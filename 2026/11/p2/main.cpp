#include <algorithm>
#include <cassert>
#include <format>
#include <iostream>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <print>
#include <ranges>
#include <stdexcept>
#include <tuple>
#include <utility>

#include "../../variantutil.hpp"
#include "../task.hpp"

namespace
{
class RangeTree
{
    struct Node;
    using NodePtr = std::shared_ptr<Node>;

    static constexpr auto MARGIN_MIN = std::numeric_limits<task::LVal>::min();
    static constexpr auto MARGIN_MAX = std::numeric_limits<task::LVal>::max();

public:
    struct Margins
    {
        task::LVal left = MARGIN_MIN;
        task::LVal right = MARGIN_MAX;
    };

    explicit RangeTree(task::LVal value)
        : root(std::make_shared<Node>(value, 1, Margins{.left = 0, .right = 0},
                                      1, std::nullopt))
    {
    }

    [[nodiscard]]
    auto count() const
    {
        return root->count;
    }

    [[nodiscard]]
    Margins getMargins() const
    {
        const auto [minMargin, maxMargin] = std::minmax({
            std::saturating_mul(
                std::saturating_add(root->margins.left, root->offset),
                root->mult),
            std::saturating_mul(
                std::saturating_add(root->margins.right, root->offset),
                root->mult),
        });
        return {
            .left = minMargin,
            .right = maxMargin,
        };
    }

    [[nodiscard]]
    RangeTree move(const task::LVal offset, const task::LVal mult) const
    {
        return RangeTree(std::make_shared<Node>(offset, mult,
                                                this->getMargins(), root->count,
                                                Children{NodePtr{}, root}));
    }
    [[nodiscard]]
    std::optional<RangeTree> cut(const Margins &margins) const
    {
        const auto count = calcCount(root, margins);
        const auto baseMargins = this->getMargins();
        Margins cutMargins{
            .left = std::max({margins.left, baseMargins.left}),
            .right = std::min({margins.right, baseMargins.right}),
        };
        if(count > 0)
        {
            assert(cutMargins.left <= cutMargins.right);
            return RangeTree(std::make_shared<Node>(0, 1, cutMargins, count,
                                                    Children{NodePtr{}, root}));
        }
        return std::nullopt;
    }
    [[nodiscard]]
    static RangeTree combine(const RangeTree &left, const RangeTree &right)
    {
        if(left.getMargins().right > right.getMargins().left)
        {
            return combine(right, left);
        }
        assert(left.root);
        assert(right.root);
        const auto leftMargins = left.getMargins();
        const auto rightMargins = right.getMargins();
        assert(leftMargins.right < rightMargins.left);
        const auto offset = -rightMargins.left;
        const Margins combinedMargins{
            .left = std::saturating_add(leftMargins.left, offset),
            .right = std::saturating_add(rightMargins.right, offset),
        };
        return RangeTree(std::make_shared<Node>(
            -offset, 1, combinedMargins, left.root->count + right.root->count,
            Children{left.move(offset, 1).root, right.move(offset, 1).root}));
    }

    [[nodiscard]]
    auto count(const Margins &margins) const
    {
        return calcCount(this->root, margins);
    }

private:
    using Children = std::tuple<NodePtr, NodePtr>;
    struct Node
    {
        task::LVal offset{};
        task::LVal mult{};
        Margins margins;
        task::ULVal count{};
        std::optional<Children> children;
    };

    explicit RangeTree(NodePtr node) : root(std::move(node))
    {
    }

    [[nodiscard]]
    static task::ULVal calcCount(const NodePtr &node, const Margins &margins)
    {
        if(margins.left > margins.right)
        {
            return 0;
        }
        auto [minMargin, maxMargin] = std::minmax({
            std::saturating_sub(std::saturating_mul(margins.left, node->mult),
                                node->offset),
            std::saturating_sub(std::saturating_mul(margins.right, node->mult),
                                node->offset),
        });
        if(node->children)
        {
            if(minMargin <= node->margins.left &&
               maxMargin >= node->margins.right)
            {
                return node->count;
            }
            minMargin = std::max({minMargin, node->margins.left});
            maxMargin = std::min({maxMargin, node->margins.right});
            if(!std::get<0>(*node->children))
            {
                const auto &right = std::get<1>(*node->children);
                assert(right);
                return calcCount(right,
                                 {.left = minMargin, .right = maxMargin});
            }
            task::ULVal count = 0;
            if(minMargin < 0)
            {
                assert(std::get<0>(*node->children));
                count +=
                    calcCount(std::get<0>(*node->children),
                              Margins{
                                  .left = minMargin,
                                  .right = std::min(
                                      {static_cast<task::LVal>(-1), maxMargin}),
                              });
            }
            if(maxMargin >= 0)
            {
                assert(std::get<1>(*node->children));
                count +=
                    calcCount(std::get<1>(*node->children),
                              Margins{
                                  .left = std::max(
                                      {static_cast<task::LVal>(0), minMargin}),
                                  .right = maxMargin,
                              });
            }
            return count;
        }
        if(minMargin >= 0 && maxMargin <= 0)
        {
            return node->count;
        }
        return 0;
    }

    NodePtr root;
};

struct FusedArith
{
    task::LVal offset{};
    task::LVal mult{};
};

constexpr task::LVal arithMult(const task::Arith operation)
{
    switch(operation)
    {
    case task::Arith::PLUS:
        return 1;
    case task::Arith::MINUS:
        return -1;
    }
    std::unreachable();
}

constexpr FusedArith inverseArithOperation(const task::Arith operation,
                                           const task::Arg &left,
                                           const task::Arg &right)
{
    return std::visit(
        variantutil::match(
            [&](const task::AccArg &, const task::ConstArg &arg) -> FusedArith {
                return {
                    .offset =
                        arithMult(task::inverseArith(operation)) * arg.value,
                    .mult = 1,
                };
            },
            [&](const task::ConstArg &arg, const task::AccArg &) -> FusedArith {
                return {
                    .offset = -arg.value,
                    .mult = (operation == task::Arith::MINUS ? -1 : 1),
                };
            },
            [](const auto &, const auto &) -> FusedArith {
                throw std::domain_error("invalid for reverse");
            }),
        left, right);
}

constexpr auto inverseCond(const task::Logic operation, const task::Arg &left,
                           const task::Arg &right)
{
    using Result = std::tuple<task::Logic, task::LVal>;
    return std::visit(
        variantutil::match(
            [&](const task::AccArg &, const task::ConstArg &arg) -> Result {
                return {operation, arg.value};
            },
            [&](const task::ConstArg &arg, const task::AccArg &) -> Result {
                return {task::inverseLogic(operation), arg.value};
            },
            [](const auto &, const auto &) -> Result {
                throw std::domain_error("invalid for reverse");
            }),
        left, right);
}

task::ULVal reverseExecute(const task::Instructions &instructions,
                           const task::LVal output)
{
    RangeTree cands(output);
    for(const auto &[idx, instr] :
        instructions | std::views::reverse | std::views::enumerate)
    {
        cands = std::visit(
            variantutil::match(
                [&](const task::ArithInstruction &arith) {
                    const auto [offset, mult] = inverseArithOperation(
                        arith.op, arith.left, arith.right);
                    return cands.move(offset, mult);
                },
                [&](const task::CondInstruction &cond) {
                    const auto [operation, val] = inverseCond(
                        cond.cond.op, cond.cond.left, cond.cond.right);
                    auto maybeLeft = [&] {
                        const auto [operation, val] = inverseCond(
                            cond.cond.op, cond.cond.left, cond.cond.right);
                        switch(operation)
                        {
                        case task::Logic::LESS:
                            return cands.cut({.left = val});
                        case task::Logic::GREATER:
                            return cands.cut({.right = val});
                        }
                        std::unreachable();
                    }();
                    auto maybeRight = [&] {
                        const auto [offset, mult] = inverseArithOperation(
                            cond.instr.op, cond.instr.left, cond.instr.right);
                        switch(operation)
                        {
                        case task::Logic::LESS:
                            return cands.move(offset, mult)
                                .cut({.right = val - 1});
                        case task::Logic::GREATER:
                            return cands.move(offset, mult)
                                .cut({.left = val + 1});
                        }
                        std::unreachable();
                    }();
                    if(maybeLeft && maybeRight)
                    {
                        return RangeTree::combine(*maybeLeft, *maybeRight);
                    }
                    if(maybeLeft)
                    {
                        return std::move(*maybeLeft);
                    }
                    assert(maybeRight);
                    return std::move(*maybeRight);
                }),
            instr);
    }
    return cands.count();
}
}

int main()
{
    constexpr task::LVal OUTPUT = 2026;
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    std::println("{}", reverseExecute(*maybeInput, OUTPUT));
    return 0;
}

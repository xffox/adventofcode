#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <functional>
#include <ranges>
#include <utility>
#include <vector>

#include "../matrix.hpp"

namespace task
{
using uval = unsigned int;
using ulval = unsigned long long int;
using Board = std::vector<std::vector<ulval>>;

enum class Op : std::uint8_t
{
    ADD,
    MULT,
};

struct Homework
{
    Board nums;
    std::vector<Op> ops;
};

constexpr ulval execOp(const Op operation, const ulval left, const ulval right)
{
    switch(operation)
    {
    case Op::ADD:
        return left + right;
    case Op::MULT:
        return left * right;
    }
    std::unreachable();
}

constexpr ulval initOpValue(const Op operation)
{
    switch(operation)
    {
    case Op::ADD:
        return 0;
    case Op::MULT:
        return 1;
    }
    std::unreachable();
}

constexpr task::ulval exec(const task::Homework &homework)
{
    assert(homework.nums.size() == homework.ops.size());
    return std::ranges::fold_left(
        std::views::zip(homework.nums, homework.ops) |
            std::views::transform([](const auto &entry) {
                const auto &[col, operation] = entry;
                return std::ranges::fold_left(
                    col, initOpValue(operation),
                    [operation](const auto res, const auto val) {
                        return execOp(operation, res, val);
                    });
            }),
        static_cast<ulval>(0), std::plus<>{});
}
}

#endif

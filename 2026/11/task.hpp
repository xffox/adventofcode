#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <cstdint>
#include <expected>
#include <format>
#include <functional>
#include <istream>
#include <iterator>
#include <optional>
#include <ranges>
#include <regex>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include "../base.hpp"
#include "../variantutil.hpp"

namespace task
{
using Val = int;
using LVal = long long int;
using ULVal = unsigned long long int;
struct AccArg
{
};
struct ConstArg
{
    LVal value{};
};
enum class Arith : std::uint8_t
{
    PLUS,
    MINUS,
};
enum class Logic : std::uint8_t
{
    LESS,
    GREATER,
};
using Arg = std::variant<AccArg, ConstArg>;
struct ArithInstruction
{
    Arg left;
    Arg right;
    Arith op{};
};
struct LogicCond
{
    Arg left;
    Arg right;
    Logic op{};
};
struct CondInstruction
{
    ArithInstruction instr;
    LogicCond cond;
};
using Instruction = std::variant<ArithInstruction, CondInstruction>;
using Instructions = std::vector<Instruction>;

std::expected<Instructions, std::string> readInput(std::istream &stream)
{
    using Result = std::expected<Instruction, std::string>;
    constexpr auto parseArg = [](std::string_view value) -> std::optional<Arg> {
        if(value == "acc")
        {
            return AccArg{};
        }
        return base::readValue<LVal>(value).transform(
            [](const auto val) { return Arg{ConstArg{val}}; });
    };
    constexpr auto parseArith =
        [](std::string_view value) -> std::optional<Arith> {
        if(value == "+")
        {
            return Arith::PLUS;
        }
        if(value == "-")
        {
            return Arith::MINUS;
        }
        return std::nullopt;
    };
    constexpr auto parseLogic =
        [](std::string_view value) -> std::optional<Logic> {
        if(value == "<")
        {
            return Logic::LESS;
        }
        if(value == ">")
        {
            return Logic::GREATER;
        }
        return std::nullopt;
    };
    std::vector<
        std::tuple<std::regex, std::function<Result(const std::smatch &)>>>
        parsers{
            {
                std::regex(R"(acc = (-?\d+|acc) (\+|-) (-?\d+|acc))"),
                [&](const auto &match) -> Result {
                    const auto fst = parseArg(match[1].str());
                    const auto operation = parseArith(match[2].str());
                    const auto snd = parseArg(match[3].str());
                    if(!fst || !snd || !operation)
                    {
                        return std::unexpected("invalid arg");
                    }
                    return ArithInstruction{
                        .left = *fst,
                        .right = *snd,
                        .op = *operation,
                    };
                },
            },
            {
                std::regex(
                    R"(acc = (-?\d+|acc) (\+|-) (-?\d+|acc) if (-?\d+|acc) (<|>) (-?\d+|acc))"),
                [&](const auto &match) -> Result {
                    const auto fst = parseArg(match[1].str());
                    const auto operation = parseArith(match[2].str());
                    const auto snd = parseArg(match[3].str());
                    const auto condFst = parseArg(match[4].str());
                    const auto logic = parseLogic(match[5].str());
                    const auto condSnd = parseArg(match[6].str());
                    if(!fst || !snd || !operation || !condFst || !logic ||
                       !condSnd)
                    {
                        return std::unexpected("invalid arg");
                    }
                    return CondInstruction{
                        .instr =
                            ArithInstruction{
                                .left = *fst,
                                .right = *snd,
                                .op = *operation,
                            },
                        .cond =
                            LogicCond{
                                .left = *condFst,
                                .right = *condSnd,
                                .op = *logic,
                            },
                    };
                },
            },
    };
    Instructions instructions;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator<char>{stream},
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        const auto lineStr = line | std::ranges::to<std::string>();
        if(lineStr.empty())
        {
            continue;
        }
        bool found = false;
        for(const auto &[pattern, parser] : parsers)
        {
            std::smatch match;
            if(std::regex_match(lineStr, match, pattern))
            {
                if(const auto maybeInstruction = parser(match))
                {
                    found = true;
                    instructions.push_back(*maybeInstruction);
                }
                else
                {
                    return std::unexpected(
                        std::format("instruction not parsed: {}", lineStr));
                }
            }
        }
        if(!found)
        {
            return std::unexpected(
                std::format("instruction not recognized: {}", lineStr));
        }
    }
    return instructions;
}

constexpr auto arithOperation(const Arith operation, const LVal left,
                              const LVal right)
{
    switch(operation)
    {
    case Arith::PLUS:
        return left + right;
    case Arith::MINUS:
        return left - right;
    }
    std::unreachable();
}
constexpr auto logicOperation(const Logic operation, const LVal left,
                              const LVal right)
{
    switch(operation)
    {
    case Logic::LESS:
        return left < right;
    case Logic::GREATER:
        return left > right;
    }
    std::unreachable();
}

constexpr auto inverseArith(const Arith operation)
{
    switch(operation)
    {
    case Arith::PLUS:
        return Arith::MINUS;
    case Arith::MINUS:
        return Arith::PLUS;
    }
    std::unreachable();
}

constexpr auto inverseLogic(const Logic operation)
{
    switch(operation)
    {
    case Logic::LESS:
        return Logic::GREATER;
    case Logic::GREATER:
        return Logic::LESS;
    }
    std::unreachable();
}

struct State
{
    LVal acc{};
};

namespace inner_task
{
    constexpr auto accessArg(const State &state, const Arg &arg)
    {
        return std::visit(
            variantutil::match([](const ConstArg &val) { return val.value; },
                               [&state](const AccArg &) { return state.acc; }),
            arg);
    }
}

constexpr bool execCond(const State &state, const LogicCond &cond)
{
    return logicOperation(cond.op, inner_task::accessArg(state, cond.left),
                          inner_task::accessArg(state, cond.right));
}

inline LVal execute(const Instructions &instructions, LVal acc)
{
    State state{
        .acc = acc,
    };
    const auto runArith = [&state](const ArithInstruction &arith) {
        return arithOperation(arith.op,
                              inner_task::accessArg(state, arith.left),
                              inner_task::accessArg(state, arith.right));
    };
    for(const auto &instr : instructions)
    {
        const auto res = std::visit(
            variantutil::match(runArith,
                               [&state, runArith](const CondInstruction &cond) {
                                   if(execCond(state, cond.cond))
                                   {
                                       return runArith(cond.instr);
                                   }
                                   return state.acc;
                               }),
            instr);
        state.acc = res;
    }
    return state.acc;
}
}

#endif

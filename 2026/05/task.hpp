#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <array>
#include <expected>
#include <format>
#include <functional>
#include <istream>
#include <iterator>
#include <ranges>
#include <regex>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

#include "../base.hpp"
#include "../variantutil.hpp"

namespace task
{
using UVal = unsigned int;
using UChar = unsigned char;
struct ButtonAppend
{
    UChar val{};
};
struct ButtonMult
{
    UVal val{};
};
struct ButtonDiv
{
    UVal val{};
};
struct ButtonReplace
{
    UChar src{};
    UChar dst{};
};
struct ButtonOct
{
};
struct ButtonBackspace
{
};
using Button = std::variant<ButtonAppend, ButtonMult, ButtonDiv, ButtonReplace,
                            ButtonOct, ButtonBackspace>;

namespace detail_task
{
    constexpr UVal BASE = 10;
}

inline std::expected<std::vector<Button>, std::string> readInput(
    std::istream &stream)
{
    using ParserRes = std::expected<Button, std::string>;
    const auto parsers = std::to_array<
        std::tuple<std::regex, std::function<ParserRes(const std::smatch &)>>>({
        {std::regex(R"(\[(\d)\])"),
         [](const std::smatch &match) -> ParserRes {
             if(const auto maybeVal = base::readValue<UChar>(match[1].str()))
             {
                 return Button{ButtonAppend{*maybeVal}};
             }
             return std::unexpected("invalid value");
         }},
        {std::regex(R"(\[\*(\d+)\])"),
         [](const std::smatch &match) -> ParserRes {
             if(const auto maybeVal = base::readValue<UVal>(match[1].str()))
             {
                 return Button{ButtonMult{*maybeVal}};
             }
             return std::unexpected("invalid value");
         }},
        {std::regex(R"(\[/(\d+)\])"),
         [](const std::smatch &match) -> ParserRes {
             if(const auto maybeVal = base::readValue<UVal>(match[1].str()))
             {
                 return Button{ButtonDiv{*maybeVal}};
             }
             return std::unexpected("invalid value");
         }},
        {std::regex(R"(\[(\d)->(\d)\])"),
         [](const std::smatch &match) -> ParserRes {
             if(const auto maybeFst = base::readValue<UChar>(match[1].str()))
             {
                 if(const auto maybeSnd =
                        base::readValue<UChar>(match[2].str()))
                 {
                     return Button{
                         ButtonReplace{.src = *maybeFst, .dst = *maybeSnd}};
                 }
             }
             return std::unexpected("invalid value");
         }},
        {std::regex(R"(\[oct\])"),
         [](const std::smatch &) { return Button{ButtonOct{}}; }},
        {std::regex(R"(\[bksp\])"),
         [](const std::smatch &) { return Button{ButtonBackspace{}}; }},
    });
    std::vector<Button> buttons;
    for(const auto &button :
        std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::filter([](const char val) { return val != '\n'; }) |
            std::views::lazy_split(' '))
    {
        const auto buttonStr = button | std::ranges::to<std::string>();
        bool found = false;
        for(const auto &[pattern, func] : parsers)
        {
            std::smatch match;
            if(std::regex_match(buttonStr, match, pattern))
            {
                if(const auto maybeButton = func(match))
                {
                    buttons.push_back(*maybeButton);
                }
                else
                {
                    return std::unexpected(
                        std::format("button parse failed: \"{}\": {}",
                                    buttonStr, maybeButton.error()));
                }
                found = true;
                break;
            }
        }
        if(!found)
        {
            return std::unexpected(
                std::format("button unrecognized: \"{}\"", buttonStr));
        }
    }
    return buttons;
}

constexpr UVal eval(const UVal value, const Button &button)
{
    return std::visit(
        variantutil::match(
            [=](const ButtonAppend &append) {
                return (value * detail_task::BASE) + append.val;
            },
            [=](const ButtonMult &mult) { return value * mult.val; },
            [=](const ButtonDiv &div) { return value / div.val; },
            [=](const ButtonReplace &replace) {
                auto cur = value;
                decltype(cur) res = 0;
                decltype(cur) mult = 1;
                do
                {
                    auto rpl = cur % detail_task::BASE;
                    if(rpl == replace.src)
                    {
                        rpl = replace.dst;
                    }
                    res = res + (mult * rpl);
                    mult *= detail_task::BASE;
                    cur /= detail_task::BASE;
                } while(cur != 0);
                return res;
            },
            [=](const ButtonOct &) {
                constexpr UVal TGT_BASE = 8;
                UVal res = 0;
                UVal mult = 1;
                for(auto cur = value; cur != 0;
                    cur /= TGT_BASE, mult *= detail_task::BASE)
                {
                    res = res + (mult * (cur % TGT_BASE));
                }
                return res;
            },
            [=](const ButtonBackspace &) { return value / detail_task::BASE; }),
        button);
}

constexpr auto countDigits(UVal value)
{
    UVal res = 0;
    do
    {
        ++res;
        value /= detail_task::BASE;
    } while(value != 0);
    return res;
}
}

#endif

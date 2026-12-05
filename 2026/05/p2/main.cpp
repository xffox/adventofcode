#include <algorithm>
#include <concepts>
#include <format>
#include <functional>
#include <iostream>
#include <print>
#include <ranges>
#include <stdexcept>
#include <unordered_set>
#include <utility>

#include "../task.hpp"

namespace
{
static_assert(task::countDigits(0) == 1);
static_assert(task::countDigits(3) == 1);
static_assert(task::countDigits(1234) == 4);
static_assert(task::countDigits(16289) == 5);

template<std::ranges::forward_range R>
requires std::same_as<std::ranges::range_value_t<R>, task::Button>
task::UVal solve(const R &buttons)
{
    constexpr task::UVal MAX_DIGITS = 4;
    std::unordered_set<task::UVal> values{0};
    while(true)
    {
        decltype(values) nextValues = values;
        for(const auto val : values)
        {
            for(const auto &button : buttons)
            {
                const auto res = task::eval(val, button);
                if(task::countDigits(res) <= MAX_DIGITS)
                {
                    nextValues.insert(res);
                }
            }
        }
        if(nextValues.size() == values.size())
        {
            break;
        }
        values = std::move(nextValues);
    }
    return std::ranges::fold_left(values, static_cast<task::UVal>(0),
                                  std::plus{});
}
}

int main()
{
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    std::println("{}", solve(*maybeInput));
    return 0;
}

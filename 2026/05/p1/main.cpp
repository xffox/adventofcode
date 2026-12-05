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
template<std::ranges::forward_range R>
requires std::same_as<std::ranges::range_value_t<R>, task::Button>
task::UVal solve(const R &buttons)
{
    constexpr task::UVal DEPTH = 3;
    std::unordered_set<task::UVal> values{0};
    for(auto i = decltype(DEPTH){0}; i < DEPTH; ++i)
    {
        decltype(values) nextValues = values;
        for(const auto val : values)
        {
            for(const auto &button : buttons)
            {
                nextValues.insert(task::eval(val, button));
            }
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

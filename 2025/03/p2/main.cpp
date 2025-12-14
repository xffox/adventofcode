#include <algorithm>
#include <format>
#include <functional>
#include <iostream>
#include <ranges>
#include <stdexcept>

#include "../task.hpp"

namespace
{
template<std::ranges::forward_range R>
task::ulval sumJoltages(const R &banks)
{
    constexpr task::uval size = 12;
    return std::ranges::fold_left(
        banks | std::views::transform([](const auto &ratings) {
            return task::maxJoltage(ratings, size);
        }),
        static_cast<task::ulval>(0), std::plus<>{});
}
}

int main()
{
    const auto maybeInput = task::parseInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    std::cout << sumJoltages(*maybeInput) << '\n';
    return 0;
}

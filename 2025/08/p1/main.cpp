#include <algorithm>
#include <format>
#include <functional>
#include <iostream>
#include <ranges>
#include <stdexcept>

#include "../task.hpp"

namespace
{

template<std::ranges::random_access_range R>
task::uval findConnections(const R &positions, const task::uval connectionCount)
{
    constexpr task::uval LARGEST_COUNT = 3;
    task::CircuitBuilder builder(positions);
    for(auto i = decltype(connectionCount){0}; i < connectionCount; ++i)
    {
        builder.step();
    }
    auto sizes = builder.circuitSizes();
    const auto count =
        std::min({LARGEST_COUNT, static_cast<task::uval>(sizes.size())});
    std::ranges::nth_element(sizes, std::ranges::begin(sizes) + count,
                             std::greater<>{});
    return std::ranges::fold_left(sizes | std::views::take(count),
                                  static_cast<task::uval>(1),
                                  std::multiplies<>{});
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
    const auto &[connectionCount, positions] = *maybeInput;
    std::cout << findConnections(positions, connectionCount) << '\n';
    return 0;
}

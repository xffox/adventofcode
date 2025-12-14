#include <format>
#include <iostream>
#include <optional>
#include <ranges>
#include <stdexcept>

#include "../task.hpp"

namespace
{

template<std::ranges::random_access_range R>
task::ulval findLast(const R &positions)
{
    task::CircuitBuilder builder(positions);
    std::optional<task::Pair> lastPair;
    while(builder.circuitCount() > 1)
    {
        lastPair = builder.step();
        if(!lastPair)
        {
            break;
        }
    }
    if(lastPair)
    {
        const auto &[fst, snd] = *lastPair;
        return static_cast<task::ulval>(positions.at(fst).x) *
               static_cast<task::ulval>(positions.at(snd).x);
    }
    return 0;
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
    std::cout << findLast(positions) << '\n';
    return 0;
}

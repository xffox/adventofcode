#include <format>
#include <iostream>
#include <print>
#include <stdexcept>
#include <utility>

#include "../task.hpp"

int main()
{
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    const auto &[connections, coords, tgt] = *maybeInput;
    const auto maybeGrid = task::buildGrid(connections);
    if(!maybeGrid)
    {
        throw std::domain_error(
            std::format("invalid grid: {}", maybeGrid.error()));
    }
    const auto maybeRes = task::middleLight(*maybeGrid);
    if(!maybeRes)
    {
        throw std::domain_error(std::format("middle not found"));
    }
    std::println("{}", std::to_underlying(*maybeRes));
    return 0;
}

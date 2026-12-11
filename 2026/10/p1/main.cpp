#include <algorithm>
#include <cassert>
#include <expected>
#include <format>
#include <functional>
#include <iostream>
#include <print>
#include <set>
#include <stdexcept>
#include <string>

#include "../task.hpp"

namespace
{

std::expected<task::UVal, std::string> shelterStepsBroadcast(
    const task::World &world)
{
    // assuming robots are independent
    task::UVal total = 0;
    auto shelters = world.shelters;
    for(const auto &robot : world.robots)
    {
        if(const auto maybeRes = task::findPath(world.board, robot, shelters))
        {
            const auto &[dst, shelter] = *maybeRes;
            total += dst;
            const auto eraseRes = shelters.erase(shelter);
            assert(eraseRes > 0);
        }
        else
        {
            return std::unexpected(
                std::format("path not found for: {}", robot));
        }
    }
    return total;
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
    std::println("{}",
                 std::ranges::fold_left(
                     *maybeInput | std::views::transform([](const auto &input) {
                         return shelterStepsBroadcast(input).value();
                     }),
                     static_cast<task::ULVal>(1), std::multiplies{}));
    return 0;
}

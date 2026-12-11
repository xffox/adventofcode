#include <format>
#include <iostream>
#include <print>
#include <stdexcept>

#include "../task.hpp"

int main()
{
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    const auto res = task::deduceInitial(*maybeInput);
    std::println("{}", task::boardCost(res));
    return 0;
}

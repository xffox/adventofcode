#include <format>
#include <iostream>
#include <print>
#include <stdexcept>

#include "../task.hpp"

int main()
{
    constexpr task::LVal INPUT = 2026;
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    std::println("{}", task::execute(*maybeInput, INPUT));
    return 0;
}

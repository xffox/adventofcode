#include <format>
#include <iostream>
#include <print>
#include <stdexcept>

#include "../task.hpp"

int main()
{
    constexpr task::ULVal OFFSET = 100000000000000;
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    auto input = *maybeInput;
    input.start += OFFSET;
    std::println("{}", generatePassword(input));
    return 0;
}

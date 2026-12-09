#include <format>
#include <iostream>
#include <print>
#include <stdexcept>
#include <string_view>

#include "../task.hpp"

int main()
{
    constexpr std::string_view TARGET = "SHOVEL";
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    const auto maybeRes = task::findLocation(*maybeInput, task::Name(TARGET));
    if(!maybeRes)
    {
        throw std::domain_error("location not found");
    }
    std::println("{},{}", maybeRes->r, maybeRes->c);
    return 0;
}

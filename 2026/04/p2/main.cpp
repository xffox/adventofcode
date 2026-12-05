#include <iostream>
#include <print>
#include <ranges>

#include "../task.hpp"

int main()
{
    const auto input = task::readInput(std::cin);
    const auto barcode =
        input | std::views::join | std::ranges::to<task::Barcode>();
    std::println("{}", task::cost(barcode));
    return 0;
}

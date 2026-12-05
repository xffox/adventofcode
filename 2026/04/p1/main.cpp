#include <algorithm>
#include <functional>
#include <iostream>
#include <print>
#include <ranges>

#include "../task.hpp"

int main()
{
    const auto input = task::readInput(std::cin);
    std::println(
        "{}", std::ranges::fold_left(input | std::views::transform(task::cost),
                                     static_cast<task::UVal>(0), std::plus{}));
    return 0;
}

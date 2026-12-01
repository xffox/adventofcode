#include <iostream>
#include <print>

#include "../task.hpp"

int main()
{
    const auto ids = task::readInput(std::cin);
    std::println("{}", task::solve<false>(ids));
    return 0;
}

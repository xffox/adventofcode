#include <format>
#include <iostream>
#include <stdexcept>
#include <tuple>

#include "../task.hpp"

int main()
{
    const auto maybeDiagram = task::parseDiagram(std::cin);
    if(!maybeDiagram)
    {
        throw std::invalid_argument(
            std::format("invalid diagram: {}", maybeDiagram.error()));
    }
    std::cout << task::evolve(
                     std::get<0>(*maybeDiagram), std::get<1>(*maybeDiagram),
                     [](const auto val) { return std::tuple{val + 1, 0}; }) -
                     1
              << '\n';
    return 0;
}

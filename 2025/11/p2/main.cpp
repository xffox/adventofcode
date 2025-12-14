#include <format>
#include <iostream>
#include <stdexcept>

#include "../task.hpp"

int main()
{
    const auto maybeDevices = task::parseDevices(std::cin);
    if(!maybeDevices)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeDevices.error()));
    }
    const task::Node START("svr");
    const task::Node END("out");
    std::cout << task::countPaths(*maybeDevices, START, END, {"dac", "fft"})
              << '\n';
    return 0;
}

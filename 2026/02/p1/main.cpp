#include <iostream>
#include <print>
#include <string_view>

#include "../task.hpp"

namespace
{
task::UVal exec(std::string_view program)
{
    task::UVal cur = 0;
    task::UVal pos = 0;
    for(const auto idx : task::asIndices(program))
    {
        auto diff = (idx + task::MOD - cur) % task::MOD;
        if(diff == 0)
        {
            diff = task::MOD;
        }
        pos += diff;
        cur = idx;
    }
    return pos;
}
}

int main()
{
    const auto input = task::readInput(std::cin);
    std::println("{}", exec(input));
    return 0;
}

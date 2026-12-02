#include <iostream>
#include <iterator>
#include <print>
#include <string_view>
#include <unordered_map>

#include "../task.hpp"

namespace
{
task::UVal maxPossibleDist(std::string_view program)
{
    std::unordered_map<task::UVal, task::UVal> counts;
    for(const auto idx : task::asIndices(program))
    {
        const auto iter = counts.emplace(idx, 0).first;
        iter->second += 1;
    }
    task::UVal cur = 0;
    task::UVal result = 0;
    while(!counts.empty())
    {
        for(task::UVal dist = task::MOD;; dist -= 1)
        {
            const auto nxt = (cur + dist) % task::MOD;
            const auto iter = counts.find(nxt);
            if(iter != std::end(counts))
            {
                result += dist;
                result += task::MOD * (iter->second - 1);
                counts.erase(iter);
                cur = nxt;
                break;
            }
        }
    }
    return result;
}
}

int main()
{
    const auto input = task::readInput(std::cin);
    std::println("{}", maxPossibleDist(input));
    return 0;
}

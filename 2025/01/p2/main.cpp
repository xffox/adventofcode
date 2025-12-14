#include <cmath>
#include <format>
#include <iostream>
#include <ranges>
#include <stdexcept>

#include "../task.hpp"

namespace
{
template<std::ranges::forward_range R>
task::uval countZeros(const R &diffs)
{
    constexpr task::val mod = 100;
    constexpr task::uval start = 50;
    task::uval cnt = 0;
    task::val cur = start;
    for(const auto diff : diffs)
    {
        cnt += abs(diff / mod);
        const auto prev = cur;
        cur += (diff % mod);
        cnt += (cur >= mod) || (prev > 0 && cur <= 0);
        cur = (cur + mod) % mod;
    }
    return cnt;
}
}

int main()
{
    const auto maybeVals = task::parseInput(std::cin);
    if(!maybeVals)
    {
        throw std::runtime_error(
            std::format("invalid input: {}", maybeVals.error()));
    }
    std::cout << countZeros(*maybeVals) << '\n';
    return 0;
}

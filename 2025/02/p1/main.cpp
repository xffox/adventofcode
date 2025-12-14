#include <algorithm>
#include <format>
#include <iostream>
#include <ranges>
#include <stdexcept>

#include "../task.hpp"

namespace
{
constexpr auto arithSum(const auto start, const auto end)
{
    return (end + start) * (end - start + 1) / 2;
}

template<std::ranges::forward_range R>
task::ulval sumInvalidIDs(const R &ranges)
{
    task::ulval res{};
    for(const auto &rng : ranges)
    {
        const auto begDigits = task::digits(rng.beg);
        const auto endDigits = task::digits(rng.end);
        for(auto ds = begDigits; ds <= endDigits; ++ds)
        {
            if(ds % 2 == 0)
            {
                const auto minVal =
                    std::max({task::powBase(ds) / task::BASE,
                              static_cast<task::ulval>(rng.beg)});
                const auto maxVal = std::min(
                    {task::powBase(ds) - 1, static_cast<task::ulval>(rng.end)});
                const auto halfBase = task::powBase(ds / 2);
                const task::ulval start =
                    (minVal / halfBase) +
                    (minVal / halfBase < minVal % halfBase);
                const task::ulval end = (maxVal / halfBase) -
                                        (maxVal / halfBase > maxVal % halfBase);
                if(start <= end)
                {
                    const auto sum = arithSum(start, end);
                    res += sum + (sum * halfBase);
                }
            }
        }
    }
    return res;
}
}

int main()
{
    const auto maybeInput = task::parseInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    std::cout << sumInvalidIDs(*maybeInput) << '\n';
    return 0;
}

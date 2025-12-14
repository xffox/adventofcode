#include <algorithm>
#include <cassert>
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

constexpr task::ulval sumForChunk(const task::ulval minVal,
                                  const task::ulval maxVal,
                                  const task::uval chunk)
{
    const auto ds = task::digits(minVal);
    const auto base = task::powBase(chunk);
    assert(base > 0);
    const auto unfold = [=](const task::ulval value) {
        task::ulval res = 0;
        for(task::uval i = 0; i < ds; i += chunk)
        {
            res = (res * base) + value;
        }
        return res;
    };
    const auto topBase = task::powBase(ds - chunk);
    auto start = minVal / topBase;
    start += static_cast<task::ulval>(minVal > unfold(start));
    auto end = maxVal / topBase;
    end -= static_cast<task::ulval>(maxVal < unfold(end));
    if(start <= end)
    {
        task::ulval sum = 0;
        const auto coef = arithSum(start, end);
        for(task::uval i = 0; i < ds; i += chunk)
        {
            sum += coef * task::powBase(i);
        }
        const auto startFull = unfold(start);
        const auto endFull = unfold(end);
        for(task::uval divChunk = 1; divChunk < chunk; ++divChunk)
        {
            if(chunk % divChunk == 0)
            {
                sum -= sumForChunk(startFull, endFull, divChunk);
            }
        }
        return sum;
    }
    return static_cast<task::ulval>(0);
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
            const auto minVal = std::max({task::powBase(ds) / task::BASE,
                                          static_cast<task::ulval>(rng.beg)});
            const auto maxVal = std::min(
                {task::powBase(ds) - 1, static_cast<task::ulval>(rng.end)});
            const auto maxChunk = ds / 2;
            for(task::uval chunk = 1; chunk <= maxChunk; ++chunk)
            {
                if(ds % chunk != 0)
                {
                    continue;
                }
                res += sumForChunk(minVal, maxVal, chunk);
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

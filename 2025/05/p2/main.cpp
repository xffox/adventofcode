#include <format>
#include <iostream>
#include <map>
#include <stdexcept>

#include "../task.hpp"

namespace
{
task::ulval countFresh(const task::Inventory &inventory)
{
    using Diff = int;
    std::multimap<task::ulval, Diff> diffs;
    for(const auto &range : inventory.fresh)
    {
        diffs.emplace(range.beg, 1);
        diffs.emplace(range.end + 1, -1);
    }
    task::ulval res{};
    task::ulval prev = 0;
    Diff curDiff = 0;
    for(const auto &[val, diff] : diffs)
    {
        if(curDiff > 0)
        {
            res += val - prev;
        }
        curDiff += diff;
        prev = val;
    }
    return res;
}
}

int main()
{
    const auto maybeInventory = task::parseInventory(std::cin);
    if(!maybeInventory)
    {
        throw std::invalid_argument(
            std::format("invalid inventory: {}", maybeInventory.error()));
    }
    std::cout << countFresh(*maybeInventory) << '\n';
    return 0;
}

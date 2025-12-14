#include <algorithm>
#include <format>
#include <iostream>
#include <stdexcept>

#include "../task.hpp"

namespace
{
task::uval countFresh(const task::Inventory &inventory)
{
    return std::ranges::count_if(
        inventory.ingredients, [&inventory](const auto ingredient) {
            return std::ranges::any_of(
                inventory.fresh, [ingredient](const auto &range) {
                    return ingredient >= range.beg && ingredient <= range.end;
                });
        });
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

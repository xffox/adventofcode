#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <ranges>
#include <string>
#include <vector>

#include "../base.hpp"

namespace task
{
using uval = unsigned int;
using ulval = unsigned long long int;

struct Range
{
    ulval beg{};
    ulval end{};
};
struct Inventory
{
    std::vector<Range> fresh;
    std::vector<ulval> ingredients;
};

inline std::expected<Inventory, std::string> parseInventory(
    std::istream &stream)
{
    Inventory inventory{};
    auto lines = std::ranges::subrange(std::istreambuf_iterator(stream),
                                       std::istreambuf_iterator<char>{}) |
                 std::views::lazy_split('\n');
    auto lineIter = std::ranges::begin(lines);
    for(; lineIter != std::ranges::end(lines); ++lineIter)
    {
        const auto range = *lineIter | std::views::lazy_split('-') |
                           std::ranges::to<std::vector<std::string>>();
        if(range.empty())
        {
            break;
        }
        if(range.size() != 2)
        {
            return std::unexpected("invalid range");
        }
        const auto maybeBegin = base::readValue<ulval>(range[0]);
        const auto maybeEnd = base::readValue<ulval>(range[1]);
        if(!maybeBegin || !maybeEnd)
        {
            return std::unexpected("invalid range value");
        }
        inventory.fresh.emplace_back(*maybeBegin, *maybeEnd);
    }
    for(; lineIter != std::ranges::end(lines); ++lineIter)
    {
        const auto line = *lineIter | std::ranges::to<std::string>();
        if(line.empty())
        {
            continue;
        }
        const auto maybeIngredient = base::readValue<ulval>(line);
        if(!maybeIngredient)
        {
            return std::unexpected(std::format("invalid ingredient: {}", line));
        }
        inventory.ingredients.push_back(*maybeIngredient);
    }
    return inventory;
}
}

#endif

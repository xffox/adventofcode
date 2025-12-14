#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <expected>
#include <istream>
#include <iterator>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

#include "../base.hpp"
#include "../geom.hpp"

namespace task
{
using uval = unsigned int;
using ulval = unsigned long long int;
using val = int;
using Pos = geom::Pos;

inline std::expected<std::vector<Pos>, std::string> parseInput(
    std::istream &stream)
{
    constexpr uval COORDS = 2;
    std::vector<Pos> positions;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        const auto coords = line | std::views::lazy_split(',') |
                            std::views::transform([](const auto &entry) {
                                const auto str =
                                    entry | std::ranges::to<std::string>();
                                return base::readValue<val>(str);
                            }) |
                            std::ranges::to<std::vector<std::optional<val>>>();
        if(coords.empty())
        {
            continue;
        }
        if(coords.size() != COORDS ||
           std::ranges::any_of(
               coords, [](const auto &entry) { return !entry.has_value(); }))
        {
            return std::unexpected("invalid position");
        }
        // input pos is in different order
        positions.emplace_back(*coords[1], *coords[0]);
    }
    return positions;
}
}

#endif

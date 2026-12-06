#include <format>
#include <iostream>
#include <iterator>
#include <optional>
#include <print>
#include <ranges>
#include <set>
#include <stdexcept>
#include <type_traits>

#include "../task.hpp"

namespace
{
constexpr auto swapDims(const task::Pos &pos)
{
    return task::Pos{
        .r = pos.c,
        .c = pos.r,
    };
}

std::optional<task::Pos> findPos(const task::Grid &grid,
                                 const task::Coords &coords,
                                 const task::ID tgtID)
{
    task::Coords gridCoords{};
    for(const auto &[idx, coord] : coords | std::views::enumerate)
    {
        const task::ID coordID{
            static_cast<std::underlying_type_t<task::ID>>(idx + 1)};
        const auto iter = grid.find(coordID);
        if(iter == std::end(grid))
        {
            return std::nullopt;
        }
        gridCoords[idx] = iter->second;
    }
    const auto tgtIter = grid.find(tgtID);
    if(tgtIter == std::end(grid))
    {
        return std::nullopt;
    };
    auto tgtPos = tgtIter->second;
    const auto maybeMiddle = task::middleLight(grid);
    if(!maybeMiddle)
    {
        return std::nullopt;
    }
    const auto &gridMiddle = grid.at(*maybeMiddle);
    constexpr task::UVal DIRS = 4;
    constexpr task::UVal MIRRORS = 2;
    constexpr task::Pos ROTATE{0, -1};
    const auto rotate = [&](const auto &pos) {
        return gridMiddle + task::geom::rotate(pos - gridMiddle, ROTATE);
    };
    const auto mirror = [&](const auto &pos) { return swapDims(pos); };
    for(auto i = decltype(MIRRORS){0}; i < MIRRORS; ++i)
    {
        for(auto j = decltype(DIRS){0}; j < DIRS; ++j)
        {
            const auto diffs = std::views::zip(coords, gridCoords) |
                               std::views::transform([](const auto &entry) {
                                   const auto &[fst, snd] = entry;
                                   return fst - snd;
                               }) |
                               std::ranges::to<std::set<task::Pos>>();
            if(diffs.size() == 1)
            {
                return *std::begin(diffs) + tgtPos;
            }
            for(auto &pos : gridCoords)
            {
                pos = rotate(pos);
            }
            tgtPos = rotate(tgtPos);
        }
        for(auto &pos : gridCoords)
        {
            pos = mirror(pos);
        }
        tgtPos = mirror(tgtPos);
    }
    return std::nullopt;
}
}

int main()
{
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    const auto &[connections, coords, tgt] = *maybeInput;
    const auto maybeGrid = task::buildGrid(connections);
    if(!maybeGrid)
    {
        throw std::domain_error(
            std::format("invalid grid: {}", maybeGrid.error()));
    }
    const auto maybeRes = findPos(*maybeGrid, coords, tgt);
    if(!maybeRes)
    {
        throw std::domain_error(std::format("target position not found"));
    }
    std::println("{},{}", maybeRes->r, maybeRes->c);
    return 0;
}

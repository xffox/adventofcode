#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <expected>
#include <flat_map>
#include <flat_set>
#include <format>
#include <istream>
#include <iterator>
#include <optional>
#include <queue>
#include <ranges>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include "../base.hpp"
#include "../geom.hpp"

namespace task
{
namespace geom = geom;

using UVal = unsigned int;
enum class ID : UVal
{
};
using Pos = geom::Pos;
using Connections = std::flat_map<ID, std::flat_set<ID>>;
using Grid = std::flat_map<ID, Pos>;
using Coords = std::array<Pos, 3>;

inline std::expected<std::tuple<Connections, Coords, ID>, std::string>
readInput(std::istream &stream)
{
    constexpr char CON_SEP = '-';
    constexpr char OTH_SEP = ',';
    constexpr char POS_SEP = ',';
    Connections connections;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        const auto lineStr = line | std::ranges::to<std::string>();
        if(lineStr.empty())
        {
            break;
        }
        std::string_view entry = lineStr;
        const auto conSepPos = entry.find(CON_SEP);
        if(conSepPos == std::string_view::npos)
        {
            return std::unexpected(std::format("invalid entry: {}", entry));
        }
        const auto maybeFst = base::readValue<std::underlying_type_t<ID>>(
            entry.substr(0, conSepPos));
        const auto fst = ID{*maybeFst};
        if(!maybeFst)
        {
            return std::unexpected(std::format("invalid entry: {}", entry));
        }
        auto othStr = entry.substr(conSepPos + 1);
        if(othStr.empty())
        {
            return std::unexpected(std::format("invalid entry: {}", entry));
        }
        while(!othStr.empty())
        {
            auto othSepPos = othStr.find(OTH_SEP);
            if(othSepPos == std::string_view::npos)
            {
                othSepPos = othStr.size();
            }
            const auto maybeOth = base::readValue<std::underlying_type_t<ID>>(
                othStr.substr(0, othSepPos));
            if(!maybeOth)
            {
                return std::unexpected(std::format("invalid entry: {}", entry));
            }
            const auto oth = ID{*maybeOth};
            connections[fst].insert(oth);
            connections[oth].insert(fst);
            if(othSepPos < othStr.size())
            {
                ++othSepPos;
            }
            othStr = othStr.substr(othSepPos);
        }
    }
    stream.ignore();
    Coords coords{};
    for(auto &&coord : coords)
    {
        std::string lineStr;
        std::getline(stream, lineStr);
        std::string_view line = lineStr;
        const auto sepPos = line.find(POS_SEP);
        if(sepPos == std::string_view::npos)
        {
            return std::unexpected(std::format("invalid coordinate: {}", line));
        }
        const auto maybeRow =
            base::readValue<decltype(Pos::r)>(line.substr(0, sepPos));
        const auto maybeCol =
            base::readValue<decltype(Pos::c)>(line.substr(sepPos + 1));
        if(!maybeRow || !maybeCol)
        {
            return std::unexpected(std::format("invalid coordinate: {}", line));
        }
        coord = {*maybeRow, *maybeCol};
    }
    std::string lineStr;
    std::getline(stream, lineStr);
    const auto maybeTgt = base::readValue<std::underlying_type_t<ID>>(lineStr);
    if(!maybeTgt)
    {
        return std::unexpected(std::format("invalid target ID: {}", lineStr));
    }
    const ID tgtID{*maybeTgt};
    return std::tuple{std::move(connections), coords, tgtID};
}

inline std::expected<Grid, std::string> buildGrid(
    const Connections &connections)
{
    constexpr int DIRS = 4;
    std::flat_map<ID, std::set<Pos>> seen;
    std::queue<std::tuple<ID, Pos, bool>> front;
    const auto makeCands = [](const auto &pos) {
        std::set<Pos> cands;
        for(int i = 0; i < DIRS; ++i)
        {
            const auto diff = ((i / 2) * 2) - 1;
            const Pos cand = pos + Pos{
                                       .r = diff * (i % 2),
                                       .c = diff * (1 - (i % 2)),
                                   };
            if(cand.r >= 0 && cand.c >= 0)
            {
                cands.insert(cand);
            }
        }
        return cands;
    };
    {
        const auto cornerIter =
            std::ranges::find_if(connections, [](const auto &entry) {
                return entry.second.size() == 2;
            });
        if(cornerIter == std::end(connections))
        {
            return std::unexpected("no corner found");
        }
        const Pos pos{0, 0};
        seen.emplace(cornerIter->first, std::set{pos});
        const auto cands = makeCands(pos);
        assert(cands.size() == cornerIter->second.size());
        for(const auto &[light, cand] :
            std::views::zip(cornerIter->second, cands))
        {
            seen.emplace(light, std::set{cand});
            front.emplace(light, cand, true);
        }
    }
    while(!front.empty())
    {
        const auto [cur, pos, changed] = front.front();
        front.pop();
        auto cands = makeCands(pos);
        if(const auto curIter = connections.find(cur);
           curIter != std::end(connections))
        {
            for(const auto next : curIter->second)
            {
                if(const auto nextIter = seen.find(next);
                   nextIter != std::end(seen))
                {
                    if(nextIter->second.size() == 1)
                    {
                        cands.erase(*std::begin(nextIter->second));
                    }
                }
            }
            for(const auto next : curIter->second)
            {
                if(const auto nextIter = seen.find(next);
                   nextIter != std::end(seen))
                {
                    if(nextIter->second.size() != 1)
                    {
                        std::set<Pos> intersection;
                        std::ranges::set_intersection(
                            cands, nextIter->second,
                            std::inserter(intersection,
                                          std::end(intersection)));
                        nextIter->second = std::move(intersection);
                        if(nextIter->second.size() == 1)
                        {
                            front.emplace(next, *std::begin(nextIter->second),
                                          true);
                        }
                    }
                    else
                    {
                        if(changed)
                        {
                            front.emplace(next, *std::begin(nextIter->second),
                                          false);
                        }
                    }
                }
                else
                {
                    seen.emplace(next, cands);
                    if(cands.size() == 1)
                    {
                        front.emplace(next, *std::begin(cands), true);
                    }
                }
            }
        }
    }
    Grid grid;
    for(const auto &[light, cands] : seen)
    {
        assert(cands.size() == 1);
        grid.emplace(light, *std::begin(cands));
    }
    return grid;
}

inline std::optional<task::ID> middleLight(const task::Grid &grid)
{
    const auto maxIter = std::ranges::max_element(
        grid, {}, [](const auto &entry) { return entry.second; });
    if(maxIter == std::ranges::end(grid))
    {
        return std::nullopt;
    }
    const task::Pos middlePos{
        .r = maxIter->second.r / 2,
        .c = maxIter->second.c / 2,
    };
    const auto middleIter = std::ranges::find_if(
        grid, [&](const auto &entry) { return entry.second == middlePos; });
    if(middleIter == std::ranges::end(grid))
    {
        return std::nullopt;
    }
    return middleIter->first;
}
}

#endif

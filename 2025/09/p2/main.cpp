#include <algorithm>
#include <array>
#include <cassert>
#include <format>
#include <iostream>
#include <print>
#include <ranges>
#include <stdexcept>
#include <vector>

#include "../../base.hpp"
#include "../../geom.hpp"
#include "../task.hpp"

namespace
{
struct Line
{
    task::Pos start;
    task::Pos end;
};

constexpr task::uval LINE_DIRECTOINS = 2;

constexpr auto directionIndex(const Line &line)
{
    return static_cast<task::uval>(line.start.c == line.end.c);
}

constexpr task::ulval area(const task::Pos &fst, const task::Pos &snd)
{
    const auto [minRow, maxRow] = std::minmax({fst.r, snd.r});
    const auto [minCol, maxCol] = std::minmax({fst.c, snd.c});
    return static_cast<task::ulval>(maxRow - minRow + 1) *
           static_cast<task::ulval>(maxCol - minCol + 1);
}

template<std::ranges::random_access_range R>
task::ulval largestArea(const R &positions)
{
    constexpr task::Pos ROTATION{0, -1};
    struct LineDescr
    {
        task::val majorPos{};
        task::val minorPosStart{};
        task::val minorPosEnd{};
    };
    constexpr auto makeLineDescr = [](const Line &line) {
        const auto dirIdx = directionIndex(line);
        if(dirIdx)
        {
            return LineDescr{
                .majorPos = line.start.c,
                .minorPosStart = line.start.r,
                .minorPosEnd = line.end.r,
            };
        }
        return LineDescr{
            .majorPos = line.start.r,
            .minorPosStart = line.start.c,
            .minorPosEnd = line.end.c,
        };
    };
    constexpr auto majorPosProj = [](const auto &descr) {
        return descr.majorPos;
    };
    std::array<std::vector<LineDescr>, LINE_DIRECTOINS> lines{};
    const auto size = std::ranges::size(positions);
    // bounded area traversal is assumed
    for(auto i = decltype(size){0}; i < size; ++i)
    {
        const Line line{.start = positions[i],
                        .end = positions[(i + 1) % size]};
        const auto dirIdx = directionIndex(line);
        const auto descr = makeLineDescr(line);
        lines[dirIdx].push_back(descr);
    }
    std::ranges::for_each(lines, [=](auto &lines) {
        std::ranges::sort(lines, {}, majorPosProj);
    });
    task::ulval maxArea = 0;
    for(task::uval i = 0; i < size; ++i)
    {
        for(task::uval j = i + 1; j < size; ++j)
        {
            const auto &fst = positions[i];
            const auto &snd = positions[j];
            const auto curArea = area(fst, snd);
            if(curArea <= maxArea)
            {
                continue;
            }
            if([&] {
                   const auto [minRow, maxRow] = std::minmax({fst.r, snd.r});
                   const auto [minCol, maxCol] = std::minmax({fst.c, snd.c});
                   const task::Pos size{.r = maxRow - minRow,
                                        .c = maxCol - minCol};
                   task::Pos pos{minRow, minCol};
                   task::Pos dir{0, 1};
                   for(auto i = decltype(LINE_DIRECTOINS){0};
                       i < LINE_DIRECTOINS; ++i)
                   {
                       const auto nextPos = pos + (size * dir);
                       const Line line{.start = pos, .end = nextPos};
                       const auto nextDir = rotate(dir, ROTATION);
                       const Line nextLine{.start = nextPos + (size * nextDir),
                                           .end = pos + (size * nextDir)};
                       const auto dirIdx = directionIndex(line);
                       const auto &dirLines = lines[dirIdx];
                       const auto lineDescr = makeLineDescr(line);
                       const auto [minMinorPos, maxMinorPos] = std::minmax(
                           {lineDescr.minorPosStart, lineDescr.minorPosEnd});
                       const auto nextLineDescr = makeLineDescr(nextLine);
                       const auto [minMajorPos, maxMajorPos] = std::minmax(
                           {lineDescr.majorPos, nextLineDescr.majorPos});
                       for(auto iter = std::ranges::lower_bound(
                               dirLines, minMajorPos, {}, majorPosProj);
                           iter != std::ranges::end(dirLines) &&
                           iter->majorPos <= maxMajorPos;
                           ++iter)
                       {
                           const auto &descr = *iter;
                           if(!((descr.minorPosStart <= minMinorPos &&
                                 descr.minorPosEnd <= minMinorPos) ||
                                (descr.minorPosStart >= maxMinorPos &&
                                 descr.minorPosEnd >= maxMinorPos)))
                           {
                               if((descr.majorPos != lineDescr.majorPos ||
                                   base::sign(descr.minorPosEnd -
                                              descr.minorPosStart) !=
                                       base::sign(lineDescr.minorPosEnd -
                                                  lineDescr.minorPosStart)) &&
                                  (descr.majorPos != nextLineDescr.majorPos ||
                                   base::sign(descr.minorPosEnd -
                                              descr.minorPosStart) !=
                                       base::sign(nextLineDescr.minorPosEnd -
                                                  nextLineDescr.minorPosStart)))
                               {
                                   return false;
                               }
                           }
                       }
                       pos = nextPos;
                       dir = nextDir;
                   }
                   return true;
               }())
            {
                maxArea = curArea;
            }
        }
    }
    return maxArea;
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
    std::println("{}", largestArea(*maybeInput));
    return 0;
}

#include <algorithm>
#include <cassert>
#include <format>
#include <functional>
#include <iostream>
#include <ranges>
#include <stdexcept>
#include <vector>

#include "../task.hpp"

namespace
{
template<std::ranges::forward_range R>
task::ulval largestArea(const R &positions)
{
    constexpr auto findMargin = [](const auto &positions, auto &&less) {
        std::vector<task::Pos> result;
        if(positions.empty())
        {
            return result;
        }
        result.push_back(positions.front());
        auto minCol = positions.front().c;
        for(const auto &pos : positions | std::views::drop(1))
        {
            if(less(pos.c, minCol))
            {
                result.push_back(pos);
                minCol = pos.c;
            }
        }
        return result;
    };
    constexpr auto maxArea = [](const auto &fstMargin, const auto &sndMargin) {
        task::ulval maxArea = 0;
        for(const auto &fst : fstMargin)
        {
            for(const auto &snd : sndMargin)
            {
                if(fst.r > snd.r)
                {
                    break;
                }
                const auto [minCol, maxCol] = std::minmax({fst.c, snd.c});
                const auto area = static_cast<task::ulval>(snd.r - fst.r + 1) *
                                  static_cast<task::ulval>(maxCol - minCol + 1);
                maxArea = std::max({maxArea, area});
            }
        }
        return maxArea;
    };
    auto sortedPositions =
        positions | std::ranges::to<std::vector<task::Pos>>();
    std::ranges::sort(sortedPositions);
    return std::max(
        {[&] {
             const auto fstMargin = findMargin(sortedPositions, std::less<>{});
             const auto sndMargin = findMargin(
                 sortedPositions | std::views::reverse, std::greater<>{});
             return maxArea(fstMargin, sndMargin);
         }(),
         [&] {
             const auto fstMargin =
                 findMargin(sortedPositions, std::greater<>{});
             const auto sndMargin = findMargin(
                 sortedPositions | std::views::reverse, std::less<>{});
             return maxArea(fstMargin, sndMargin);
         }()});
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
    std::cout << largestArea(*maybeInput) << '\n';
    return 0;
}

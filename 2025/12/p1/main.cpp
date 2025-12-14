#include <algorithm>
#include <format>
#include <iostream>
#include <print>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../matrix.hpp"
#include "../task.hpp"

namespace
{
task::Present rotate(const task::Present &present)
{
    task::Present result(present.columns(), present.rows());
    for(task::uval rowIdx = 0; rowIdx < result.rows(); ++rowIdx)
    {
        for(task::uval colIdx = 0; colIdx < result.columns(); ++colIdx)
        {
            result.ix(rowIdx, colIdx) =
                present.ix(result.columns() - 1 - colIdx, rowIdx);
        }
    }
    return result;
}
task::Present flip(const task::Present &present)
{
    task::Present result(present.rows(), present.columns());
    for(task::uval rowIdx = 0; rowIdx < result.rows(); ++rowIdx)
    {
        for(task::uval colIdx = 0; colIdx < result.columns(); ++colIdx)
        {
            result.ix(rowIdx, colIdx) =
                present.ix(rowIdx, present.columns() - 1 - colIdx);
        }
    }
    return result;
}

class Solver
{
public:
    explicit Solver(const task::PresentCol &presents)
        : presents(presents.size())
    {
        constexpr task::uval DIRS = 4;
        for(const auto &[idx, present] : presents | std::views::enumerate)
        {
            auto &curPresentInfo = this->presents[idx];
            auto &curPresents = curPresentInfo.transforms;
            const auto presentExists = [&](const auto &present) {
                return std::ranges::find(curPresents, present) !=
                       std::ranges::end(curPresents);
            };
            auto curPresent = present;
            for(auto i = decltype(DIRS){0}; i < DIRS; ++i)
            {
                if(!presentExists(curPresent))
                {
                    curPresents.push_back(curPresent);
                }
                auto curFlipPresent = flip(curPresent);
                if(!presentExists(curFlipPresent))
                {
                    curPresents.push_back(std::move(curFlipPresent));
                }
                curPresent = rotate(curPresent);
            }
            for(task::uval rowIdx = 0; rowIdx < present.rows(); ++rowIdx)
            {
                for(task::uval colIdx = 0; colIdx < present.columns(); ++colIdx)
                {
                    curPresentInfo.filledCount +=
                        static_cast<task::val>(present.ix(rowIdx, colIdx) != 0);
                }
            }
        }
    }

    [[nodiscard]]
    bool canFit(const task::Region &region) const
    {
        const auto totalFilledCount = std::ranges::fold_left(
            region.counts | std::views::enumerate, static_cast<task::uval>(0),
            [&](const task::uval res, const auto &entry) {
                const auto &[idx, count] = entry;
                return res + (presents.at(idx).filledCount * count);
            });
        if(totalFilledCount >
           static_cast<task::uval>(region.size.r * region.size.c))
        {
            return false;
        }
        task::Present board(region.size.r, region.size.c);
        const auto traverse = [&](const auto &traverse, task::uval presentIdx,
                                  task::uval presentCount,
                                  task::Pos pos) -> bool {
            for(; presentIdx < region.counts.size() &&
                  presentCount >= region.counts[presentIdx];
                ++presentIdx)
            {
                presentCount = 0;
                pos = {};
            }
            if(presentIdx >= region.counts.size())
            {
                return true;
            }
            bool first = true;
            for(task::uval rowIdx = pos.r; rowIdx < board.rows(); ++rowIdx)
            {
                task::uval colIdx = 0;
                if(first)
                {
                    colIdx = pos.c;
                    first = false;
                }
                for(; colIdx < board.columns(); ++colIdx)
                {
                    for(const auto &fig : presents.at(presentIdx).transforms)
                    {
                        const task::Pos nextPos{
                            .r = static_cast<task::val>(rowIdx),
                            .c = static_cast<task::val>(colIdx)};
                        if(canAdd(board, fig, nextPos))
                        {
                            update(board, fig, nextPos, 1);
                            if(traverse(traverse, presentIdx, presentCount + 1,
                                        nextPos + task::Pos{0, 1}))
                            {
                                return true;
                            }
                            update(board, fig, nextPos, 0);
                        }
                    }
                }
            }
            return false;
        };
        const auto res = traverse(traverse, 0, 0, {});
        return res;
    }

private:
    static bool canAdd(const task::Present &board, const task::Present &present,
                       const task::Pos &pos)
    {
        if(static_cast<task::uval>(pos.r) + present.rows() > board.rows() ||
           static_cast<task::uval>(pos.c) + present.columns() > board.columns())
        {
            return false;
        }
        return [&] {
            for(task::uval rowIdx = 0; rowIdx < present.rows(); ++rowIdx)
            {
                for(task::uval colIdx = 0; colIdx < present.columns(); ++colIdx)
                {
                    if(present.ix(rowIdx, colIdx) &&
                       board.ix(pos.r + rowIdx, pos.c + colIdx))
                    {
                        return false;
                    }
                }
            }
            return true;
        }();
    }

    static void update(task::Present &board, const task::Present &present,
                       const task::Pos &pos, const auto value)
    {
        for(task::uval rowIdx = 0; rowIdx < present.rows(); ++rowIdx)
        {
            for(task::uval colIdx = 0; colIdx < present.columns(); ++colIdx)
            {
                if(present.ix(rowIdx, colIdx) != 0)
                {
                    board.ix(pos.r + rowIdx, pos.c + colIdx) = value;
                }
            }
        }
    }

    struct PresentInfo
    {
        std::vector<task::Present> transforms;
        task::uval filledCount{};
    };

    std::vector<PresentInfo> presents;
};
}

int main()
{
    const auto maybeInput = task::parseInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    const Solver solver(maybeInput->presents);
    std::println("{}", std::ranges::count_if(
                           maybeInput->regions, [&](const auto &region) {
                               const auto res = solver.canFit(region);
                               return res;
                           }));
    return 0;
}

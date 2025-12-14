#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <functional>
#include <istream>
#include <iterator>
#include <map>
#include <optional>
#include <ranges>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "../geom.hpp"
#include "../matrix.hpp"

namespace task
{
using uval = unsigned int;
using ulval = unsigned long long int;
using Pos = geom::Pos;
enum class Cell : std::uint8_t
{
    EMPTY,
    SPLITTER,
};
using Board = matrix::Matrix<Cell>;

inline std::expected<std::tuple<Board, Pos>, std::string> parseDiagram(
    std::istream &stream)
{
    std::optional<Pos> startPos;
    std::vector<std::vector<Cell>> rows;
    for(const auto &[rowIdx, line] : std::views::zip(
            std::views::iota(static_cast<std::size_t>(0)),
            std::ranges::subrange(std::istreambuf_iterator(stream),
                                  std::istreambuf_iterator<char>{}) |
                std::views::lazy_split('\n')))
    {
        std::vector<Cell> row;
        for(const auto &[colIdx, val] : std::views::zip(
                std::views::iota(static_cast<std::size_t>(0)), line))
        {
            Cell cell{};
            switch(val)
            {
            case 'S':
                if(startPos)
                {
                    return std::unexpected("multiple start positions");
                }
                startPos = Pos{.r = static_cast<int>(rowIdx),
                               .c = static_cast<int>(colIdx)};
                cell = Cell::EMPTY;
                break;
            case '.':
                cell = Cell::EMPTY;
                break;
            case '^':
                cell = Cell::SPLITTER;
                break;
            default:
                return std::unexpected(std::format("invalid cell: {}", val));
            }
            row.push_back(cell);
        }
        if(row.empty())
        {
            continue;
        }
        if(!rows.empty() && rows.back().size() != row.size())
        {
            return std::unexpected("row sizes mismatch");
        }
        rows.push_back(std::move(row));
    }
    if(!startPos)
    {
        return std::unexpected("start position is missing");
    }
    const auto rowCount = rows.size();
    const auto colCount = !rows.empty() ? rows.front().size() : 0;
    Board board(rowCount, colCount);
    for(std::size_t rowIdx = 0; rowIdx < rowCount; ++rowIdx)
    {
        for(std::size_t colIdx = 0; colIdx < colCount; ++colIdx)
        {
            board.ix(rowIdx, colIdx) = rows[rowIdx][colIdx];
        }
    }
    return std::tuple{std::move(board), *startPos};
}

template<std::invocable<task::ulval> Split>
task::ulval evolve(const task::Board &board, const task::Pos &startPos,
                   Split &&split)
{
    auto &&curSplit = std::forward<Split>(split);
    std::map<task::Pos, task::ulval> timelines{{startPos, 1}};
    constexpr task::Pos horDiff{0, 1};
    constexpr task::Pos vertDiff{1, 0};
    for(std::size_t row = startPos.r; row < board.rows(); ++row)
    {
        decltype(timelines) nextTimelies;
        for(const auto &[pos, cnt] : timelines)
        {
            switch(board.ix(pos.r, pos.c))
            {
            case task::Cell::EMPTY:
                nextTimelies[pos + vertDiff] += cnt;
                break;
            case task::Cell::SPLITTER:
                const auto [left, right] = curSplit(cnt);
                nextTimelies[pos + vertDiff - horDiff] += left;
                nextTimelies[pos + vertDiff + horDiff] += right;
                break;
            }
        }
        timelines = std::move(nextTimelies);
    }
    return std::ranges::fold_left(
        timelines | std::views::transform(
                        [](const auto &entry) { return entry.second; }),
        static_cast<task::ulval>(0), std::plus<>{});
}
}

#endif

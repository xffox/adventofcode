#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <cstdint>
#include <expected>
#include <istream>
#include <iterator>
#include <optional>
#include <queue>
#include <ranges>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "../geom.hpp"
#include "../matrix.hpp"

namespace task
{
using Val = int;
using UVal = unsigned int;
using ULVal = unsigned long long int;

namespace geom = geom;

using geom::Pos;
using Board = matrix::Matrix<int>;

struct World
{
    Board board;
    std::set<Pos> robots;
    std::set<Pos> shelters;
};

namespace inner_task
{
    enum class Cell : std::uint8_t
    {
        EMPTY,
        CRYSTAL,
        ROBOT,
        SHELTER,
    };

    constexpr std::expected<Cell, std::string> parseCell(const char val)
    {
        switch(val)
        {
        case '.':
            return Cell::EMPTY;
        case '#':
            return Cell::CRYSTAL;
        case '@':
            return Cell::ROBOT;
        case 'S':
            return Cell::SHELTER;
        default:
            return std::unexpected(std::format("invalid cell: {}", val));
        }
    }
}

inline std::expected<std::vector<World>, std::string> readInput(
    std::istream &stream)
{
    std::vector<World> results;
    while(true)
    {
        std::vector<std::vector<char>> rows;
        for(const auto &line :
            std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                                  std::istreambuf_iterator<char>{}) |
                std::views::lazy_split('\n'))
        {
            rows.push_back(line | std::ranges::to<std::vector<char>>());
            if(rows.back().empty())
            {
                rows.pop_back();
                break;
            }
        }
        stream.ignore();
        if(rows.empty())
        {
            break;
        }
        const auto rowCount = rows.size();
        const auto colCount = (!rows.empty() ? rows.front().size() : 0);
        Board board(rowCount, colCount);
        decltype(World::robots) robots;
        decltype(World::shelters) shelters;
        for(const auto &[rowIdx, row] : rows | std::views::enumerate)
        {
            if(row.size() != colCount)
            {
                return std::unexpected("invalid board: row sizes mismatch");
            }
            for(const auto &[colIdx, val] : row | std::views::enumerate)
            {
                if(const auto maybeCell = inner_task::parseCell(val))
                {
                    [&] {
                        switch(*maybeCell)
                        {
                        case inner_task::Cell::EMPTY:
                            board.ix(rowIdx, colIdx) = 0;
                            return;
                        case inner_task::Cell::CRYSTAL:
                            board.ix(rowIdx, colIdx) = 1;
                            return;
                        case inner_task::Cell::ROBOT:
                            robots.emplace(rowIdx, colIdx);
                            return;
                        case inner_task::Cell::SHELTER:
                            shelters.emplace(rowIdx, colIdx);
                            return;
                        }
                        std::unreachable();
                    }();
                }
                else
                {
                    return std::unexpected(
                        std::format("invalid board: {}", maybeCell.error()));
                }
            }
        }
        results.emplace_back(std::move(board), std::move(robots),
                             std::move(shelters));
    }
    return results;
}

inline std::optional<std::tuple<task::UVal, task::Pos>> findPath(
    const task::Board &board, const task::Pos &start,
    const std::set<task::Pos> &dsts)
{
    const task::Pos size{
        .r = static_cast<task::Val>(board.rows()),
        .c = static_cast<task::Val>(board.columns()),
    };
    std::queue<std::tuple<task::Pos, task::UVal>> front;
    matrix::Matrix<int> seen(board.rows(), board.columns());
    const auto append = [&](const task::Pos &pos, const task::UVal dist) {
        auto &seenVal = seen.ix(pos.r, pos.c);
        if(!seenVal)
        {
            seenVal = true;
            front.emplace(pos, dist);
        }
    };
    append(start, 0);
    while(!front.empty())
    {
        auto [cur, dist] = std::move(front.front());
        front.pop();
        if(const auto iter = dsts.find(cur); iter != std::end(dsts))
        {
            return std::tuple{dist, *iter};
        }
        task::geom::forNeighbours(
            [&](const auto &pos) {
                if(board.ix(pos.r, pos.c) == 0)
                {
                    append(pos, dist + 1);
                }
                return true;
            },
            cur, size);
    }
    return std::nullopt;
}
}

#endif

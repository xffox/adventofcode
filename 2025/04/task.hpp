#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

#include "../geom.hpp"
#include "../matrix.hpp"

namespace task
{
enum class Cell : std::uint8_t
{
    EMPTY,
    ROLL,
};
using Board = matrix::Matrix<Cell>;
using Pos = geom::Pos;
using uval = unsigned int;

inline std::expected<Board, std::string> parseInput(std::istream &stream)
{
    std::vector<std::vector<Cell>> rows;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        std::vector<Cell> row;
        for(const auto val : line)
        {
            Cell cell{};
            switch(val)
            {
            case '.':
                cell = Cell::EMPTY;
                break;
            case '@':
                cell = Cell::ROLL;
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
    return board;
}

template<std::invocable<Pos> Func>
constexpr void forNeighbours(Func &&func, const Pos &pos, const Pos &size)
{
    auto &&curFunc = std::forward<Func>(func);
    for(int dr = -1; dr <= 1; ++dr)
    {
        for(int dc = -1; dc <= 1; ++dc)
        {
            if(dr == 0 && dc == 0)
            {
                continue;
            }
            const auto nextPos = pos + Pos{
                                           .r = dr,
                                           .c = dc,
                                       };
            if(nextPos.r >= 0 && nextPos.r < size.r && nextPos.c >= 0 &&
               nextPos.c < size.c)
            {
                curFunc(nextPos);
            }
        }
    }
}
}

#endif

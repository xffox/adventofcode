#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <array>
#include <expected>
#include <istream>
#include <ranges>
#include <string>
#include <tuple>
#include <vector>

#include "../geom.hpp"
#include "../matrix.hpp"

namespace task
{
using UVal = unsigned int;
using Val = int;
using Board = matrix::Matrix<int>;
using Pos = geom::Pos;

inline std::expected<Board, std::string> readInput(std::istream &stream)
{
    std::vector<std::vector<bool>> rows;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        rows.push_back(line | std::views::transform([](const char val) {
                           return val == '#';
                       }) |
                       std::ranges::to<std::vector<bool>>());
        if(rows.back().empty())
        {
            rows.pop_back();
        }
    }
    const auto rowCount = rows.size();
    const auto colCount = (!rows.empty() ? rows.front().size() : 0);
    Board result(rowCount, colCount);
    for(const auto &[rowIdx, row] : rows | std::views::enumerate)
    {
        if(row.size() != colCount)
        {
            return std::unexpected("invalid board");
        }
        for(const auto &[colIdx, val] : row | std::views::enumerate)
        {
            result.ix(rowIdx, colIdx) = static_cast<int>(val);
        }
    }
    return result;
}

template<bool rotate>
UVal countSquares(const Board &board)
{
    constexpr UVal CORNERS = 4;
    constexpr Pos ROTATE{0, -1};
    UVal count = 0;
    for(UVal rowIdx = 0; rowIdx < board.rows(); ++rowIdx)
    {
        for(UVal colIdx = 0; colIdx < board.columns(); ++colIdx)
        {
            if(board.ix(rowIdx, colIdx) != 0)
            {
                for(UVal size = 1;
                    size < std::min({board.rows(), board.columns()}); ++size)
                {
                    for(UVal split = 0; split < (rotate ? size : 1); ++split)
                    {
                        Pos dir{static_cast<Val>(split),
                                static_cast<Val>(size - split)};
                        auto pos = Pos{static_cast<Val>(rowIdx),
                                       static_cast<Val>(colIdx)};
                        UVal cur = 1;
                        for(UVal corner = 0; corner < CORNERS;
                            ++corner, dir = geom::rotate(dir, ROTATE))
                        {
                            pos = pos + dir;
                            if((pos.r < 0 ||
                                static_cast<UVal>(pos.r) >= board.rows() ||
                                pos.c < 0 ||
                                static_cast<UVal>(pos.c) >= board.columns() ||
                                board.ix(pos.r, pos.c) == 0))
                            {
                                cur = 0;
                                break;
                            }
                        }
                        count += cur;
                    }
                }
            }
        }
    }
    return count;
}
}

#endif

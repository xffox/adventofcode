#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <concepts>
#include <expected>
#include <flat_map>
#include <format>
#include <istream>
#include <iterator>
#include <regex>
#include <string>

#include "../geom.hpp"
#include "../matrix.hpp"

namespace task
{
using Val = int;
using UVal = unsigned int;
using ULVal = unsigned long long int;
using Room = char;

namespace geom = geom;

using geom::Pos;

using MundaneBoard = matrix::Matrix<int>;
using RecursiveBoard = matrix::Matrix<Room>;

struct Board
{
    MundaneBoard mundane;
    RecursiveBoard recursive;
};

using Schematic = std::flat_map<Room, Board>;

namespace inner_task
{
    template<typename R, std::invocable<char> P>
    std::expected<matrix::Matrix<R>, std::string> readBoard(
        std::istream &stream, P &&parser)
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
        const auto rowCount = rows.size();
        const auto colCount = (!rows.empty() ? rows.front().size() : 0);
        matrix::Matrix<R> board(rowCount, colCount);
        for(const auto &[rowIdx, row] : rows | std::views::enumerate)
        {
            if(row.size() != colCount)
            {
                return std::unexpected(std::format(
                    "invalid board: row sizes mismatch: prev={} cur={}",
                    colCount, row.size()));
            }
            for(const auto &[colIdx, val] : row | std::views::enumerate)
            {
                if(const auto maybeCell = parser(val))
                {
                    board.ix(rowIdx, colIdx) = *maybeCell;
                }
                else
                {
                    return std::unexpected(
                        std::format("invalid cell: {}", val));
                }
            }
        }
        return board;
    }
}

inline std::expected<Schematic, std::string> readInput(std::istream &stream)
{
    const std::regex roomRegex(R"-(Room "(\w)":)-");
    Schematic result;
    while(stream)
    {
        std::string line;
        std::smatch match;
        std::getline(stream, line);
        if(line.empty())
        {
            break;
        }
        if(!std::regex_match(line, match, roomRegex))
        {
            return std::unexpected(
                std::format("invalid room format: {}", line));
        }
        const auto room = match[1].str().at(0);
        stream.ignore();
        auto maybeRecursiveBoard = inner_task::readBoard<Room>(
            stream, [](const char val) { return std::optional(val); });
        if(!maybeRecursiveBoard)
        {
            return std::unexpected(std::format("invalid recursive board: {}",
                                               maybeRecursiveBoard.error()));
        }
        stream.ignore();
        auto maybeMundaneBoard = inner_task::readBoard<int>(
            stream, [](const char val) -> std::optional<int> {
                switch(val)
                {
                case '#':
                    return 1;
                case '.':
                    return 0;
                default:
                    return std::nullopt;
                }
            });
        if(!maybeMundaneBoard)
        {
            return std::unexpected(std::format("invalid mundane board: {}",
                                               maybeMundaneBoard.error()));
        }
        stream.ignore();
        stream.ignore();
        result.emplace(room, Board{
                                 .mundane = std::move(*maybeMundaneBoard),
                                 .recursive = std::move(*maybeRecursiveBoard),
                             });
    }
    return result;
}
}

#endif

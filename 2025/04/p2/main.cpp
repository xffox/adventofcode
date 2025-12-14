#include <cstddef>
#include <format>
#include <iostream>
#include <queue>
#include <stdexcept>

#include "../../matrix.hpp"
#include "../task.hpp"

namespace
{
task::uval countRemovals(task::Board board)
{
    constexpr std::size_t TARGET_NEIGHBOURS = 4;
    const task::Pos size{
        .r = static_cast<int>(board.rows()),
        .c = static_cast<int>(board.columns()),
    };
    matrix::Matrix<task::uval> counts(board.rows(), board.columns());
    std::queue<task::Pos> ready;
    for(std::size_t rowIdx = 0; rowIdx < board.rows(); ++rowIdx)
    {
        for(std::size_t colIdx = 0; colIdx < board.columns(); ++colIdx)
        {
            if(board.ix(rowIdx, colIdx) == task::Cell::ROLL)
            {
                const task::Pos pos{.r = static_cast<int>(rowIdx),
                                    .c = static_cast<int>(colIdx)};
                task::uval neighbours = 0;
                task::forNeighbours(
                    [&neighbours, &board](const auto &pos) {
                        neighbours += static_cast<task::uval>(
                            board.ix(pos.r, pos.c) == task::Cell::ROLL);
                    },
                    pos, size);
                counts.ix(rowIdx, colIdx) = neighbours;
                if(neighbours < TARGET_NEIGHBOURS)
                {
                    ready.push(pos);
                }
            }
        }
    }
    task::uval result = 0;
    while(!ready.empty())
    {
        const auto pos = ready.front();
        ready.pop();
        ++result;
        task::forNeighbours(
            [&](const auto &pos) {
                auto &count = counts.ix(pos.r, pos.c);
                if(count == TARGET_NEIGHBOURS)
                {
                    ready.push(pos);
                }
                --count;
            },
            pos, size);
    }
    return result;
}
}

int main()
{
    const auto maybeBoard = task::parseInput(std::cin);
    if(!maybeBoard)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeBoard.error()));
    }
    std::cout << countRemovals(*maybeBoard) << '\n';
    return 1;
}

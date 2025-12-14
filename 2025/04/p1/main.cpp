#include <cstddef>
#include <format>
#include <iostream>
#include <stdexcept>

#include "../task.hpp"

namespace
{
task::uval countAccessible(const task::Board &board)
{
    constexpr std::size_t TARGET_NEIGHBOURS = 4;
    task::uval result = 0;
    const task::Pos size{
        .r = static_cast<int>(board.rows()),
        .c = static_cast<int>(board.columns()),
    };
    for(std::size_t rowIdx = 0; rowIdx < board.rows(); ++rowIdx)
    {
        for(std::size_t colIdx = 0; colIdx < board.columns(); ++colIdx)
        {
            if(board.ix(rowIdx, colIdx) == task::Cell::ROLL)
            {
                task::uval neighbours = 0;
                task::forNeighbours(
                    [&neighbours, &board](const auto &pos) {
                        neighbours += static_cast<task::uval>(
                            board.ix(pos.r, pos.c) == task::Cell::ROLL);
                    },
                    task::Pos{.r = static_cast<int>(rowIdx),
                              .c = static_cast<int>(colIdx)},
                    size);
                result +=
                    static_cast<task::uval>(neighbours < TARGET_NEIGHBOURS);
            }
        }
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
    std::cout << countAccessible(*maybeBoard) << '\n';
    return 1;
}

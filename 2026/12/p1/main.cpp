#include <array>
#include <expected>
#include <flat_map>
#include <format>
#include <inplace_vector>
#include <iostream>
#include <optional>
#include <print>
#include <queue>
#include <ranges>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>

#include "../../matrix.hpp"
#include "../task.hpp"

namespace
{
using DistMatrix = matrix::Matrix<std::optional<task::ULVal>>;
using WeightMatrix = matrix::Matrix<DistMatrix>;

constexpr task::UVal DIRECTIONS = 4;

using DistArray = std::array<std::optional<task::ULVal>, DIRECTIONS>;

const DistMatrix DEFAULT_DIST_MATRIX(DIRECTIONS, DIRECTIONS);

constexpr task::UVal diffIdx(const task::Pos &pos)
{
    return ((((pos.r + 1) / 2) + ((pos.c + 1) / 2)) * 2) +
           static_cast<int>(pos.c != 0);
}
static_assert(diffIdx({.r = -1, .c = 0}) == 0);
static_assert(diffIdx({.r = 0, .c = -1}) == 1);
static_assert(diffIdx({.r = 1, .c = 0}) == 2);
static_assert(diffIdx({.r = 0, .c = 1}) == 3);

matrix::Matrix<DistArray> distances(const WeightMatrix &board,
                                    const task::Pos &pos, const task::Pos &diff)
{
    matrix::Matrix<DistArray> dists(board.rows(), board.columns());
    const task::Pos size{
        .r = static_cast<task::Val>(board.rows()),
        .c = static_cast<task::Val>(board.columns()),
    };
    std::queue<std::tuple<task::Pos, task::Pos, task::ULVal>> front;
    const auto append = [&](const task::Pos &cur, const task::Pos &diff,
                            const task::ULVal dist) {
        auto &curDist = dists.ix(cur.r, cur.c)[diffIdx(diff)];
        if(!curDist || dist < *curDist)
        {
            curDist = dist;
            front.emplace(cur, diff, dist);
        }
    };
    append(pos, diff, 0);
    while(!front.empty())
    {
        auto [cur, diff, dist] = std::move(front.front());
        front.pop();
        const auto curIdx = diffIdx(diff);
        task::geom::forNeighbours(
            [&](const auto &pos) {
                const auto moveDiff = pos - cur;
                const auto moveIdx = diffIdx(moveDiff);
                const auto &weight = board.ix(cur.r, cur.c);
                if(const auto &moveDist = weight.ix(curIdx, moveIdx))
                {
                    append(pos, moveDiff, dist + *moveDist);
                }
                return true;
            },
            cur, size);
    }
    return dists;
}

std::expected<DistMatrix, std::string> calcRecursiveWeights(
    const WeightMatrix &board)
{
    constexpr task::Pos ROTATION(0, -1);
    constexpr task::Pos INV_ROTATION(0, 1);
    DistMatrix result(DIRECTIONS, DIRECTIONS);
    std::inplace_vector<task::Pos, DIRECTIONS> dirs;
    task::geom::forDiffs([&dirs](const auto &diff) {
        dirs.push_back(diff);
        return true;
    });
    for(const auto &diff : dirs)
    {
        const auto idx = diffIdx(diff);
        for(const auto &outDiff : dirs)
        {
            const auto outIdx = diffIdx(outDiff);
            const auto otherDiff = task::geom::rotate(diff, INV_ROTATION);
            const auto otherOutDiff = task::geom::rotate(
                task::geom::rotate(task::geom::rotate(outDiff, ROTATION),
                                   ROTATION),
                INV_ROTATION);
            const auto prepareStart = [&](const auto &diff) {
                if(diff.r == 0)
                {
                    return task::Pos{
                        .r = diff.c > 0
                                 ? 0
                                 : static_cast<task::Val>(board.rows()) - 1,
                        .c = diff.c > 0
                                 ? 0
                                 : static_cast<task::Val>(board.columns()) - 1,
                    };
                }
                return task::Pos{
                    .r = diff.r > 0 ? 0
                                    : static_cast<task::Val>(board.rows()) - 1,
                    .c = diff.r > 0 ? static_cast<task::Val>(board.rows()) - 1
                                    : 0,
                };
            };
            const task::Pos start = prepareStart(otherDiff);
            const task::Pos outStart = prepareStart(otherOutDiff);
            std::optional<task::ULVal> uniqueDist;
            for(task::Val i = 0;; ++i)
            {
                auto cur = start + (otherDiff * i);
                if(cur.r < 0 ||
                   static_cast<task::UVal>(cur.r) >= board.rows() ||
                   cur.c < 0 ||
                   static_cast<task::UVal>(cur.c) >= board.columns())
                {
                    break;
                }
                const auto dists = distances(board, cur, diff);
                for(task::Val j = 0;; ++j)
                {
                    auto outCur = outStart + (otherOutDiff * j);
                    if(outCur.r < 0 ||
                       static_cast<task::UVal>(outCur.r) >= board.rows() ||
                       outCur.c < 0 ||
                       static_cast<task::UVal>(outCur.c) >= board.columns())
                    {
                        break;
                    }
                    if(cur == outCur)
                    {
                        continue;
                    }
                    const auto &allDists = dists.ix(outCur.r, outCur.c);
                    bool failed = false;
                    task::geom::forDiffs([&](const auto &candDiff) {
                        const auto candIdx = diffIdx(candDiff);
                        if(const auto &dist = allDists[candIdx])
                        {
                            if(const auto &add = board.ix(outCur.r, outCur.c)
                                                     .ix(candIdx, outIdx))
                            {
                                const auto totalDist = *dist + *add;
                                if(uniqueDist && *uniqueDist != totalDist)
                                {
                                    failed = true;
                                    return false;
                                }
                                if(dist)
                                {
                                    uniqueDist = totalDist;
                                }
                            }
                        }
                        return true;
                    });
                    if(failed)
                    {
                        return std::unexpected(std::format(
                            "mismatched weights: from={} to={}  s={} d={}",
                            diff, outDiff, cur, outCur));
                    }
                }
            }
            result.ix(idx, outIdx) = uniqueDist;
        }
    }
    return result;
}

WeightMatrix prepareWeights(const task::MundaneBoard &board)
{
    WeightMatrix result(board.rows(), board.columns(),
                        DistMatrix(DIRECTIONS, DIRECTIONS));
    for(task::UVal i = 0; i < board.rows(); ++i)
    {
        for(task::UVal j = 0; j < board.columns(); ++j)
        {
            if(board.ix(i, j) == 0)
            {
                const task::Pos cur{
                    .r = static_cast<task::Val>(i),
                    .c = static_cast<task::Val>(j),
                };
                const auto extractValue =
                    [&board](const task::Pos &pos) -> std::optional<int> {
                    if(pos.r >= 0 &&
                       static_cast<task::UVal>(pos.r) < board.rows() &&
                       pos.c >= 0 &&
                       static_cast<task::UVal>(pos.c) < board.columns())
                    {
                        return board.ix(pos.r, pos.c);
                    }
                    return std::nullopt;
                };
                task::geom::forDiffs([&](const auto &fromDiff) {
                    const auto fromPos = cur - fromDiff;
                    const auto maybeFrom = extractValue(fromPos);
                    task::geom::forDiffs([&](const auto &toDiff) {
                        const auto toPos = cur + toDiff;
                        if(toPos != fromPos)
                        {
                            const auto maybeTo = extractValue(toPos);
                            if(maybeFrom.value_or(0) == 0 &&
                               maybeTo.value_or(0) == 0)
                            {
                                const auto fromIdx = diffIdx(fromDiff);
                                const auto toIdx = diffIdx(toDiff);
                                result.ix(cur.r, cur.c).ix(fromIdx, toIdx) = 1;
                            }
                        }
                        return true;
                    });
                    return true;
                });
            }
        }
    }
    return result;
}

WeightMatrix prepareWeights(
    const task::RecursiveBoard &board,
    const std::flat_map<task::Room, DistMatrix> &weights)
{
    WeightMatrix result(board.rows(), board.columns(), DEFAULT_DIST_MATRIX);
    for(task::UVal i = 0; i < board.rows(); ++i)
    {
        for(task::UVal j = 0; j < board.columns(); ++j)
        {
            result.ix(i, j) = weights.at(board.ix(i, j));
        }
    }
    return result;
}

std::expected<task::ULVal, std::string> findPathLength(
    const task::Schematic &schematic, const task::Room targetRoom,
    const task::UVal iters)
{
    std::flat_map<task::Room, DistMatrix> roomWeights;
    for(const auto &[room, board] : schematic)
    {
        auto maybeMundaneDists =
            calcRecursiveWeights(prepareWeights(board.mundane));
        if(!maybeMundaneDists)
        {
            return std::unexpected(
                std::format("invalid mundane board: room={}: {}", room,
                            maybeMundaneDists.error()));
        }
        roomWeights.emplace(room, std::move(*maybeMundaneDists));
    }
    for(auto i = decltype(iters){0}; i < iters + 1; ++i)
    {
        decltype(roomWeights) nextRoomWeights;
        for(const auto &[room, board] : schematic)
        {
            auto maybeRecursiveDists = calcRecursiveWeights(
                prepareWeights(board.recursive, roomWeights));
            if(!maybeRecursiveDists)
            {
                return std::unexpected(
                    std::format("invalid recursive board: room={}: {}", room,
                                maybeRecursiveDists.error()));
            }
            nextRoomWeights.emplace(room, std::move(*maybeRecursiveDists));
        }
        roomWeights = std::move(nextRoomWeights);
    }
    if(const auto &maybeDist =
           roomWeights.at(targetRoom).ix(diffIdx({0, 1}), diffIdx({0, 1})))
    {
        return *maybeDist - 1;
    }
    return std::unexpected("not path found");
}
}

int main()
{
    constexpr task::Room TARGET_ROOM = 'T';
    constexpr task::Room ITERS = 8;
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    const auto maybeResult = findPathLength(*maybeInput, TARGET_ROOM, ITERS);
    if(!maybeResult)
    {
        throw std::domain_error(
            std::format("path not found: {}", maybeResult.error()));
    }
    std::println("{}", *maybeResult);
    return 0;
}

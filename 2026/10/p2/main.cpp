#include <algorithm>
#include <cassert>
#include <expected>
#include <format>
#include <functional>
#include <inplace_vector>
#include <iostream>
#include <map>
#include <optional>
#include <print>
#include <queue>
#include <ranges>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "../../matrix.hpp"
#include "../task.hpp"

namespace
{
using DistMatrix = matrix::Matrix<std::optional<task::UVal>>;

constexpr task::UVal MAX_ROBOTS = 15;

using RobotCol = std::inplace_vector<task::Pos, MAX_ROBOTS>;

DistMatrix distances(const task::Board &board, const task::Pos &pos)
{
    DistMatrix dists(board.rows(), board.columns());
    const task::Pos size{
        .r = static_cast<task::Val>(board.rows()),
        .c = static_cast<task::Val>(board.columns()),
    };
    std::queue<std::tuple<task::Pos, task::UVal>> front;
    const auto append = [&](const task::Pos &pos, const task::UVal dist) {
        auto &curDist = dists.ix(pos.r, pos.c);
        if(!curDist)
        {
            curDist = dist;
            front.emplace(pos, dist);
        }
    };
    append(pos, 0);
    while(!front.empty())
    {
        auto [cur, dist] = std::move(front.front());
        front.pop();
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
    return dists;
}

std::expected<task::UVal, std::string> shelterStepsBroadcast(
    const task::World &world)
{
    struct State
    {
        RobotCol robots;
        task::UVal dist{};
        task::UVal metric{};
    };
    struct StateMore
    {
        constexpr bool operator()(const State &left, const State &right) const
        {
            const auto orderKey = [](const State &cand) {
                return std::tuple{cand.metric, cand.dist};
            };
            return orderKey(left) > orderKey(right);
        }
    };
    const task::Pos size{
        .r = static_cast<task::Val>(world.board.rows()),
        .c = static_cast<task::Val>(world.board.columns()),
    };
    std::priority_queue<State, std::vector<State>, StateMore> front;
    std::map<RobotCol, task::UVal> seen;
    const auto robots = world.robots | std::ranges::to<RobotCol>();
    const auto robotTargets =
        robots | std::views::transform([&](const auto &robot) {
            const auto [dist, pos] =
                task::findPath(world.board, robot, world.shelters).value();
            return pos;
        }) |
        std::ranges::to<std::vector<task::Pos>>();
    const auto dists = robotTargets |
                       std::views::transform([&](const auto &pos) {
                           return distances(world.board, pos);
                       }) |
                       std::ranges::to<std::vector<DistMatrix>>();
    const auto append = [&](RobotCol robots, const task::UVal dist) {
        const auto [iter, inserted] = seen.emplace(robots, dist);
        if(inserted || dist < iter->second)
        {
            iter->second = dist;
            const auto metric = std::ranges::fold_left(
                std::views::zip(robots, dists) |
                    std::views::transform([](const auto &entry) -> task::UVal {
                        const auto &[src, dists] = entry;
                        return dists.ix(src.r, src.c).value();
                    }),
                static_cast<task::UVal>(0), std::plus{});
            front.emplace(std::move(robots), dist, metric);
        }
    };
    append(robots, 0);
    std::optional<task::UVal> bestDist;
    while(!front.empty())
    {
        auto state = front.top();
        front.pop();
        const auto &cur = state.robots;
        const auto dist = state.dist;
        {
            const auto minRequired = std::ranges::max(
                std::views::zip(state.robots, dists) |
                std::views::transform([](const auto &entry) -> task::UVal {
                    const auto &[src, dists] = entry;
                    return dists.ix(src.r, src.c).value();
                }));
            if(bestDist && dist + minRequired >= *bestDist)
            {
                continue;
            }
        }
        if(std::ranges::equal(cur, robotTargets))
        {
            bestDist = std::min({bestDist.value_or(dist), dist});
            continue;
        };
        constexpr int DIRECTIONS = 4;
        for(int i = 0; i < DIRECTIONS; ++i)
        {
            const auto diff = ((i / 2 * 2) - 1);
            const task::Pos posDiff{
                .r = (i % 2) * diff,
                .c = (1 - (i % 2)) * diff,
            };
            RobotCol nextRobots;
            for(const auto &robot : cur)
            {
                const auto nextRobot = robot + posDiff;
                if(nextRobot.r >= 0 && nextRobot.r < size.r &&
                   nextRobot.c >= 0 && nextRobot.c < size.c &&
                   world.board.ix(nextRobot.r, nextRobot.c) == 0)
                {
                    nextRobots.push_back(nextRobot);
                }
                else
                {
                    nextRobots.push_back(robot);
                }
            }
            append(std::move(nextRobots), dist + 1);
        }
    }
    if(bestDist)
    {
        return *bestDist;
    }
    return std::unexpected("solution not found");
}
}

int main()
{
    const auto maybeInput = task::readInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    std::println("{}",
                 std::ranges::fold_left(
                     *maybeInput | std::views::transform([](const auto &input) {
                         return shelterStepsBroadcast(input).value();
                     }),
                     static_cast<task::ULVal>(1), std::multiplies{}));
    return 0;
}

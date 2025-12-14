#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <deque>
#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <list>
#include <optional>
#include <ranges>
#include <string>
#include <tuple>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../base.hpp"

namespace task
{
using uval = unsigned int;
using ulval = unsigned long long int;
using val = int;
struct Pos
{
    val x{};
    val y{};
    val z{};
};
using Box = task::uval;
using Pair = std::tuple<Box, Box>;

inline std::expected<std::tuple<uval, std::vector<Pos>>, std::string>
parseInput(std::istream &stream)
{
    constexpr uval COMPONENTS = 3;
    auto lines = std::ranges::subrange(std::istreambuf_iterator(stream),
                                       std::istreambuf_iterator<char>{}) |
                 std::views::lazy_split('\n');
    auto lineIter = std::ranges::begin(lines);
    const auto lineEndIter = std::ranges::end(lines);
    if(lineIter == lineEndIter)
    {
        return std::unexpected("missing connection count");
    }
    const auto connectionCountStr = *lineIter | std::ranges::to<std::string>();
    const auto maybeConnectionCount = base::readValue<uval>(connectionCountStr);
    if(!maybeConnectionCount)
    {
        return std::unexpected(
            std::format("invalid connection count: {}", connectionCountStr));
    }
    ++lineIter;
    std::vector<Pos> positions;
    for(; lineIter != lineEndIter; ++lineIter)
    {
        const auto values = *lineIter | std::views::lazy_split(',') |
                            std::views::transform([](const auto &entry) {
                                const auto str =
                                    entry | std::ranges::to<std::string>();
                                return base::readValue<int>(str);
                            }) |
                            std::ranges::to<std::vector<std::optional<val>>>();
        if(values.empty())
        {
            continue;
        }
        if(values.size() != COMPONENTS ||
           std::ranges::any_of(
               values, [](const auto &entry) { return !entry.has_value(); }))
        {
            return std::unexpected("invalid position");
        }
        positions.emplace_back(*values[0], *values[1], *values[2]);
    }
    return std::tuple{*maybeConnectionCount, std::move(positions)};
}

constexpr auto pow2(const task::ulval val)
{
    return val * val;
}
constexpr task::ulval distanceSq(const task::Pos &left, const task::Pos &right)
{
    return pow2(left.x - right.x) + pow2(left.y - right.y) +
           pow2(left.z - right.z);
}

class CircuitBuilder
{
public:
    template<std::ranges::random_access_range R>
    explicit CircuitBuilder(const R &positions)
    {
        const auto size = std::ranges::size(positions);
        boxes.reserve(size);
        for(auto fstIter = std::ranges::begin(positions);
            fstIter != std::ranges::end(positions); ++fstIter)
        {
            const task::uval fstIdx =
                std::ranges::distance(std::ranges::begin(positions), fstIter);
            for(auto sndIter = fstIter + 1;
                sndIter != std::ranges::end(positions); ++sndIter)
            {
                const task::uval sndIdx = std::ranges::distance(
                    std::ranges::begin(positions), sndIter);
                distances.emplace_back(distanceSq(*fstIter, *sndIter),
                                       std::tuple{fstIdx, sndIdx});
            }
            const auto iter =
                circuits.insert(std::end(circuits), std::unordered_set{fstIdx});
            boxes.emplace_back(iter);
        }
        std::ranges::sort(distances, {},
                          [](const auto &entry) { return std::get<0>(entry); });
    }

    std::optional<Pair> step()
    {
        if(distances.empty())
        {
            return std::nullopt;
        }
        const auto pair = std::get<1>(distances.front());
        const auto &[fst, snd] = pair;
        distances.pop_front();
        const auto fstIter = boxes.at(fst);
        const auto sndIter = boxes.at(snd);
        if(fstIter != sndIter)
        {
            const auto merge = [&inst = *this](this const auto &merge,
                                               const auto fstIter,
                                               const auto sndIter) -> void {
                if(fstIter->size() < sndIter->size())
                {
                    merge(sndIter, fstIter);
                    return;
                }
                for(const auto sndBox : *sndIter)
                {
                    inst.boxes.at(sndBox) = fstIter;
                }
                fstIter->merge(*sndIter);
                inst.circuits.erase(sndIter);
            };
            merge(fstIter, sndIter);
        }
        return pair;
    }

    [[nodiscard]]
    uval circuitCount() const
    {
        return circuits.size();
    }

    [[nodiscard]]
    std::ranges::forward_range auto circuitSizes() const
    {
        return circuits | std::views::transform([](const auto &circuit) {
                   return circuit.size();
               }) |
               std::ranges::to<std::vector<task::uval>>();
    }

private:
    using CircuitList = std::list<std::unordered_set<Box>>;

    CircuitList circuits;
    std::vector<CircuitList::iterator> boxes;
    std::deque<std::tuple<task::ulval, Pair>> distances;
};
}

#endif

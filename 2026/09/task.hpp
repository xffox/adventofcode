#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <queue>
#include <ranges>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include "../geom.hpp"
#include "../matrix.hpp"
#include "../variantutil.hpp"

namespace task
{
using Val = int;
using UVal = unsigned int;
using ULVal = unsigned long long int;

namespace geom = geom;

using Pos = geom::Pos;

enum class Trace : std::uint8_t
{
    VERT,
    HOR,
    BELOW_RIGHT,
    BELOW_LEFT,
    ABOVE_RIGHT,
    ABOVE_LEFT,
};

inline constexpr auto TRACES = std::to_array({
    Trace::VERT,
    Trace::HOR,
    Trace::BELOW_RIGHT,
    Trace::BELOW_LEFT,
    Trace::ABOVE_RIGHT,
    Trace::ABOVE_LEFT,
});

struct ObstructionCell
{
};
struct DamagedCell
{
};
struct TraceCell
{
    Trace trace{};
};
using Cell = std::variant<ObstructionCell, DamagedCell, TraceCell>;

using Board = matrix::Matrix<Cell>;

namespace inner_task
{
    inline std::expected<Cell, std::string> parseCell(const char val)
    {
        switch(val)
        {
        case '#':
            return ObstructionCell{};
        case '.':
            return DamagedCell{};
        case '|':
            return TraceCell{Trace::VERT};
        case '-':
            return TraceCell{Trace::HOR};
        case 'F':
            return TraceCell{Trace::BELOW_RIGHT};
        case '7':
            return TraceCell{Trace::BELOW_LEFT};
        case 'L':
            return TraceCell{Trace::ABOVE_RIGHT};
        case 'J':
            return TraceCell{Trace::ABOVE_LEFT};
        default:
            return std::unexpected(std::format("invalid cell: {}", val));
        }
    }
}

inline std::expected<Board, std::string> readInput(std::istream &stream)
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
        }
    }
    const auto rowCount = rows.size();
    const auto colCount = (!rows.empty() ? rows.front().size() : 0);
    Board result(rowCount, colCount);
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
                result.ix(rowIdx, colIdx) = *maybeCell;
            }
            else
            {
                return std::unexpected(
                    std::format("invalid board: {}", maybeCell.error()));
            }
        }
    }
    return result;
}

inline std::string formatBoard(const task::Board &board)
{
    std::stringstream stream;
    for(task::UVal i = 0; i < board.rows(); ++i)
    {
        for(task::UVal j = 0; j < board.columns(); ++j)
        {
            stream << std::visit(
                variantutil::match(
                    [](const task::ObstructionCell &) { return '#'; },
                    [](const task::DamagedCell &) { return '.'; },
                    [](const task::TraceCell &trace) {
                        switch(trace.trace)
                        {
                        case task::Trace::VERT:
                            return '|';
                        case task::Trace::HOR:
                            return '-';
                        case task::Trace::BELOW_RIGHT:
                            return 'F';
                        case task::Trace::BELOW_LEFT:
                            return '7';
                        case task::Trace::ABOVE_RIGHT:
                            return 'L';
                        case task::Trace::ABOVE_LEFT:
                            return 'J';
                        }
                        std::unreachable();
                    }),
                board.ix(i, j));
        }
        stream << '\n';
    }
    return std::move(stream).str();
}

namespace inner_task
{
    std::array<Pos, 2> traceNeighbours(const Trace trace)
    {
        switch(trace)
        {
        case Trace::VERT:
            return {Pos{.r = -1, .c = 0}, Pos{.r = 1, .c = 0}};
        case Trace::HOR:
            return {Pos{.r = 0, .c = -1}, Pos{.r = 0, .c = 1}};
        case Trace::BELOW_RIGHT:
            return {Pos{.r = 1, .c = 0}, Pos{.r = 0, .c = 1}};
        case Trace::BELOW_LEFT:
            return {Pos{.r = 1, .c = 0}, Pos{.r = 0, .c = -1}};
        case Trace::ABOVE_RIGHT:
            return {Pos{.r = -1, .c = 0}, Pos{.r = 0, .c = 1}};
        case Trace::ABOVE_LEFT:
            return {Pos{.r = -1, .c = 0}, Pos{.r = 0, .c = -1}};
        }
        std::unreachable();
    }

    task::UVal traceCost(const Trace trace)
    {
        switch(trace)
        {
        case Trace::VERT:
            return 2;
        case Trace::HOR:
            return 3;
        case Trace::BELOW_RIGHT:
            return 5;
        case Trace::BELOW_LEFT:
            return 7;
        case Trace::ABOVE_RIGHT:
            return 11;
        case Trace::ABOVE_LEFT:
            return 13;
        }
        std::unreachable();
    }

    inline auto candidates(const Board &board, const Pos &pos)
    {
        const Pos size{
            .r = static_cast<Val>(board.rows()),
            .c = static_cast<Val>(board.columns()),
        };
        enum class Result : std::uint8_t
        {
            INVALID,
            WILDCARD,
            EXACT,
        };
        const auto checkDiff = [&](const auto &diff) -> Result {
            const auto tgt = pos + diff;
            return std::visit(
                variantutil::match(
                    [](const ObstructionCell &) { return Result::INVALID; },
                    [](const DamagedCell &) { return Result::WILDCARD; },
                    [&](const TraceCell &trace) {
                        if(std::ranges::contains(traceNeighbours(trace.trace),
                                                 Pos{} - diff))
                        {
                            return Result::EXACT;
                        }
                        return Result::INVALID;
                    }),
                board.ix(tgt.r, tgt.c));
        };
        // TODO: try to return range
        const auto checkTrace = [&](const auto trace, const auto &connect) {
            const auto curTraceNeighbours = traceNeighbours(trace);
            bool valid = true;
            UVal neighbourCount = 0;
            geom::forNeighbours(
                [&](const auto &nextPos) {
                    const auto diff = nextPos - pos;
                    const auto check = checkDiff(diff);
                    if(std::ranges::contains(curTraceNeighbours, diff))
                    {
                        ++neighbourCount;
                        if(!connect(check))
                        {
                            valid = false;
                            return false;
                        }
                    }
                    else
                    {
                        if(check == Result::EXACT)
                        {
                            valid = false;
                            return false;
                        }
                    }
                    return true;
                },
                pos, size);
            if(neighbourCount != curTraceNeighbours.size())
            {
                valid = false;
            }
            return valid;
        };
        for(const auto cand : TRACES)
        {
            if(checkTrace(cand, [](const auto trace) {
                   return trace == Result::EXACT;
               }))
            {
                return std::vector{cand};
            }
        }
        std::vector<Trace> result;
        for(const auto cand : TRACES)
        {
            if(checkTrace(cand, [](const auto trace) {
                   return trace != Result::INVALID;
               }))
            {
                result.push_back(cand);
            }
        }
        return result;
    }

    inline std::optional<Trace> findUnique(const Board &board, const Pos &pos)
    {
        if(const auto *const damaged =
               std::get_if<DamagedCell>(&board.ix(pos.r, pos.c)))
        {
            const auto cands = inner_task::candidates(board, pos);
            if(cands.size() == 1)
            {
                return cands.front();
            }
        }
        return std::nullopt;
    }

    inline void propagate(Board &board, const Pos &pos)
    {
        std::queue<Pos> front;
        front.push(pos);
        while(!front.empty())
        {
            const auto cur = front.front();
            front.pop();
            geom::forNeighbours(
                [&](const auto &nextPos) {
                    if(const auto maybeTrace = findUnique(board, nextPos))
                    {
                        board.ix(nextPos.r, nextPos.c) = TraceCell{*maybeTrace};
                        front.push(nextPos);
                    }
                    return true;
                },
                cur,
                Pos{
                    .r = static_cast<Val>(board.rows()),
                    .c = static_cast<Val>(board.columns()),
                });
        }
    }

    struct DirPos
    {
        Pos src{};
        Pos dst{};

        friend auto operator<=>(const DirPos &, const DirPos &) = default;

        [[nodiscard]]
        constexpr DirPos inverse() const
        {
            return {
                .src = dst,
                .dst = src,
            };
        }
    };

    template<typename Stop, typename Getter>
    std::tuple<DirPos, UVal> traversePath(const DirPos &pos, Stop &&cont,
                                          Getter &&getter)
    {
        auto cur = pos.dst;
        auto prev = pos.src;
        UVal len = 0;
        while(true)
        {
            if(!cont(DirPos{.src = prev, .dst = cur}))
            {
                break;
            }
            ++len;
            const auto val = getter(cur);
            const auto neighbours =
                inner_task::traceNeighbours(std::get<TraceCell>(val).trace);
            const auto iter =
                std::ranges::find_if(neighbours, [&](const auto &diff) {
                    const auto next = cur + diff;
                    return next != prev;
                });
            if(iter != std::ranges::end(neighbours))
            {
                prev = cur;
                cur = cur + *iter;
            }
            else
            {
                assert(false);
                break;
            }
            if(cur == pos.dst ||
               !std::holds_alternative<TraceCell>(getter(cur)))
            {
                break;
            }
        }
        return std::tuple{DirPos{.src = prev, .dst = cur}, len};
    }

    struct Zone
    {
        std::map<Pos, Trace> traces;
        std::map<DirPos, std::tuple<DirPos, UVal>> connections;
    };
    struct ZoneInfo
    {
        std::vector<Zone> zones;
        std::set<Pos> cells;
        std::set<DirPos> outer;
    };

    ZoneInfo buildZones(const Board &board, const Pos &pos)
    {
        decltype(ZoneInfo::zones) zones;
        const Pos size{
            .r = static_cast<Val>(board.rows()),
            .c = static_cast<Val>(board.columns()),
        };
        std::set<Pos> zone;
        decltype(ZoneInfo::outer) outer;
        std::queue<Pos> front;
        const auto append = [&](const auto &pos) {
            if(zone.insert(pos).second)
            {
                front.push(pos);
            }
        };
        append(pos);
        while(!front.empty())
        {
            const auto cur = front.front();
            front.pop();
            geom::forNeighbours(
                [&](const auto &pos) {
                    const auto &val = board.ix(pos.r, pos.c);
                    if(std::holds_alternative<DamagedCell>(val))
                    {
                        append(pos);
                    }
                    else if(const auto *const trace =
                                std::get_if<TraceCell>(&val))
                    {
                        const auto neighbours = traceNeighbours(trace->trace);
                        const auto tgtDiff = cur - pos;
                        if(std::ranges::contains(neighbours, tgtDiff))
                        {
                            outer.emplace(pos, cur);
                        }
                    }
                    return true;
                },
                cur, size);
        }
        std::map<Pos, Trace> traces;
        auto traverseBoard = board;
        const auto traverse = [&](this const auto &traverse,
                                  const auto iter) -> void {
            if(iter == std::end(zone))
            {
                auto restOuter = outer;
                decltype(Zone::connections) connections;
                UVal seenCount = 0;
                while(!restOuter.empty())
                {
                    const auto startIter = std::begin(restOuter);
                    const auto startRes = *startIter;
                    restOuter.erase(startIter);
                    const auto [traverseRes, traverseLen] = traversePath(
                        startRes,
                        [&](const auto &pos) {
                            if(restOuter.contains(pos.inverse()))
                            {
                                return false;
                            }
                            ++seenCount;
                            return true;
                        },
                        [&](const auto &pos) {
                            return traverseBoard.ix(pos.r, pos.c);
                        });
                    const auto eraseRes =
                        restOuter.erase(traverseRes.inverse());
                    assert(eraseRes > 0);
                    connections.emplace(startRes,
                                        std::tuple{traverseRes, traverseLen});
                    connections.emplace(
                        traverseRes.inverse(),
                        std::tuple{startRes.inverse(), traverseLen});
                }
                if(seenCount == zone.size())
                {
                    zones.emplace_back(traces, std::move(connections));
                }
                return;
            }
            const auto &pos = *iter;
            const auto oldValue = traverseBoard.ix(pos.r, pos.c);
            for(const auto cand : inner_task::candidates(traverseBoard, pos))
            {
                traces[pos] = cand;
                traverseBoard.ix(pos.r, pos.c) = TraceCell{cand};
                traverse(std::next(iter));
            }
            traverseBoard.ix(pos.r, pos.c) = oldValue;
            traces.erase(pos);
        };
        traverse(std::begin(zone));
        return {
            .zones = std::move(zones),
            .cells = std::move(zone),
            .outer = std::move(outer),
        };
    }
}

inline Board deduceInitial(Board board)
{
    for(UVal i = 0; i < board.rows(); ++i)
    {
        for(UVal j = 0; j < board.columns(); ++j)
        {
            const Pos pos{
                .r = static_cast<Val>(i),
                .c = static_cast<Val>(j),
            };
            if(const auto maybeTrace = inner_task::findUnique(board, pos))
            {
                board.ix(i, j) = TraceCell{*maybeTrace};
                inner_task::propagate(board, pos);
            }
        }
    }
    return board;
}

inline task::ULVal boardCost(const Board &board)
{
    task::ULVal cost = 0;
    for(UVal i = 0; i < board.rows(); ++i)
    {
        for(UVal j = 0; j < board.columns(); ++j)
        {
            if(const auto *const trace =
                   std::get_if<TraceCell>(&board.ix(i, j)))
            {
                cost += static_cast<task::ULVal>(
                            inner_task::traceCost(trace->trace)) *
                        ((i + 1) + (j * 1000));
            }
        }
    }
    return cost;
}

inline Board fixBoard(Board board)
{
    board = deduceInitial(std::move(board));
    UVal totalLen = 0;
    for(UVal i = 0; i < board.rows(); ++i)
    {
        for(UVal j = 0; j < board.columns(); ++j)
        {
            const auto &val = board.ix(i, j);
            totalLen += static_cast<UVal>(
                !std::holds_alternative<ObstructionCell>(val));
        }
    }
    while(true)
    {
        using ZoneCol = std::vector<inner_task::ZoneInfo>;
        ZoneCol zones;
        std::map<inner_task::DirPos, std::tuple<inner_task::DirPos, UVal>>
            portals;
        std::map<Pos, std::size_t> posZones;
        matrix::Matrix<int> seen(board.rows(), board.columns());
        for(UVal i = 0; i < board.rows(); ++i)
        {
            for(UVal j = 0; j < board.columns(); ++j)
            {
                const auto &val = board.ix(i, j);
                if(seen.ix(i, j) != 0)
                {
                    continue;
                }
                if(std::holds_alternative<DamagedCell>(val))
                {
                    auto zone = inner_task::buildZones(
                        board, {
                                   .r = static_cast<Val>(i),
                                   .c = static_cast<Val>(j),
                               });
                    for(const auto &pos : zone.cells)
                    {
                        seen.ix(pos.r, pos.c) = 1;
                    }
                    for(const auto &outerPos : zone.outer)
                    {
                        const auto portalPos = outerPos.inverse();
                        if(const auto iter = portals.find(portalPos);
                           iter == std::end(portals))
                        {
                            const auto [traverseRes, traverseLen] =
                                inner_task::traversePath(
                                    portalPos,
                                    [&](const auto &) { return true; },
                                    [&](const auto &pos) {
                                        return board.ix(pos.r, pos.c);
                                    });
                            portals.emplace(portalPos, std::tuple{traverseRes,
                                                                  traverseLen});
                        }
                    }
                    const auto zoneIdx = zones.size();
                    const auto zoneIter =
                        zones.insert(std::end(zones), std::move(zone));
                    for(const auto &[src, dst] : zoneIter->outer)
                    {
                        posZones.emplace(dst, zoneIdx);
                    }
                }
            }
        }
        bool found = false;
        for(auto &zone : zones)
        {
            if(zones.size() > 1)
            {
                const auto [first, last] = std::ranges::remove_if(
                    zone.zones, [&](const auto &curZone) {
                        return std::ranges::any_of(
                            zone.outer, [&](const auto &start) {
                                auto cur = start;
                                while(true)
                                {
                                    const auto &[dst, dstLen] =
                                        curZone.connections.at(cur);
                                    const auto &[tgt, tgtLen] = portals.at(dst);
                                    if(tgt == start)
                                    {
                                        return true;
                                    }
                                    if(posZones.at(tgt.dst) !=
                                       posZones.at(start.dst))
                                    {
                                        return false;
                                    }
                                    cur = tgt;
                                }
                            });
                    });
                zone.zones.erase(first, last);
            }
            if(zone.zones.size() == 1)
            {
                found = true;
                auto restOuter = zone.outer;
                const auto &traces = zone.zones.front().traces;
                while(!restOuter.empty())
                {
                    const auto startIter = std::begin(restOuter);
                    const auto startPos = *startIter;
                    restOuter.erase(startIter);
                    const auto [dst, dstLen] = inner_task::traversePath(
                        startPos,
                        [&](const auto &pos) {
                            if(const auto iter = traces.find(pos.dst);
                               iter != std::end(traces))
                            {
                                board.ix(pos.dst.r, pos.dst.c) =
                                    TraceCell{iter->second};
                                return true;
                            }
                            return false;
                        },
                        [&](const auto &pos) {
                            if(const auto iter = traces.find(pos);
                               iter != std::end(traces))
                            {
                                return Cell{TraceCell{iter->second}};
                            }
                            return board.ix(pos.r, pos.c);
                        });
                    restOuter.erase(dst.inverse());
                }
            }
        }
        if(!found)
        {
            if(!zones.empty())
            {
                std::vector<std::optional<std::size_t>> selectedZones(
                    zones.size());
                const auto startPos = *std::begin(zones.front().outer);
                const auto traverse = [&](this const auto &traverse,
                                          const inner_task::DirPos &pos,
                                          const UVal dist) -> bool {
                    if(dist > 0 && pos == startPos)
                    {
                        if(dist == totalLen)
                        {
                            for(const auto &[idx, zone] :
                                zones | std::views::enumerate)
                            {
                                for(const auto &[pos, val] :
                                    zone.zones[selectedZones[idx].value()]
                                        .traces)
                                {
                                    board.ix(pos.r, pos.c) = TraceCell{val};
                                }
                            }
                            return true;
                        }
                        return false;
                    }
                    const auto zoneIdx = posZones.at(pos.dst);
                    const auto &curZones = zones[zoneIdx].zones;
                    const auto moveNext = [&](const auto selIdx) {
                        const auto &tgtZone = curZones.at(selIdx);
                        const auto &[dst, dstLen] = tgtZone.connections.at(pos);
                        const auto &[tgt, tgtLen] = portals.at(dst);
                        return traverse(tgt, dist + dstLen + tgtLen);
                    };
                    bool res = false;
                    if(const auto maybeSelIdx = selectedZones[zoneIdx])
                    {
                        res = moveNext(*maybeSelIdx);
                    }
                    else
                    {
                        for(std::size_t i = 0; i < curZones.size(); ++i)
                        {
                            selectedZones[zoneIdx] = i;
                            res = moveNext(i);
                            selectedZones[zoneIdx].reset();
                            if(res)
                            {
                                break;
                            }
                        }
                    }
                    return res;
                };
                const auto res = traverse(startPos, 0);
                assert(res);
            }
            return board;
        }
    }
}
}

#endif

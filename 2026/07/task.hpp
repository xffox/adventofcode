#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <array>
#include <cassert>
#include <concepts>
#include <expected>
#include <flat_map>
#include <flat_set>
#include <format>
#include <functional>
#include <istream>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <queue>
#include <ranges>
#include <regex>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include "../base.hpp"
#include "../geom.hpp"
#include "../variantutil.hpp"

namespace task
{
using UVal = unsigned int;
using Name = std::string;

namespace inner_task
{
    using PosVal = int;
};

using Pos = geom::Pos;

constexpr Pos operator/(const Pos &left, const inner_task::PosVal right)
{
    return {.r = left.r / right, .c = left.c / right};
}

struct ExactLocation
{
    Pos pos{};
};
struct RelativeLocation
{
    Pos diff{};
    Name from;
};
struct BetweenLocation
{
    Name fst;
    Name snd;
};
struct AboveBetweenLocation
{
    Name fst;
    Name snd;
};
struct BesideBetweenLocation
{
    Name fst;
    Name snd;
};
struct EqualLocation
{
    Name oth;
};
using Location = std::variant<ExactLocation, RelativeLocation, BetweenLocation,
                              BesideBetweenLocation, EqualLocation>;
struct NamedLocation
{
    Name name;
    Location location;
};

inline std::expected<std::vector<NamedLocation>, std::string> readInput(
    std::istream &stream)
{
    using Result = std::expected<NamedLocation, std::string>;
    static const std::vector<
        std::tuple<std::regex, std::function<Result(const std::smatch &)>>>
        parsers{
            {std::regex(R"(([A-Z]+) is at (\d+),(\d+))"),
             [](const auto &value) -> Result {
                 const auto maybeRow = base::readValue<int>(value[2].str());
                 const auto maybeCol = base::readValue<int>(value[3].str());
                 if(!maybeRow || !maybeCol)
                 {
                     return std::unexpected("invalid location");
                 }
                 return NamedLocation{
                     .name = value[1].str(),
                     .location = ExactLocation{
                         .pos = Pos{
                             .r = static_cast<decltype(Pos::r)>(*maybeRow),
                             .c = static_cast<decltype(Pos::c)>(*maybeCol),
                         }}};
             }},
            {std::regex(R"(([A-Z]+) is ((\+|-)\d+),((\+|-)\d+) from ([A-Z]+))"),
             [](const auto &value) -> Result {
                 const auto stripPlus = [](const auto &val) {
                     if(!val.empty() && val.front() == '+')
                     {
                         return val.substr(1);
                     }
                     return val;
                 };
                 const auto rowStr = stripPlus(value[2].str());
                 const auto colStr = stripPlus(value[4].str());
                 const auto maybeRow = base::readValue<int>(rowStr);
                 if(!maybeRow)
                 {
                     return std::unexpected(
                         std::format("invalid row coord: {}", rowStr));
                 }
                 const auto maybeCol = base::readValue<int>(colStr);
                 if(!maybeCol)
                 {
                     return std::unexpected(
                         std::format("invalid col coord: {}", colStr));
                 }
                 return NamedLocation{
                     .name = value[1].str(),
                     .location = RelativeLocation{
                         .diff =
                             Pos{
                                 .r = static_cast<decltype(Pos::r)>(*maybeRow),
                                 .c = static_cast<decltype(Pos::c)>(*maybeCol),
                             },
                         .from = value[6].str(),
                     }};
             }},
            {std::regex(R"(([A-Z]+) is between ([A-Z]+) and ([A-Z]+))"),
             [](const auto &value) {
                 return NamedLocation{.name = value[1].str(),
                                      .location = BetweenLocation{
                                          .fst = value[2].str(),
                                          .snd = value[3].str(),
                                      }};
             }}};
    std::vector<NamedLocation> result;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator<char>{stream},
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        const auto lineStr = line | std::ranges::to<std::string>();
        if(lineStr.empty())
        {
            continue;
        }
        bool found = false;
        for(const auto &[pattern, parser] : parsers)
        {
            std::smatch match;
            if(std::regex_match(lineStr, match, pattern))
            {
                auto maybeLocation = parser(match);
                if(maybeLocation)
                {
                    result.push_back(std::move(*maybeLocation));
                    found = true;
                    break;
                }
                return std::unexpected(
                    std::format("invalid location: {}", maybeLocation.error()));
            }
        }
        if(!found)
        {
            return std::unexpected(
                std::format("invalid location: {}: not parsed", lineStr));
        }
    }
    return result;
}

namespace inner_task
{
    template<std::ranges::forward_range R>
    requires std::same_as<std::ranges::range_value_t<R>, task::NamedLocation>
    std::optional<task::Pos> solve(const R &locations, const Name &target)
    {
        std::flat_map<task::Name, std::vector<task::Location>> conns;
        for(const auto &[name, location] : locations)
        {
            conns[name].push_back(location);
            std::visit(variantutil::match(
                           [&](const RelativeLocation &val) {
                               const auto invDiff = Pos{} - val.diff;
                               conns[val.from].push_back(RelativeLocation{
                                   .diff = invDiff, .from = name});
                           },
                           [&](const BetweenLocation &val) {
                               conns[val.fst].push_back(BesideBetweenLocation{
                                   .fst = name, .snd = val.snd});
                               conns[val.snd].push_back(BesideBetweenLocation{
                                   .fst = name, .snd = val.fst});
                           },
                           [](const auto &) {}),
                       location);
        }
        std::flat_map<task::Name, task::Pos> mem;
        std::flat_map<
            task::Name,
            std::vector<std::tuple<Location, std::flat_set<task::Name>>>>
            pending;
        std::flat_map<task::Name, std::flat_set<task::Name>> dependencies;
        std::flat_set<task::Name> seen;
        std::queue<task::Name> front;
        std::queue<task::Name> ready;
        const auto append = [&](const auto &cand) {
            if(seen.insert(cand).second)
            {
                front.push(cand);
            }
        };
        const auto notify = [&](const auto &cand) {
            if(!mem.contains(cand))
            {
                ready.push(cand);
            }
        };
        append(target);
        while(!front.empty() || !ready.empty())
        {
            while(!ready.empty())
            {
                const auto cur = std::move(ready.front());
                ready.pop();
                const auto pendingIter = pending.find(cur);
                if(pendingIter == std::end(pending))
                {
                    continue;
                }
                bool inserted = false;
                for(const auto &[loc, deps] : pendingIter->second)
                {

                    if(deps.empty())
                    {
                        const auto pos = std::visit(
                            variantutil::match(
                                [](const task::ExactLocation &val) {
                                    return val.pos;
                                },
                                [&](const task::RelativeLocation &val) {
                                    const auto &from = mem.at(val.from);
                                    return from + val.diff;
                                },
                                [&](const task::BetweenLocation &val) {
                                    const auto &fst = mem.at(val.fst);
                                    const auto &snd = mem.at(val.snd);
                                    const auto diff = (snd - fst);
                                    return fst + (diff / 2);
                                },
                                [&](const task::BesideBetweenLocation &val) {
                                    const auto fst = mem.at(val.fst);
                                    const auto snd = mem.at(val.snd);
                                    return fst + (fst - snd);
                                },
                                [&](const task::EqualLocation &val) {
                                    return mem.at(val.oth);
                                }),
                            loc);
                        const auto insRes = mem.emplace(cur, pos).second;
                        assert(insRes);
                        inserted = true;
                        break;
                    }
                }
                assert(inserted);
                pending.erase(cur);
                if(cur == target)
                {
                    return mem.at(cur);
                }
                if(const auto depIter = dependencies.find(cur);
                   depIter != std::end(dependencies))
                {
                    for(const auto &dep : depIter->second)
                    {
                        if(const auto pendIter = pending.find(dep);
                           pendIter != std::end(pending))
                        {
                            bool done = false;
                            for(auto &pending : pendIter->second)
                            {
                                auto &pendDeps = std::get<1>(pending);
                                pendDeps.erase(cur);
                                if(pendDeps.empty())
                                {
                                    done = true;
                                }
                            }
                            if(done)
                            {
                                notify(dep);
                            }
                        }
                    }
                }
            }
            if(!front.empty())
            {
                const auto cur = std::move(front.front());
                front.pop();
                if(mem.contains(cur))
                {
                    continue;
                }
                if(const auto iter = conns.find(cur); iter != std::end(conns))
                {
                    std::vector<std::tuple<Location, std::flat_set<task::Name>>>
                        locDeps;
                    for(const auto &loc : iter->second)
                    {
                        auto deps = std::visit(
                            variantutil::match(
                                [](const task::ExactLocation &) {
                                    return std::flat_set<task::Name>{};
                                },
                                [](const task::RelativeLocation &val) {
                                    return std::flat_set<task::Name>{val.from};
                                },
                                [&](const task::BetweenLocation &val) {
                                    return std::flat_set<task::Name>{val.fst,
                                                                     val.snd};
                                },
                                [&](const task::BesideBetweenLocation &val) {
                                    return std::flat_set<task::Name>{val.fst,
                                                                     val.snd};
                                },
                                [&](const task::EqualLocation &val) {
                                    return std::flat_set<task::Name>{val.oth};
                                }),
                            loc);
                        deps = deps | std::views::filter([&](const auto &dep) {
                                   return !mem.contains(dep);
                               }) |
                               std::ranges::to<std::flat_set<Name>>();
                        locDeps.emplace_back(loc, std::move(deps));
                    }
                    const auto insertRes = pending.emplace(cur, locDeps).second;
                    assert(insertRes);
                    const auto depsIter =
                        std::ranges::find_if(locDeps, [](const auto &entry) {
                            return std::get<1>(entry).empty();
                        });
                    if(depsIter != std::ranges::end(locDeps))
                    {
                        notify(cur);
                    }
                    else
                    {
                        for(const auto &[loc, deps] : locDeps)
                        {
                            for(const auto &dep : deps)
                            {
                                dependencies[dep].insert(cur);
                                append(dep);
                            }
                        }
                    }
                }
            }
        }
        return std::nullopt;
    }

    class Equivalence
    {
    public:
        Equivalence() = default;
        Equivalence(const Equivalence &that)
        {
            for(const auto &cur : that.equivs)
            {
                const auto iter = equivs.insert(std::end(equivs), cur);
                for(const auto &name : *iter)
                {
                    nameEquivs.emplace(name, iter);
                }
            }
        }
        Equivalence(Equivalence &&) = default;
        Equivalence &operator=(const Equivalence &that)
        {
            // TODO: cleanup
            return (*this = auto(that));
        }
        Equivalence &operator=(Equivalence &&that) = default;

        void addName(Name name)
        {
            if(!nameEquivs.contains(name))
            {
                const auto iter =
                    equivs.insert(std::end(equivs), std::flat_set{name});
                nameEquivs.emplace(std::move(name), iter);
            }
        }

        bool merge(const Name &fst, const Name &snd)
        {
            const auto fstIter = nameEquivs.at(fst);
            const auto sndIter = nameEquivs.at(snd);
            if(fstIter == sndIter)
            {
                return false;
            }
            for(const auto &sndEquiv : *sndIter)
            {
                fstIter->insert(sndEquiv);
                nameEquivs[sndEquiv] = fstIter;
            }
            equivs.erase(sndIter);
            return true;
        }

        [[nodiscard]]
        const auto &clazz(const Name &name) const
        {
            return *nameEquivs.at(name);
        }

        [[nodiscard]]
        bool equiv(const Name &left, const Name &right) const
        {
            return nameEquivs.at(left) == nameEquivs.at(right);
        }

        // TODO: better access
        [[nodiscard]]
        const auto &all() const
        {
            return equivs;
        }

    private:
        using EquivCol = std::list<std::flat_set<Name>>;

        EquivCol equivs;
        std::flat_map<Name, EquivCol::iterator> nameEquivs;
    };
}

template<std::ranges::forward_range R>
requires std::same_as<std::ranges::range_value_t<R>, task::NamedLocation>
std::optional<task::Pos> findLocation(const R &locations,
                                      const task::Name &target)
{
    auto extendedLocations =
        locations | std::ranges::to<std::vector<NamedLocation>>();
    std::multimap<std::tuple<Name, Name>, Name> sourceLines;
    std::multimap<std::tuple<Name, Pos>, Name> points;
    std::map<std::tuple<Name, Name>, Pos> displacements;
    inner_task::Equivalence equivalence;
    for(const auto &[name, location] : locations)
    {
        equivalence.addName(name);
        std::visit(
            variantutil::match(
                [&](const RelativeLocation &val) {
                    equivalence.addName(val.from);
                    const auto invDiff = Pos{} - val.diff;
                    points.emplace(std::tuple{name, val.diff}, val.from);
                    points.emplace(std::tuple{val.from, invDiff}, name);
                    displacements.emplace(std::tuple{val.from, name}, val.diff);
                    displacements.emplace(std::tuple{name, val.from}, invDiff);
                },
                [&](const BetweenLocation &val) {
                    equivalence.addName(val.fst);
                    equivalence.addName(val.snd);
                    sourceLines.emplace(std::tuple{val.fst, val.snd}, name);
                    sourceLines.emplace(std::tuple{val.snd, val.fst}, name);
                    sourceLines.emplace(std::tuple{name, val.snd}, val.fst);
                    sourceLines.emplace(std::tuple{name, val.fst}, val.snd);
                },
                [&](const BesideBetweenLocation &val) {
                    equivalence.addName(val.fst);
                    equivalence.addName(val.snd);
                },
                [](const ExactLocation &) {},
                [&](const EqualLocation &val) {
                    equivalence.addName(val.oth);
                }),
            location);
    }
    // TODO: sloppy, might need better reuse in the equivalence loop
    for(const auto &[pairFst, tgtFst] : sourceLines)
    {
        for(const auto &[pairSnd, tgtSnd] : sourceLines)
        {
            const auto &[startFst, endFst] = pairFst;
            const auto &[startSnd, endSnd] = pairSnd;
            if(pairFst != pairSnd)
            {
                const auto fstIter =
                    displacements.find(std::tuple{startFst, startSnd});
                const auto sndIter =
                    displacements.find(std::tuple{endFst, endSnd});
                if(fstIter != std::end(displacements) &&
                   sndIter != std::end(displacements) &&
                   fstIter->second == sndIter->second)
                {
                    points.emplace(std::tuple{tgtFst, fstIter->second}, tgtSnd);
                    points.emplace(std::tuple{tgtSnd, Pos{} - fstIter->second},
                                   tgtFst);
                    extendedLocations.emplace_back(
                        tgtSnd, RelativeLocation{.diff = fstIter->second,
                                                 .from = tgtFst});
                }
            }
        }
    }
    bool found = true;
    while(found)
    {
        found = false;
        const auto processPoints = [&](const auto &points) {
            for(const auto &[key, value] : points)
            {
                const auto &curEquiv = equivalence.clazz(std::get<0>(key));
                std::flat_set<Name> res;
                for(const auto &equivalence : curEquiv)
                {
                    for(auto range = points.equal_range(
                            std::tuple{equivalence, std::get<1>(key)});
                        range.first != range.second; ++range.first)
                    {
                        res.insert(range.first->second);
                    }
                }
                for(const auto &fst : res)
                {
                    for(const auto &snd : res)
                    {
                        if(fst != snd)
                        {
                            if(!equivalence.equiv(fst, snd))
                            {
                                found = (found || equivalence.merge(fst, snd));
                            }
                        }
                    }
                }
            }
        };
        processPoints(points);
        const auto processSourceLines = [&](const auto sourceLines) {
            for(const auto &[key, value] : sourceLines)
            {
                const auto leftEquiv = equivalence.clazz(std::get<0>(key));
                const auto rightEquiv = equivalence.clazz(std::get<1>(key));
                std::flat_set<Name> res;
                for(const auto &leftCand : leftEquiv)
                {
                    for(const auto &rightCand : rightEquiv)
                    {
                        for(auto range = sourceLines.equal_range(
                                std::tuple{leftCand, rightCand});
                            range.first != range.second; ++range.first)
                        {
                            res.insert(range.first->second);
                        }
                    }
                }
                for(const auto &fst : res)
                {
                    for(const auto &snd : res)
                    {
                        if(fst != snd)
                        {
                            if(!equivalence.equiv(fst, snd))
                            {
                                found = (found || equivalence.merge(fst, snd));
                            }
                        }
                    }
                }
            }
        };
        processSourceLines(sourceLines);
    }
    for(const auto &equiv : equivalence.all())
    {
        if(equiv.size() > 1)
        {
            for(const auto &fst : equiv)
            {
                for(const auto &snd : equiv)
                {
                    if(fst == snd)
                    {
                        continue;
                    }
                    extendedLocations.emplace_back(fst, EqualLocation{snd});
                    extendedLocations.emplace_back(snd, EqualLocation{fst});
                }
            }
        }
    }
    return inner_task::solve(extendedLocations, target);
}
}

#endif

#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <concepts>
#include <functional>
#include <istream>
#include <iterator>
#include <ranges>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace task
{
using UVal = unsigned int;
using ULVal = unsigned long long int;
using ID = UVal;

inline std::vector<ID> readInput(std::istream &stream)
{
    return std::ranges::subrange(std::istream_iterator<ID>(stream),
                                 std::istream_iterator<ID>{}) |
           std::ranges::to<std::vector<ID>>();
}

template<bool top, std::ranges::forward_range R>
requires std::same_as<std::ranges::range_value_t<R>, ID>
ULVal solve(const R &ids)
{
    constexpr UVal TOP_COUNT = 3;
    std::unordered_map<ID, UVal> counts;
    for(const auto curId : ids)
    {
        const auto iter = counts.emplace(curId, 0).first;
        iter->second += 1;
    }
    auto sortedCounts =
        counts | std::ranges::to<std::vector<std::tuple<ID, UVal>>>();
    if(sortedCounts.size() >= TOP_COUNT)
    {
        std::ranges::nth_element(
            sortedCounts,
            std::next(std::ranges::begin(sortedCounts), TOP_COUNT),
            std::conditional_t<top, std::greater<>, std::less<>>{},
            [](const auto &entry) { return std::get<1>(entry); });
    }
    return std::ranges::fold_left(
        sortedCounts | std::views::take(TOP_COUNT) |
            std::views::transform(
                [](const auto &entry) { return std::get<0>(entry); }),
        static_cast<ULVal>(1), std::multiplies{});
}
}

#endif

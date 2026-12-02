#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <concepts>
#include <istream>
#include <ranges>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>

namespace task
{
using UVal = unsigned int;

inline constexpr std::string_view WAYPOINTS = "roygbv";
inline constexpr UVal MOD = WAYPOINTS.size();

inline std::string readInput(std::istream &stream)
{
    std::string program;
    std::getline(stream, program);
    return program;
}

template<std::ranges::forward_range R>
requires std::same_as<std::ranges::range_value_t<R>, char>
auto asIndices(const R &program)
{
    static const auto waypointMap = [] {
        return WAYPOINTS | std::views::enumerate |
               std::views::transform([](const auto &entry) {
                   return std::tuple{std::get<1>(entry), std::get<0>(entry)};
               }) |
               std::ranges::to<std::unordered_map<char, UVal>>();
    }();
    return program | std::views::transform(
                         [&](const auto val) { return waypointMap.at(val); });
}
}

#endif

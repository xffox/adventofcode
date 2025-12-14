#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <ranges>
#include <string>
#include <vector>

#include "../base.hpp"

namespace task
{
using uval = unsigned int;
using ulval = unsigned long long int;

struct Range
{
    ulval beg{};
    ulval end{};
};

inline std::expected<std::vector<Range>, std::string> parseInput(
    std::istream &stream)
{
    std::vector<Range> result;
    for(const auto &rng :
        std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::filter([](const auto &val) { return val != '\n'; }) |
            std::views::lazy_split(','))
    {
        const auto parts = rng | std::views::lazy_split('-') |
                           std::ranges::to<std::vector<std::string>>();
        if(parts.size() != 2)
        {
            return std::unexpected("invalid range");
        }
        const auto maybeFst = base::readValue<ulval>(parts[0]);
        if(!maybeFst)
        {
            return std::unexpected(
                std::format("invalid range value: {}", parts[0]));
        }
        const auto maybeSnd = base::readValue<ulval>(parts[1]);
        if(!maybeSnd)
        {
            return std::unexpected(
                std::format("invalid range value: {}", parts[1]));
        }
        result.emplace_back(*maybeFst, *maybeSnd);
    }
    return result;
}

inline constexpr task::uval BASE = 10;

constexpr task::uval digits(task::ulval value)
{
    task::uval result = 0;
    for(; value != 0; value /= BASE)
    {
        ++result;
    }
    return std::max({static_cast<task::uval>(1), result});
}

constexpr task::ulval powBase(task::uval pow)
{
    task::ulval res = 1;
    for(; pow != 0; --pow)
    {
        res *= BASE;
    }
    return res;
}
}

#endif

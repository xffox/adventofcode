#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <cstddef>
#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "../base.hpp"

namespace task
{
using Rating = unsigned char;
using uval = unsigned int;
using ulval = unsigned long long int;
using RatingCol = std::vector<Rating>;

inline std::expected<std::vector<RatingCol>, std::string> parseInput(
    std::istream &stream)
{
    std::vector<RatingCol> result;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        result.emplace_back();
        for(const auto val : line)
        {
            std::string_view str(&val, 1);
            const auto maybeRating = base::readValue<Rating>(str);
            if(!maybeRating)
            {
                return std::unexpected(
                    std::format("invalid rating input: {}", val));
            }
            result.back().push_back(*maybeRating);
        }
        if(result.back().empty())
        {
            result.pop_back();
        }
    }
    return result;
}

inline task::ulval maxJoltage(const task::RatingCol &ratings,
                              const task::uval size)
{
    constexpr task::ulval BASE = 10;
    std::vector<task::Rating> cur;
    const auto ratingsSize = ratings.size();
    for(const auto &[idx, rating] : ratings | std::views::enumerate)
    {
        for(auto offset =
                size -
                std::min({size, static_cast<task::uval>(ratingsSize - idx)});
            offset < cur.size(); ++offset)
        {
            if(cur[offset] < rating)
            {
                cur.resize(offset);
                break;
            }
        }
        cur.push_back(rating);
        cur.resize(std::min({cur.size(), static_cast<std::size_t>(size)}));
    }
    return std::ranges::fold_left(
        cur, static_cast<task::ulval>(0),
        [](const auto res, const auto val) { return (res * BASE) + val; });
}

}

#endif

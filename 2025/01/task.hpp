#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <expected>
#include <istream>
#include <iterator>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "../base.hpp"

namespace task
{
using val = int;
using uval = unsigned int;

inline std::expected<std::vector<val>, std::string> parseInput(
    std::istream &stream)
{
    std::vector<int> result;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        const auto str = line | std::ranges::to<std::string>();
        std::string_view strView(str);
        if(strView.empty())
        {
            continue;
        }
        val val = 1;
        switch(strView.front())
        {
        case 'L':
            val = -1;
            break;
        case 'R':
            break;
        default:
            return std::unexpected("invalid rotation direction");
        }
        if(const auto maybeMag = base::readValue<uval>(strView.substr(1)))
        {
            val *= static_cast<int>(*maybeMag);
        }
        else
        {
            return std::unexpected("invalid rotation magnitude");
        }
        result.push_back(val);
    }
    return result;
}
}

#endif

#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <iostream>
#include <istream>
#include <iterator>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

namespace task
{
using Barcode = std::string;
using UVal = unsigned int;

inline constexpr char ANY = '?';

inline auto readInput(std::istream &stream)
{
    const auto data =
        std::ranges::subrange(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>{}) |
        std::ranges::to<std::string>();
    return data | std::views::lazy_split('\n') |
           std::views::transform([](const auto &line) {
               return line | std::ranges::to<Barcode>();
           }) |
           std::views::filter(
               [](const auto &entry) { return !entry.empty(); }) |
           std::ranges::to<std::vector<Barcode>>();
}

constexpr task::UVal cost(const task::Barcode &barcode)
{
    for(task::UVal step = 1;; ++step)
    {
        bool valid = true;
        std::vector<std::optional<char>> hist(step);
        for(const auto &[idx, val] : barcode | std::views::enumerate)
        {
            const auto cur =
                (val != task::ANY ? std::optional{val} : std::nullopt);
            auto &prev = hist[idx % step];
            if(cur && prev && *cur != *prev)
            {
                valid = false;
                break;
            }
            if(cur)
            {
                prev = cur;
            }
        }
        if(valid)
        {
            return step;
        }
    }
}
}

#endif

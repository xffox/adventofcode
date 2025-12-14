#include <cassert>
#include <cstddef>
#include <expected>
#include <format>
#include <iostream>
#include <istream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../../base.hpp"
#include "../task.hpp"

namespace
{
std::expected<task::Homework, std::string> parseHomework(std::istream &stream)
{
    task::Homework homework{};
    std::vector<std::string> rows;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        auto lineStr = line | std::ranges::to<std::string>();
        if(lineStr.empty())
        {
            continue;
        }
        rows.push_back(std::move(lineStr));
    }
    if(rows.empty())
    {
        return std::unexpected("empty input");
    }
    {
        auto words = rows.back() | std::views::lazy_split(' ') |
                     std::views::filter([](const auto &word) {
                         return std::ranges::count_if(
                                    word, [](auto &&) { return true; }) != 0;
                     }) |
                     std::ranges::to<std::vector<std::string>>();
        for(const auto &word : words)
        {
            if(word.size() == 1)
            {
                if(const auto maybeOp = [&] -> std::optional<task::Op> {
                       switch(word.front())
                       {
                       case '+':
                           return task::Op::ADD;
                       case '*':
                           return task::Op::MULT;
                       default:
                           return std::nullopt;
                       }
                   }())
                {
                    homework.ops.push_back(*maybeOp);
                    continue;
                }
            }
            return std::unexpected(
                std::format("invalid operation: '{}'", word));
        }
    }
    rows.pop_back();
    if(!rows.empty())
    {
        constexpr task::ulval BASE = 10;
        const auto maxCols =
            std::ranges::max_element(rows, {}, [](const auto &row) {
                return row.size();
            })->size();
        std::vector<task::ulval> colValues;
        for(std::size_t colIdx = 0; colIdx < maxCols; ++colIdx)
        {
            bool empty = true;
            task::ulval value = 0;
            for(const auto &row : rows)
            {
                const auto character = row.at(colIdx);
                if(character != ' ')
                {
                    empty = false;
                    std::string_view buf(&character, 1);
                    const auto maybeDigit = base::readValue<task::ulval>(buf);
                    if(!maybeDigit)
                    {
                        return std::unexpected(std::format(
                            "invalid value character: {}", character));
                    }
                    value = (value * BASE) + *maybeDigit;
                }
            }
            if(!empty)
            {
                colValues.push_back(value);
            }
            if(empty || colIdx + 1 >= maxCols)
            {
                homework.nums.push_back(std::move(colValues));
                colValues.clear();
            }
        }
    }
    if(homework.nums.size() != homework.ops.size())
    {
        return std::unexpected("nums and operations sizes mismatch");
    }
    return homework;
}
}

int main()
{
    const auto maybeHomeword = parseHomework(std::cin);
    if(!maybeHomeword)
    {
        throw std::invalid_argument(
            std::format("invalid homework: {}", maybeHomeword.error()));
    }
    std::cout << exec(*maybeHomeword) << '\n';
    return 0;
}

#include <cstddef>
#include <expected>
#include <format>
#include <iostream>
#include <istream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../base.hpp"
#include "../task.hpp"

namespace
{
std::expected<task::Homework, std::string> parseHomework(std::istream &stream)
{
    task::Homework homework{};
    std::vector<std::vector<task::ulval>> values;
    std::vector<std::string> prevWords;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        const auto lineStr = line | std::ranges::to<std::string>();
        auto words = lineStr | std::views::lazy_split(' ') |
                     std::views::filter([](const auto &word) {
                         return std::ranges::count_if(
                                    word, [](auto &&) { return true; }) != 0;
                     }) |
                     std::ranges::to<std::vector<std::string>>();
        if(words.empty())
        {
            continue;
        }
        if(!prevWords.empty())
        {
            std::vector<task::ulval> row;
            for(const auto &word : prevWords)
            {
                const auto maybeValue = base::readValue<task::ulval>(word);
                if(!maybeValue)
                {
                    return std::unexpected(
                        std::format("invalid value: '{}'", word));
                }
                row.push_back(*maybeValue);
            }
            if(!values.empty() && values.back().size() != row.size())
            {
                return std::unexpected("row sizes mismatch");
            }
            values.push_back(std::move(row));
        }
        prevWords = std::move(words);
    }
    for(const auto &word : prevWords)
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
        return std::unexpected(std::format("invalid operation: '{}'", word));
    }
    const auto numCols = !values.empty() ? values.front().size() : 0;
    if(numCols != homework.ops.size())
    {
        return std::unexpected("nums and operations sizes mismatch");
    }
    homework.nums.resize(numCols);
    for(const auto &row : values)
    {
        for(const auto &[idx, val] : row | std::views::enumerate)
        {
            homework.nums[idx].push_back(val);
        }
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

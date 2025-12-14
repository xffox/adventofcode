#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <cstddef>
#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <ranges>
#include <regex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../base.hpp"
#include "../geom.hpp"
#include "../matrix.hpp"

namespace task
{
using val = int;
using uval = unsigned int;
using ID = unsigned int;
using Pos = geom::Pos;
struct Region
{
    Pos size{};
    std::vector<uval> counts;
};
using Present = matrix::Matrix<val>;
using PresentCol = std::vector<Present>;
struct Input
{
    PresentCol presents;
    std::vector<Region> regions;
};

inline std::expected<Input, std::string> parseInput(std::istream &stream)
{
    const std::regex idRegex("([0-9]+):");
    const std::regex regionRegex("([0-9]+)x([0-9]+):(( [0-9]+)+)");
    Input input{};
    const auto inputStr =
        std::ranges::subrange(std::istreambuf_iterator(stream),
                              std::istreambuf_iterator<char>{}) |
        std::ranges::to<std::string>();
    auto lines = inputStr | std::views::split('\n');
    auto lineIter = std::ranges::begin(lines);
    for(; lineIter != std::ranges::end(lines); ++lineIter)
    {
        const auto &line = *lineIter;
        std::smatch match;
        if(std::regex_match(begin(line), end(line), match, idRegex))
        {
            const auto idStr = match[1].str();
            if(const auto maybeID = base::readValue<ID>(idStr))
            {
                ++lineIter;
                std::vector<std::vector<bool>> rows;
                for(; lineIter != std::ranges::end(lines); ++lineIter)
                {
                    const auto size = std::ranges::size(*lineIter);
                    if(size == 0)
                    {
                        break;
                    }
                    if(!rows.empty() && size != rows.back().size())
                    {
                        return std::unexpected("present row sizes mismatch");
                    }
                    rows.emplace_back();
                    for(const auto val : *lineIter)
                    {
                        bool presentCell = false;
                        switch(val)
                        {
                        case '#':
                            presentCell = true;
                            break;
                        case '.':
                            presentCell = false;
                            break;
                        default:
                            return std::unexpected(
                                std::format("invalid present value: {}", val));
                        }
                        rows.back().push_back(presentCell);
                    }
                }
                const auto presentRows = rows.size();
                const auto presentCols =
                    !rows.empty() ? rows.front().size() : 0;
                Present present(presentRows, presentCols);
                for(std::size_t rowIdx = 0; rowIdx < present.rows(); ++rowIdx)
                {
                    for(std::size_t colIdx = 0; colIdx < present.columns();
                        ++colIdx)
                    {
                        present.ix(rowIdx, colIdx) =
                            static_cast<int>(rows[rowIdx][colIdx]);
                    }
                }
                // assume the IDs are regular
                input.presents.emplace_back(std::move(present));
            }
            else
            {
                return std::unexpected(std::format("invalid ID: {}", idStr));
            }
        }
        else
        {
            break;
        }
    }
    for(; lineIter != std::ranges::end(lines); ++lineIter)
    {
        const auto &line = *lineIter;
        if(std::ranges::empty(line))
        {
            continue;
        }
        std::smatch match;
        if(std::regex_match(begin(line), end(line), match, regionRegex))
        {
            const auto maybeSizeRows = base::readValue<val>(match[1].str());
            const auto maybeSizeCols = base::readValue<val>(match[2].str());
            if(!maybeSizeRows || !maybeSizeCols)
            {
                return std::unexpected("invalid region size");
            }
            const auto countsStr = match[3].str();
            std::vector<uval> counts;
            for(const auto &count :
                countsStr | std::views::drop(1) | std::views::split(' '))
            {
                const auto countStr = count | std::ranges::to<std::string>();
                if(const auto maybeVal = base::readValue<uval>(countStr))
                {
                    counts.push_back(*maybeVal);
                }
                else
                {
                    return std::unexpected(
                        std::format("invalid count: {}", countStr));
                }
            }
            input.regions.emplace_back(
                Pos{.r = *maybeSizeRows, .c = *maybeSizeCols},
                std::move(counts));
        }
        else
        {
            std::unexpected("invalid region");
        }
    }
    return input;
}
}

#endif

#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <optional>
#include <ranges>
#include <regex>
#include <string>
#include <utility>
#include <vector>

#include "../base.hpp"

namespace task
{
using val = int;
using uval = unsigned int;

struct Machine
{
    std::vector<bool> lights;
    std::vector<std::vector<uval>> buttons;
    std::vector<uval> requirements;
};

inline std::expected<std::vector<Machine>, std::string> parseInput(
    std::istream &stream)
{
    const std::regex machineRegex(
        R"(\[([\.#]+)] ((\([0-9,]+\) )+)\{([0-9,]+)\})");
    const std::regex buttomRegex(R"(\(([0-9,]+)\) )");
    std::vector<Machine> machines;
    constexpr auto parseValues =
        [](const auto &values) -> std::optional<std::vector<uval>> {
        std::vector<uval> result;
        for(const auto &val : values | std::views::lazy_split(','))
        {
            const auto valStr = val | std::ranges::to<std::string>();
            if(const auto maybeVal = base::readValue<uval>(valStr))
            {
                result.push_back(*maybeVal);
            }
            else
            {
                return std::nullopt;
            }
        }
        return result;
    };
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        const auto lineStr = line | std::ranges::to<std::string>();
        if(lineStr.empty())
        {
            continue;
        }
        std::smatch match;
        if(std::regex_match(lineStr, match, machineRegex))
        {
            Machine machine{};
            for(const auto val : match[1].str())
            {
                switch(val)
                {
                case '#':
                    machine.lights.push_back(true);
                    break;
                case '.':
                    machine.lights.push_back(false);
                    break;
                default:
                    return std::unexpected(
                        std::format("invalid light value: {}", val));
                }
            }
            {
                const auto &buttonsStr = match[2].str();
                for(const auto &toggle : std::ranges::subrange(
                        std::sregex_iterator(begin(buttonsStr), end(buttonsStr),
                                             buttomRegex),
                        std::sregex_iterator{}))
                {
                    if(auto maybeValues = parseValues(toggle.str(1)))
                    {
                        machine.buttons.push_back(std::move(*maybeValues));
                    }
                    else
                    {
                        return std::unexpected("invalid button");
                    }
                }
            }
            {
                const auto &requirementsStr = match[match.size() - 1].str();
                if(auto maybeRequirements = parseValues(requirementsStr))
                {
                    machine.requirements = std::move(*maybeRequirements);
                }
                else
                {
                    return std::unexpected(std::format(
                        "invalid requirements: {}", requirementsStr));
                }
            }
            machines.push_back(std::move(machine));
        }
        else
        {
            return std::unexpected(
                std::format("invalid machine value: {}", lineStr));
        }
    }
    return machines;
}
}

#endif

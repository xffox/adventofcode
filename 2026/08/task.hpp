#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <cassert>
#include <cmath>
#include <expected>
#include <flat_map>
#include <format>
#include <istream>
#include <iterator>
#include <regex>
#include <string>
#include <tuple>
#include <utility>

#include "../base.hpp"

namespace task
{
using UVal = unsigned int;
using ULVal = unsigned long long int;
struct Param
{
    std::string seed;
    ULVal start{};
    UVal length{};
};

inline std::expected<Param, std::string> readInput(std::istream &stream)
{
    const std::regex seedRegex(R"(Seed: ([a-z]+))");
    const std::regex startRegex(R"(Password start: (\d+))");
    const std::regex lenRegex(R"(Password length: (\d+))");
    std::string line;
    std::getline(stream, line);
    std::smatch match;
    if(!std::regex_match(line, match, seedRegex))
    {
        return std::unexpected(std::format("invalid seed line: {}", line));
    }
    auto seed = match[1].str();
    std::getline(stream, line);
    if(!std::regex_match(line, match, startRegex))
    {
        return std::unexpected(std::format("invalid start line: {}", line));
    }
    const auto maybeStart = base::readValue<ULVal>(match[1].str());
    if(!maybeStart)
    {
        return std::unexpected("invalid start value");
    }
    std::getline(stream, line);
    if(!std::regex_match(line, match, lenRegex))
    {
        return std::unexpected(std::format("invalid length line: {}", line));
    }
    const auto maybeLen = base::readValue<UVal>(match[1].str());
    if(!maybeLen)
    {
        return std::unexpected("invalid length value");
    }
    return Param{
        .seed = std::move(seed),
        .start = *maybeStart,
        .length = *maybeLen,
    };
}

namespace inner_task
{
    constexpr task::UVal iterationOffset(const task::ULVal iteration)
    {
        return iteration * (iteration - 1) / 2;
    }

    inline std::tuple<task::UVal, task::UVal> findSource(
        const task::ULVal idx, const task::UVal initOffset)
    {
        if(idx < initOffset)
        {
            return {0, idx};
        }
        const auto val = idx - initOffset;
        const auto iteration = static_cast<task::UVal>(std::floor(
                                   (std::sqrt((8 * val) + 1) - 1) / 2)) +
                               1;
        const auto startIdx = iterationOffset(iteration);
        const std::tuple res{iteration, idx - (initOffset + startIdx)};
        return res;
    }
}

inline std::string generatePassword(const task::Param &param)
{
    std::flat_map<task::UVal, std::string> mem;
    const auto assembleChunks = [&](const auto &findChunk, task::ULVal idx,
                                    const task::UVal size) {
        std::string res;
        for(task::ULVal endIdx = idx + size; idx < endIdx;)
        {
            task::UVal chunkSize = endIdx - idx;
            const auto [tgtStep, offset] =
                inner_task::findSource(idx, param.seed.size());
            if(tgtStep > 0)
            {
                const auto chunk = findChunk(tgtStep);
                chunkSize =
                    std::min({chunkSize,
                              static_cast<task::UVal>(chunk.size() - offset)});
                res.append(chunk.substr(offset, chunkSize));
            }
            else
            {
                chunkSize = std::min(
                    {chunkSize,
                     static_cast<task::UVal>(param.seed.size() - offset)});
                res.append(param.seed.substr(offset, chunkSize));
            }
            idx += chunkSize;
        }
        return res;
    };
    // TODO: optimize return type
    const auto findChunk = [&](this const auto &findChunk,
                               const task::UVal step) -> std::string {
        assert(step > 0);
        auto iter = mem.find(step);
        if(iter == std::end(mem))
        {
            auto res = assembleChunks(findChunk, step - 1, step);
            std::ranges::reverse(res);
            iter = mem.emplace(step, std::move(res)).first;
        }
        return iter->second;
    };
    return assembleChunks(findChunk, param.start - 1, param.length);
}
}

#endif

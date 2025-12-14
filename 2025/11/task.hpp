#ifndef ADVENTOFCODE_TASK_HPP
#define ADVENTOFCODE_TASK_HPP

#include <algorithm>
#include <expected>
#include <format>
#include <istream>
#include <iterator>
#include <queue>
#include <ranges>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace task
{
using uval = unsigned int;
using ulval = unsigned long long int;
using Node = std::string;
using ConnectionMap = std::unordered_map<Node, std::unordered_set<Node>>;

inline std::expected<ConnectionMap, std::string> parseDevices(
    std::istream &stream)
{
    ConnectionMap result;
    for(const auto &line :
        std::ranges::subrange(std::istreambuf_iterator(stream),
                              std::istreambuf_iterator<char>{}) |
            std::views::lazy_split('\n'))
    {
        std::optional<Node> head;
        auto iter = std::end(result);
        for(const auto &word : line | std::views::lazy_split(' '))
        {
            auto wordStr = word | std::ranges::to<std::string>();
            if(!head)
            {
                if(!wordStr.ends_with(':'))
                {
                    return std::unexpected(
                        std::format("invalid source node: {}", wordStr));
                }
                wordStr.pop_back();
                head = std::move(wordStr);
                iter = result.try_emplace(*head).first;
            }
            else
            {
                iter->second.insert(std::move(wordStr));
            }
        }
    }
    return result;
}

namespace inner_task
{
    inline task::ulval countPaths(const task::ConnectionMap &connections,
                                  const task::Node &start,
                                  const task::Node &end)
    {
        ulval paths = 0;
        struct State
        {
            ulval count = 0;

            [[nodiscard]]
            constexpr State combine(const State &state) const
            {
                return State{.count = count + state.count};
            }
        };
        std::unordered_map<task::Node, State> seen;
        std::queue<Node> front;
        front.emplace(start);
        seen[start] = State{
            .count = 1,
        };
        while(!front.empty())
        {
            const auto node = std::move(front.front());
            front.pop();
            auto &state = seen[node];
            const auto curState = state;
            state = {};
            if(node == end)
            {
                paths += curState.count;
                continue;
            }
            if(curState.count > 0)
            {
                if(const auto iter = connections.find(node);
                   iter != std::end(connections))
                {
                    for(const auto &next : iter->second)
                    {
                        auto &nextState = seen[next];
                        nextState = nextState.combine(curState);
                        front.push(next);
                    }
                }
            }
        }
        return paths;
    }
}

inline task::ulval countPaths(const task::ConnectionMap &connections,
                              const task::Node &start, const task::Node &end,
                              const std::unordered_set<Node> &required = {})
{
    if(required.empty())
    {
        return inner_task::countPaths(connections, start, end);
    }
    task::ulval result = 0;
    auto cands = required | std::ranges::to<std::vector<Node>>();
    do
    {
        std::vector<Node> order{start};
        order.insert(std::end(order), std::begin(cands), std::end(cands));
        order.push_back(end);
        task::ulval curPaths = 1;
        for(const auto &[src, dst] :
            std::views::zip(order, order | std::views::drop(1)))
        {
            curPaths *= inner_task::countPaths(connections, src, dst);
        }
        result += curPaths;
    } while(std::ranges::next_permutation(cands).found);
    return result;
}
}

#endif

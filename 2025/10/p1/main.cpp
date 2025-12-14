#include <algorithm>
#include <format>
#include <functional>
#include <iostream>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <vector>

#include "../task.hpp"

namespace
{
task::uval minSteps(const task::Machine &machine)
{
    std::optional<task::uval> bestSteps;
    std::vector<bool> state(machine.lights.size());
    const auto append = [&](this const auto &append, const task::uval steps,
                            const task::uval idx) {
        if(machine.lights == state)
        {
            bestSteps = std::min({steps, bestSteps.value_or(steps)});
            return;
        }
        if(idx >= machine.buttons.size() || (bestSteps && steps >= *bestSteps))
        {
            return;
        }
        const auto toggleIndicators = [&] {
            for(const auto indicator : machine.buttons[idx])
            {
                auto &&val = state.at(indicator);
                val = val ^ 1;
            }
        };
        append(steps, idx + 1);
        toggleIndicators();
        append(steps + 1, idx + 1);
        toggleIndicators();
    };
    append(0, 0);
    return bestSteps.value_or(0);
}

template<std::ranges::forward_range R>
task::uval sumMinSteps(const R &machines)
{
    return std::ranges::fold_left(machines | std::views::transform(minSteps),
                                  static_cast<task::uval>(0), std::plus<>{});
}
}

int main()
{
    const auto maybeInput = task::parseInput(std::cin);
    if(!maybeInput)
    {
        throw std::invalid_argument(
            std::format("invalid input: {}", maybeInput.error()));
    }
    std::cout << sumMinSteps(*maybeInput) << '\n';
    return 0;
}

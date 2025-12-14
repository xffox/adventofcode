#include <algorithm>
#include <cassert>
#include <cstddef>
#include <format>
#include <functional>
#include <iostream>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../fract.hpp"
#include "../../matrix.hpp"
#include "../task.hpp"

namespace
{
task::uval minSteps(const task::Machine &machine)
{
    const auto maxVal = std::ranges::max(machine.requirements);
    matrix::Matrix<fract::Fract> cands(machine.requirements.size(),
                                       machine.buttons.size() + 1, 0);
    for(const auto &[idx, button] : machine.buttons | std::views::enumerate)
    {
        for(const auto indicator : button)
        {
            cands.ix(indicator, idx) = 1;
        }
    }
    for(const auto &[idx, req] : machine.requirements | std::views::enumerate)
    {
        cands.ix(idx, cands.columns() - 1) = req;
    }
    const auto origCands = cands;
    const auto maxIdx = std::min({cands.rows(), cands.columns()});
    auto indices =
        std::views::iota(static_cast<task::uval>(0),
                         static_cast<task::uval>(cands.columns() - 1)) |
        std::ranges::to<std::vector<task::uval>>();
    for(task::uval idx = 0; idx < maxIdx; ++idx)
    {
        auto rowIndices =
            std::views::iota(static_cast<std::size_t>(idx), cands.rows());
        const auto iter = std::ranges::find_if(rowIndices, [&](const auto row) {
            return cands.ix(row, idx) != 0;
        });
        if(iter != std::ranges::end(rowIndices))
        {
            const auto targetRow = *iter;
            for(task::uval opCol = 0; opCol < cands.columns(); ++opCol)
            {
                std::swap(cands.ix(targetRow, opCol), cands.ix(idx, opCol));
            }
        }
        else
        {
            auto colIndices = std::views::iota(static_cast<std::size_t>(idx),
                                               cands.columns() - 1);
            const auto iter =
                std::ranges::find_if(colIndices, [&](const auto col) {
                    return cands.ix(idx, col) != 0;
                });
            if(iter != std::ranges::end(colIndices))
            {
                const auto targetCol = *iter;
                for(task::uval opRow = 0; opRow < cands.rows(); ++opRow)
                {
                    std::swap(cands.ix(opRow, targetCol), cands.ix(opRow, idx));
                }
                std::swap(indices.at(idx), indices.at(targetCol));
            }
            else
            {
                continue;
            }
        }
        for(task::uval row = idx + 1; row < cands.rows(); ++row)
        {
            const auto coef = (0 - cands.ix(row, idx)) / cands.ix(idx, idx);
            for(task::uval opCol = 0; opCol < cands.columns(); ++opCol)
            {
                cands.ix(row, opCol) += cands.ix(idx, opCol) * coef;
            }
        }
    }
    std::optional<task::uval> bestSteps;
    std::vector<task::uval> counts;
    const auto append = [&](this const auto &append, const auto idx) {
        if(idx == 0)
        {
            const auto total = std::ranges::fold_left(
                counts, static_cast<task::uval>(0), std::plus<>{});
            bestSteps = std::min({total, bestSteps.value_or(total)});
            return;
        }
        if(idx - 1 >= maxIdx)
        {
            for(task::uval value = 0; value <= maxVal; ++value)
            {
                counts.push_back(value);
                append(idx - 1);
                counts.pop_back();
            }
        }
        else
        {
            fract::Fract sum = 0;
            for(auto i = idx; i < cands.columns() - 1; ++i)
            {
                sum += cands.ix(idx - 1, i) * *(rbegin(counts) + i - idx);
            }
            const auto coef = cands.ix(idx - 1, idx - 1);
            sum = cands.ix(idx - 1, cands.columns() - 1) - sum;
            task::uval count = 0;
            if(coef != 0)
            {
                const auto res = sum / coef;
                if(res < 0 || res.denominator() != 1)
                {
                    return;
                }
                count = res.numerator();
            }
            else
            {
                if(sum != 0)
                {
                    return;
                }
                for(task::uval value = 0; value <= maxVal; ++value)
                {
                    counts.push_back(value);
                    append(idx - 1);
                    counts.pop_back();
                }
                return;
            }
            counts.push_back(count);
            append(idx - 1);
            counts.pop_back();
        }
    };
    append(cands.columns() - 1);
    assert(bestSteps);
    return *bestSteps;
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

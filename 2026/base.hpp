#ifndef ADVENTOFCODE_BASE_HPP
#define ADVENTOFCODE_BASE_HPP

#include <algorithm>
#include <charconv>
#include <concepts>
#include <iterator>
#include <optional>
#include <ranges>
#include <string>
#include <system_error>

namespace base
{
template<std::integral T, std::ranges::contiguous_range R>
std::optional<T> readValue(const R &data)
{
    T result{};
    const auto *startPtr = std::ranges::data(data);
    const auto size = std::ranges::size(data);
    const auto *lastPtr = startPtr + size;
    const auto [ptr, ec] = std::from_chars(startPtr, lastPtr, result);
    if(ec == std::errc{} && ptr == lastPtr)
    {
        return result;
    }
    return std::nullopt;
}
template<std::integral T, std::ranges::input_range R>
std::optional<T> readValue(const R &data)
{
    std::string dataStr;
    std::ranges::copy(data, std::back_inserter(dataStr));
    return readValue<T>(dataStr);
}

template<std::signed_integral T>
constexpr T sign(T val)
{
    return (val > 0) - (val < 0);
}
}

#endif

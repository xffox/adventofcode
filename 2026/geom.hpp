#ifndef ADVENTOFCODE_GEOM_HPP
#define ADVENTOFCODE_GEOM_HPP

#include <cmath>
#include <concepts>
#include <format>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>

namespace geom
{
struct Pos
{
    int r;
    int c;

    friend auto operator<=>(const Pos &, const Pos &) = default;
};

constexpr Pos operator+(const Pos &left, const Pos &right)
{
    return Pos{left.r + right.r, left.c + right.c};
}
constexpr Pos operator-(const Pos &left, const Pos &right)
{
    return Pos{left.r - right.r, left.c - right.c};
}
constexpr Pos operator*(const Pos &left, const Pos &right)
{
    return Pos{left.r * right.r, left.c * right.c};
}
constexpr Pos operator*(const Pos &left, const int mult)
{
    return Pos{left.r * mult, left.c * mult};
}
constexpr Pos operator*(const int mult, const Pos &right)
{
    return right * mult;
}
constexpr Pos operator/(const Pos &left, const Pos &right)
{
    return Pos{left.r / right.r, left.c / right.c};
}
constexpr Pos norm(const Pos &pos)
{
    const auto normVal = [](auto val) {
        return (val != 0 ? val / std::abs(val) : val);
    };
    return Pos{
        normVal(pos.r),
        normVal(pos.c),
    };
}
constexpr int dist(const Pos &left, const Pos &right)
{
    return std::abs(left.r - right.r) + std::abs(left.c - right.c);
}

constexpr Pos rotate(const Pos &left, const Pos &right)
{
    return Pos{
        left.r * right.r - left.c * right.c,
        left.r * right.c + left.c * right.r,
    };
}

constexpr Pos div(const Pos &left, const Pos &right)
{
    const auto num = rotate(left, right);
    const auto den = rotate(right, right);
    return Pos{num.r / den.r, num.c / den.r};
}

template<std::invocable<Pos> F>
constexpr void forDiffs(F func)
{
    constexpr int NEIGHBOURS = 4;
    for(int i = 0; i < NEIGHBOURS; ++i)
    {
        const auto diff = ((i / 2 * 2) - 1);
        const auto diffRow = (i % 2) * diff;
        const auto diffCol = (!(i % 2)) * diff;
        if(!func(Pos{
               .r = diffRow,
               .c = diffCol,
           }))
        {
            break;
        }
    }
}

template<typename F>
requires requires(F f) {
    { f(std::declval<Pos>()) } -> std::convertible_to<bool>;
}
constexpr F forNeighbours(F func, const Pos &pos, const Pos &size)
{
    // TODO: cleanup
    forDiffs([&](const auto &diff) {
        const auto nr = pos.r + diff.r;
        const auto nc = pos.c + diff.c;
        if(nr >= 0 && nr < size.r && nc >= 0 && nc < size.c)
        {
            if(!func(Pos{.r = nr, .c = nc}))
            {
                return false;
            }
        }
        return true;
    });
    return func;
}

std::ostream &operator<<(std::ostream &stream, const geom::Pos &pos)
{
    return stream << '(' << pos.r << ',' << pos.c << ')';
}
}

template<>
struct std::formatter<geom::Pos> : std::formatter<std::string>
{
    template<class FmtContext>
    FmtContext::iterator format(const geom::Pos &pos, FmtContext &ctx) const
    {
        std::ostringstream stream;
        stream << pos;
        return std::formatter<std::string>::format(stream.str(), ctx);
    }
};

#endif

#ifndef ADVENTOFCODE_FRACT_HPP
#define ADVENTOFCODE_FRACT_HPP

#include <compare>
#include <numeric>

namespace fract
{
class Fract
{
    using LVal = long long int;

public:
    using Val = int;

    constexpr Fract() : Fract(0, 1, NormTag{})
    {
    }
    constexpr Fract(const Val value) : num(value), den(1)
    {
    }
    constexpr Fract(const Val num, const Val den) : Fract(num, den, NormTag{})
    {
    }

    friend constexpr Fract operator+(const Fract &left, const Fract &right)
    {
        return Fract((static_cast<LVal>(left.num) * right.den) +
                         (static_cast<LVal>(right.num) * left.den),
                     static_cast<LVal>(left.den) * right.den, NormTag{});
    }
    friend constexpr Fract operator-(const Fract &left, const Fract &right)
    {
        return Fract((static_cast<LVal>(left.num) * right.den) -
                         (static_cast<LVal>(right.num) * left.den),
                     static_cast<LVal>(left.den) * right.den, NormTag{});
    }
    friend constexpr Fract operator*(const Fract &left, const Fract &right)
    {
        return Fract(static_cast<LVal>(left.num) * right.num,
                     static_cast<LVal>(left.den) * right.den, NormTag{});
    }
    friend constexpr Fract operator/(const Fract &left, const Fract &right)
    {
        return Fract(static_cast<LVal>(left.num) * right.den,
                     static_cast<LVal>(left.den) * right.num, NormTag{});
    }

    constexpr Fract &operator+=(const Fract &other)
    {
        return (*this = *this + other);
    }
    constexpr Fract &operator-=(const Fract &other)
    {
        return (*this = *this - other);
    }
    constexpr Fract &operator*=(const Fract &other)
    {
        return (*this = *this * other);
    }
    constexpr Fract &operator/=(const Fract &other)
    {
        return (*this = *this / other);
    }

    friend constexpr std::strong_ordering operator<=>(const Fract &left,
                                                      const Fract &right)
    {
        return static_cast<LVal>(left.num) * right.den <=>
               static_cast<LVal>(right.num) * left.den;
    }
    friend constexpr bool operator==(const Fract &left,
                                     const Fract &right) = default;

    [[nodiscard]]
    constexpr auto numerator() const
    {
        return num;
    }
    [[nodiscard]]
    constexpr auto denominator() const
    {
        return den;
    }

private:
    struct NormTag
    {
    };

    constexpr Fract(const LVal num, const LVal den, NormTag)
        : Fract(num, den, std::gcd(num, den),
                (static_cast<Val>(den >= 0) * 2) - 1)
    {
    }
    constexpr Fract(const LVal num, const LVal den, const LVal gcd,
                    const Val sign)
        : num(static_cast<Val>(num / gcd) * sign),
          den(static_cast<Val>(den / gcd) * sign)
    {
    }

    Val num{};
    Val den{};
};
}

#endif

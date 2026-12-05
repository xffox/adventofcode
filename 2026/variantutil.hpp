#ifndef ADVENTOFCODE_VARIANTUTIL_HPP
#define ADVENTOFCODE_VARIANTUTIL_HPP

#include <type_traits>
#include <utility>

namespace variantutil
{
namespace inner_variantutil
{
    template<typename... Cs>
    class Matcher : public Cs...
    {
    public:
        template<typename... ArgCs>
        constexpr Matcher(ArgCs &&...cases) : Cs(std::forward<ArgCs>(cases))...
        {
        }

        using Cs::operator()...;
    };
    template<typename... Cs>
    Matcher(Cs &&...) -> Matcher<std::decay_t<Cs>...>;
}

template<typename... Cs>
constexpr auto match(Cs &&...cases)
{
    return inner_variantutil::Matcher(std::forward<Cs>(cases)...);
}
}

#endif

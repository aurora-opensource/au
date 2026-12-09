// Copyright 2022 Aurora Operations, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <cstdint>
#include <limits>
#include <utility>

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
#include <compare>
#endif

#include "au/config.hh"
#include "au/fwd.hh"
#include "au/packs.hh"
#include "au/power_aliases.hh"
#include "au/stdx/utility.hh"
#include "au/utility/factoring.hh"
#include "au/utility/string_constant.hh"
#include "au/zero.hh"

// "Magnitude" is a collection of templated types, representing positive real numbers.
//
// The key design goal is to support products and rational powers _exactly_, including for many
// irrational numbers, such as Pi, or sqrt(2).
//
// Even though there is only one possible value for each type, we encourage users to use these
// values wherever possible, because they interact correctly via standard `*`, `/`, `==`, and `!=`
// operations, and this leads to more readable code.

namespace au {

template <typename... BPs>
struct Magnitude {
    // Having separate `static_assert` instances for the individual conditions produces more
    // readable errors if we fail.
    static_assert(AreAllPowersNonzero<Magnitude, Magnitude<BPs...>>::value,
                  "All powers must be nonzero");
    static_assert(AreBasesInOrder<Magnitude, Magnitude<BPs...>>::value,
                  "Bases must be listed in ascending order");

    // We also want to use the "full" validity check.  This should be equivalent to the above
    // conditions, but if we add more conditions later, we want them to get picked up here
    // automatically.
    static_assert(IsValidPack<Magnitude, Magnitude<BPs...>>::value, "Ill-formed Magnitude");
};

// Define readable operations for product, quotient, power, inverse on Magnitudes.
template <typename... BPs>
using MagProduct = PackProduct<Magnitude, BPs...>;
template <typename... BPs>
using MagProductT [[deprecated("Use `MagProduct` instead (without the `T` suffix).")]] =
    MagProduct<BPs...>;

template <typename T, std::intmax_t ExpNum, std::intmax_t ExpDen = 1>
using MagPower = PackPower<Magnitude, T, ExpNum, ExpDen>;
template <typename T, std::intmax_t ExpNum, std::intmax_t ExpDen = 1>
using MagPowerT [[deprecated("Use `MagPower` instead (without the `T` suffix).")]] =
    MagPower<T, ExpNum, ExpDen>;

template <typename T, typename U>
using MagQuotient = PackQuotient<Magnitude, T, U>;
template <typename T, typename U>
using MagQuotientT [[deprecated("Use `MagQuotient` instead (without the `T` suffix).")]] =
    MagQuotient<T, U>;

template <typename T>
using MagInverse = PackInverse<Magnitude, T>;
template <typename T>
using MagInverseT [[deprecated("Use `MagInverse` instead (without the `T` suffix).")]] =
    MagInverse<T>;

// Enable negative magnitudes with a type representing (-1) that appears/disappears under powers.
struct Negative {};
template <typename... BPs, std::intmax_t ExpNum, std::intmax_t ExpDen>
struct PackPowerImpl<Magnitude, Magnitude<Negative, BPs...>, std::ratio<ExpNum, ExpDen>>
    : std::conditional<(std::ratio<ExpNum, ExpDen>::num % 2 == 0),

                       // Even powers of (-1) are 1 for any root.
                       MagPower<Magnitude<BPs...>, ExpNum, ExpDen>,

                       // At this point, we know we're taking the D'th root of (-1), which is (-1)
                       // if D is odd, and a hard compiler error if D is even.
                       MagProduct<Magnitude<Negative>, MagPower<Magnitude<BPs...>, ExpNum, ExpDen>>>
// Implement the hard error for raising to (odd / even) power:
{
    static_assert(std::ratio<ExpNum, ExpDen>::den % 2 == 1,
                  "Cannot take even root of negative magnitude");
};
template <typename... LeftBPs, typename... RightBPs>
struct PackProductImpl<Magnitude, Magnitude<Negative, LeftBPs...>, Magnitude<Negative, RightBPs...>>
    : stdx::type_identity<MagProduct<Magnitude<LeftBPs...>, Magnitude<RightBPs...>>> {};

// Define negation.
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator-(Magnitude<Negative, BPs...>) {
    return Magnitude<BPs...>{};
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator-(Magnitude<BPs...>) {
    return Magnitude<Negative, BPs...>{};
}

// A printable label to indicate the Magnitude for human readers.
template <typename MagT>
struct MagnitudeLabel;

// A sizeof()-compatible API to get the label for a Magnitude.
template <typename MagT>
constexpr const auto &mag_label(MagT = MagT{});

// A helper function to create a Magnitude from an integer constant.
template <std::uintmax_t N>
AU_DEVICE_FUNC constexpr auto mag();

// A user-defined literal for Magnitude, which is equivalent to `mag<N>()`.
//
// To use, add `using namespace ::au::au_literals;`.
namespace au_literals {
template <char... Cs>
AU_DEVICE_FUNC constexpr auto operator""_mag();
}  // namespace au_literals

// Check whether a Magnitude is representable in type T.
template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr bool representable_in(Magnitude<BPs...> m);

// Get the value of this Magnitude in a "traditional" numeric type T.
template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr T get_value(Magnitude<BPs...>);

// Let `Zero` "act like" a `Magnitude` for purposes of `get_value`.
template <typename T>
AU_DEVICE_FUNC constexpr T get_value(Zero) {
    return T{0};
}

// A base type for prime numbers.
template <std::uintmax_t N>
struct Prime {
    static_assert(auimpl::is_prime(N), "Prime<N> requires that N is prime");

    static AU_DEVICE_FUNC constexpr std::uintmax_t value() { return N; }
};

// A base type for pi.
struct Pi {
    // The reason we define this manually, rather than using something like `M_PIl`, is because the
    // latter is not available on certain architectures.  We do test against `M_PIl`.  Those tests
    // are not run on architectures that don't support `M_PIl`, but as long as they are run on any
    // architectures at all, that's enough to give confidence in this value.
    //
    // Source for value: http://www.pi-world-ranking-list.com/lists/details/hogg.html
    static AU_DEVICE_FUNC constexpr long double value() {
        return 3.14159265358979323846264338327950288419716939L;
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Define the lexicographic ordering of bases for Magnitude.

namespace auimpl {
template <typename T, typename U>
struct OrderByValue : stdx::bool_constant<(T::value() < U::value())> {};

template <typename T>
struct OrderByValue<Negative, T> : std::true_type {};

template <typename T>
struct OrderByValue<T, Negative> : std::false_type {};

template <>
struct OrderByValue<Negative, Negative> : std::false_type {};
}  // namespace auimpl

template <typename A, typename B>
struct InOrderFor<Magnitude, A, B> : LexicographicTotalOrdering<A, B, auimpl::OrderByValue> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Type trait based interface for Magnitude.

template <typename MagT>
struct IntegerPartImpl;
template <typename MagT>
using IntegerPart = typename IntegerPartImpl<MagT>::type;
template <typename MagT>
using IntegerPartT [[deprecated("Use `IntegerPart` instead (without the `T` suffix).")]] =
    IntegerPart<MagT>;

template <typename MagT>
struct AbsImpl;
template <typename MagT>
using Abs = typename AbsImpl<MagT>::type;

template <typename MagT>
struct SignImpl;
template <typename MagT>
using Sign = typename SignImpl<MagT>::type;

template <typename MagT>
struct NumeratorImpl;
template <typename MagT>
using Numerator = typename NumeratorImpl<MagT>::type;
template <typename MagT>
using NumeratorT [[deprecated("Use `Numerator` instead (without the `T` suffix).")]] =
    Numerator<MagT>;

template <typename MagT>
using Denominator = Numerator<MagInverse<Abs<MagT>>>;
template <typename MagT>
using DenominatorT [[deprecated("Use `Denominator` instead (without the `T` suffix).")]] =
    Denominator<MagT>;

template <typename MagT>
struct IsPositive : std::true_type {};
template <typename... BPs>
struct IsPositive<Magnitude<Negative, BPs...>> : std::false_type {};

template <typename MagT>
struct IsRational
    : std::is_same<MagT,
                   MagQuotient<IntegerPart<Numerator<MagT>>, IntegerPart<Denominator<MagT>>>> {};

template <typename MagT>
struct IsInteger : std::is_same<MagT, IntegerPart<MagT>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Validation utilities for rational Magnitude arithmetic operations.
//
// Many common mathematical operations (comparison, addition, etc.) are not feasible in _general_
// for magnitudes.  However, we _can_ support them for _specific subsets_ of magnitudes, the
// simplest being purely rational magnitudes, whose absolute numerator and denominator fit in a
// 64-bit integer.  We have decided to provide these operations for _this subset only_, as it
// satisfies many practical use cases.

namespace auimpl {
template <typename MagT>
struct IsMagnitudeU64RationalCompatibleHelper {
    static constexpr bool is_rational() { return IsRational<MagT>::value; }
    static constexpr bool numerator_fits() {
        return representable_in<std::uint64_t>(Abs<Numerator<MagT>>{});
    }
    static constexpr bool denominator_fits() {
        return representable_in<std::uint64_t>(Denominator<MagT>{});
    }
};
template <>
struct IsMagnitudeU64RationalCompatibleHelper<Zero> {
    static constexpr bool is_rational() { return true; }
    static constexpr bool numerator_fits() { return true; }
    static constexpr bool denominator_fits() { return true; }
};

template <typename MagT>
struct IsMagnitudeU64RationalCompatible : IsMagnitudeU64RationalCompatibleHelper<MagT> {
    using IsMagnitudeU64RationalCompatibleHelper<MagT>::is_rational;
    using IsMagnitudeU64RationalCompatibleHelper<MagT>::numerator_fits;
    using IsMagnitudeU64RationalCompatibleHelper<MagT>::denominator_fits;
};

// Instantiating this struct will produce clear compiler errors if the Magnitude doesn't meet the
// requirements for arithmetic operations.
template <typename MagT>
struct AssertMagnitudeU64RationalCompatible {
    using Check = IsMagnitudeU64RationalCompatible<MagT>;
    static_assert(Check::is_rational(), "Mag must be purely rational");
    static_assert(Check::numerator_fits(), "Mag numerator too large to fit in uint64_t");
    static_assert(Check::denominator_fits(), "Mag denominator too large to fit in uint64_t");
};
}  // namespace auimpl

// The "common magnitude" of two Magnitudes is the largest Magnitude that evenly divides both.
//
// This is possible only if the quotient of the inputs is rational.  If it's not, then the "common
// magnitude" is one that is related to both inputs, and symmetrical under a change in order (to
// fulfill the requirements of a `std::common_type` specialization).
template <typename... Ms>
struct CommonMagnitudeImpl;
template <typename... Ms>
using CommonMagnitude = typename CommonMagnitudeImpl<Ms...>::type;
template <typename... Ms>
using CommonMagnitudeT [[deprecated("Use `CommonMagnitude` instead (without the `T` suffix).")]] =
    CommonMagnitude<Ms...>;

// The sum of arbitrarily many `Magnitude` and/or `Zero` types.
//
// We only support this when it is "easy" to compute, where "easy" is defined as:
// 1) all inputs being expressible as integer multiples of some common factor;
// 2) each such integer's absolute value fitting in a `uint64_t`;
// 3) *and*, the absolute value of the sum also fitting in a `uint64_t`.
//
// For all other cases, we currently produce a compile time error.
template <typename... Ms>
struct MagSumImpl;
template <typename... Ms>
using MagSum = typename MagSumImpl<Ms...>::type;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Value based interface for Magnitude (and Zero).

AU_DEVICE_VAR constexpr auto ONE = Magnitude<>{};

template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr auto operator*(Magnitude<BP1s...>, Magnitude<BP2s...>) {
    return MagProduct<Magnitude<BP1s...>, Magnitude<BP2s...>>{};
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr Zero operator*(Zero, Magnitude<BPs...>) {
    return {};
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr Zero operator*(Magnitude<BPs...>, Zero) {
    return {};
}

template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr auto operator/(Magnitude<BP1s...>, Magnitude<BP2s...>) {
    return MagQuotient<Magnitude<BP1s...>, Magnitude<BP2s...>>{};
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr Zero operator/(Zero, Magnitude<BPs...>) {
    return {};
}

template <int E, typename... BPs>
AU_DEVICE_FUNC constexpr auto pow(Magnitude<BPs...>) {
    return MagPower<Magnitude<BPs...>, E>{};
}

template <int N, typename... BPs>
AU_DEVICE_FUNC constexpr auto root(Magnitude<BPs...>) {
    return MagPower<Magnitude<BPs...>, 1, N>{};
}

template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr auto operator==(Magnitude<BP1s...>, Magnitude<BP2s...>) {
    return std::is_same<Magnitude<BP1s...>, Magnitude<BP2s...>>::value;
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator==(Zero, Magnitude<BPs...>) {
    return false;
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator==(Magnitude<BPs...>, Zero) {
    return false;
}

template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr auto operator!=(Magnitude<BP1s...> m1, Magnitude<BP2s...> m2) {
    return !(m1 == m2);
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator!=(Zero, Magnitude<BPs...>) {
    return true;
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator!=(Magnitude<BPs...>, Zero) {
    return true;
}

namespace auimpl {

// Compare absolute values of two magnitudes.
//
// Returns:
//   -1 if |m1| < |m2|
//    0 if |m1| == |m2|
//   +1 if |m1| > |m2|
template <typename M1, typename M2>
AU_DEVICE_FUNC constexpr int compare_absolute_magnitudes(M1, M2) {
    using AbsM1OverM2 = Abs<MagQuotient<M1, M2>>;
    (void)AssertMagnitudeU64RationalCompatible<AbsM1OverM2>{};

    constexpr auto lhs = get_value<std::uint64_t>(Numerator<AbsM1OverM2>{});
    constexpr auto rhs = get_value<std::uint64_t>(Denominator<AbsM1OverM2>{});
    return (lhs > rhs) - (lhs < rhs);
}

}  // namespace auimpl

// Comparison operators for Magnitude types.
//
// These will only be defined for the subset of Magnitudes where this is easy to compute.
template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr bool operator<(Magnitude<BP1s...> m1, Magnitude<BP2s...> m2) {
    constexpr bool m1_positive = is_positive(m1);
    constexpr bool m2_positive = is_positive(m2);

    if (!m1_positive && m2_positive) {
        return true;
    }
    if (m1_positive && !m2_positive) {
        return false;
    }

    constexpr int abs_cmp = auimpl::compare_absolute_magnitudes(m1, m2);
    return m1_positive ? (abs_cmp < 0) : (abs_cmp > 0);
}

template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr bool operator>(Magnitude<BP1s...> m1, Magnitude<BP2s...> m2) {
    return m2 < m1;
}

template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr bool operator<=(Magnitude<BP1s...> m1, Magnitude<BP2s...> m2) {
    return !(m2 < m1);
}

template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr bool operator>=(Magnitude<BP1s...> m1, Magnitude<BP2s...> m2) {
    return !(m1 < m2);
}

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr auto operator<=>(Magnitude<BP1s...> m1, Magnitude<BP2s...> m2) {
    return ((m1 > m2) - (m1 < m2)) <=> 0;
}
#endif

// Zero/Magnitude comparisons: Zero is less than any positive magnitude, greater than any negative.
template <typename... BPs>
AU_DEVICE_FUNC constexpr bool operator<(Zero, Magnitude<BPs...>) {
    return IsPositive<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool operator>(Zero, Magnitude<BPs...>) {
    return !IsPositive<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool operator<=(Zero, Magnitude<BPs...>) {
    return IsPositive<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool operator>=(Zero, Magnitude<BPs...>) {
    return !IsPositive<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool operator<(Magnitude<BPs...>, Zero) {
    return !IsPositive<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool operator>(Magnitude<BPs...>, Zero) {
    return IsPositive<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool operator<=(Magnitude<BPs...>, Zero) {
    return !IsPositive<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool operator>=(Magnitude<BPs...>, Zero) {
    return IsPositive<Magnitude<BPs...>>::value;
}

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator<=>(Zero, Magnitude<BPs...> m) {
    return 0 <=> get_value<int>(sign(m));
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator<=>(Magnitude<BPs...> m, Zero) {
    return get_value<int>(sign(m)) <=> 0;
}
#endif

//
// Rounding helpers for Magnitudes: versions of trunc, round, ceil, floor.
//
// Again, these are only defined for the subset of Magnitudes where this is easy to compute.
//

// `mag_trunc(m)`: truncates `m` toward zero.
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto mag_trunc(Magnitude<BPs...> m) {
    using AbsMag = Abs<Magnitude<BPs...>>;
    (void)auimpl::AssertMagnitudeU64RationalCompatible<AbsMag>{};

    constexpr auto abs_quotient = get_value<std::uint64_t>(Numerator<AbsMag>{}) /
                                  get_value<std::uint64_t>(Denominator<AbsMag>{});

    return std::conditional_t<abs_quotient == 0u,
                              Zero,
                              // The extra `== 0u` avoids asking the compiler for `mag<0>()`.
                              // Note that it will never be used anyway.
                              decltype(sign(m) * mag<abs_quotient + (abs_quotient == 0u)>())>{};
}

// `mag_floor(m)`: rounds `m` down toward negative infinity.
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto mag_floor(Magnitude<BPs...> m) {
    constexpr auto trunced = mag_trunc(m);
    return std::conditional_t<(is_positive(m) || (m == trunced)),
                              decltype(trunced),
                              decltype(trunced - Magnitude<>{})>{};
}

// `mag_ceil(m)`: rounds `m` up toward positive infinity.
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto mag_ceil(Magnitude<BPs...> m) {
    constexpr auto trunced = mag_trunc(m);
    return std::conditional_t<(!is_positive(m) || (m == trunced)),
                              decltype(trunced),
                              decltype(trunced + Magnitude<>{})>{};
}

// `mag_round(m)`: rounds `m` to the nearest integer, rounding halfway cases away from zero.
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto mag_round(Magnitude<BPs...> m) {
    constexpr auto trunced = mag_trunc(m);
    return trunced + std::conditional_t<abs(m - trunced) >= Magnitude<Pow<Prime<2>, -1>>{},
                                        Sign<Magnitude<BPs...>>,
                                        Zero>{};
}

AU_DEVICE_FUNC constexpr Zero mag_trunc(Zero) { return {}; }
AU_DEVICE_FUNC constexpr Zero mag_floor(Zero) { return {}; }
AU_DEVICE_FUNC constexpr Zero mag_ceil(Zero) { return {}; }
AU_DEVICE_FUNC constexpr Zero mag_round(Zero) { return {}; }

//
// Addition, subtraction, and mod for Magnitudes (and Zero).
//
// Again, these are only defined for the subset of Magnitudes where this is easy to compute.
//

// Addition:
template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr auto operator+(Magnitude<BP1s...>, Magnitude<BP2s...>) {
    return MagSum<Magnitude<BP1s...>, Magnitude<BP2s...>>{};
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator+(Zero, Magnitude<BPs...> m) {
    return m;
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator+(Magnitude<BPs...> m, Zero) {
    return m;
}

// Subtraction:
template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr auto operator-(Magnitude<BP1s...> m1, Magnitude<BP2s...> m2) {
    return m1 + (-m2);
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator-(Zero, Magnitude<BPs...> m) {
    return -m;
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr auto operator-(Magnitude<BPs...> m, Zero) {
    return m;
}

// Mod:
template <typename... BP1s, typename... BP2s>
AU_DEVICE_FUNC constexpr auto operator%(Magnitude<BP1s...> m1, Magnitude<BP2s...> m2) {
    return m1 - mag_trunc(m1 / m2) * m2;
}
template <typename... BPs>
AU_DEVICE_FUNC constexpr Zero operator%(Zero, Magnitude<BPs...>) {
    return {};
}

//
// Value-based interface for Magnitude type traits.
//

template <typename... BPs>
AU_DEVICE_FUNC constexpr auto integer_part(Magnitude<BPs...>) {
    return IntegerPart<Magnitude<BPs...>>{};
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr auto abs(Magnitude<BPs...>) {
    return Abs<Magnitude<BPs...>>{};
}
AU_DEVICE_FUNC constexpr auto abs(Zero z) { return z; }

template <typename... BPs>
AU_DEVICE_FUNC constexpr auto sign(Magnitude<BPs...>) {
    return Sign<Magnitude<BPs...>>{};
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr auto numerator(Magnitude<BPs...>) {
    return Numerator<Magnitude<BPs...>>{};
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr auto denominator(Magnitude<BPs...>) {
    return Denominator<Magnitude<BPs...>>{};
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool is_positive(Magnitude<BPs...>) {
    return IsPositive<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool is_rational(Magnitude<BPs...>) {
    return IsRational<Magnitude<BPs...>>::value;
}

template <typename... BPs>
AU_DEVICE_FUNC constexpr bool is_integer(Magnitude<BPs...>) {
    return IsInteger<Magnitude<BPs...>>::value;
}

// Get the value of this Magnitude in a "traditional" numeric type T.
//
// If T is an integral type, then the Magnitude must be integral as well.
template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr T get_value(Magnitude<BPs...>);

// Value-based interface around CommonMagnitude.
template <typename... Ms>
AU_DEVICE_FUNC constexpr auto common_magnitude(Ms...) {
    return CommonMagnitude<Ms...>{};
}

// `ScalarOf<T>` extracts the scalar type from `T` using a prioritized set of probes.
//
// This is designed for ODR safety.  Every probe tests an intrinsic property of `T`, so the answer
// is the same in every translation unit.  Users can specialize `ScalarOfTrait<T>` for types that
// don't match any probe.  Conflicting specializations could produce ODR violations, but not if used
// correctly:
//
//   - For types that don't match any probes, users must grep their codebase for `ScalarOfTrait`
//     to find the file that includes the specialization, and include it, creating a new file only
//     if none already exists.
//
//   - For types that _do_ match one of the probes, users are not motivated to specialize in the
//     first place.
//
// Auto-detection priority:
//   1. is_arithmetic<T>  -> T itself
//   2. T::Scalar         -> T::Scalar           (Eigen convention)
//   3. T::value_type     -> T::value_type       (STL convention)
//   4. .real() member    -> decltype(t.real())  (std::complex convention)
//   5. none              -> empty (no ::type member; user must specialize)
template <typename T, typename Enable = void>
struct ScalarOfTrait;
template <typename T>
using ScalarOf = typename ScalarOfTrait<T>::type;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Implementation details below.
////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////
// `mag<N>()` implementation.

namespace auimpl {

// Helper to perform prime factorization.
template <std::uintmax_t N>
struct PrimeFactorizationImpl;
template <std::uintmax_t N>
using PrimeFactorization = typename PrimeFactorizationImpl<N>::type;

// Base case: factorization of 1.
template <>
struct PrimeFactorizationImpl<1u> : stdx::type_identity<Magnitude<>> {};

template <std::uintmax_t N>
struct PrimeFactorizationImpl {
    static_assert(N > 0, "Can only factor positive integers");

    static constexpr std::uintmax_t base = find_prime_factor(N);
    static constexpr std::uintmax_t power = multiplicity(base, N);
    static constexpr std::uintmax_t remainder = N / int_pow(base, power);

    using type = MagProduct<Magnitude<Pow<Prime<base>, static_cast<std::intmax_t>(power)>>,
                            PrimeFactorization<remainder>>;
};

// `mag<0>()` is `Zero` rather than a `Magnitude`: `0` has no prime factorization.
template <std::uintmax_t N>
struct MagOrZeroImpl : PrimeFactorizationImpl<N> {};
template <>
struct MagOrZeroImpl<0u> : stdx::type_identity<Zero> {};
template <std::uintmax_t N>
using MagOrZero = typename MagOrZeroImpl<N>::type;

}  // namespace auimpl

template <std::uintmax_t N>
AU_DEVICE_FUNC constexpr auto mag() {
    return auimpl::MagOrZero<N>{};
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// User-defined literal for magnitude.

namespace auimpl {

// The value of `c` as a digit in any base up to 16, or -1 if `c` is not a hexadecimal digit.
constexpr int digit_value(char c) {
    return c >= '0' && c <= '9'   ? c - '0'
           : c >= 'a' && c <= 'f' ? c - 'a' + 10
           : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                  : -1;
}

constexpr bool is_decimal_digit(char c) { return c >= '0' && c <= '9'; }

constexpr bool is_hex_digit(char c) { return digit_value(c) >= 0; }

constexpr bool is_exponent_marker(char c) { return c == 'e' || c == 'E'; }

constexpr bool is_binary_exponent_marker(char c) { return c == 'p' || c == 'P'; }

constexpr bool never_matches(char) { return false; }

// Whether a `_mag` literal is a floating point literal, i.e., has a decimal point or an exponent.
// Only meaningful for literals without a `0x`/`0X` prefix, where `e`/`E` are digits.
template <char... Cs>
constexpr bool is_decimal_floating_point() {
    constexpr char chars[] = {Cs...};
    for (std::size_t i = 0u; i < sizeof...(Cs); ++i) {
        if (chars[i] == '.' || is_exponent_marker(chars[i])) {
            return true;
        }
    }
    return false;
}

// The base of a `_mag` literal, following the C++ rules: 16 for a `0x`/`0X` prefix, 2 for
// `0b`/`0B`, 8 for an integer with a leading `0` (e.g., `017`), and 10 otherwise.  A floating point
// literal with a leading `0` (e.g., `0.5`, `012.5`, or `01e3`) is decimal.
template <char... Cs>
constexpr int literal_base() {
    constexpr char chars[] = {Cs..., '\0'};
    return chars[0] != '0'                      ? 10
           : chars[1] == 'x' || chars[1] == 'X' ? 16
           : chars[1] == 'b' || chars[1] == 'B' ? 2
           : is_decimal_floating_point<Cs...>() ? 10
                                                : 8;
}

// Count the mantissa digits (as identified by `is_digit`) after the `.` in a `_mag` literal,
// stopping at the first character for which `is_marker` returns true.  For example, `12.34_mag` and
// `1.23e4_mag` have two decimal places, `0x1.8p0_mag` has one hex place, and `1234_mag` has none.
template <char... Cs>
constexpr int count_places(bool (*is_marker)(char), bool (*is_digit)(char)) {
    constexpr char chars[] = {Cs...};
    int num_places = 0;
    bool after_point = false;
    for (std::size_t i = 0u; i < sizeof...(Cs); ++i) {
        if (is_marker(chars[i])) {
            break;
        }
        if (chars[i] == '.') {
            after_point = true;
        } else if (after_point && is_digit(chars[i])) {
            ++num_places;
        }
    }
    return num_places;
}

// Parse the (signed) exponent of a `_mag` literal: the decimal integer following the first
// character for which `is_marker` returns true.  This serves both the `e`/`E` exponent of decimal
// literals and the `p`/`P` exponent of hex literals, since C++ writes both in decimal.  For
// example, `6.022e23_mag` produces `23`, and `0x1p-3_mag` produces `-3`.  A literal with no marker
// produces `0`.
template <char... Cs>
constexpr std::int64_t parse_exponent(bool (*is_marker)(char)) {
    constexpr char chars[] = {Cs...};
    std::uint64_t exponent = 0u;
    std::int64_t sign = 1;
    bool in_exponent = false;
    for (std::size_t i = 0u; i < sizeof...(Cs); ++i) {
        const char c = chars[i];
        if (is_marker(c)) {
            in_exponent = true;
        } else if (in_exponent) {
            if (c == '-') {
                sign = -1;
            } else if (c >= '0' && c <= '9') {
                exponent = exponent * 10u + static_cast<std::uint64_t>(c - '0');
            }
        }
    }
    return sign * static_cast<std::int64_t>(exponent);
}

// Parse the significant digits (the mantissa) of a `_mag` literal as an integer in `base`, ignoring
// any `.` and `'`, and stopping at the first character for which `is_marker` returns true.  For
// example, `12.34_mag` and `1.234e3_mag` produce `1234` in base 10, and `0x1.Ep4_mag` produces `30`
// in base 16.  A `0x` prefix needs no special handling: its `0` is a leading zero, and `x` is not a
// digit.
template <char... Cs>
constexpr std::uintmax_t parse_mantissa(bool (*is_marker)(char), int base) {
    constexpr char chars[] = {Cs...};
    std::uintmax_t result = 0u;
    for (std::size_t i = 0u; i < sizeof...(Cs); ++i) {
        if (is_marker(chars[i])) {
            break;
        }
        const int value = digit_value(chars[i]);
        if (value >= 0 && value < base) {
            result =
                result * static_cast<std::uintmax_t>(base) + static_cast<std::uintmax_t>(value);
        }
    }
    return result;
}

template <int Base, char... Cs>
struct MagLiteralParser;

template <char... Cs>
struct MagLiteralParser<10, Cs...> {
    AU_DEVICE_FUNC static constexpr auto value() {
        return mag<parse_mantissa<Cs...>(is_exponent_marker, 10)>() *
               pow<parse_exponent<Cs...>(is_exponent_marker) -
                   count_places<Cs...>(is_exponent_marker, is_decimal_digit)>(mag<10>());
    }
};

template <char... Cs>
struct MagLiteralParser<16, Cs...> {
    AU_DEVICE_FUNC static constexpr auto value() {
        // Each hex place divides by 16, i.e., by 2^4.
        return mag<parse_mantissa<Cs...>(is_binary_exponent_marker, 16)>() *
               pow<parse_exponent<Cs...>(is_binary_exponent_marker) -
                   4 * count_places<Cs...>(is_binary_exponent_marker, is_hex_digit)>(mag<2>());
    }
};

template <char... Cs>
struct MagLiteralParser<2, Cs...> {
    AU_DEVICE_FUNC static constexpr auto value() {
        return mag<parse_mantissa<Cs...>(never_matches, 2)>();
    }
};

template <char... Cs>
struct MagLiteralParser<8, Cs...> {
    AU_DEVICE_FUNC static constexpr auto value() {
        return mag<parse_mantissa<Cs...>(never_matches, 8)>();
    }
};

// Whether `Cs...` has the form of a `_mag` literal in `Base`, which is `literal_base<Cs...>()`.
// After the prefix (`0x`/`0X` for base 16, `0b`/`0B` for base 2), there must be at least one digit
// below `Base`, and optional `'` separators.  Bases 10 and 16 also allow at most one `.`, and an
// exponent (`e`/`E` for base 10, `p`/`P` for base 16) with an optional sign and at least one
// decimal digit.  A base 16 literal with a `.` must have an exponent.
//
// The compiler only calls `operator""_mag` with valid literals, so this can only fail when someone
// calls the operator directly.  We do not check where `'` separators appear, since they never
// affect the value.
template <int Base, char... Cs>
constexpr bool all_valid_literal_chars() {
    constexpr char chars[] = {Cs..., '\0'};
    bool (*const is_marker)(char) = Base == 10   ? is_exponent_marker
                                    : Base == 16 ? is_binary_exponent_marker
                                                 : never_matches;
    std::size_t i = Base == 16 || Base == 2 ? 2u : 0u;
    std::size_t num_digits = 0u;
    std::size_t num_points = 0u;
    for (; i < sizeof...(Cs) && !is_marker(chars[i]); ++i) {
        const int value = digit_value(chars[i]);
        if (value >= 0 && value < Base) {
            ++num_digits;
        } else if (chars[i] == '.' && (Base == 10 || Base == 16)) {
            ++num_points;
        } else if (chars[i] != '\'') {
            return false;
        }
    }
    if (num_digits == 0u || num_points > 1u) {
        return false;
    }
    if (i == sizeof...(Cs)) {
        return !(Base == 16 && num_points > 0u);
    }

    // Skip the exponent marker, and its sign if it has one.
    ++i;
    if (i < sizeof...(Cs) && (chars[i] == '+' || chars[i] == '-')) {
        ++i;
    }
    std::size_t num_exponent_digits = 0u;
    for (; i < sizeof...(Cs); ++i) {
        if (is_decimal_digit(chars[i])) {
            ++num_exponent_digits;
        } else if (chars[i] != '\'') {
            return false;
        }
    }
    return num_exponent_digits > 0u;
}

}  // namespace auimpl

namespace au_literals {
template <char... Cs>
AU_DEVICE_FUNC constexpr auto operator""_mag() {
    static_assert(auimpl::all_valid_literal_chars<auimpl::literal_base<Cs...>(), Cs...>(),
                  "operator\"\"_mag must be called with the characters of a valid integer or "
                  "floating point literal");
    return auimpl::MagLiteralParser<auimpl::literal_base<Cs...>(), Cs...>::value();
}
}  // namespace au_literals

////////////////////////////////////////////////////////////////////////////////////////////////////
// `integer_part()` implementation.

template <typename B, typename P>
struct IntegerPartOfBasePower : stdx::type_identity<Magnitude<>> {};

// Raise B to the largest natural number power which won't exceed (N/D), or 0 if there isn't one.
template <std::uintmax_t B, std::intmax_t N, std::intmax_t D>
struct IntegerPartOfBasePower<Prime<B>, std::ratio<N, D>>
    : stdx::type_identity<MagPower<Magnitude<Prime<B>>, ((N >= D) ? (N / D) : 0)>> {};

template <typename... BPs>
struct IntegerPartImpl<Magnitude<BPs...>>
    : stdx::type_identity<
          MagProduct<typename IntegerPartOfBasePower<Base<BPs>, Exp<BPs>>::type...>> {};

template <typename... BPs>
struct IntegerPartImpl<Magnitude<Negative, BPs...>>
    : stdx::type_identity<MagProduct<Magnitude<Negative>, IntegerPart<Magnitude<BPs...>>>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `abs()` implementation.

template <typename... BPs>
struct AbsImpl<Magnitude<Negative, BPs...>> : stdx::type_identity<Magnitude<BPs...>> {};

template <typename... BPs>
struct AbsImpl<Magnitude<BPs...>> : stdx::type_identity<Magnitude<BPs...>> {};

template <>
struct AbsImpl<Zero> : stdx::type_identity<Zero> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `sign()` implementation.

template <typename... BPs>
struct SignImpl<Magnitude<BPs...>> : stdx::type_identity<Magnitude<>> {};

template <typename... BPs>
struct SignImpl<Magnitude<Negative, BPs...>> : stdx::type_identity<Magnitude<Negative>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `numerator()` implementation.

template <typename... BPs>
struct NumeratorImpl<Magnitude<BPs...>>
    : stdx::type_identity<
          MagProduct<std::conditional_t<(Exp<BPs>::num > 0), Magnitude<BPs>, Magnitude<>>...>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `get_value<T>(Magnitude)` implementation.

namespace auimpl {

enum class MagRepresentationOutcome {
    kOk,
    kErrNonIntegerInIntegerType,
    kErrNegativeNumberInUnsignedType,
    kErrInvalidRoot,
    kErrCannotFit,
};

template <typename T>
struct MagRepresentationOrError {
    MagRepresentationOutcome outcome;

    // Only valid/meaningful if `outcome` is `kOk`.
    T value = {0};
};

// The widest arithmetic type in the same category.
//
// Used for intermediate computations.
template <typename T>
using Widen = std::conditional_t<
    std::is_arithmetic<T>::value,
    std::conditional_t<std::is_floating_point<T>::value,
                       long double,
                       std::conditional_t<std::is_signed<T>::value, std::intmax_t, std::uintmax_t>>,
    T>;

template <typename T>
AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> checked_int_pow(T base, std::uintmax_t exp) {
    MagRepresentationOrError<T> result = {MagRepresentationOutcome::kOk, T{1}};
    while (exp > 0u) {
        if (exp % 2u == 1u) {
            if (base > std::numeric_limits<T>::max() / result.value) {
                return MagRepresentationOrError<T>{MagRepresentationOutcome::kErrCannotFit};
            }
            result.value *= base;
        }

        exp /= 2u;

        if (base > std::numeric_limits<T>::max() / base) {
            return (exp == 0u)
                       ? result
                       : MagRepresentationOrError<T>{MagRepresentationOutcome::kErrCannotFit};
        }
        base *= base;
    }
    return result;
}

template <typename T>
using IsKnownToBeInteger = stdx::bool_constant<(std::numeric_limits<T>::is_specialized &&
                                                std::numeric_limits<T>::is_integer)>;

template <typename T>
struct NontrivialRootForInt {
    AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> operator()(T, std::uintmax_t) const {
        // There exist input values where a valid answer exists.  If this were a fully general root
        // finding function, we would want to support them.  However, those situations can't arise
        // in this instance.  We would never take a non-trivial root that returns an integer,
        // because all inputs are products of rational powers of basis numbers.  If the result were
        // an integer, then this would be made from rational powers of primes, and those rational
        // exponents would have been converted to lowest terms already.
        return {MagRepresentationOutcome::kErrNonIntegerInIntegerType};
    }
};

template <typename T>
struct GeneralNontrivialRoot;

template <typename T, bool IsTKnownToBeInteger>
struct NontrivialRootImpl
    : std::conditional_t<IsTKnownToBeInteger, NontrivialRootForInt<T>, GeneralNontrivialRoot<T>> {
    static_assert(IsKnownToBeInteger<T>::value == IsTKnownToBeInteger, "Internal library error");
};

template <typename T>
AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> root(T x, std::uintmax_t n) {
    // The "zeroth root" would be mathematically undefined.
    if (n == 0) {
        return {MagRepresentationOutcome::kErrInvalidRoot};
    }

    // The "first root" is trivial.
    if (n == 1) {
        return {MagRepresentationOutcome::kOk, x};
    }

    // Handle special cases of zero and one.
    if (x == 0 || x == 1) {
        return {MagRepresentationOutcome::kOk, x};
    }

    return NontrivialRootImpl<T, IsKnownToBeInteger<T>::value>{}(x, n);
}

template <typename T>
struct GeneralNontrivialRoot {
    AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> operator()(T x, std::uintmax_t n) const {
        // Handle negative numbers: only odd roots are allowed.
        if (x < 0) {
            if (n % 2 == 0) {
                return {MagRepresentationOutcome::kErrInvalidRoot};
            }

            const auto negative_result = root(-x, n);
            if (negative_result.outcome != MagRepresentationOutcome::kOk) {
                return {negative_result.outcome};
            }

            return {MagRepresentationOutcome::kOk, static_cast<T>(-negative_result.value)};
        }

        // Handle numbers bewtween 0 and 1.
        if (x < 1) {
            const auto inverse_result = root(T{1} / x, n);
            if (inverse_result.outcome != MagRepresentationOutcome::kOk) {
                return {inverse_result.outcome};
            }
            return {MagRepresentationOutcome::kOk, static_cast<T>(T{1} / inverse_result.value)};
        }

        //
        // At this point, error conditions are finished, and we can proceed with the "core"
        // algorithm.
        //

        // Always use `long double` for intermediate computations.  We don't ever expect people to
        // be calling this at runtime, so we want maximum accuracy.
        long double lo = 1.0;
        long double hi = static_cast<long double>(x);

        // Do a binary search to find the closest value such that `checked_int_pow` recovers the
        // input.
        //
        // Because we know `n > 1`, and `x > 1`, and x^n is monotonically increasing, we know that
        // `checked_int_pow(lo, n) < x < checked_int_pow(hi, n)`.  We will preserve this as an
        // invariant.
        while (lo < hi) {
            long double mid = lo + (hi - lo) / 2;

            auto result = checked_int_pow(mid, n);

            if (result.outcome != MagRepresentationOutcome::kOk) {
                return {result.outcome};
            }

            // Early return if we get lucky with an exact answer.
            if (result.value == x) {
                return {MagRepresentationOutcome::kOk, static_cast<T>(mid)};
            }

            // Check for stagnation.
            if (mid == lo || mid == hi) {
                break;
            }

            // Preserve the invariant that `checked_int_pow(lo, n) < x < checked_int_pow(hi, n)`.
            if (result.value < x) {
                lo = mid;
            } else {
                hi = mid;
            }
        }

        // Pick whichever one gets closer to the target.
        const auto lo_diff = x - checked_int_pow(lo, n).value;
        const auto hi_diff = checked_int_pow(hi, n).value - x;
        return {MagRepresentationOutcome::kOk, static_cast<T>(lo_diff < hi_diff ? lo : hi)};
    }
};
enum class SignOfExponent { kPositiveSign, kNegativeSign };

template <typename T, std::uintmax_t N, std::uintmax_t D, typename B, SignOfExponent>
struct BasePowerValueImpl;

template <typename T, std::intmax_t N, std::uintmax_t D, typename B>
AU_DEVICE_FUNC constexpr MagRepresentationOrError<Widen<T>> base_power_value(B base) {
    return BasePowerValueImpl<T,
                              static_cast<std::uintmax_t>(N < 0 ? -N : N),
                              D,
                              B,
                              (N < 0 ? SignOfExponent::kNegativeSign
                                     : SignOfExponent::kPositiveSign)>{}(base);
}

template <typename T, std::uintmax_t N, std::uintmax_t D, typename B>
struct BasePowerValueImpl<T, N, D, B, SignOfExponent::kNegativeSign> {
    AU_DEVICE_FUNC constexpr MagRepresentationOrError<Widen<T>> operator()(B base) const {
        const auto inverse_result =
            BasePowerValueImpl<T, N, D, B, SignOfExponent::kPositiveSign>{}(base);
        if (inverse_result.outcome != MagRepresentationOutcome::kOk) {
            return inverse_result;
        }
        return {
            MagRepresentationOutcome::kOk,
            Widen<T>{1} / inverse_result.value,
        };
    }
};

template <typename T, std::uintmax_t N, std::uintmax_t D, typename B>
struct BasePowerValueImpl<T, N, D, B, SignOfExponent::kPositiveSign> {
    AU_DEVICE_FUNC constexpr MagRepresentationOrError<Widen<T>> operator()(B base) const {
        const auto power_result = checked_int_pow(static_cast<Widen<T>>(base), N);
        if (power_result.outcome != MagRepresentationOutcome::kOk) {
            return {power_result.outcome};
        }
        return (D > 1) ? root(power_result.value, D) : power_result;
    }
};

template <typename T, std::size_t N>
AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> product(
    const MagRepresentationOrError<T> (&values)[N]) {
    for (const auto &x : values) {
        if (x.outcome != MagRepresentationOutcome::kOk) {
            return x;
        }
    }

    T result{1};
    for (const auto &x : values) {
        if ((x.value > 1) && (result > std::numeric_limits<T>::max() / x.value)) {
            return {MagRepresentationOutcome::kErrCannotFit};
        }
        result *= x.value;
    }
    return {MagRepresentationOutcome::kOk, result};
}

template <std::size_t N>
AU_DEVICE_FUNC constexpr bool all(const bool (&values)[N]) {
    for (const auto &x : values) {
        if (!x) {
            return false;
        }
    }
    return true;
}

template <typename T>
using TypeOfRealMember = decltype(std::declval<T>().real());

// Detection aliases for ScalarOf probes.
template <typename T>
using ScalarMember = typename T::Scalar;

template <typename T>
using ValueTypeMember = typename T::value_type;

struct EmptyType {};

template <typename T>
using TypeMemberOf = typename T::type;

// DetectedIdentity<Detect, T>: has ::type = Detect<T> when Detect<T> is well-formed.
// Otherwise empty.  The bool-specialization avoids instantiating Detect<T> on the miss path.
template <template <typename> class Detect,
          typename T,
          bool = stdx::experimental::is_detected<Detect, T>::value>
struct DetectedIdentity : EmptyType {};
template <template <typename> class Detect, typename T>
struct DetectedIdentity<Detect, T, true> : stdx::type_identity<Detect<T>> {};

// Individual scalar type probes.  Each is a single-parameter template so it can be
// passed to FirstValidTrait.
template <typename T, bool = std::is_arithmetic<T>::value>
struct ScalarForArithmeticImpl : EmptyType {};
template <typename T>
struct ScalarForArithmeticImpl<T, true> : stdx::type_identity<T> {};
template <typename T>
struct ScalarForArithmetic : ScalarForArithmeticImpl<T> {};

template <typename T>
struct ScalarForScalarMember : DetectedIdentity<ScalarMember, T> {};

template <typename T>
struct ScalarForValueType : DetectedIdentity<ValueTypeMember, T> {};

template <typename T>
struct ScalarForRealMember : DetectedIdentity<TypeOfRealMember, T> {};

// FirstValidTrait<T, Trait1, Trait2, ...>: inherits from the first Trait<T> that defines ::type.
// Short-circuits: later traits are never instantiated if an earlier one matches.
template <typename T, template <typename> class... Traits>
struct FirstValidTrait : EmptyType {};

template <bool Found, typename Candidate, typename T, template <typename> class... Rest>
struct FirstValidTraitDispatch;
template <typename Candidate, typename T, template <typename> class... Rest>
struct FirstValidTraitDispatch<true, Candidate, T, Rest...> : Candidate {};
template <typename Candidate, typename T, template <typename> class... Rest>
struct FirstValidTraitDispatch<false, Candidate, T, Rest...> : FirstValidTrait<T, Rest...> {};

template <typename T, template <typename> class First, template <typename> class... Rest>
struct FirstValidTrait<T, First, Rest...>
    : FirstValidTraitDispatch<stdx::experimental::is_detected<TypeMemberOf, First<T>>::value,
                              First<T>,
                              T,
                              Rest...> {};

}  // namespace auimpl

// ScalarOf: default implementation uses FirstValidTrait to short-circuit through probes.
template <typename T, typename Enable>
struct ScalarOfTrait : auimpl::FirstValidTrait<T,
                                               auimpl::ScalarForArithmetic,
                                               auimpl::ScalarForScalarMember,
                                               auimpl::ScalarForValueType,
                                               auimpl::ScalarForRealMember> {};

namespace auimpl {

// RealPart<T>: prefers ScalarOf<T> if available, falls back to T itself.
template <typename T>
struct RealPartImpl : std::conditional_t<stdx::experimental::is_detected<ScalarOf, T>::value,
                                         ScalarOfTrait<T>,
                                         stdx::type_identity<T>> {};
template <typename T>
using RealPart = typename RealPartImpl<T>::type;

template <typename Target, typename Enable = void>
struct SafeCastingChecker {
    template <typename T>
    AU_DEVICE_FUNC constexpr bool operator()(T x) {
        return stdx::cmp_less_equal(std::numeric_limits<RealPart<Target>>::lowest(), x) &&
               stdx::cmp_greater_equal(std::numeric_limits<RealPart<Target>>::max(), x);
    }
};

template <typename Target>
struct SafeCastingChecker<Target, std::enable_if_t<std::is_integral<Target>::value>> {
    template <typename T>
    AU_DEVICE_FUNC constexpr bool operator()(T x) {
        return std::is_integral<T>::value &&
               stdx::cmp_less_equal(std::numeric_limits<RealPart<Target>>::lowest(), x) &&
               stdx::cmp_greater_equal(std::numeric_limits<RealPart<Target>>::max(), x);
    }
};

template <typename T, typename InputT>
AU_DEVICE_FUNC constexpr bool safe_to_cast_to(InputT x) {
    return SafeCastingChecker<T>{}(x);
}

template <typename T, typename MagT>
struct GetValueResultImplForNonIntegerInIntegralType {
    AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> operator()() {
        return {MagRepresentationOutcome::kErrNonIntegerInIntegerType};
    }
};

template <typename T, typename MagT>
struct GetValueResultImplForDefaultCase;
template <typename T, typename... BPs>
struct GetValueResultImplForDefaultCase<T, Magnitude<BPs...>> {
    AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> operator()() {
        // Force the expression to be evaluated in a constexpr context.
        constexpr auto widened_result = product(
            {base_power_value<RealPart<T>,
                              Exp<BPs>::num,
                              static_cast<std::uintmax_t>(Exp<BPs>::den)>(Base<BPs>::value())...});

        constexpr bool will_fit = widened_result.outcome == MagRepresentationOutcome::kOk &&
                                  safe_to_cast_to<T>(widened_result.value);

        return will_fit ? MagRepresentationOrError<T>{MagRepresentationOutcome::kOk,
                                                      static_cast<T>(widened_result.value)}
                        : MagRepresentationOrError<T>{MagRepresentationOutcome::kErrCannotFit};
    }
};

template <typename T, typename MagT>
struct GetValueResultImpl
    : std::conditional_t<
          stdx::conjunction<std::is_integral<T>, stdx::negation<IsInteger<MagT>>>::value,
          GetValueResultImplForNonIntegerInIntegralType<T, MagT>,
          GetValueResultImplForDefaultCase<T, MagT>> {};

template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> get_value_result(Magnitude<BPs...>) {
    constexpr auto result = GetValueResultImpl<T, Magnitude<BPs...>>{}();
    return result;
}

// This simple overload avoids edge cases with creating and passing zero-sized arrays.
template <typename T>
AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> get_value_result(Magnitude<>) {
    return {MagRepresentationOutcome::kOk, static_cast<T>(1)};
}

template <typename T, typename MagT, bool IsCandidate>
struct IsExactlyLowestOfSignedIntegral : std::false_type {};
template <typename T, typename... BPs>
struct IsExactlyLowestOfSignedIntegral<T, Magnitude<Negative, BPs...>, true>
    : std::is_same<
          decltype(mag<static_cast<std::make_unsigned_t<T>>(std::numeric_limits<T>::max()) + 1u>()),
          Magnitude<BPs...>> {};
template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr bool is_exactly_lowest_of_signed_integral(Magnitude<BPs...>) {
    return IsExactlyLowestOfSignedIntegral<
        T,
        Magnitude<BPs...>,
        stdx::conjunction<std::is_integral<T>, std::is_signed<T>>::value>::value;
}

template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr MagRepresentationOrError<T> get_value_result(
    Magnitude<Negative, BPs...> m) {
    if (std::is_unsigned<T>::value) {
        return {MagRepresentationOutcome::kErrNegativeNumberInUnsignedType};
    }

    if (is_exactly_lowest_of_signed_integral<T>(m)) {
        return {MagRepresentationOutcome::kOk, std::numeric_limits<T>::lowest()};
    }

    const auto result = get_value_result<T>(Magnitude<BPs...>{});
    if (result.outcome != MagRepresentationOutcome::kOk) {
        return result;
    }
    return {MagRepresentationOutcome::kOk, static_cast<T>(-result.value)};
}

// Instantiating `ErrorForMagRepOutcome<M>` produces exactly one `static_assert` failure when `M` is
// not `kOk`, whose error message describes `M`.
template <MagRepresentationOutcome Actual, MagRepresentationOutcome Expected>
struct ErrorForMagRepOutcomeImpl {
    // Default in case we forget to cover an enum value.
    static_assert(Actual == Expected, "Unknown error occurred");
};
template <MagRepresentationOutcome Actual>
using ErrorForMagRepOutcome = ErrorForMagRepOutcomeImpl<Actual, MagRepresentationOutcome::kOk>;

// Specializations for each error type below.
template <MagRepresentationOutcome Expected>
struct ErrorForMagRepOutcomeImpl<MagRepresentationOutcome::kErrNonIntegerInIntegerType, Expected> {
    static_assert(Expected == MagRepresentationOutcome::kErrNonIntegerInIntegerType,
                  "Cannot represent non-integer in integral destination type");
};
template <MagRepresentationOutcome Expected>
struct ErrorForMagRepOutcomeImpl<MagRepresentationOutcome::kErrNegativeNumberInUnsignedType,
                                 Expected> {
    static_assert(Expected == MagRepresentationOutcome::kErrNegativeNumberInUnsignedType,
                  "Cannot represent negative number in unsigned destination type");
};
template <MagRepresentationOutcome Expected>
struct ErrorForMagRepOutcomeImpl<MagRepresentationOutcome::kErrInvalidRoot, Expected> {
    static_assert(Expected == MagRepresentationOutcome::kErrInvalidRoot,
                  "Could not compute root for rational power of base");
};
template <MagRepresentationOutcome Expected>
struct ErrorForMagRepOutcomeImpl<MagRepresentationOutcome::kErrCannotFit, Expected> {
    static_assert(Expected == MagRepresentationOutcome::kErrCannotFit,
                  "Value outside range of destination type");
};

// Return `x`, but force `ErrorType` to be instantiated first, so that any `static_assert` it
// carries fires.
template <typename ErrorType, typename T>
AU_DEVICE_FUNC constexpr T checked_value(ErrorType, T x) {
    return x;
}

}  // namespace auimpl

template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr bool representable_in(Magnitude<BPs...> m) {
    using namespace auimpl;

    return get_value_result<T>(m).outcome == MagRepresentationOutcome::kOk;
}

template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr T get_value(Magnitude<BPs...> m) {
    using namespace auimpl;

    constexpr auto result = get_value_result<T>(m);
    return checked_value(ErrorForMagRepOutcome<result.outcome>{}, result.value);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MagnitudeLabel` implementation.

namespace auimpl {
enum class MagLabelCategory {
    kInteger,
    kRational,
    kUnsupported,
};

template <typename... BPs>
constexpr MagLabelCategory categorize_mag_label(Magnitude<BPs...> m) {
    // This unsightly "nested ternary" approach makes this entire function into --- _technically_
    // --- a one-liner, which appeases the Green Hills compiler.
    return IsInteger<Magnitude<BPs...>>::value
               ? (get_value_result<std::uintmax_t>(m).outcome == MagRepresentationOutcome::kOk
                      ? MagLabelCategory::kInteger
                      : MagLabelCategory::kUnsupported)
               : (IsRational<Magnitude<BPs...>>::value ? MagLabelCategory::kRational
                                                       : MagLabelCategory::kUnsupported);
}

template <typename MagT, MagLabelCategory Category>
struct MagnitudeLabelImplementation {
    static constexpr const char value[25] = "(UNLABELED SCALE FACTOR)";

    static constexpr const bool has_exposed_slash = false;
};
template <typename MagT, MagLabelCategory Category>
constexpr const char MagnitudeLabelImplementation<MagT, Category>::value[25];
template <typename MagT, MagLabelCategory Category>
constexpr const bool MagnitudeLabelImplementation<MagT, Category>::has_exposed_slash;

template <typename MagT>
struct MagnitudeLabelImplementation<MagT, MagLabelCategory::kInteger>
    : auimpl::UIToA<get_value<std::uintmax_t>(MagT{})> {
    static constexpr const bool has_exposed_slash = false;
};
template <typename MagT>
constexpr const bool
    MagnitudeLabelImplementation<MagT, MagLabelCategory::kInteger>::has_exposed_slash;

// Analogous to `auimpl::ExtendedLabel`, but for magnitudes.
//
// This makes it easier to name the exact type for compound labels.
template <std::size_t ExtensionStrlen, typename... Mags>
using ExtendedMagLabel =
    StringConstant<concatenate(MagnitudeLabel<Mags>::value...).size() + ExtensionStrlen>;

template <typename MagT>
struct MagnitudeLabelImplementation<MagT, MagLabelCategory::kRational> {
    using LabelT = ExtendedMagLabel<3u, Numerator<MagT>, Denominator<MagT>>;
    static constexpr LabelT value = join_by(
        " / ", MagnitudeLabel<Numerator<MagT>>::value, MagnitudeLabel<Denominator<MagT>>::value);

    static constexpr const bool has_exposed_slash = true;
};
template <typename MagT>
constexpr typename MagnitudeLabelImplementation<MagT, MagLabelCategory::kRational>::LabelT
    MagnitudeLabelImplementation<MagT, MagLabelCategory::kRational>::value;
template <typename MagT>
constexpr const bool
    MagnitudeLabelImplementation<MagT, MagLabelCategory::kRational>::has_exposed_slash;

}  // namespace auimpl

template <typename... BPs>
struct MagnitudeLabel<Magnitude<BPs...>>
    : auimpl::MagnitudeLabelImplementation<Magnitude<BPs...>,
                                           auimpl::categorize_mag_label(Magnitude<BPs...>{})> {};

template <typename... BPs>
struct MagnitudeLabel<Magnitude<Negative, BPs...>> :
    // Inherit for "has exposed slash".
    MagnitudeLabel<Magnitude<BPs...>> {
    using LabelT = auimpl::ExtendedMagLabel<1u, Magnitude<BPs...>>;
    static constexpr LabelT value =
        auimpl::concatenate("-", MagnitudeLabel<Magnitude<BPs...>>::value);
};
template <typename... BPs>
constexpr typename MagnitudeLabel<Magnitude<Negative, BPs...>>::LabelT
    MagnitudeLabel<Magnitude<Negative, BPs...>>::value;

template <typename MagT>
constexpr const auto &mag_label(MagT) {
    return auimpl::as_char_array(MagnitudeLabel<MagT>::value);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CommonMagnitude` implementation.

namespace auimpl {
// Helper: prepend a base power, but only if the Exp is negative.
template <typename BP, typename MagT>
struct PrependIfExpNegativeImpl;
template <typename BP, typename MagT>
using PrependIfExpNegative = typename PrependIfExpNegativeImpl<BP, MagT>::type;
template <typename BP, typename... Ts>
struct PrependIfExpNegativeImpl<BP, Magnitude<Ts...>>
    : std::conditional<(Exp<BP>::num < 0), Magnitude<BP, Ts...>, Magnitude<Ts...>> {};

// Remove all positive powers from M.
template <typename M>
using NegativePowers = MagQuotient<M, NumeratorPart<M>>;
}  // namespace auimpl

// 1-ary case: identity.
template <typename M>
struct CommonMagnitudeImpl<M> : stdx::type_identity<M> {};

// 2-ary base case: both Magnitudes null.
template <>
struct CommonMagnitudeImpl<Magnitude<>, Magnitude<>> : stdx::type_identity<Magnitude<>> {};

// 2-ary base case: only left Magnitude is null.
template <typename Head, typename... Tail>
struct CommonMagnitudeImpl<Magnitude<>, Magnitude<Head, Tail...>>
    : stdx::type_identity<auimpl::NegativePowers<Magnitude<Head, Tail...>>> {};

// 2-ary base case: only right Magnitude is null.
template <typename Head, typename... Tail>
struct CommonMagnitudeImpl<Magnitude<Head, Tail...>, Magnitude<>>
    : stdx::type_identity<auimpl::NegativePowers<Magnitude<Head, Tail...>>> {};

// 2-ary recursive case: two non-null Magnitudes.
template <typename H1, typename... T1, typename H2, typename... T2>
struct CommonMagnitudeImpl<Magnitude<H1, T1...>, Magnitude<H2, T2...>> :

    // If the bases for H1 and H2 are in-order, prepend H1-if-negative to the remainder.
    std::conditional<
        (InOrderFor<Magnitude, Base<H1>, Base<H2>>::value),
        auimpl::PrependIfExpNegative<H1, CommonMagnitude<Magnitude<T1...>, Magnitude<H2, T2...>>>,

        // If the bases for H2 and H1 are in-order, prepend H2-if-negative to the remainder.
        std::conditional_t<
            (InOrderFor<Magnitude, Base<H2>, Base<H1>>::value),
            auimpl::PrependIfExpNegative<H2,
                                         CommonMagnitude<Magnitude<T2...>, Magnitude<H1, T1...>>>,

            // If we got here, the bases must be the same.  (We can assume that `InOrderFor` does
            // proper checking to guard against equivalent-but-not-identical bases, which would
            // violate total ordering.)
            std::conditional_t<
                (std::ratio_subtract<Exp<H1>, Exp<H2>>::num < 0),
                auimpl::Prepend<CommonMagnitude<Magnitude<T1...>, Magnitude<T2...>>, H1>,
                auimpl::Prepend<CommonMagnitude<Magnitude<T1...>, Magnitude<T2...>>, H2>>>> {};

// N-ary case: recurse.
template <typename M1, typename M2, typename... Tail>
struct CommonMagnitudeImpl<M1, M2, Tail...>
    : CommonMagnitudeImpl<M1, CommonMagnitude<M2, Tail...>> {};

// Zero is always ignored.
template <typename M>
struct CommonMagnitudeImpl<M, Zero> : stdx::type_identity<M> {};
template <typename M>
struct CommonMagnitudeImpl<Zero, M> : stdx::type_identity<M> {};
template <>
struct CommonMagnitudeImpl<Zero, Zero> : stdx::type_identity<Zero> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MagSum` implementation.

namespace auimpl {

// `U64MagSum<Ms...>` is the `Magnitude` (or `Zero`) equal to the sum of the Magnitudes `Ms...`, as
// long as these preconditions are met:
//
// 1. The absolute value of each member of `Ms...` fits in a `std::uint64_t`.
// 2. The absolute value of the sum of all members of `Ms...` fits in a `std::uint64_t`.
template <typename... Ms>
struct U64MagSumImpl {
    struct U64SumResult {
        std::uint64_t sum = 0u;
        int overflow = 0;
    };

    static constexpr U64SumResult compute() {
        const std::uint64_t abs_values[] = {get_value<std::uint64_t>(Abs<Ms>{})...};
        const int overflows[] = {(IsPositive<Ms>::value ? 0 : -1)...};

        U64SumResult result = {0u, 0};
        for (std::size_t i = 0u; i < sizeof...(Ms); ++i) {
            std::uint64_t old_sum = result.sum;
            result.sum += (overflows[i] >= 0) ? abs_values[i] : -abs_values[i];
            result.overflow += overflows[i] + (result.sum < old_sum);
        }

        return result;
    }
    static constexpr std::uint64_t sum = compute().sum;
    static constexpr int overflow = compute().overflow;

    static_assert((overflow == 0) || (overflow == -1 && sum > 0u),
                  "Magnitude sum overflowed uint64_t");

    using Sign = std::conditional_t<(overflow == -1), Magnitude<Negative>, Magnitude<>>;

    using AbsMag = std::conditional_t<(overflow == 0) && (sum == 0u),
                                      Zero,
                                      // The surprising `sum == 0u` avoids asking for `mag<0>()`.
                                      // It's fine, because it can never actually be used.
                                      decltype(mag<(overflow == -1 ? -sum : sum) + (sum == 0u)>())>;

    using type = decltype(Sign{} * AbsMag{});
};
template <typename... Ms>
using U64MagSum = typename U64MagSumImpl<Ms...>::type;

template <typename... Ms>
constexpr std::uint64_t U64MagSumImpl<Ms...>::sum;

template <typename... Ms>
constexpr int U64MagSumImpl<Ms...>::overflow;

template <typename... Ms>
struct MagSumImplHelper {
    using Common = CommonMagnitude<Ms...>;
    using type = decltype(Common{} * U64MagSum<decltype(Ms{} / Common{})...>{});
};

// The sum of no things is nothing.
template <>
struct MagSumImplHelper<> : stdx::type_identity<Zero> {};

// Keep stripping off zeros until we find at least one nonzero element, so that the common magnitude
// machinery can find something meaningful and avoid dividing by zero.  (Zeros in the middle will be
// automatically handled correctly as long as there are nonzero elements.)
template <typename... Ms>
struct MagSumImplHelper<Zero, Ms...> : MagSumImplHelper<Ms...> {};

}  // namespace auimpl

template <typename... Ms>
struct MagSumImpl : auimpl::MagSumImplHelper<Ms...> {};

}  // namespace  au

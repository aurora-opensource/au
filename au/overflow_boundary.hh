// Copyright 2025 Aurora Operations, Inc.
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

#include <limits>
#include <type_traits>

#include "au/abstract_operations.hh"
#include "au/config.hh"
#include "au/magnitude.hh"
#include "au/operators.hh"
#include "au/stdx/type_traits.hh"

// These utilities help assess overflow risk for an operation `Op` by finding the minimum and
// maximum values in the "scalar type" of `OpInput<Op>` that are guaranteed to not overflow.
//
// The "scalar type" of `T` is usually just `T`, but if `T` is something like `std::complex<U>`, or
// `Eigen::Vector<U, N>`, then it would be `U`.

namespace au {
namespace auimpl {

//
// `MinPossible<Op>::value()` is the smallest representable value in the "scalar type" for
// `OpInput<Op>` (see above comments for definition of "scalar type").
//
// This exists to give us an interface for `numeric_limits<T>::lowest()` that is as easy as possible
// to use with `MinGood<Op, Limits>`.  That means it automatically applies to the scalar type, and
// that it stores the result behind a `::value()` interface.
//
template <typename Op>
struct MinPossibleImpl;
template <typename Op>
using MinPossible = typename MinPossibleImpl<Op>::type;

//
// `MaxPossible<Op>::value()` is the largest representable value in the "scalar type" for
// `OpInput<Op>` (see above comments for definition of "scalar type").
//
template <typename Op>
struct MaxPossibleImpl;
template <typename Op>
using MaxPossible = typename MaxPossibleImpl<Op>::type;

//
// `MinGood<Op>::value()` is a constexpr constant of the "scalar type" for `OpInput<Op>` that is the
// minimum value that does not overflow.
//
// If no input is safe, then `MinGood` is greater than `MaxGood`.
//
template <typename Op, typename Limits>
struct MinGoodImpl;
template <typename Op, typename Limits = void>
using MinGood = typename MinGoodImpl<Op, Limits>::type;

//
// `MaxGood<Op>::value()` is a constexpr constant of the "scalar type" for `OpInput<Op>` that is the
// maximum value that does not overflow.
//
// If no input is safe, then `MaxGood` is less than `MinGood`.
//
template <typename Op, typename Limits = void>
struct MaxGoodImpl;
template <typename Op, typename Limits = void>
using MaxGood = typename MaxGoodImpl<Op, Limits>::type;

//
// `CanOverflowBelow<Op>::value` is `true` if there is any value in `OpInput<Op>` that can cause the
// operation to exceed its bounds.
//
template <typename Op>
struct CanOverflowBelow;

//
// `CanOverflowAbove<Op>::value` is `true` if there is any value in `OpInput<Op>` that can cause the
// operation to exceed its bounds.
//
template <typename Op>
struct CanOverflowAbove;

// `MinValueChecker<Op>::is_too_small(x)` checks whether the value `x` is small enough to overflow
// the bounds of the operation.
template <typename Op>
struct MinValueChecker;

// `MaxValueChecker<Op>::is_too_large(x)` checks whether the value `x` is large enough to overflow
// the bounds of the operation.
template <typename Op>
struct MaxValueChecker;

// `would_value_overflow<Op>(x)` checks whether the value `x` would exceed the bounds of the
// operation at any stage.
template <typename Op>
AU_DEVICE_FUNC constexpr bool would_value_overflow(const OpInput<Op> &x) {
    return MinValueChecker<Op>::is_too_small(x) || MaxValueChecker<Op>::is_too_large(x);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// IMPLEMENTATION DETAILS
////////////////////////////////////////////////////////////////////////////////////////////////////

// General note:
//
// The implementation strategy will be to decompose to increasingly specific cases, using
// `std::conditional` constructs that are _at most one layer deep_.  This should keep every
// individual piece as easy to understand as possible, although it does mean we'll tend to be
// navigating many layers deep from the top-level API to the ultimate implementation.
//
// It's easier to navigate these helpers if we put a shorthand comment at the top of each.  Here's
// the key:
//
// (A) = arithmetic (integral or floating point)
// (F) = floating point
// (I) = integral (signed or unsigned)
// (N) = non-arithmetic
// (S) = signed integral
// (U) = unsigned integral
// (X) = any type

////////////////////////////////////////////////////////////////////////////////////////////////////
// Predicate helpers

//
// `IsDefinitelyBounded<T>::value` is `true` if `T` is known to have specific min/max values.
//
template <typename T>
using IsDefinitelyBounded =
    stdx::conjunction<stdx::bool_constant<(std::numeric_limits<T>::is_specialized)>,
                      stdx::bool_constant<(std::numeric_limits<T>::is_bounded)>>;

//
// `IsDefinitelyUnsigned<T>::value` is `true` if `T` is known to be an unsigned type.
//
template <typename T>
using IsDefinitelyUnsigned =
    stdx::conjunction<stdx::bool_constant<std::numeric_limits<T>::is_specialized>,
                      stdx::bool_constant<!std::numeric_limits<T>::is_signed>>;

//
// `IsAbsProbablyBiggerThanOne<T, M>::value` is `true` if `Abs<M>` is bigger than 1.
//
template <typename T, typename M, MagRepresentationOutcome Outcome>
struct IsAbsProbablyBiggerThanOneHelper : std::false_type {};

template <typename T, typename M>
struct IsAbsProbablyBiggerThanOneHelper<T, M, MagRepresentationOutcome::kOk>
    : stdx::bool_constant<(get_value<T>(Abs<M>{}) >= T{1})> {};

template <typename T, typename M>
struct IsAbsProbablyBiggerThanOneHelper<T, M, MagRepresentationOutcome::kErrCannotFit>
    : std::true_type {};

template <typename T, typename M>
struct IsAbsProbablyBiggerThanOne
    : IsAbsProbablyBiggerThanOneHelper<T, M, get_value_result<T>(Abs<M>{}).outcome> {};

// `UpperLimit<T, Limits>::value()` returns `Limits::upper()` (assumed to be of type `T`), unless
// `Limits` is `void`, in which case it means "no limit" and we return the highest possible value.
template <typename T, typename Limits>
struct UpperLimit {
    static constexpr T value() { return Limits::upper(); }
};
template <typename T>
struct UpperLimit<T, void> {
    static constexpr T value() { return std::numeric_limits<T>::max(); }
};

// `LowerLimit<T, Limits>::value()` returns `Limits::lower()` (assumed to be of type `T`), unless
// `Limits` is `void`, in which case it means "no limit" and we return the lowest possible value.
template <typename T, typename Limits>
struct LowerLimit {
    static constexpr T value() { return Limits::lower(); }
};
template <typename T>
struct LowerLimit<T, void> {
    static constexpr T value() { return std::numeric_limits<T>::lowest(); }
};

// `LimitsFor<Op, Limits>` produces a type which can be the `Limits` argument for some other op.
template <typename Op, typename Limits>
struct LimitsFor {
    static constexpr RealPart<OpInput<Op>> lower() { return MinGood<Op, Limits>::value(); }
    static constexpr RealPart<OpInput<Op>> upper() { return MaxGood<Op, Limits>::value(); }
};

// Inherit from this struct to produce a compiler error in case we try to use a combination of types
// that isn't yet supported.
template <typename T>
struct OverflowBoundaryNotYetImplemented {
    struct NotYetImplemented {};
    static_assert(std::is_same<T, NotYetImplemented>::value,
                  "Overflow boundary not yet implemented for this type.");
};

// A type whose `::value()` function returns the higher of `std::numeric_limits<T>::lowest()`, or
// `LowerLimit<U, ULimit>` expressed in `T`.  Assumes that `U` is more expansive than `T`, so that
// we can cast everything to `U` to do the comparisons.
template <typename T, typename U, typename ULimit>
struct ValueOfSourceLowestUnlessDestLimitIsHigher {
    static constexpr T value() {
        constexpr auto LOWEST_T_IN_U = static_cast<U>(std::numeric_limits<T>::lowest());
        constexpr auto U_LIMIT = LowerLimit<U, ULimit>::value();
        return (LOWEST_T_IN_U <= U_LIMIT) ? static_cast<T>(U_LIMIT)
                                          : std::numeric_limits<T>::lowest();
    }
};

// A type whose `::value()` function returns the lower of `std::numeric_limits<T>::max()`, or
// `UpperLimit<U, ULimit>` expressed in `T`.  Assumes that `U` is more expansive than `T`, so that
// we can cast everything to `U` to do the comparisons.
template <typename T, typename U, typename ULimit>
struct ValueOfSourceHighestUnlessDestLimitIsLower {
    static constexpr T value() {
        constexpr auto HIGHEST_T_IN_U = static_cast<U>(std::numeric_limits<T>::max());
        constexpr auto U_LIMIT = UpperLimit<U, ULimit>::value();
        return (HIGHEST_T_IN_U >= U_LIMIT) ? static_cast<T>(U_LIMIT)
                                           : std::numeric_limits<T>::max();
    }
};

// A type whose `::value()` function returns the lowest value of `U`, expressed in `T`.
template <typename T, typename U = T, typename ULimit = void>
struct ValueOfLowestInDestination {
    static constexpr T value() { return static_cast<T>(LowerLimit<U, ULimit>::value()); }

    static_assert(static_cast<U>(value()) == LowerLimit<U, ULimit>::value(),
                  "This utility assumes lossless round trips");
};

// A type whose `::value()` function returns the highest value of `U`, expressed in `T`.
template <typename T, typename U = T, typename ULimit = void>
struct ValueOfHighestInDestination {
    static constexpr T value() { return static_cast<T>(UpperLimit<U, ULimit>::value()); }

    static_assert(static_cast<U>(value()) == UpperLimit<U, ULimit>::value(),
                  "This utility assumes lossless round trips");
};

// A type whose `::value()` function is capped at the highest value in `Float` (assumed to be a
// floating point type) that can be cast to `Int` (assumed to be an integral type).  We need to be
// really careful in how we express this, because max int values tend not to be nice powers of 2.
// Therefore, even though we can cast the `Int` max to `Float` successfully, casting back to `Int`
// will produce a compile time error because the closest representable integer in `Float` is
// slightly _higher_ than that max.
//
// On the implementation side, keep in mind that our library supports C++14, and most common
// floating point utilities (such as `std::nextafter`) are not `constexpr` compatible in C++14.
// Therefore, we need to use alternative strategies to explore the floating point type.  These are
// always evaluated at compile time, so we are not especially concerned about the efficiency: it
// should have no runtime effect at all, and we expect even the compile time impact --- which we
// measure regularly as we land commits --- to be too small to measure.
template <typename Float, typename Int, typename IntLimit>
struct ValueOfMaxFloatNotExceedingMaxInt {
    // The `Float` value where all mantissa bits are set to `1`, and the exponent is `0`.
    static constexpr Float max_mantissa() {
        constexpr Float ONE = Float{1};
        Float x = ONE;
        Float last = x;
        while (x + ONE > x) {
            last = x;
            x += x + ONE;
        }
        return last;
    }

    // Function to do the actual computation of the value.
    static constexpr Float compute_value() {
        constexpr Float LIMIT = static_cast<Float>(std::numeric_limits<Int>::max());
        constexpr Float MAX_MANTISSA = max_mantissa();

        return (LIMIT <= MAX_MANTISSA) ? LIMIT : double_first_until_second(MAX_MANTISSA, LIMIT);
    }

    static constexpr Float double_first_until_second(Float x, Float limit) {
        while (x + x < limit) {
            x += x;
        }
        return x;
    }

    // `value()` implementation simply computes the result _once_ (caching it), and then returns it.
    static constexpr Float value() {
        constexpr Float FLOAT_LIMIT = compute_value();
        constexpr Float EXPLICIT_LIMIT = static_cast<Float>(UpperLimit<Int, IntLimit>::value());
        constexpr Float RESULT = (FLOAT_LIMIT <= EXPLICIT_LIMIT) ? FLOAT_LIMIT : EXPLICIT_LIMIT;
        return RESULT;
    }
};

constexpr bool is_ok_or_err_cannot_fit(MagRepresentationOutcome outcome) {
    return outcome == MagRepresentationOutcome::kOk ||
           outcome == MagRepresentationOutcome::kErrCannotFit;
}

template <typename T, typename M>
struct IsCompatibleApartFromMaybeOverflow
    : stdx::bool_constant<is_ok_or_err_cannot_fit(get_value_result<T>(M{}).outcome)> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `Bound<T>`: one end of the range of safe inputs, before it is fitted into `T`.
//
// For each op, we compute the ideal lower and upper bounds of the inputs whose output is within the
// limits.  An ideal bound need not be a value of `T`: it can be below the lowest value of `T`, or
// above the highest.  `Bound<T>` records which of these is the case, and holds the value when it is
// in range.
//
// `MinGood` and `MaxGood` come from the pair of bounds as follows:
//
// - A lower bound below the range of `T` makes `MinGood` the lowest value of `T`.
// - An upper bound above the range of `T` makes `MaxGood` the highest value of `T`.
// - If no value of `T` lies between the bounds, then there is no safe input.  This happens if the
//   lower bound is above the range, if the upper bound is below it, or if the lower bound is
//   greater than the upper bound.  We represent it by making `MinGood` the highest value of `T`,
//   and `MaxGood` the lowest.
//
// In general, _any_ result with `MinGood > MaxGood` means "no safe input": every input fails the
// overflow checks.

enum class BoundPlacement { kBelowRange, kInRange, kAboveRange };

template <typename T>
struct Bound {
    BoundPlacement placement;

    // Meaningful only when `placement` is `kInRange`.
    T value;
};

template <typename T>
constexpr Bound<T> bound_in_range(T value) {
    return Bound<T>{BoundPlacement::kInRange, value};
}

template <typename T>
constexpr Bound<T> bound_below_range() {
    return Bound<T>{BoundPlacement::kBelowRange, T{0}};
}

template <typename T>
constexpr Bound<T> bound_above_range() {
    return Bound<T>{BoundPlacement::kAboveRange, T{0}};
}

template <typename T>
constexpr bool is_in_range(const Bound<T> &b) {
    return b.placement == BoundPlacement::kInRange;
}

template <typename T>
constexpr bool bounds_enclose_nothing(const Bound<T> &lower, const Bound<T> &upper) {
    return (lower.placement == BoundPlacement::kAboveRange) ||
           (upper.placement == BoundPlacement::kBelowRange) ||
           (is_in_range(lower) && is_in_range(upper) && Less{}(upper.value, lower.value));
}

// A type whose `::value()` is `MinGood`, given `Bounds`: a type with static constexpr functions
// `lower()` and `upper()`, which each return a `Bound<T>`.
template <typename T, typename Bounds>
struct MinGoodFromBounds {
    static constexpr T value() {
        constexpr Bound<T> LOWER = Bounds::lower();
        constexpr Bound<T> UPPER = Bounds::upper();
        return bounds_enclose_nothing(LOWER, UPPER)               ? std::numeric_limits<T>::max()
               : (LOWER.placement == BoundPlacement::kBelowRange) ? std::numeric_limits<T>::lowest()
                                                                  : LOWER.value;
    }
};

// A type whose `::value()` is `MaxGood`, given `Bounds` (see `MinGoodFromBounds` above).
template <typename T, typename Bounds>
struct MaxGoodFromBounds {
    static constexpr T value() {
        constexpr Bound<T> LOWER = Bounds::lower();
        constexpr Bound<T> UPPER = Bounds::upper();
        return bounds_enclose_nothing(LOWER, UPPER)               ? std::numeric_limits<T>::lowest()
               : (UPPER.placement == BoundPlacement::kAboveRange) ? std::numeric_limits<T>::max()
                                                                  : UPPER.value;
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Arithmetic helpers for computing bounds.

// The ideal bound for `-x`.  For a signed integral type, the lowest value has no negation in range.
// For an unsigned type, every nonzero value has a negation below the range.
template <typename T>
constexpr Bound<T> negate(T x, IfSigned) {
    return Less{}(x, -std::numeric_limits<T>::max()) ? bound_above_range<T>()
                                                     : bound_in_range(static_cast<T>(-x));
}
template <typename T>
constexpr Bound<T> negate(T x, IfUnsigned) {
    return (x == T{0}) ? bound_in_range(T{0}) : bound_below_range<T>();
}
template <typename T>
constexpr Bound<T> negate(T x) {
    return negate(x, SignednessTag<T>{});
}

//
// `a / d`, rounded toward negative infinity (`divide_rounding_down`) or positive infinity
// (`divide_rounding_up`), as an ideal bound.  The divisor `d` must not be 0.
//

// For integral types, the only quotient out of range is the lowest value of a signed type, divided
// by -1.  For any other type, division is taken to be exact.
template <typename T>
constexpr bool is_minus_one(T x) {
    return Less{}(x, T{0}) && (x + T{1} == T{0});
}
template <typename T>
constexpr bool is_quotient_above_range(T a, T d) {
    return is_minus_one(d) && (a == std::numeric_limits<T>::lowest());
}

// Integer division truncates toward zero.  So when `a / d` is not an integer, truncating rounds it
// up if it is negative (that is, if `a` and `d` have opposite signs), and down if it is positive.
//
// These require that `a / d` is in range (see `is_quotient_above_range`).
template <typename T>
constexpr bool does_truncation_round_up(T a, T d) {
    return (a % d != T{0}) && (Less{}(a, T{0}) != Less{}(d, T{0}));
}
template <typename T>
constexpr bool does_truncation_round_down(T a, T d) {
    return (a % d != T{0}) && (Less{}(a, T{0}) == Less{}(d, T{0}));
}

template <typename T>
constexpr Bound<T> divide_rounding_down(T a, T d, IfIntegral) {
    return is_quotient_above_range(a, d)
               ? bound_above_range<T>()
               : bound_in_range(static_cast<T>(a / d - T{does_truncation_round_up(a, d)}));
}
template <typename T>
constexpr Bound<T> divide_rounding_down(T a, T d, IfNotIntegral) {
    return bound_in_range(static_cast<T>(a / d));
}
template <typename T>
constexpr Bound<T> divide_rounding_down(T a, T d) {
    return divide_rounding_down(a, d, IntegralityTag<T>{});
}

template <typename T>
constexpr Bound<T> divide_rounding_up(T a, T d, IfIntegral) {
    return is_quotient_above_range(a, d)
               ? bound_above_range<T>()
               : bound_in_range(static_cast<T>(a / d + T{does_truncation_round_down(a, d)}));
}
template <typename T>
constexpr Bound<T> divide_rounding_up(T a, T d, IfNotIntegral) {
    return bound_in_range(static_cast<T>(a / d));
}
template <typename T>
constexpr Bound<T> divide_rounding_up(T a, T d) {
    return divide_rounding_up(a, d, IntegralityTag<T>{});
}

// `MultiplyValueBy<Outcome>::bound(x, k)` is `x * k`, as an ideal bound.  Here, `k` is the value
// of a positive magnitude that is at least 1, as represented in `T`, and `Outcome` says how that
// representation went.  Only two outcomes are supported: the magnitude fits in `T` (`kOk`), or it
// is too big (`kErrCannotFit`).  Any other outcome (e.g., a non-integer magnitude, when `T` is
// integral) is a compile time error.
template <MagRepresentationOutcome Outcome>
struct MultiplyValueBy {
    static_assert(is_ok_or_err_cannot_fit(Outcome),
                  "Internal library error: factor must be representable in T, unless too big");
};

template <>
struct MultiplyValueBy<MagRepresentationOutcome::kOk> {
    template <typename T>
    static constexpr Bound<T> bound(T x, T k) {
        return Greater{}(x, std::numeric_limits<T>::max() / k) ? bound_above_range<T>()
               : Less{}(x, std::numeric_limits<T>::lowest() / k)
                   ? bound_below_range<T>()
                   : bound_in_range(static_cast<T>(x * k));
    }
};

// The magnitude is too big to fit in `T` (so `k` is meaningless): every nonzero `x` leaves the
// range.
template <>
struct MultiplyValueBy<MagRepresentationOutcome::kErrCannotFit> {
    template <typename T>
    static constexpr Bound<T> bound(T x, T) {
        return Greater{}(x, T{0}) ? bound_above_range<T>()
               : Less{}(x, T{0})  ? bound_below_range<T>()
                                  : bound_in_range(T{0});
    }
};

// `b * k`, as an ideal bound.  See `MultiplyValueBy` for the meaning of `Outcome` and `k`.
template <MagRepresentationOutcome Outcome, typename T>
constexpr Bound<T> multiply_bound_by(const Bound<T> &b, T k) {
    return is_in_range(b) ? MultiplyValueBy<Outcome>::bound(b.value, k) : b;
}

// `b * K`, as an ideal bound, for a positive magnitude `K` that is at least 1.
template <typename T, typename K>
constexpr Bound<T> multiply_bound_by_mag(const Bound<T> &b, K) {
    constexpr auto K_RESULT = get_value_result<T>(K{});
    return multiply_bound_by<K_RESULT.outcome>(b, K_RESULT.value);
}

// `QuotientBounds<Outcome>` finds the inputs `x` whose quotient `x / K` is within a bound `q`,
// where `K` is a positive integer magnitude, and `/` is the division `DivideTypeByInteger`
// performs. `Outcome` says how representing `K` in `T` went.  The functions take `k`, its value in
// `T`.
//
// - `lowest_input_with_quotient_at_least(q, k)` is a lower bound on `x` such that `x / K >= q`.
// - `highest_input_with_quotient_at_most(q, k)` is an upper bound on `x` such that `x / K <= q`.
//
// Only two outcomes are supported: `K` fits in `T` (`kOk`), or it is too big (`kErrCannotFit`).
template <MagRepresentationOutcome Outcome>
struct QuotientBounds {
    static_assert(is_ok_or_err_cannot_fit(Outcome),
                  "Internal library error: divisor must be representable in T, unless too big");
};

// Integer division truncates toward zero.  So if `q` is not positive, the inputs that produce `q`
// reach down to `q * k - (k - 1)`, not just `q * k`.  (For example, `-13 / 7 == -1`.)  If `q` is
// positive, `q * k` is already the lowest of them, so there is nothing to widen.
//
// `product` is the bound `q * k`.  Since `k` is positive, `product` has the same sign as `q`.
template <typename T>
constexpr Bound<T> widen_lower_bound_for_truncation(const Bound<T> &product, T k, IfIntegral) {
    return (!is_in_range(product) || Greater{}(product.value, T{0})) ? product
           : Less{}(product.value, static_cast<T>(std::numeric_limits<T>::lowest() + (k - T{1})))
               ? bound_below_range<T>()
               : bound_in_range(static_cast<T>(product.value - (k - T{1})));
}
template <typename T>
constexpr Bound<T> widen_lower_bound_for_truncation(const Bound<T> &product, T, IfNotIntegral) {
    return product;
}

// The mirror image of `widen_lower_bound_for_truncation`: if `q` is not negative, the inputs that
// produce `q` reach up to `q * k + (k - 1)`.
template <typename T>
constexpr Bound<T> widen_upper_bound_for_truncation(const Bound<T> &product, T k, IfIntegral) {
    return (!is_in_range(product) || Less{}(product.value, T{0})) ? product
           : Greater{}(product.value, static_cast<T>(std::numeric_limits<T>::max() - (k - T{1})))
               ? bound_above_range<T>()
               : bound_in_range(static_cast<T>(product.value + (k - T{1})));
}
template <typename T>
constexpr Bound<T> widen_upper_bound_for_truncation(const Bound<T> &product, T, IfNotIntegral) {
    return product;
}

// For integral types, `x / K` truncates toward zero, so we widen the bound `q * K` to include every
// input whose quotient is `q` (see `widen_lower_bound_for_truncation`).  For other types, division
// is taken to be exact, and `q * K` is the bound.
template <>
struct QuotientBounds<MagRepresentationOutcome::kOk> {
    template <typename T>
    static constexpr Bound<T> lowest_input_with_quotient_at_least(const Bound<T> &q, T k) {
        return widen_lower_bound_for_truncation(
            multiply_bound_by<MagRepresentationOutcome::kOk>(q, k), k, IntegralityTag<T>{});
    }

    template <typename T>
    static constexpr Bound<T> highest_input_with_quotient_at_most(const Bound<T> &q, T k) {
        return widen_upper_bound_for_truncation(
            multiply_bound_by<MagRepresentationOutcome::kOk>(q, k), k, IntegralityTag<T>{});
    }
};

// If `K` is too big to fit in `T`, then the quotient is always 0.  So either every input is safe,
// or none is, depending on whether 0 is within the bound `q`.
template <>
struct QuotientBounds<MagRepresentationOutcome::kErrCannotFit> {
    template <typename T>
    static constexpr Bound<T> lowest_input_with_quotient_at_least(const Bound<T> &q, T) {
        return (q.placement == BoundPlacement::kBelowRange ||
                (is_in_range(q) && !Greater{}(q.value, T{0})))
                   ? bound_below_range<T>()
                   : bound_above_range<T>();
    }

    template <typename T>
    static constexpr Bound<T> highest_input_with_quotient_at_most(const Bound<T> &q, T) {
        return (q.placement == BoundPlacement::kAboveRange ||
                (is_in_range(q) && !Less{}(q.value, T{0})))
                   ? bound_above_range<T>()
                   : bound_below_range<T>();
    }
};

// A lower bound on `x` such that `x / K >= q`, for a positive integer magnitude `K`.  (See
// `QuotientBounds` for details.)
template <typename T, typename K>
constexpr Bound<T> lowest_input_with_quotient_at_least(const Bound<T> &q, K) {
    static_assert(IsPositive<K>::value, "Internal library error: divisor must be positive");
    constexpr auto K_RESULT = get_value_result<T>(K{});
    return QuotientBounds<K_RESULT.outcome>::lowest_input_with_quotient_at_least(q, K_RESULT.value);
}

// An upper bound on `x` such that `x / K <= q`, for a positive integer magnitude `K`.  (See
// `QuotientBounds` for details.)
template <typename T, typename K>
constexpr Bound<T> highest_input_with_quotient_at_most(const Bound<T> &q, K) {
    static_assert(IsPositive<K>::value, "Internal library error: divisor must be positive");
    constexpr auto K_RESULT = get_value_result<T>(K{});
    return QuotientBounds<K_RESULT.outcome>::highest_input_with_quotient_at_most(q, K_RESULT.value);
}

// The limits on an op's output, as a pair of bounds (see `MinGoodFromBounds`).
template <typename T, typename Limits>
struct LimitsAsBounds {
    static constexpr Bound<T> lower() { return bound_in_range(LowerLimit<T, Limits>::value()); }
    static constexpr Bound<T> upper() { return bound_in_range(UpperLimit<T, Limits>::value()); }
};

// The bounds on `y` such that `-y` is within the limits: that is, the negated limits, swapped.
template <typename T, typename Limits>
struct NegatedLimitsAsBounds {
    static constexpr Bound<T> lower() { return negate(UpperLimit<T, Limits>::value()); }
    static constexpr Bound<T> upper() { return negate(LowerLimit<T, Limits>::value()); }
};

// Whether `x` is within the limits.
template <typename Limits, typename T>
constexpr bool limits_contain(T x) {
    return !Less{}(x, LowerLimit<T, Limits>::value()) &&
           !Greater{}(x, UpperLimit<T, Limits>::value());
}

// The bounds for an op whose only possible safe input is 0: it is safe if 0 is within the limits,
// and otherwise no input is safe.
template <typename T, typename Limits>
struct BoundsAllowingOnlyZero {
    static constexpr Bound<T> lower() {
        return limits_contain<Limits>(T{0}) ? bound_in_range(T{0}) : bound_above_range<T>();
    }
    static constexpr Bound<T> upper() {
        return limits_contain<Limits>(T{0}) ? bound_in_range(T{0}) : bound_below_range<T>();
    }
};

// The value of `T` just above (`next_value_up`) or just below (`next_value_down`) `x`, for a
// floating point `x` that has such a neighbour.  (C++14 has no `constexpr` version of
// `std::nextafter`.)
//
// We find the smallest power of two, `step`, such that moving `x` by `step` changes it.  Let `gap`
// be the distance to the neighbour (also a power of two).  Any `step` below `gap / 2` rounds back
// to `x`.  A `step` of `gap / 2` is a tie: it rounds either to `x` or to the neighbour.  A `step`
// of `gap` lands exactly on the neighbour.  So the first `step` that changes `x` always gives the
// neighbour.
//
// We start from the smallest positive value, and double.  The search takes at most a couple of
// thousand steps (for `double`), and only runs when a limit falls between two values of `T`.
template <typename T>
constexpr T next_value_up(T x) {
    T step = std::numeric_limits<T>::denorm_min();
    while (x + step == x) {
        step += step;
    }
    return x + step;
}
template <typename T>
constexpr T next_value_down(T x) {
    T step = std::numeric_limits<T>::denorm_min();
    while (x - step == x) {
        step += step;
    }
    return x - step;
}

//
// `FitIntoType<T, U>` brings a limit `x`, which is a value of `U`, into the type `T`, rounding
// inward:
//
// - `lowest_at_least(x)` is the ideal bound for the smallest value of `T` that is at least `x`.
// - `highest_at_most(x)` is the ideal bound for the largest value of `T` that is at most `x`.
//
// Both `T` and `U` must be arithmetic, so "not integral" means floating point.  In the comments, we
// write `T <- U`: for example, `(F) <- (I)` brings an integral value into a floating point type.
//
template <typename T,
          typename U,
          typename TIntegrality = IntegralityTag<T>,
          typename UIntegrality = IntegralityTag<U>>
struct FitIntoType;

// (I) <- (I)
//
// Every value of `T` is an integer, so a value of `U` in the range of `T` is also a value of `T`.
template <typename T, typename U>
struct FitIntoType<T, U, IfIntegral, IfIntegral> {
    static constexpr Bound<T> fit(U x) {
        return Less{}(x, std::numeric_limits<T>::lowest())   ? bound_below_range<T>()
               : Greater{}(x, std::numeric_limits<T>::max()) ? bound_above_range<T>()
                                                             : bound_in_range(static_cast<T>(x));
    }
    static constexpr Bound<T> lowest_at_least(U x) { return fit(x); }
    static constexpr Bound<T> highest_at_most(U x) { return fit(x); }
};

// (F) <- (F)
//
// When `T` is narrower than `U`, a value of `U` in the range of `T` can fall between two values of
// `T`.  Casting it rounds to the nearest of these, so we step to the other one if this rounded the
// wrong way.  (Comparing values of `T` and `U` with the built-in operators is exact, because the
// narrower type converts to the wider one, which never rounds.)
template <typename T, typename U>
struct FitIntoType<T, U, IfNotIntegral, IfNotIntegral> {
    static constexpr Bound<T> lowest_at_least(U x) {
        return x < std::numeric_limits<T>::lowest() ? bound_below_range<T>()
               : x > std::numeric_limits<T>::max()  ? bound_above_range<T>()
               : static_cast<T>(x) < x ? bound_in_range(next_value_up(static_cast<T>(x)))
                                       : bound_in_range(static_cast<T>(x));
    }
    static constexpr Bound<T> highest_at_most(U x) {
        return x < std::numeric_limits<T>::lowest() ? bound_below_range<T>()
               : x > std::numeric_limits<T>::max()  ? bound_above_range<T>()
               : static_cast<T>(x) > x ? bound_in_range(next_value_down(static_cast<T>(x)))
                                       : bound_in_range(static_cast<T>(x));
    }
};

// (F) <- (I)
//
// Every integer is within the range of a floating point type, but not every integer is a value of
// it.  As for `(F) <- (F)`, we cast, and then step to the neighbouring value if we rounded the
// wrong way.  But here, comparing the values exactly takes more care.
template <typename T, typename U>
struct FitIntoType<T, U, IfNotIntegral, IfIntegral> {
    // One more than the highest value of `U`.  This is a power of two, so it is exact in `T`.
    static constexpr T one_past_max_of_u() {
        return static_cast<T>(std::numeric_limits<U>::max() / 2 + 1) * T{2};
    }

    // The sign of `(f - x)`, computed exactly, when `f` is the value of `T` nearest to `x`.
    //
    // Since `f` is nearest to `x`, it can't be below the lowest value of `U` (which is 0 or a power
    // of two, so it's exact in `T`).  If it is below `one_past_max_of_u()`, then it is a value of
    // `U`, and we can compare in `U`.  Otherwise, it is above every value of `U`.
    static constexpr int compare(T f, U x) {
        return !(f < one_past_max_of_u())        ? 1
               : Less{}(static_cast<U>(f), x)    ? -1
               : Greater{}(static_cast<U>(f), x) ? 1
                                                 : 0;
    }

    static constexpr Bound<T> lowest_at_least(U x) {
        return bound_in_range((compare(static_cast<T>(x), x) < 0) ? next_value_up(static_cast<T>(x))
                                                                  : static_cast<T>(x));
    }
    static constexpr Bound<T> highest_at_most(U x) {
        return bound_in_range((compare(static_cast<T>(x), x) > 0)
                                  ? next_value_down(static_cast<T>(x))
                                  : static_cast<T>(x));
    }
};

// (I) <- (F)
//
// We first check whether `x` is outside the range of `T`.  If not, then casting `x` to `T`
// truncates toward zero, and we adjust by 1 if this rounded the wrong way.
//
// Casting the truncated value back to `U` is exact.  If `x` is at least `2^D` in size (where `D` is
// the number of digits in `U`), then `x` is already an integer.  Otherwise, the truncated value is
// an integer smaller than `2^D`, which `U` can represent.
template <typename T, typename U>
struct FitIntoType<T, U, IfIntegral, IfNotIntegral> {
    // The lowest value of `T` is 0 or a (negative) power of two, so it is exact in `U`.
    static constexpr U lowest_of_t() { return static_cast<U>(std::numeric_limits<T>::lowest()); }

    // One more than the highest value of `T`.  This is a power of two, so it is exact in `U`.
    static constexpr U one_past_max_of_t() {
        return static_cast<U>(std::numeric_limits<T>::max() / 2 + 1) * U{2};
    }

    static constexpr bool is_below_range(U x) { return x < lowest_of_t(); }
    static constexpr bool is_above_range(U x) { return !(x < one_past_max_of_t()); }

    // Requires `x` to be within the range of `T`.
    static constexpr T truncated(U x) { return static_cast<T>(x); }

    static constexpr Bound<T> lowest_at_least(U x) {
        return is_below_range(x)                     ? bound_below_range<T>()
               : is_above_range(x)                   ? bound_above_range<T>()
               : !(static_cast<U>(truncated(x)) < x) ? bound_in_range(truncated(x))
               // Truncation rounded down.  If it was already at the top of the range, then no value
               // of `T` is big enough.
               : (truncated(x) == std::numeric_limits<T>::max())
                   ? bound_above_range<T>()
                   : bound_in_range(static_cast<T>(truncated(x) + T{1}));
    }

    static constexpr Bound<T> highest_at_most(U x) {
        return is_below_range(x)   ? bound_below_range<T>()
               : is_above_range(x) ? bound_above_range<T>()
               // Truncation rounded up.  This can't happen at the bottom of the range, because `x`
               // is at least the lowest value of `T`.
               : (static_cast<U>(truncated(x)) > x)
                   ? bound_in_range(static_cast<T>(truncated(x) - T{1}))
                   : bound_in_range(truncated(x));
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MinPossible<Op>` implementation.

// A "limit" of `void` means "no limit", so its `value()` is the lowest value of the type.
template <typename Op>
struct MinPossibleImpl : stdx::type_identity<LowerLimit<RealPart<OpInput<Op>>, void>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MaxPossible<Op>` implementation.

// A "limit" of `void` means "no limit", so its `value()` is the highest value of the type.
template <typename Op>
struct MaxPossibleImpl : stdx::type_identity<UpperLimit<RealPart<OpInput<Op>>, void>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `StaticCast<T, U>` implementation.

//
// `MinGood<StaticCast<T, U>>` implementation cluster.
//
// See comment above for meanings of (N), (X), (A), etc.
//

// (N) -> (X) (placeholder)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromNonArithmetic
    : OverflowBoundaryNotYetImplemented<StaticCast<T, U>> {};

// (A) -> (N) (placeholder)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromArithmeticToNonArithmetic
    : OverflowBoundaryNotYetImplemented<StaticCast<T, U>> {};

// (S) -> (S)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromSignedToSigned
    : std::conditional<sizeof(T) <= sizeof(U),
                       ValueOfSourceLowestUnlessDestLimitIsHigher<T, U, ULimit>,
                       ValueOfLowestInDestination<T, U, ULimit>> {};

// (S) -> (I)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromSignedToIntegral
    : std::conditional_t<std::is_unsigned<U>::value,
                         stdx::type_identity<ValueOfZero<T>>,
                         MinGoodImplForStaticCastFromSignedToSigned<T, U, ULimit>> {};

// (S) -> (A)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromSignedToArithmetic
    : std::conditional_t<
          std::is_floating_point<U>::value,
          stdx::type_identity<ValueOfSourceLowestUnlessDestLimitIsHigher<T, U, ULimit>>,
          MinGoodImplForStaticCastFromSignedToIntegral<T, U, ULimit>> {};

// (I) -> (A)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromIntegralToArithmetic
    : std::conditional_t<
          std::is_unsigned<T>::value,
          stdx::type_identity<ValueOfSourceLowestUnlessDestLimitIsHigher<T, U, ULimit>>,
          MinGoodImplForStaticCastFromSignedToArithmetic<T, U, ULimit>> {};

// (F) -> (F)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromFloatingPointToFloatingPoint
    : std::conditional<sizeof(T) <= sizeof(U),
                       ValueOfSourceLowestUnlessDestLimitIsHigher<T, U, ULimit>,
                       ValueOfLowestInDestination<T, U, ULimit>> {};

// (F) -> (A)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromFloatingPointToArithmetic
    : std::conditional_t<std::is_floating_point<U>::value,
                         MinGoodImplForStaticCastFromFloatingPointToFloatingPoint<T, U, ULimit>,
                         stdx::type_identity<ValueOfLowestInDestination<T, U, ULimit>>> {};

// (A) -> (A)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromArithmeticToArithmetic
    : std::conditional_t<std::is_integral<T>::value,
                         MinGoodImplForStaticCastFromIntegralToArithmetic<T, U, ULimit>,
                         MinGoodImplForStaticCastFromFloatingPointToArithmetic<T, U, ULimit>> {};

// (A) -> (X)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastFromArithmetic
    : std::conditional_t<std::is_arithmetic<U>::value,
                         MinGoodImplForStaticCastFromArithmeticToArithmetic<T, U, ULimit>,
                         MinGoodImplForStaticCastFromArithmeticToNonArithmetic<T, U, ULimit>> {};

// (X) -> (X)
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastUsingRealPart
    : std::conditional_t<
          std::is_arithmetic<RealPart<T>>::value,
          MinGoodImplForStaticCastFromArithmetic<RealPart<T>, RealPart<U>, ULimit>,
          MinGoodImplForStaticCastFromNonArithmetic<RealPart<T>, RealPart<U>, ULimit>> {};

template <typename T, typename U, typename ULimit>
struct MinGoodImpl<StaticCast<T, U>, ULimit> : MinGoodImplForStaticCastUsingRealPart<T, U, ULimit> {
};

//
// `MaxGood<StaticCast<T, U>>` implementation cluster.
//
// See comment above for meanings of (N), (X), (A), etc.
//

// (N) -> (X) (placeholder)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastFromNonArithmetic
    : OverflowBoundaryNotYetImplemented<StaticCast<T, U>> {};

// (A) -> (N) (placeholder)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastFromArithmeticToNonArithmetic
    : OverflowBoundaryNotYetImplemented<StaticCast<T, U>> {};

// (I) -> (I)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastFromIntegralToIntegral
    : std::conditional<(static_cast<std::common_type_t<T, U>>(std::numeric_limits<T>::max()) <=
                        static_cast<std::common_type_t<T, U>>(std::numeric_limits<U>::max())),
                       ValueOfSourceHighestUnlessDestLimitIsLower<T, U, ULimit>,
                       ValueOfHighestInDestination<T, U, ULimit>> {};

// (I) -> (A)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastFromIntegralToArithmetic
    : std::conditional_t<
          std::is_integral<U>::value,
          MaxGoodImplForStaticCastFromIntegralToIntegral<T, U, ULimit>,
          stdx::type_identity<ValueOfSourceHighestUnlessDestLimitIsLower<T, U, ULimit>>> {};

// (F) -> (F)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastFromFloatingPointToFloatingPoint
    : std::conditional<sizeof(T) <= sizeof(U),
                       ValueOfSourceHighestUnlessDestLimitIsLower<T, U, ULimit>,
                       ValueOfHighestInDestination<T, U, ULimit>> {};

// (F) -> (A)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastFromFloatingPointToArithmetic
    : std::conditional_t<std::is_floating_point<U>::value,
                         MaxGoodImplForStaticCastFromFloatingPointToFloatingPoint<T, U, ULimit>,
                         stdx::type_identity<ValueOfMaxFloatNotExceedingMaxInt<T, U, ULimit>>> {};

// (A) -> (A)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastFromArithmeticToArithmetic
    : std::conditional_t<std::is_integral<T>::value,
                         MaxGoodImplForStaticCastFromIntegralToArithmetic<T, U, ULimit>,
                         MaxGoodImplForStaticCastFromFloatingPointToArithmetic<T, U, ULimit>> {};

// (A) -> (X)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastFromArithmetic
    : std::conditional_t<std::is_arithmetic<U>::value,
                         MaxGoodImplForStaticCastFromArithmeticToArithmetic<T, U, ULimit>,
                         MaxGoodImplForStaticCastFromArithmeticToNonArithmetic<T, U, ULimit>> {};

// (X) -> (X)
template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastUsingRealPart
    : std::conditional_t<
          std::is_arithmetic<RealPart<T>>::value,
          MaxGoodImplForStaticCastFromArithmetic<RealPart<T>, RealPart<U>, ULimit>,
          MaxGoodImplForStaticCastFromNonArithmetic<RealPart<T>, RealPart<U>, ULimit>> {};

template <typename T, typename U, typename ULimit>
struct MaxGoodImpl<StaticCast<T, U>, ULimit> : MaxGoodImplForStaticCastUsingRealPart<T, U, ULimit> {
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `ImplicitConversion<T, U>` implementation.

//
// `MinGood<ImplicitConversion<T, U>>` implementation.
//
template <typename T, typename U, typename ULimit>
struct MinGoodImpl<ImplicitConversion<T, U>, ULimit> : MinGoodImpl<StaticCast<T, U>, ULimit> {};

//
// `MaxGood<ImplicitConversion<T, U>>` implementation.
//
template <typename T, typename U, typename ULimit>
struct MaxGoodImpl<ImplicitConversion<T, U>, ULimit> : MaxGoodImpl<StaticCast<T, U>, ULimit> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MultiplyTypeBy<T, M>` implementation.

// `true` if `T` is bounded, and `Abs<M>` is smaller than 1.  Then the bounds on `x` are the limits
// divided by `M`, which can be outside the range of `T`.  (In practice, this means `T` is floating
// point: no integral type can represent such an `M`.)
template <typename T, typename M>
using IsShrinkingFactorInBoundedType =
    stdx::conjunction<stdx::negation<IsAbsProbablyBiggerThanOne<T, M>>, IsDefinitelyBounded<T>>;

// Bounds for `x * M`, when `Abs<M>` is at least 1 (or `T` is unbounded), so that dividing the
// limits by `M` can't leave the range of `T`.  We divide the limits by `M` (whose value in `T` is
// `m`), rounding inward.  A negative `m` swaps the limits.
//
// This primary template handles the case where `M` is too big to fit in `T`: then only `x = 0` can
// produce a result in range.
template <typename T, typename M, typename Limits, MagRepresentationOutcome Outcome>
struct BoundsForMultiplyByDividingLimits : BoundsAllowingOnlyZero<T, Limits> {
    static_assert(Outcome == MagRepresentationOutcome::kErrCannotFit,
                  "Internal library error: factor must be representable in T, unless too big");
};

template <typename T, typename M, typename Limits>
struct BoundsForMultiplyByDividingLimits<T, M, Limits, MagRepresentationOutcome::kOk> {
    static constexpr T m() { return get_value<T>(M{}); }

    static constexpr Bound<T> lower() {
        return divide_rounding_up(
            IsPositive<M>::value ? LowerLimit<T, Limits>::value() : UpperLimit<T, Limits>::value(),
            m());
    }
    static constexpr Bound<T> upper() {
        return divide_rounding_down(
            IsPositive<M>::value ? UpperLimit<T, Limits>::value() : LowerLimit<T, Limits>::value(),
            m());
    }
};

// Bounds for `x * M`, when `Abs<M>` is less than 1 and `T` is bounded.  `x * M` is within the
// limits exactly when `x * Abs<M>` is within the limits (or, for negative `M`, the negated limits).
// We multiply those by the inverse of `Abs<M>`, noting when this leaves the range.
//
// (Negating the limits is exact here, unlike for `BoundsForMultiplyByDividingLimits`, because `T`
// is in practice floating point.)
template <typename T, typename M, typename Limits>
struct BoundsForMultiplyByMultiplyingLimitsByInverse {
    using LimitsOnProductWithAbs = std::conditional_t<IsPositive<M>::value,
                                                      LimitsAsBounds<T, Limits>,
                                                      NegatedLimitsAsBounds<T, Limits>>;

    static constexpr Bound<T> lower() {
        return multiply_bound_by_mag(LimitsOnProductWithAbs::lower(), MagInverse<Abs<M>>{});
    }
    static constexpr Bound<T> upper() {
        return multiply_bound_by_mag(LimitsOnProductWithAbs::upper(), MagInverse<Abs<M>>{});
    }
};

template <typename T, typename M, typename Limits>
struct BoundsForMultiplyCompatibleTypeBy
    : std::conditional_t<
          IsShrinkingFactorInBoundedType<T, M>::value,
          BoundsForMultiplyByMultiplyingLimitsByInverse<T, M, Limits>,
          BoundsForMultiplyByDividingLimits<T, M, Limits, get_value_result<T>(M{}).outcome>> {};

// If `M` cannot be represented in `T` (apart from being too big), we can't yet compute the bounds.
// As an extremely conservative placeholder, we treat 0 as the only safe input.
template <typename T, typename M, typename Limits>
struct BoundsForMultiplyTypeByAssumingSignedTypeOrPositiveFactor
    : std::conditional_t<IsCompatibleApartFromMaybeOverflow<T, M>::value,
                         BoundsForMultiplyCompatibleTypeBy<T, M, Limits>,
                         BoundsAllowingOnlyZero<T, Limits>> {};

// Multiplying an unsigned value by a negative factor makes every nonzero value negative, so only 0
// can be safe.
template <typename T, typename M, typename Limits>
struct BoundsForMultiplyTypeBy
    : std::conditional_t<
          stdx::conjunction<IsDefinitelyUnsigned<T>, stdx::negation<IsPositive<M>>>::value,
          BoundsAllowingOnlyZero<T, Limits>,
          BoundsForMultiplyTypeByAssumingSignedTypeOrPositiveFactor<T, M, Limits>> {};

template <typename T, typename M, typename Limits>
struct MinGoodImpl<MultiplyTypeBy<T, M>, Limits>
    : stdx::type_identity<
          MinGoodFromBounds<RealPart<T>, BoundsForMultiplyTypeBy<RealPart<T>, M, Limits>>> {};

template <typename T, typename M, typename Limits>
struct MaxGoodImpl<MultiplyTypeBy<T, M>, Limits>
    : stdx::type_identity<
          MaxGoodFromBounds<RealPart<T>, BoundsForMultiplyTypeBy<RealPart<T>, M, Limits>>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `DivideTypeByInteger<T, M>` implementation.

// Bounds on `x` such that `x / K` is within `QuotientRange` (a pair of bounds, as for
// `MinGoodFromBounds`), for a positive integer magnitude `K`.
template <typename T, typename K, typename QuotientRange>
struct BoundsForDivisionByPositiveInteger {
    static constexpr Bound<T> lower() {
        return lowest_input_with_quotient_at_least(QuotientRange::lower(), K{});
    }
    static constexpr Bound<T> upper() {
        return highest_input_with_quotient_at_most(QuotientRange::upper(), K{});
    }
};

// Bounds for `x / M`, when `M` fits in `T`, but `Abs<M>` does not.  (In practice, this means `T` is
// a signed integral type, and `M` is its lowest value.)  No other value of `T` is as far from 0 as
// `M`, so the quotient is 1 when `x` is `M`, and 0 otherwise.
//
// Each of the two quotients may or may not be within the limits, and that decides the safe inputs:
//
// - both:     every input
// - only 0:   every input above `M`
// - only 1:   only `M`
// - neither:  none
template <typename T, typename M, typename Limits>
struct BoundsForDivisionByIntegerWhoseAbsCannotFit {
    static constexpr T m() { return get_value<T>(M{}); }
    static constexpr bool is_zero_ok() { return limits_contain<Limits>(T{0}); }
    static constexpr bool is_one_ok() { return limits_contain<Limits>(T{1}); }

    static constexpr Bound<T> lower() {
        return is_one_ok()    ? (is_zero_ok() ? bound_below_range<T>() : bound_in_range(m()))
               : is_zero_ok() ? bound_in_range(static_cast<T>(m() + T{1}))
                              : bound_above_range<T>();
    }
    static constexpr Bound<T> upper() {
        return is_zero_ok()  ? bound_above_range<T>()
               : is_one_ok() ? bound_in_range(m())
                             : bound_below_range<T>();
    }
};

// Bounds for `x / M`, in every other case.  Dividing by a negative `M` is the same as dividing by
// `Abs<M>`, then negating, because integer division truncates toward zero.
template <typename T, typename M, typename Limits>
struct BoundsForDivisionViaAbs
    : BoundsForDivisionByPositiveInteger<T,
                                         Abs<M>,
                                         std::conditional_t<IsPositive<M>::value,
                                                            LimitsAsBounds<T, Limits>,
                                                            NegatedLimitsAsBounds<T, Limits>>> {};

template <typename T, typename M>
struct DoesIntegerFitButNotItsAbs
    : stdx::bool_constant<(get_value_result<T>(M{}).outcome == MagRepresentationOutcome::kOk) &&
                          (get_value_result<T>(Abs<M>{}).outcome ==
                           MagRepresentationOutcome::kErrCannotFit)> {};

// Bounds for `x / M`.
template <typename T, typename M, typename Limits>
struct BoundsForDivideTypeByInteger
    : std::conditional_t<DoesIntegerFitButNotItsAbs<T, M>::value,
                         BoundsForDivisionByIntegerWhoseAbsCannotFit<T, M, Limits>,
                         BoundsForDivisionViaAbs<T, M, Limits>> {};

template <typename T, typename M, typename Limits>
struct MinGoodImpl<DivideTypeByInteger<T, M>, Limits>
    : stdx::type_identity<
          MinGoodFromBounds<RealPart<T>, BoundsForDivideTypeByInteger<RealPart<T>, M, Limits>>> {};

template <typename T, typename M, typename Limits>
struct MaxGoodImpl<DivideTypeByInteger<T, M>, Limits>
    : stdx::type_identity<
          MaxGoodFromBounds<RealPart<T>, BoundsForDivideTypeByInteger<RealPart<T>, M, Limits>>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `OpSequence<Ops...>` implementation.

//
// `MinGood<OpSequence<Ops...>>` implementation cluster.
//

template <typename OnlyOp, typename Limits>
struct MinGoodImpl<OpSequenceImpl<OnlyOp>, Limits> : MinGoodImpl<OnlyOp, Limits> {};

template <typename Op1, typename Op2, typename... Ops, typename Limits>
struct MinGoodImpl<OpSequenceImpl<Op1, Op2, Ops...>, Limits>
    : MinGoodImpl<Op1, LimitsFor<OpSequenceImpl<Op2, Ops...>, Limits>> {
    static_assert(std::is_same<OpOutput<Op1>, OpInput<Op2>>::value,
                  "Output of each op in sequence must match input of next op");
};

//
// `MaxGood<OpSequence<Ops...>>` implementation cluster.
//

template <typename OnlyOp, typename Limits>
struct MaxGoodImpl<OpSequenceImpl<OnlyOp>, Limits> : MaxGoodImpl<OnlyOp, Limits> {};

template <typename Op1, typename Op2, typename... Ops, typename Limits>
struct MaxGoodImpl<OpSequenceImpl<Op1, Op2, Ops...>, Limits>
    : MaxGoodImpl<Op1, LimitsFor<OpSequenceImpl<Op2, Ops...>, Limits>> {
    static_assert(std::is_same<OpOutput<Op1>, OpInput<Op2>>::value,
                  "Output of each op in sequence must match input of next op");
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CanOverflowBelow<Op>` implementation.

template <typename Op>
struct CanOverflowBelow : stdx::bool_constant<(MinGood<Op>::value() > MinPossible<Op>::value())> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CanOverflowAbove<Op>` implementation.

template <typename Op>
struct CanOverflowAbove : stdx::bool_constant<(MaxGood<Op>::value() < MaxPossible<Op>::value())> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MinValueChecker<Op>` and `MaxValueChecker<Op>` implementation.

template <typename Op, bool IsOverflowPossible>
struct MinValueCheckerImpl {
    static AU_DEVICE_FUNC constexpr bool is_too_small(const OpInput<Op> &x) {
        return x < MinGood<Op>::value();
    }
};
template <typename Op>
struct MinValueCheckerImpl<Op, false> {
    static AU_DEVICE_FUNC constexpr bool is_too_small(const OpInput<Op> &) { return false; }
};
template <typename Op>
struct MinValueChecker : MinValueCheckerImpl<Op, CanOverflowBelow<Op>::value> {};

template <typename Op, bool IsOverflowPossible>
struct MaxValueCheckerImpl {
    static AU_DEVICE_FUNC constexpr bool is_too_large(const OpInput<Op> &x) {
        return x > MaxGood<Op>::value();
    }
};
template <typename Op>
struct MaxValueCheckerImpl<Op, false> {
    static AU_DEVICE_FUNC constexpr bool is_too_large(const OpInput<Op> &) { return false; }
};
template <typename Op>
struct MaxValueChecker : MaxValueCheckerImpl<Op, CanOverflowAbove<Op>::value> {};

}  // namespace auimpl
}  // namespace au

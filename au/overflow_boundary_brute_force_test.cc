// Copyright 2026 Aurora Operations, Inc.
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

#include <algorithm>
#include <cstdint>
#include <limits>
#include <set>
#include <vector>

#include "au/overflow_boundary.hh"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

using ::testing::Eq;

namespace au {
namespace auimpl {

////////////////////////////////////////////////////////////////////////////////////////////////////
// Brute force checks.
//
// For integer types, we can check `would_value_overflow` against a reference that is too simple to
// share its bugs: compute the exact result of the op in `int64_t`, and see whether it is in range.
// We do this for every input of 8- and 16-bit types.  For 32-bit types, we check windows of inputs
// around the extremes, around zero, and around `MinGood` and `MaxGood`.  The set of safe inputs is
// an interval for every op we test, so if the boundaries are wrong, these windows will show it.
//
// The ops we care about must handle a "limits" argument.  This represents the range their output
// must land in, which can be narrower than the range of the output type.  Normally, limits come
// only from later ops in an `OpSequence`, so there's no _natural_ way to choose them freely in a
// test.  `ConstrainedOutput<Op, Limits>` lets us: it is a test-only op which is `Op`, except that
// its `MinGood` and `MaxGood` respect `Limits`.

template <typename Op, typename Limits>
struct ConstrainedOutput;
template <typename Op, typename Limits>
struct OpInputImpl<ConstrainedOutput<Op, Limits>> : stdx::type_identity<OpInput<Op>> {};
template <typename Op, typename Limits>
struct OpOutputImpl<ConstrainedOutput<Op, Limits>> : stdx::type_identity<OpOutput<Op>> {};
template <typename Op, typename Limits>
struct MinGoodImpl<ConstrainedOutput<Op, Limits>, void> : MinGoodImpl<Op, Limits> {};
template <typename Op, typename Limits>
struct MaxGoodImpl<ConstrainedOutput<Op, Limits>, void> : MaxGoodImpl<Op, Limits> {};

namespace {

template <typename T>
constexpr bool fits_in(int64_t y) {
    static_assert(std::is_integral<T>::value &&
                      std::numeric_limits<T>::digits <= std::numeric_limits<int64_t>::digits,
                  "Every value of T must be representable in int64_t");
    return y >= static_cast<int64_t>(std::numeric_limits<T>::lowest()) &&
           y <= static_cast<int64_t>(std::numeric_limits<T>::max());
}

// `ExactArithmetic<Op>::apply_to(x)` is the result of the arithmetic that `Op` performs on `x`,
// computed in `int64_t`, so that it can't overflow.
template <typename Op>
struct ExactArithmetic {
    static int64_t apply_to(int64_t x) { return WithInputType<int64_t, Op>::apply_to(x); }
};

// A cast does no arithmetic: it doesn't change the value, only the type.  (We can't use the cast
// itself here, because it would still produce its original destination type.)
template <typename T, typename U>
struct ExactArithmetic<StaticCast<T, U>> {
    static int64_t apply_to(int64_t x) { return x; }
};

// The outcome of applying an op (or a sequence of ops) to an input, without overflow.
struct ExactOutcome {
    int64_t value;

    // `false` if any op produced a value outside the range it allows.
    bool is_every_step_in_range;
};

// `ApplyExactly<Op>::to(x)` applies `Op` to `x`, and tracks whether any step left its output type.
template <typename Op>
struct ApplyExactly {
    static ExactOutcome to(int64_t x) {
        const auto value = ExactArithmetic<Op>::apply_to(x);
        return {value, fits_in<OpOutput<Op>>(value)};
    }
};

template <typename Op>
struct ApplyExactly<OpSequenceImpl<Op>> : ApplyExactly<Op> {};

template <typename Op, typename... Ops>
struct ApplyExactly<OpSequenceImpl<Op, Ops...>> {
    static ExactOutcome to(int64_t x) {
        const auto first = ApplyExactly<Op>::to(x);
        return first.is_every_step_in_range ? ApplyExactly<OpSequenceImpl<Ops...>>::to(first.value)
                                            : first;
    }
};

// A `ConstrainedOutput` is in range only if its op is, and the result is also within its limits.
template <typename Op, typename Limits>
struct ApplyExactly<ConstrainedOutput<Op, Limits>> {
    static ExactOutcome to(int64_t x) {
        using Out = OpOutput<Op>;
        constexpr auto LOWER = static_cast<int64_t>(LowerLimit<Out, Limits>::value());
        constexpr auto UPPER = static_cast<int64_t>(UpperLimit<Out, Limits>::value());

        const auto result = ApplyExactly<Op>::to(x);
        return {
            result.value,
            result.is_every_step_in_range && (result.value >= LOWER) && (result.value <= UPPER),
        };
    }
};

// The inputs we check for `Op`.
//
// For small types (up to 16 bits), just check all of them.
//
// For anything bigger, we set up windows around "key" values.
template <typename Op>
std::vector<OpInput<Op>> inputs_to_check() {
    using T = OpInput<Op>;
    static_assert(std::is_integral<T>::value && sizeof(T) <= 4, "Need exact results in int64_t");

    // We count in `int64_t`, so that stepping past the ends of `T` can't overflow.  Every value we
    // produce is in `[lowest, highest]`, so converting it back to `T` is safe.
    const auto lowest = static_cast<int64_t>(std::numeric_limits<T>::lowest());
    const auto highest = static_cast<int64_t>(std::numeric_limits<T>::max());
    if (sizeof(T) <= 2) {
        std::vector<T> all;
        for (auto i = lowest; i <= highest; ++i) {
            all.push_back(static_cast<T>(i));
        }
        return all;
    }

    constexpr int64_t HALF_WIDTH = 100;
    std::set<int64_t> inputs;
    for (const auto center : {lowest,
                              static_cast<int64_t>(MinGood<Op>::value()),
                              int64_t{0},
                              static_cast<int64_t>(MaxGood<Op>::value()),
                              highest}) {
        for (auto i = std::max(lowest, center - HALF_WIDTH);
             i <= std::min(highest, center + HALF_WIDTH);
             ++i) {
            inputs.insert(i);
        }
    }

    std::vector<T> result;
    for (const auto i : inputs) {
        result.push_back(static_cast<T>(i));
    }
    return result;
}

template <typename BareOp, typename Limits>
void expect_overflow_check_matches_brute_force() {
    using Op = ConstrainedOutput<BareOp, Limits>;

    for (const auto x : inputs_to_check<Op>()) {
        const bool overflows = !ApplyExactly<Op>::to(x).is_every_step_in_range;
        const bool predicted = would_value_overflow<Op>(x);
        // Unary `+` prints 8-bit types as numbers, rather than as characters.
        EXPECT_THAT(predicted, Eq(overflows)) << "x = " << +x;
    }
}

template <typename Out, std::intmax_t Lower, std::intmax_t Upper>
struct IntegerLimits {
    static constexpr Out lower() { return static_cast<Out>(Lower); }
    static constexpr Out upper() { return static_cast<Out>(Upper); }
};

template <bool LimitsFit>
struct IfLimitsFitImpl {
    template <typename Op, typename Limits>
    static void expect_match() {
        expect_overflow_check_matches_brute_force<Op, Limits>();
    }
};

template <>
struct IfLimitsFitImpl<false> {
    template <typename Op, typename Limits>
    static void expect_match() {
        // Nothing to do.
    }
};

template <typename T, std::intmax_t Lower, std::intmax_t Upper>
struct IfLimitsFit : IfLimitsFitImpl<fits_in<T>(Lower) && fits_in<T>(Upper)> {};

// Check against the limits `[Lower, Upper]`, unless the output type can't represent them.
//
// We must decide this at compile time: limits that don't fit would wrap around, and the code under
// test could then fail to compile.
template <typename Op, std::intmax_t Lower, std::intmax_t Upper>
void expect_overflow_check_matches_brute_force_if_limits_fit() {
    using Out = OpOutput<Op>;
    IfLimitsFit<Out, Lower, Upper>::template expect_match<Op, IntegerLimits<Out, Lower, Upper>>();
}

template <typename Op>
void expect_brute_force_match_for_limits_containing_zero() {
    expect_overflow_check_matches_brute_force<Op, void>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 0, 0>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 0, 20>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 0, 200>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 0, 255>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -5, 5>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -20, 0>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -100, 3>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -128, 127>();

    // Large limits that aren't multiples of any factor we use, so that rounding matters at scale.
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -1'000'000'007, 999'999'937>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 0, 4'000'000'001>();

    // Just inside the ends of `int32_t`.
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -2'147'483'647, 2'147'483'646>();
}

template <typename Op>
void expect_brute_force_match_for_limits_excluding_zero() {
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 5, 200>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -200, -5>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 1, 1>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -1, -1>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 5, 4'000'000'001>();

    // Near the ends of `int32_t`, and at them.
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 999'999'937, 2'147'483'647>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -2'147'483'648, -1'000'000'007>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, 2'147'483'647, 2'147'483'647>();
    expect_overflow_check_matches_brute_force_if_limits_fit<Op, -2'147'483'648, -2'147'483'648>();
}

// The library never multiplies or divides a type smaller than `int`: it promotes to `int` first
// (see `conversion_strategy.hh`).  So to cover every input of a small type, we check the sequence
// the library really uses: cast to `int`, then apply the op.
template <typename T, typename Op>
using AfterPromoting = OpSequence<StaticCast<T, int>, Op>;

TEST(WouldValueOverflow, MatchesBruteForceForMultiplyingPromotedSmallTypes) {
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, MultiplyTypeBy<int, decltype(mag<2>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, MultiplyTypeBy<int, decltype(mag<3>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, MultiplyTypeBy<int, decltype(-mag<1>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, MultiplyTypeBy<int, decltype(-mag<3>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int16_t, MultiplyTypeBy<int, decltype(-mag<128>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<uint8_t, MultiplyTypeBy<int, decltype(mag<3>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<uint8_t, MultiplyTypeBy<int, decltype(-mag<3>())>>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForMultiplyingInt32NearBoundaries) {
    expect_brute_force_match_for_limits_containing_zero<MultiplyTypeBy<int32_t, Magnitude<>>>();
    expect_brute_force_match_for_limits_containing_zero<
        MultiplyTypeBy<int32_t, decltype(mag<3>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        MultiplyTypeBy<int32_t, decltype(-mag<1>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        MultiplyTypeBy<int32_t, decltype(-mag<3>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        MultiplyTypeBy<uint32_t, decltype(mag<3>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        MultiplyTypeBy<uint32_t, decltype(-mag<3>())>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForMultiplyingInt32ByExtremeFactors) {
    // `-2^31` fits in `int32_t`, but its absolute value does not.
    expect_brute_force_match_for_limits_containing_zero<
        MultiplyTypeBy<int32_t, decltype(-mag<2'147'483'648>())>>();

    // Too big to fit in `int32_t`, so only 0 can be safe.
    expect_brute_force_match_for_limits_containing_zero<
        MultiplyTypeBy<int32_t, decltype(mag<3'000'000'000>())>>();

    // Fits in `uint32_t`, but not in `int32_t`.
    expect_brute_force_match_for_limits_containing_zero<
        MultiplyTypeBy<uint32_t, decltype(mag<2'000'000'000>())>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForMultiplyingInt32WithLimitsExcludingZero) {
    expect_brute_force_match_for_limits_excluding_zero<MultiplyTypeBy<int32_t, Magnitude<>>>();
    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<int32_t, decltype(mag<2>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<int32_t, decltype(mag<3>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<int32_t, decltype(-mag<1>())>>();

    // Negating the lowest `int32_t` leaves the range, so these check the bound at exactly `-2^31`.
    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<int32_t, decltype(-mag<2>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<int32_t, decltype(-mag<2'147'483'648>())>>();

    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<int32_t, decltype(-mag<3>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<int32_t, decltype(mag<3'000'000'000>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<uint32_t, decltype(mag<3>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        MultiplyTypeBy<uint32_t, decltype(-mag<3>())>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForDividingPromotedSmallTypes) {
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, DivideTypeByInteger<int, decltype(mag<2>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, DivideTypeByInteger<int, decltype(mag<7>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, DivideTypeByInteger<int, decltype(-mag<1>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int16_t, DivideTypeByInteger<int, decltype(-mag<7>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<uint8_t, DivideTypeByInteger<int, decltype(mag<3>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<uint8_t, DivideTypeByInteger<int, decltype(-mag<3>())>>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForDividingInt32ByMinusOne) {
    // Dividing by 1 never truncates, so these bounds are exact.  Note that `lowest / -1` overflows.
    expect_brute_force_match_for_limits_containing_zero<
        DivideTypeByInteger<int32_t, decltype(-mag<1>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        DivideTypeByInteger<int32_t, decltype(-mag<1>())>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForDividingInt32ByLowest) {
    // `-2^31` fits in `int32_t`, but its absolute value does not.  The quotient is 1 for
    // `x = -2^31`, and 0 for every other `x`.  So the bounds are exact.
    expect_brute_force_match_for_limits_containing_zero<
        DivideTypeByInteger<int32_t, decltype(-pow<31>(mag<2>()))>>();
    expect_brute_force_match_for_limits_excluding_zero<
        DivideTypeByInteger<int32_t, decltype(-pow<31>(mag<2>()))>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForDividingInt32WithLimitsExcludingZero) {
    expect_brute_force_match_for_limits_excluding_zero<
        DivideTypeByInteger<int32_t, decltype(mag<7>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        DivideTypeByInteger<int32_t, decltype(-mag<7>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        DivideTypeByInteger<int32_t, decltype(mag<1000>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        DivideTypeByInteger<uint32_t, decltype(mag<3>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        DivideTypeByInteger<uint32_t, decltype(mag<5'000'000'000>())>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForDividingInt32NearBoundaries) {
    expect_brute_force_match_for_limits_containing_zero<
        DivideTypeByInteger<int32_t, decltype(mag<7>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        DivideTypeByInteger<int32_t, decltype(-mag<7>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        DivideTypeByInteger<int32_t, decltype(mag<1000>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        DivideTypeByInteger<uint32_t, decltype(mag<3>())>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForCastingSmallTypes) {
    expect_brute_force_match_for_limits_containing_zero<StaticCast<int16_t, int8_t>>();
    expect_brute_force_match_for_limits_containing_zero<StaticCast<int16_t, uint8_t>>();
    expect_brute_force_match_for_limits_containing_zero<StaticCast<uint16_t, int16_t>>();
    expect_brute_force_match_for_limits_containing_zero<StaticCast<int8_t, uint16_t>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForCastingInt32NearBoundaries) {
    expect_brute_force_match_for_limits_containing_zero<StaticCast<int32_t, int16_t>>();
    expect_brute_force_match_for_limits_containing_zero<StaticCast<int32_t, uint32_t>>();
    expect_brute_force_match_for_limits_containing_zero<StaticCast<uint32_t, int32_t>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForFullConversionSequences) {
    // Each of these is the kind of sequence a conversion produces: promote, apply the factor, and
    // cast back to the destination type.
    expect_brute_force_match_for_limits_containing_zero<
        OpSequence<StaticCast<int8_t, int>,
                   MultiplyTypeBy<int, decltype(-mag<1>())>,
                   StaticCast<int, int8_t>>>();
    expect_brute_force_match_for_limits_containing_zero<
        OpSequence<StaticCast<int16_t, int>,
                   MultiplyTypeBy<int, decltype(-mag<3>())>,
                   StaticCast<int, int8_t>>>();
    expect_brute_force_match_for_limits_containing_zero<
        OpSequence<StaticCast<int16_t, int>,
                   MultiplyTypeBy<int, decltype(mag<2>())>,
                   DivideTypeByInteger<int, decltype(mag<3>())>,
                   StaticCast<int, int8_t>>>();
    expect_brute_force_match_for_limits_containing_zero<
        OpSequence<StaticCast<uint16_t, int>,
                   MultiplyTypeBy<int, decltype(mag<2>())>,
                   DivideTypeByInteger<int, decltype(-mag<3>())>,
                   StaticCast<int, uint8_t>>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForAddingToSmallTypes) {
    // Each of these promotes to `int`.
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, AddToType<int, decltype(mag<100>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int16_t, AddToType<int, decltype(-mag<30'000>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<uint8_t, AddToType<int, decltype(-mag<300>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<uint16_t, AddToType<int, decltype(mag<70'000>())>>>();

    expect_brute_force_match_for_limits_excluding_zero<
        AfterPromoting<int8_t, AddToType<int, decltype(mag<100>())>>>();
    expect_brute_force_match_for_limits_excluding_zero<
        AfterPromoting<int16_t, AddToType<int, decltype(-mag<30'000>())>>>();
    expect_brute_force_match_for_limits_excluding_zero<
        AfterPromoting<uint8_t, AddToType<int, decltype(-mag<300>())>>>();
    expect_brute_force_match_for_limits_excluding_zero<
        AfterPromoting<uint16_t, AddToType<int, decltype(mag<70'000>())>>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForAddingToInt32) {
    expect_brute_force_match_for_limits_containing_zero<AddToType<int32_t, decltype(mag<1>())>>();
    expect_brute_force_match_for_limits_containing_zero<AddToType<int32_t, decltype(mag<7>())>>();
    expect_brute_force_match_for_limits_containing_zero<AddToType<int32_t, decltype(-mag<7>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        AddToType<int32_t, decltype(mag<1'000'000'007>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        AddToType<int32_t, decltype(-mag<2'147'483'647>())>>();
    expect_brute_force_match_for_limits_containing_zero<AddToType<uint32_t, decltype(mag<3>())>>();
    expect_brute_force_match_for_limits_containing_zero<AddToType<uint32_t, decltype(-mag<3>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        AddToType<uint32_t, decltype(mag<4'000'000'000>())>>();

    expect_brute_force_match_for_limits_excluding_zero<AddToType<int32_t, decltype(mag<7>())>>();
    expect_brute_force_match_for_limits_excluding_zero<AddToType<int32_t, decltype(-mag<7>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        AddToType<int32_t, decltype(mag<1'000'000'007>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        AddToType<int32_t, decltype(-mag<2'147'483'647>())>>();
    expect_brute_force_match_for_limits_excluding_zero<AddToType<uint32_t, decltype(mag<3>())>>();
    expect_brute_force_match_for_limits_excluding_zero<AddToType<uint32_t, decltype(-mag<3>())>>();
    expect_brute_force_match_for_limits_excluding_zero<
        AddToType<uint32_t, decltype(mag<4'000'000'000>())>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForAddingMagnitudeTooBigToFit) {
    // `AddToType` treats every input as unsafe when `Abs<M>` doesn't fit.  The reference agrees
    // in these cases, because no input could bring the sum back into range.  (It would _not_ agree
    // for `int32_t` plus `-2^31`: the reference says `0 + (-2^31)` is fine, but `AddToType` can't
    // compute it.  See the unit test `NoSafeInputIfAbsOfMagnitudeCannotBeRepresented`.)
    expect_brute_force_match_for_limits_containing_zero<
        AddToType<uint32_t, decltype(mag<5'000'000'000>())>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<int8_t, AddToType<int, decltype(mag<3'000'000'000>())>>>();
    expect_brute_force_match_for_limits_containing_zero<
        AfterPromoting<uint16_t, AddToType<int, decltype(-mag<3'000'000'000>())>>>();
}

TEST(WouldValueOverflow, MatchesBruteForceForSequencesWithAddition) {
    // The kinds of sequences a point conversion might produce: promote, shift the origin, maybe
    // apply a factor, and cast to the destination type.
    expect_brute_force_match_for_limits_containing_zero<
        OpSequence<StaticCast<int16_t, int>,
                   AddToType<int, decltype(mag<273>())>,
                   StaticCast<int, uint8_t>>>();
    expect_brute_force_match_for_limits_containing_zero<
        OpSequence<StaticCast<uint8_t, int>,
                   AddToType<int, decltype(-mag<100>())>,
                   MultiplyTypeBy<int, decltype(mag<3>())>,
                   StaticCast<int, int8_t>>>();
    expect_brute_force_match_for_limits_containing_zero<
        OpSequence<StaticCast<int16_t, int>,
                   MultiplyTypeBy<int, decltype(mag<5>())>,
                   DivideTypeByInteger<int, decltype(mag<9>())>,
                   AddToType<int, decltype(-mag<32>())>,
                   StaticCast<int, int8_t>>>();

    expect_brute_force_match_for_limits_excluding_zero<
        OpSequence<StaticCast<int16_t, int>,
                   AddToType<int, decltype(mag<273>())>,
                   StaticCast<int, uint8_t>>>();
    expect_brute_force_match_for_limits_excluding_zero<
        OpSequence<StaticCast<uint8_t, int>,
                   AddToType<int, decltype(-mag<100>())>,
                   MultiplyTypeBy<int, decltype(mag<3>())>,
                   StaticCast<int, int8_t>>>();
    expect_brute_force_match_for_limits_excluding_zero<
        OpSequence<StaticCast<int16_t, int>,
                   MultiplyTypeBy<int, decltype(mag<5>())>,
                   DivideTypeByInteger<int, decltype(mag<9>())>,
                   AddToType<int, decltype(-mag<32>())>,
                   StaticCast<int, int8_t>>>();
}

}  // namespace
}  // namespace auimpl
}  // namespace au

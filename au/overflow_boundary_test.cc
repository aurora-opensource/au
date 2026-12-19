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

#include "au/overflow_boundary.hh"

#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>

#include "au/testing.hh"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

using ::testing::Eq;
using ::testing::FloatEq;
using ::testing::Ge;
using ::testing::Gt;
using ::testing::IsFalse;
using ::testing::IsTrue;
using ::testing::Le;
using ::testing::Lt;
using ::testing::StaticAssertTypeEq;

using namespace ::au::au_literals;

namespace au {
namespace auimpl {
namespace {

constexpr auto PI = Magnitude<Pi>{};

template <typename T>
struct NoUpperLimit {
    static constexpr T upper() { return std::numeric_limits<T>::max(); }
};

template <typename T>
struct NoLowerLimit {
    static constexpr T lower() { return std::numeric_limits<T>::lowest(); }
};

template <typename T>
struct LowerLimitOfZero : NoUpperLimit<T> {
    static constexpr T lower() { return T{0}; }
};

template <typename T>
struct ImplicitLimits {
    static constexpr T lower() { return std::numeric_limits<T>::lowest(); }
    static constexpr T upper() { return std::numeric_limits<T>::max(); }
};

template <typename Out, std::intmax_t Lower, std::intmax_t Upper>
struct IntegerLimits {
    static constexpr Out lower() { return static_cast<Out>(Lower); }
    static constexpr Out upper() { return static_cast<Out>(Upper); }
};

// "No safe input" means that `MinGood` is greater than `MaxGood`.
template <typename Op, typename Limits>
void expect_no_safe_input(Op, Limits) {
    using T = RealPart<OpInput<Op>>;
    constexpr auto min_good = MinGood<Op, Limits>::value();
    constexpr auto max_good = MaxGood<Op, Limits>::value();
    StaticAssertTypeEq<std::decay_t<decltype(min_good)>, T>();
    StaticAssertTypeEq<std::decay_t<decltype(max_good)>, T>();
    EXPECT_THAT(min_good, Gt(max_good));
}

template <typename Op, typename Limits, typename T>
void expect_safe_range(Op, Limits, T min_good, T max_good) {
    EXPECT_THAT((MinGood<Op, Limits>::value()), SameTypeAndValue(min_good));
    EXPECT_THAT((MaxGood<Op, Limits>::value()), SameTypeAndValue(max_good));
}

// The same, with no limits beyond the range of the output type.
template <typename Op, typename T>
void expect_safe_range(Op, T min_good, T max_good) {
    EXPECT_THAT((MinGood<Op>::value()), SameTypeAndValue(min_good));
    EXPECT_THAT((MaxGood<Op>::value()), SameTypeAndValue(max_good));
}

template <typename T, typename M>
constexpr MultiplyTypeBy<T, M> multiply_type_by(M) {
    return MultiplyTypeBy<T, M>{};
}

template <typename T, typename M>
constexpr DivideTypeByInteger<T, M> divide_type_by_integer(M) {
    return DivideTypeByInteger<T, M>{};
}

template <typename T, typename M>
constexpr AddToType<T, M> add_to_type(M) {
    return AddToType<T, M>{};
}

// Arithmetic ops never promote (see `RequirePromotedInput`), so to apply one to a type smaller than
// `int`, we cast to the promoted type first.
template <typename T, typename Op>
using AfterPromoting = OpSequence<StaticCast<T, PromotedType<T>>, Op>;

template <typename T, typename Op>
constexpr AfterPromoting<T, Op> after_promoting(Op) {
    return AfterPromoting<T, Op>{};
}

template <typename Op>
auto min_good_value(Op) {
    return MinGood<Op>::value();
}

template <typename Op, typename Limits>
auto min_good_value(Op, Limits) {
    return MinGood<Op, Limits>::value();
}

template <typename Op>
auto max_good_value(Op) {
    return MaxGood<Op>::value();
}

template <typename Op, typename Limits>
auto max_good_value(Op, Limits) {
    return MaxGood<Op, Limits>::value();
}

template <typename... Ops>
auto op_sequence(Ops...) {
    return OpSequence<Ops...>{};
}

// Helper to create a StaticCast from the output of an operation to a destination type.
template <typename Dest, typename Op>
auto static_cast_output_type_to(Op) {
    return StaticCast<OpOutput<Op>, Dest>{};
}

template <typename Op>
bool can_overflow_below(Op) {
    return CanOverflowBelow<Op>::value;
}

template <typename Op>
bool can_overflow_above(Op) {
    return CanOverflowAbove<Op>::value;
}

// Type-parameterized test infrastructure for cast-like operations.
//
// Both `StaticCast` and `ImplicitConversion` have identical overflow boundary behavior (in fact,
// `ImplicitConversion` delegates its implementation to `StaticCast`).  This wrapper lets us test
// both with a single set of type-parameterized tests.
template <template <class, class> class Op>
struct CastLikeOp {
    template <typename Src, typename Dst>
    using Convert = Op<Src, Dst>;
};

using CastLikeOps = ::testing::Types<CastLikeOp<StaticCast>, CastLikeOp<ImplicitConversion>>;

template <typename T>
class CastLikeOpTest : public ::testing::Test {
 public:
    // Public, because the namespace-scope `Convert` alias below names `Op` (gcc enforces access
    // there; clang does not).
    template <typename Src, typename Dst>
    using Op = typename T::template Convert<Src, Dst>;
};

TYPED_TEST_SUITE(CastLikeOpTest, CastLikeOps, );

// Convenience alias to make tests more concise.
template <typename Fixture, typename Src, typename Dst>
using Convert = typename Fixture::template Op<Src, Dst>;

template <bool IsPositive>
struct MagSignIfPositiveIs : stdx::type_identity<Magnitude<>> {};
template <>
struct MagSignIfPositiveIs<false> : stdx::type_identity<Magnitude<Negative>> {};
template <bool IsPositive>
constexpr auto mag_sign_if_positive_is() {
    return typename MagSignIfPositiveIs<IsPositive>::type{};
}

// Handy little utility to turn an arbitrary floating point number into a Magnitude.
template <typename T, typename ValConst>
struct MagFromFloatingPointConstantImpl {
    static_assert(std::is_floating_point<T>::value,
                  "Must be floating point (internal library error)");

    struct Breakdown {
        bool is_positive = true;
        uint64_t coeff = 0u;
        int64_t exp = 0;

        constexpr Breakdown() = default;
    };

    static constexpr Breakdown breakdown() {
        T x = ValConst::value();

        Breakdown result;

        result.is_positive = (x >= T{0});
        if (!result.is_positive) {
            x = -x;
        }

        while (x > static_cast<T>(std::numeric_limits<uint64_t>::max())) {
            x /= T{2};
            ++result.exp;
        }
        while (result.exp > 64 && static_cast<T>(static_cast<uint64_t>(x)) != x) {
            x *= T{2};
            --result.exp;
        }

        result.coeff = static_cast<uint64_t>(x);
        return result;
    }

    static constexpr auto value() {
        constexpr auto params = breakdown();
        return mag_sign_if_positive_is<params.is_positive>() * mag<params.coeff>() *
               pow<params.exp>(mag<2>());
    }

    using type = decltype(value());
};

template <typename Float>
constexpr auto lowest_floating_point_as_mag() {
    return MagFromFloatingPointConstantImpl<Float, LowerLimit<Float, void>>::value();
}

template <typename Float>
constexpr auto highest_floating_point_as_mag() {
    return MagFromFloatingPointConstantImpl<Float, UpperLimit<Float, void>>::value();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `Bound` section:

// Types that stand for a single `Bound<T>`, via `::value()`.
template <typename T, T Value>
struct InRange {
    static constexpr Bound<T> value() { return bound_in_range(Value); }
};
template <typename T>
struct BelowRange {
    static constexpr Bound<T> value() { return bound_below_range<T>(); }
};
template <typename T>
struct AboveRange {
    static constexpr Bound<T> value() { return bound_above_range<T>(); }
};

// A `Bounds` type for `MinGoodFromBounds` and `MaxGoodFromBounds`.
template <typename Lower, typename Upper>
struct BoundsOf {
    static constexpr auto lower() { return Lower::value(); }
    static constexpr auto upper() { return Upper::value(); }
};

MATCHER_P(IsInRangeWithValue, value, "") {
    return arg.placement == BoundPlacement::kInRange && arg.value == value;
}

MATCHER(IsBelowRange, "") { return arg.placement == BoundPlacement::kBelowRange; }

MATCHER(IsAboveRange, "") { return arg.placement == BoundPlacement::kAboveRange; }

template <typename Bounds>
int8_t min_good_from(Bounds) {
    return MinGoodFromBounds<int8_t, Bounds>::value();
}
template <typename Bounds>
int8_t max_good_from(Bounds) {
    return MaxGoodFromBounds<int8_t, Bounds>::value();
}

TEST(Bound, InRangeBoundsGiveTheirValues) {
    constexpr auto bounds = BoundsOf<InRange<int8_t, -5>, InRange<int8_t, 7>>{};
    EXPECT_THAT(min_good_from(bounds), Eq(int8_t{-5}));
    EXPECT_THAT(max_good_from(bounds), Eq(int8_t{7}));
}

TEST(Bound, BoundsOutsideRangeGiveLimitsOfType) {
    constexpr auto bounds = BoundsOf<BelowRange<int8_t>, AboveRange<int8_t>>{};
    EXPECT_THAT(min_good_from(bounds), Eq(int8_t{-128}));
    EXPECT_THAT(max_good_from(bounds), Eq(int8_t{127}));
}

TEST(Bound, EmptyIntervalGivesMinGoodAboveMaxGood) {
    // Lower bound above the range.
    EXPECT_THAT(min_good_from(BoundsOf<AboveRange<int8_t>, AboveRange<int8_t>>{}), Eq(int8_t{127}));
    EXPECT_THAT(max_good_from(BoundsOf<AboveRange<int8_t>, AboveRange<int8_t>>{}),
                Eq(int8_t{-128}));

    // Upper bound below the range.
    EXPECT_THAT(min_good_from(BoundsOf<BelowRange<int8_t>, BelowRange<int8_t>>{}), Eq(int8_t{127}));
    EXPECT_THAT(max_good_from(BoundsOf<BelowRange<int8_t>, BelowRange<int8_t>>{}),
                Eq(int8_t{-128}));

    // Lower bound greater than upper bound.
    EXPECT_THAT(min_good_from(BoundsOf<InRange<int8_t, 7>, InRange<int8_t, 3>>{}), Eq(int8_t{127}));
    EXPECT_THAT(max_good_from(BoundsOf<InRange<int8_t, 7>, InRange<int8_t, 3>>{}),
                Eq(int8_t{-128}));
}

TEST(Bound, SingleValueIntervalIsNotEmpty) {
    constexpr auto bounds = BoundsOf<InRange<int8_t, 3>, InRange<int8_t, 3>>{};
    EXPECT_THAT(min_good_from(bounds), Eq(int8_t{3}));
    EXPECT_THAT(max_good_from(bounds), Eq(int8_t{3}));
}

TEST(Negate, SignedNegatesValuesWithNegationInRange) {
    EXPECT_THAT(negate(int8_t{5}), IsInRangeWithValue(int8_t{-5}));
    EXPECT_THAT(negate(int8_t{-127}), IsInRangeWithValue(int8_t{127}));
    EXPECT_THAT(negate(int8_t{127}), IsInRangeWithValue(int8_t{-127}));
    EXPECT_THAT(negate(int8_t{0}), IsInRangeWithValue(int8_t{0}));
}

TEST(Negate, SignedLowestValueNegatesAboveRange) {
    EXPECT_THAT(negate(std::numeric_limits<int32_t>::lowest()), IsAboveRange());
}

TEST(Negate, UnsignedZeroNegatesToZero) {
    EXPECT_THAT(negate(uint32_t{0}), IsInRangeWithValue(uint32_t{0}));
}

TEST(Negate, UnsignedNonzeroNegatesBelowRange) {
    EXPECT_THAT(negate(uint32_t{1}), IsBelowRange());
    EXPECT_THAT(negate(std::numeric_limits<uint32_t>::max()), IsBelowRange());
}

TEST(Negate, FloatingPointNegatesEveryValue) {
    EXPECT_THAT(negate(std::numeric_limits<double>::lowest()),
                IsInRangeWithValue(std::numeric_limits<double>::max()));
}

TEST(MultiplyBoundBy, InRangeProductStaysInRange) {
    constexpr auto kOk = MagRepresentationOutcome::kOk;
    EXPECT_THAT(multiply_bound_by<kOk>(bound_in_range(int32_t{-3}), int32_t{4}),
                IsInRangeWithValue(int32_t{-12}));
    EXPECT_THAT(multiply_bound_by<kOk>(bound_in_range(int32_t{1} << 29), int32_t{2}),
                IsInRangeWithValue(int32_t{1} << 30));
    EXPECT_THAT(multiply_bound_by<kOk>(bound_in_range(-(int32_t{1} << 30)), int32_t{2}),
                IsInRangeWithValue(std::numeric_limits<int32_t>::lowest()));
}

TEST(MultiplyBoundBy, ProductPastRangeIsOutOfRange) {
    constexpr auto kOk = MagRepresentationOutcome::kOk;
    EXPECT_THAT(multiply_bound_by<kOk>(bound_in_range(int32_t{1} << 30), int32_t{2}),
                IsAboveRange());
    EXPECT_THAT(multiply_bound_by<kOk>(bound_in_range(-(int32_t{1} << 30) - 1), int32_t{2}),
                IsBelowRange());
}

TEST(MultiplyBoundBy, OutOfRangeBoundStaysOutOfRange) {
    constexpr auto kOk = MagRepresentationOutcome::kOk;
    EXPECT_THAT(multiply_bound_by<kOk>(bound_above_range<int32_t>(), int32_t{2}), IsAboveRange());
    EXPECT_THAT(multiply_bound_by<kOk>(bound_below_range<int32_t>(), int32_t{2}), IsBelowRange());
}

TEST(MultiplyBoundBy, FactorTooBigToFitSendsEveryNonzeroValueOutOfRange) {
    constexpr auto kTooBig = MagRepresentationOutcome::kErrCannotFit;
    EXPECT_THAT(multiply_bound_by<kTooBig>(bound_in_range(int8_t{1}), int8_t{0}), IsAboveRange());
    EXPECT_THAT(multiply_bound_by<kTooBig>(bound_in_range(int8_t{-1}), int8_t{0}), IsBelowRange());
    EXPECT_THAT(multiply_bound_by<kTooBig>(bound_in_range(int8_t{0}), int8_t{0}),
                IsInRangeWithValue(int8_t{0}));
}

TEST(NextValueUp, MatchesStdNextafter) {
    for (const float x : {-1.0f, 0.0f, 1.0f, 3.0f, 1e30f, -1e-40f}) {
        EXPECT_THAT(next_value_up(x),
                    Eq(std::nextafter(x, std::numeric_limits<float>::infinity())));
    }
    for (const double x : {-1.0, 0.0, 1.0, 3.0, 1e300, -1e-310}) {
        EXPECT_THAT(next_value_up(x),
                    Eq(std::nextafter(x, std::numeric_limits<double>::infinity())));
    }
}

TEST(NextValueDown, MatchesStdNextafter) {
    // `1.0` is a power of two, so the gap below it is half the gap above it.
    for (const float x : {-1.0f, 0.0f, 1.0f, 3.0f, 1e30f, 1e-40f}) {
        EXPECT_THAT(next_value_down(x),
                    Eq(std::nextafter(x, -std::numeric_limits<float>::infinity())));
    }
    for (const double x : {-1.0, 0.0, 1.0, 3.0, 1e300, 1e-310}) {
        EXPECT_THAT(next_value_down(x),
                    Eq(std::nextafter(x, -std::numeric_limits<double>::infinity())));
    }
}

TEST(NextValue, IsConstexpr) {
    constexpr float up = next_value_up(1.0f);
    constexpr float down = next_value_down(1.0f);
    EXPECT_THAT(up, Eq(1.0f + std::numeric_limits<float>::epsilon()));
    EXPECT_THAT(down, Eq(1.0f - std::numeric_limits<float>::epsilon() / 2));
}

TEST(FitIntoType, IntegralFromIntegralKeepsValuesInRange) {
    EXPECT_THAT((FitIntoType<int8_t, int32_t>::lowest_at_least(-128)),
                IsInRangeWithValue(int8_t{-128}));
    EXPECT_THAT((FitIntoType<int8_t, int32_t>::highest_at_most(127)),
                IsInRangeWithValue(int8_t{127}));
    EXPECT_THAT((FitIntoType<uint8_t, int32_t>::lowest_at_least(0)),
                IsInRangeWithValue(uint8_t{0}));
}

TEST(FitIntoType, IntegralFromIntegralPlacesValuesOutsideRange) {
    EXPECT_THAT((FitIntoType<int8_t, int32_t>::lowest_at_least(-129)), IsBelowRange());
    EXPECT_THAT((FitIntoType<int8_t, int32_t>::highest_at_most(128)), IsAboveRange());
    EXPECT_THAT((FitIntoType<uint8_t, int32_t>::highest_at_most(-1)), IsBelowRange());
    EXPECT_THAT(
        (FitIntoType<int32_t, uint32_t>::lowest_at_least(std::numeric_limits<uint32_t>::max())),
        IsAboveRange());
}

TEST(FitIntoType, FloatFromDoubleKeepsExactValues) {
    EXPECT_THAT((FitIntoType<float, double>::lowest_at_least(0.5)), IsInRangeWithValue(0.5f));
    EXPECT_THAT((FitIntoType<float, double>::highest_at_most(0.5)), IsInRangeWithValue(0.5f));
}

TEST(FitIntoType, FloatFromDoubleRoundsInward) {
    // Between `1.0f` and the next float up; casting rounds down to `1.0f`.
    const double x = 1.0 + std::ldexp(1.0, -30);
    EXPECT_THAT((FitIntoType<float, double>::lowest_at_least(x)),
                IsInRangeWithValue(next_value_up(1.0f)));
    EXPECT_THAT((FitIntoType<float, double>::highest_at_most(x)), IsInRangeWithValue(1.0f));

    // Same, mirrored: casting rounds up (toward zero) to `-1.0f`.
    EXPECT_THAT((FitIntoType<float, double>::lowest_at_least(-x)), IsInRangeWithValue(-1.0f));
    EXPECT_THAT((FitIntoType<float, double>::highest_at_most(-x)),
                IsInRangeWithValue(next_value_down(-1.0f)));
}

TEST(FitIntoType, FloatFromDoublePlacesValuesOutsideRange) {
    EXPECT_THAT((FitIntoType<float, double>::lowest_at_least(1e300)), IsAboveRange());
    EXPECT_THAT((FitIntoType<float, double>::highest_at_most(1e300)), IsAboveRange());
    EXPECT_THAT((FitIntoType<float, double>::lowest_at_least(-1e300)), IsBelowRange());
    EXPECT_THAT((FitIntoType<float, double>::highest_at_most(-1e300)), IsBelowRange());
}

TEST(FitIntoType, FloatFromIntegralKeepsExactValues) {
    constexpr int32_t x = (1 << 24);
    EXPECT_THAT((FitIntoType<float, int32_t>::lowest_at_least(x)),
                IsInRangeWithValue(static_cast<float>(x)));
    EXPECT_THAT((FitIntoType<float, int32_t>::highest_at_most(x)),
                IsInRangeWithValue(static_cast<float>(x)));
}

TEST(FitIntoType, FloatFromIntegralRoundsInward) {
    // `2^24 + 1` is the first integer that `float` can't represent.
    constexpr int32_t x = (1 << 24) + 1;
    EXPECT_THAT((FitIntoType<float, int32_t>::lowest_at_least(x)),
                IsInRangeWithValue(static_cast<float>(x + 1)));
    EXPECT_THAT((FitIntoType<float, int32_t>::highest_at_most(x)),
                IsInRangeWithValue(static_cast<float>(x - 1)));
    EXPECT_THAT((FitIntoType<float, int32_t>::lowest_at_least(-x)),
                IsInRangeWithValue(static_cast<float>(-x + 1)));
    EXPECT_THAT((FitIntoType<float, int32_t>::highest_at_most(-x)),
                IsInRangeWithValue(static_cast<float>(-x - 1)));
}

TEST(FitIntoType, FloatFromIntegralHandlesValuesThatRoundPastMaxOfSource) {
    // The max of `int64_t` is `2^63 - 1`, which rounds up to `2^63` in `float`.
    constexpr auto x = std::numeric_limits<int64_t>::max();
    const float two_to_63 = std::ldexp(1.0f, 63);
    EXPECT_THAT((FitIntoType<float, int64_t>::lowest_at_least(x)), IsInRangeWithValue(two_to_63));
    EXPECT_THAT((FitIntoType<float, int64_t>::highest_at_most(x)),
                IsInRangeWithValue(next_value_down(two_to_63)));

    // Likewise for `uint64_t`, whose max is `2^64 - 1`.
    constexpr auto y = std::numeric_limits<uint64_t>::max();
    const float two_to_64 = std::ldexp(1.0f, 64);
    EXPECT_THAT((FitIntoType<float, uint64_t>::lowest_at_least(y)), IsInRangeWithValue(two_to_64));
    EXPECT_THAT((FitIntoType<float, uint64_t>::highest_at_most(y)),
                IsInRangeWithValue(next_value_down(two_to_64)));
}

TEST(FitIntoType, IntegralFromFloatKeepsIntegerValues) {
    EXPECT_THAT((FitIntoType<int8_t, double>::lowest_at_least(-128.0)),
                IsInRangeWithValue(int8_t{-128}));
    EXPECT_THAT((FitIntoType<int8_t, double>::highest_at_most(127.0)),
                IsInRangeWithValue(int8_t{127}));
}

TEST(FitIntoType, IntegralFromFloatRoundsInward) {
    EXPECT_THAT((FitIntoType<int8_t, double>::lowest_at_least(2.5)), IsInRangeWithValue(int8_t{3}));
    EXPECT_THAT((FitIntoType<int8_t, double>::highest_at_most(2.5)), IsInRangeWithValue(int8_t{2}));
    EXPECT_THAT((FitIntoType<int8_t, double>::lowest_at_least(-2.5)),
                IsInRangeWithValue(int8_t{-2}));
    EXPECT_THAT((FitIntoType<int8_t, double>::highest_at_most(-2.5)),
                IsInRangeWithValue(int8_t{-3}));
}

TEST(FitIntoType, IntegralFromFloatHandlesValuesJustInsideEdgesOfRange) {
    // Above the max, but below one past it: no value of `T` is at least `x`.
    EXPECT_THAT((FitIntoType<int8_t, double>::lowest_at_least(127.5)), IsAboveRange());
    EXPECT_THAT((FitIntoType<int8_t, double>::highest_at_most(127.5)),
                IsInRangeWithValue(int8_t{127}));

    // Just above the lowest value.
    EXPECT_THAT((FitIntoType<int8_t, double>::highest_at_most(-127.5)),
                IsInRangeWithValue(int8_t{-128}));
}

TEST(FitIntoType, IntegralFromFloatPlacesValuesOutsideRange) {
    EXPECT_THAT((FitIntoType<int8_t, double>::lowest_at_least(128.0)), IsAboveRange());
    EXPECT_THAT((FitIntoType<int8_t, double>::highest_at_most(128.0)), IsAboveRange());
    EXPECT_THAT((FitIntoType<int8_t, double>::lowest_at_least(-128.5)), IsBelowRange());
    EXPECT_THAT((FitIntoType<int8_t, double>::highest_at_most(-128.5)), IsBelowRange());
    EXPECT_THAT((FitIntoType<uint8_t, double>::highest_at_most(-0.5)), IsBelowRange());

    // `2^63` is one past the max of `int64_t`.
    EXPECT_THAT((FitIntoType<int64_t, double>::lowest_at_least(std::ldexp(1.0, 63))),
                IsAboveRange());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MinPossible` section:

TEST(MinPossible, GivesStdNumericLimitsLowestForSimpleTypes) {
    EXPECT_THAT((MinPossible<StaticCast<uint64_t, int>>::value()),
                SameTypeAndValue(std::numeric_limits<uint64_t>::lowest()));

    EXPECT_THAT((MinPossible<StaticCast<int8_t, int32_t>>::value()),
                SameTypeAndValue(std::numeric_limits<int8_t>::lowest()));

    EXPECT_THAT((MinPossible<StaticCast<float, double>>::value()),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));
}

TEST(MinPossible, GivesStdNumericLimitsLowestOfScalarTypeForCompoundTypes) {
    EXPECT_THAT((MinPossible<StaticCast<std::complex<float>, std::complex<double>>>::value()),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));

    EXPECT_THAT((MinPossible<StaticCast<std::complex<double>, std::complex<float>>>::value()),
                SameTypeAndValue(std::numeric_limits<double>::lowest()));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MaxPossible` section:

TEST(MaxPossible, GivesStdNumericLimitsMaxForSimpleTypes) {
    EXPECT_THAT((MaxPossible<StaticCast<uint64_t, int>>::value()),
                SameTypeAndValue(std::numeric_limits<uint64_t>::max()));

    EXPECT_THAT((MaxPossible<StaticCast<int8_t, int32_t>>::value()),
                SameTypeAndValue(std::numeric_limits<int8_t>::max()));

    EXPECT_THAT((MaxPossible<StaticCast<float, double>>::value()),
                SameTypeAndValue(std::numeric_limits<float>::max()));
}

TEST(MaxPossible, GivesStdNumericLimitsMaxOfScalarTypeForCompoundTypes) {
    EXPECT_THAT((MaxPossible<StaticCast<std::complex<float>, std::complex<double>>>::value()),
                SameTypeAndValue(std::numeric_limits<float>::max()));

    EXPECT_THAT((MaxPossible<StaticCast<std::complex<double>, std::complex<float>>>::value()),
                SameTypeAndValue(std::numeric_limits<double>::max()));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CastLikeOp` section (covers both `StaticCast` and `ImplicitConversion`):

//
// `MinGood<CastLikeOp>`:
//

TYPED_TEST(CastLikeOpTest, MinGoodIsLowestIfDestinationEqualsSource) {
    EXPECT_THAT((MinGood<Convert<TestFixture, int8_t, int8_t>>::value()),
                Eq(std::numeric_limits<int8_t>::lowest()));

    EXPECT_THAT((MinGood<Convert<TestFixture, uint16_t, uint16_t>>::value()),
                Eq(std::numeric_limits<uint16_t>::lowest()));

    EXPECT_THAT((MinGood<Convert<TestFixture, float, float>>::value()),
                Eq(std::numeric_limits<float>::lowest()));
}

TYPED_TEST(CastLikeOpTest, MinGoodIsLowestIfCastWidens) {
    EXPECT_THAT((MinGood<Convert<TestFixture, int8_t, int16_t>>::value()),
                Eq(std::numeric_limits<int8_t>::lowest()));

    EXPECT_THAT((MinGood<Convert<TestFixture, uint8_t, uint16_t>>::value()),
                Eq(std::numeric_limits<uint8_t>::lowest()));

    EXPECT_THAT((MinGood<Convert<TestFixture, float, double>>::value()),
                Eq(std::numeric_limits<float>::lowest()));
}

TYPED_TEST(CastLikeOpTest, MinGoodIsZeroFromAnySignedToAnyUnsigned) {
    EXPECT_THAT((MinGood<Convert<TestFixture, int8_t, uint64_t>>::value()),
                SameTypeAndValue(int8_t{0}));
    EXPECT_THAT((MinGood<Convert<TestFixture, int16_t, uint8_t>>::value()),
                SameTypeAndValue(int16_t{0}));
    EXPECT_THAT((MinGood<Convert<TestFixture, int32_t, uint32_t>>::value()),
                SameTypeAndValue(int32_t{0}));
}

TYPED_TEST(CastLikeOpTest, MinGoodIsZeroFromAnyUnsignedToAnyArithmetic) {
    EXPECT_THAT((MinGood<Convert<TestFixture, uint8_t, int64_t>>::value()), Eq(uint8_t{0}));
    EXPECT_THAT((MinGood<Convert<TestFixture, uint16_t, uint8_t>>::value()), Eq(uint16_t{0}));
    EXPECT_THAT((MinGood<Convert<TestFixture, uint32_t, int16_t>>::value()), Eq(uint32_t{0}));
    EXPECT_THAT((MinGood<Convert<TestFixture, uint64_t, int64_t>>::value()), Eq(uint64_t{0}));
    EXPECT_THAT((MinGood<Convert<TestFixture, uint64_t, float>>::value()), Eq(uint64_t{0}));
    EXPECT_THAT((MinGood<Convert<TestFixture, uint8_t, double>>::value()), Eq(uint8_t{0}));
}

TYPED_TEST(CastLikeOpTest, MinGoodIsLowestInDestinationWhenNarrowingToSameFamily) {
    EXPECT_THAT((MinGood<Convert<TestFixture, int64_t, int32_t>>::value()),
                SameTypeAndValue(static_cast<int64_t>(std::numeric_limits<int32_t>::lowest())));
    EXPECT_THAT((MinGood<Convert<TestFixture, double, float>>::value()),
                SameTypeAndValue(static_cast<double>(std::numeric_limits<float>::lowest())));
}

TYPED_TEST(CastLikeOpTest, MinGoodIsZeroFromAnyFloatingPointToAnyUnsigned) {
    EXPECT_THAT((MinGood<Convert<TestFixture, double, uint8_t>>::value()), SameTypeAndValue(0.0));
    EXPECT_THAT((MinGood<Convert<TestFixture, float, uint64_t>>::value()), SameTypeAndValue(0.0f));
}

TYPED_TEST(CastLikeOpTest, MinGoodIsLowestInDestinationFromAnyFloatingPointToAnySigned) {
    EXPECT_THAT((MinGood<Convert<TestFixture, double, int32_t>>::value()),
                SameTypeAndValue(static_cast<double>(std::numeric_limits<int32_t>::lowest())));
    EXPECT_THAT((MinGood<Convert<TestFixture, float, int64_t>>::value()),
                SameTypeAndValue(static_cast<float>(std::numeric_limits<int64_t>::lowest())));
}

TYPED_TEST(CastLikeOpTest, MinGoodIsLowestFromAnySignedToAnyFloatingPoint) {
    // We could imagine some hypothetical floating point and integral types for which this is not
    // true.  But floating point is designed to cover a very wide range between its min and max
    // values, and in practice, this is true for all commonly used floating point and integral
    // types.
    EXPECT_THAT((MinGood<Convert<TestFixture, int8_t, double>>::value()),
                Eq(std::numeric_limits<int8_t>::lowest()));

    EXPECT_THAT((MinGood<Convert<TestFixture, int64_t, float>>::value()),
                Eq(std::numeric_limits<int64_t>::lowest()));
}

TYPED_TEST(CastLikeOpTest, MinGoodUnchangedWithExplicitLimitOfLowestInTargetType) {
    // What all these test cases have in common is that the destination type is already the most
    // constraining factor.  Therefore, the only way to add an _explicit_ limit, which nevertheless
    // does _not_ constrain the answer, is to make that explicit limit equal to the implicit limit:
    // that is, the lowest value of the destination type.

    EXPECT_THAT((MinGood<Convert<TestFixture, int8_t, int8_t>, ImplicitLimits<int8_t>>::value()),
                Eq((MinGood<Convert<TestFixture, int8_t, int8_t>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, uint16_t, uint16_t>, ImplicitLimits<uint16_t>>::value()),
        Eq((MinGood<Convert<TestFixture, uint16_t, uint16_t>>::value())));

    EXPECT_THAT((MinGood<Convert<TestFixture, float, float>, ImplicitLimits<float>>::value()),
                Eq((MinGood<Convert<TestFixture, float, float>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, uint32_t, int32_t>, ImplicitLimits<int32_t>>::value()),
        Eq((MinGood<Convert<TestFixture, uint32_t, int32_t>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, int64_t, uint64_t>, ImplicitLimits<uint64_t>>::value()),
        Eq((MinGood<Convert<TestFixture, int64_t, uint64_t>>::value())));

    EXPECT_THAT((MinGood<Convert<TestFixture, double, float>, ImplicitLimits<float>>::value()),
                Eq((MinGood<Convert<TestFixture, double, float>>::value())));

    EXPECT_THAT((MinGood<Convert<TestFixture, float, uint64_t>, ImplicitLimits<uint64_t>>::value()),
                Eq((MinGood<Convert<TestFixture, float, uint64_t>>::value())));

    EXPECT_THAT((MinGood<Convert<TestFixture, float, int64_t>, ImplicitLimits<int64_t>>::value()),
                Eq((MinGood<Convert<TestFixture, float, int64_t>>::value())));

    EXPECT_THAT((MinGood<Convert<TestFixture, float, int32_t>, ImplicitLimits<int32_t>>::value()),
                Eq((MinGood<Convert<TestFixture, float, int32_t>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, uint32_t, uint16_t>, ImplicitLimits<uint16_t>>::value()),
        Eq((MinGood<Convert<TestFixture, uint32_t, uint16_t>>::value())));

    EXPECT_THAT((MinGood<Convert<TestFixture, uint32_t, int8_t>, ImplicitLimits<int8_t>>::value()),
                Eq((MinGood<Convert<TestFixture, uint32_t, int8_t>>::value())));

    EXPECT_THAT((MinGood<Convert<TestFixture, int64_t, int32_t>, ImplicitLimits<int32_t>>::value()),
                Eq((MinGood<Convert<TestFixture, int64_t, int32_t>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, int64_t, uint32_t>, ImplicitLimits<uint32_t>>::value()),
        Eq((MinGood<Convert<TestFixture, int64_t, uint32_t>>::value())));
}

TYPED_TEST(CastLikeOpTest, MinGoodUnchangedWithExplicitLimitLessConstrainingThanExistingResult) {
    // In these cases, we are applying a non-trivial lower limit (i.e., it is higher than the
    // `lowest()` value), but it does not constrain the result enough to change it.

    struct DoubleLimitTwiceFloatLowest : NoUpperLimit<double> {
        static constexpr double lower() {
            return static_cast<double>(std::numeric_limits<float>::lowest()) * 2.0;
        }
    };

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, float, double>, DoubleLimitTwiceFloatLowest>::value()),
        Eq((MinGood<Convert<TestFixture, float, double>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, int32_t, double>, DoubleLimitTwiceFloatLowest>::value()),
        Eq((MinGood<Convert<TestFixture, int32_t, double>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, uint16_t, double>, DoubleLimitTwiceFloatLowest>::value()),
        Eq((MinGood<Convert<TestFixture, uint16_t, double>>::value())));

    struct FloatLimitHalfFloatLowest : NoUpperLimit<float> {
        static constexpr float lower() { return std::numeric_limits<float>::lowest() / 2.0f; }
    };

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, uint64_t, float>, FloatLimitHalfFloatLowest>::value()),
        Eq((MinGood<Convert<TestFixture, uint64_t, float>>::value())));

    EXPECT_THAT((MinGood<Convert<TestFixture, int64_t, float>, FloatLimitHalfFloatLowest>::value()),
                Eq((MinGood<Convert<TestFixture, int64_t, float>>::value())));

    struct SignedLimitHalfInt64Lowest : NoUpperLimit<int64_t> {
        static constexpr int64_t lower() { return std::numeric_limits<int64_t>::lowest() / 2; }
    };

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, uint32_t, int64_t>, SignedLimitHalfInt64Lowest>::value()),
        Eq((MinGood<Convert<TestFixture, uint32_t, int64_t>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, int32_t, int64_t>, SignedLimitHalfInt64Lowest>::value()),
        Eq((MinGood<Convert<TestFixture, int32_t, int64_t>>::value())));
}

TYPED_TEST(CastLikeOpTest, MinGoodUnchangedForUnsignedDestinationAndExplicitLimitOfZero) {
    EXPECT_THAT(
        (MinGood<Convert<TestFixture, uint8_t, uint16_t>, LowerLimitOfZero<uint16_t>>::value()),
        Eq((MinGood<Convert<TestFixture, uint8_t, uint16_t>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, int32_t, uint64_t>, LowerLimitOfZero<uint64_t>>::value()),
        Eq((MinGood<Convert<TestFixture, int32_t, uint64_t>>::value())));

    EXPECT_THAT(
        (MinGood<Convert<TestFixture, double, uint32_t>, LowerLimitOfZero<uint32_t>>::value()),
        Eq((MinGood<Convert<TestFixture, double, uint32_t>>::value())));
}

TYPED_TEST(CastLikeOpTest, MinGoodCappedByExplicitFloatLimit) {
    struct FloatLowerLimitMinusOne : NoUpperLimit<float> {
        static constexpr float lower() { return -1.0f; }
    };

    EXPECT_THAT((MinGood<Convert<TestFixture, int16_t, float>, FloatLowerLimitMinusOne>::value()),
                SameTypeAndValue(int16_t{-1}));

    EXPECT_THAT((MinGood<Convert<TestFixture, int64_t, float>, FloatLowerLimitMinusOne>::value()),
                SameTypeAndValue(int64_t{-1}));

    EXPECT_THAT((MinGood<Convert<TestFixture, float, float>, FloatLowerLimitMinusOne>::value()),
                SameTypeAndValue(-1.0f));

    EXPECT_THAT((MinGood<Convert<TestFixture, double, float>, FloatLowerLimitMinusOne>::value()),
                SameTypeAndValue(-1.0));
}

TYPED_TEST(CastLikeOpTest, MinGoodCappedByExplicitDoubleLimit) {
    struct DoubleLowerLimitMinusOne : NoUpperLimit<double> {
        static constexpr double lower() { return -1.0; }
    };

    EXPECT_THAT((MinGood<Convert<TestFixture, float, double>, DoubleLowerLimitMinusOne>::value()),
                SameTypeAndValue(-1.0f));
}

TYPED_TEST(CastLikeOpTest, MinGoodCappedByExplicitI64Limit) {
    struct I64LowerLimitMinusOne : NoUpperLimit<int64_t> {
        static constexpr int64_t lower() { return -1; }
    };

    EXPECT_THAT((MinGood<Convert<TestFixture, int32_t, int64_t>, I64LowerLimitMinusOne>::value()),
                SameTypeAndValue(int32_t{-1}));

    EXPECT_THAT((MinGood<Convert<TestFixture, int64_t, int64_t>, I64LowerLimitMinusOne>::value()),
                SameTypeAndValue(int64_t{-1}));

    EXPECT_THAT((MinGood<Convert<TestFixture, float, int64_t>, I64LowerLimitMinusOne>::value()),
                SameTypeAndValue(-1.0f));
}

TYPED_TEST(CastLikeOpTest, MinGoodCappedByExplicitI16Limit) {
    struct I16LowerLimitMinusOne : NoUpperLimit<int16_t> {
        static constexpr int16_t lower() { return -1; }
    };

    EXPECT_THAT((MinGood<Convert<TestFixture, int32_t, int16_t>, I16LowerLimitMinusOne>::value()),
                SameTypeAndValue(int32_t{-1}));

    EXPECT_THAT((MinGood<Convert<TestFixture, double, int16_t>, I16LowerLimitMinusOne>::value()),
                SameTypeAndValue(-1.0));
}

TYPED_TEST(CastLikeOpTest, MinGoodForComplexOfTProvidesAnswerAsT) {
    EXPECT_THAT((MinGood<Convert<TestFixture, std::complex<float>, std::complex<double>>>::value()),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));

    EXPECT_THAT((MinGood<Convert<TestFixture, std::complex<double>, std::complex<float>>>::value()),
                SameTypeAndValue(static_cast<double>(std::numeric_limits<float>::lowest())));
}

//
// `MaxGood<CastLikeOp>`:
//

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestIfDestinationEqualsSource) {
    EXPECT_THAT((MaxGood<Convert<TestFixture, int8_t, int8_t>>::value()),
                Eq(std::numeric_limits<int8_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint16_t, uint16_t>>::value()),
                Eq(std::numeric_limits<uint16_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, float>>::value()),
                Eq(std::numeric_limits<float>::max()));
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestIfCastWidens) {
    EXPECT_THAT((MaxGood<Convert<TestFixture, int8_t, int16_t>>::value()),
                Eq(std::numeric_limits<int8_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint8_t, uint16_t>>::value()),
                Eq(std::numeric_limits<uint8_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, double>>::value()),
                Eq(std::numeric_limits<float>::max()));
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestFromSignedToUnsignedOfSameSize) {
    EXPECT_THAT((MaxGood<Convert<TestFixture, int8_t, uint8_t>>::value()),
                Eq(std::numeric_limits<int8_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int16_t, uint16_t>>::value()),
                Eq(std::numeric_limits<int16_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, uint32_t>>::value()),
                Eq(std::numeric_limits<int32_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int64_t, uint64_t>>::value()),
                Eq(std::numeric_limits<int64_t>::max()));
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestInDestinationFromUnsignedToSignedOfSameSize) {
    EXPECT_THAT((MaxGood<Convert<TestFixture, uint8_t, int8_t>>::value()),
                SameTypeAndValue(static_cast<uint8_t>(std::numeric_limits<int8_t>::max())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint64_t, int64_t>>::value()),
                SameTypeAndValue(static_cast<uint64_t>(std::numeric_limits<int64_t>::max())));
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestFromAnyIntToAnyLargerInt) {
    EXPECT_THAT((MaxGood<Convert<TestFixture, uint8_t, int16_t>>::value()),
                Eq(std::numeric_limits<uint8_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, uint64_t>>::value()),
                Eq(std::numeric_limits<int32_t>::max()));
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestInDestinationFromAnyIntToAnySmallerInt) {
    EXPECT_THAT((MaxGood<Convert<TestFixture, uint16_t, uint8_t>>::value()),
                SameTypeAndValue(static_cast<uint16_t>(std::numeric_limits<uint8_t>::max())));
    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, uint16_t>>::value()),
                SameTypeAndValue(static_cast<int32_t>(std::numeric_limits<uint16_t>::max())));
    EXPECT_THAT((MaxGood<Convert<TestFixture, uint64_t, int32_t>>::value()),
                SameTypeAndValue(static_cast<uint64_t>(std::numeric_limits<int32_t>::max())));
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestInDestinationWhenNarrowingToSameFamily) {
    EXPECT_THAT((MaxGood<Convert<TestFixture, uint16_t, uint8_t>>::value()),
                SameTypeAndValue(static_cast<uint16_t>(std::numeric_limits<uint8_t>::max())));
    EXPECT_THAT((MaxGood<Convert<TestFixture, int64_t, int32_t>>::value()),
                SameTypeAndValue(static_cast<int64_t>(std::numeric_limits<int32_t>::max())));
    EXPECT_THAT((MaxGood<Convert<TestFixture, double, float>>::value()),
                SameTypeAndValue(static_cast<double>(std::numeric_limits<float>::max())));
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestInDestinationFromAnyFloatingPointToAnySmallIntegral) {
    // The precondition for this test is that the max for the (destination) integral type is
    // _exactly_ representable in the (source) floating point type.  This helper will double check
    // this assumption.
    auto expect_max_good_is_exact_representation_of_destination_int_max =
        [](auto float_type_val, auto int_type_val, auto op) {
            using Float = decltype(float_type_val);
            using Int = decltype(int_type_val);
            using Op = typename decltype(op)::template Convert<Float, Int>;

            constexpr auto expected = static_cast<Float>(std::numeric_limits<Int>::max());

            ASSERT_THAT(static_cast<Int>(expected), Eq(std::numeric_limits<Int>::max()));
            EXPECT_THAT((MaxGood<Op>::value()), SameTypeAndValue(expected));
        };

    expect_max_good_is_exact_representation_of_destination_int_max(
        double{}, uint8_t{}, TypeParam{});
    expect_max_good_is_exact_representation_of_destination_int_max(double{}, int8_t{}, TypeParam{});
    expect_max_good_is_exact_representation_of_destination_int_max(
        double{}, uint16_t{}, TypeParam{});
    expect_max_good_is_exact_representation_of_destination_int_max(
        double{}, int16_t{}, TypeParam{});
    expect_max_good_is_exact_representation_of_destination_int_max(
        double{}, uint32_t{}, TypeParam{});
    expect_max_good_is_exact_representation_of_destination_int_max(
        double{}, int32_t{}, TypeParam{});

    expect_max_good_is_exact_representation_of_destination_int_max(float{}, uint8_t{}, TypeParam{});
    expect_max_good_is_exact_representation_of_destination_int_max(float{}, int8_t{}, TypeParam{});
    expect_max_good_is_exact_representation_of_destination_int_max(
        float{}, uint16_t{}, TypeParam{});
    expect_max_good_is_exact_representation_of_destination_int_max(float{}, int16_t{}, TypeParam{});
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestRepresentableFloatBelowCastedIntMaxForTooBigInt) {
    // `float` to 64-bit integer:
    EXPECT_THAT((MaxGood<Convert<TestFixture, float, int64_t>>::value()),
                SameTypeAndValue(
                    std::nextafter(static_cast<float>(std::numeric_limits<int64_t>::max()), 1.0f)));
    EXPECT_THAT((MaxGood<Convert<TestFixture, float, uint64_t>>::value()),
                SameTypeAndValue(std::nextafter(
                    static_cast<float>(std::numeric_limits<uint64_t>::max()), 1.0f)));

    // `double` to 64-bit integer:
    EXPECT_THAT((MaxGood<Convert<TestFixture, double, int64_t>>::value()),
                SameTypeAndValue(
                    std::nextafter(static_cast<double>(std::numeric_limits<int64_t>::max()), 1.0)));
    EXPECT_THAT((MaxGood<Convert<TestFixture, double, uint64_t>>::value()),
                SameTypeAndValue(std::nextafter(
                    static_cast<double>(std::numeric_limits<uint64_t>::max()), 1.0)));
}

TYPED_TEST(CastLikeOpTest, MaxGoodIsHighestFromAnyIntegralToAnyFloatingPoint) {
    // See comments in `MinGoodIsLowestFromAnySignedToAnyFloatingPoint` for more on the assumptions
    // we're making here.

    EXPECT_THAT((MaxGood<Convert<TestFixture, int8_t, double>>::value()),
                Eq(std::numeric_limits<int8_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint8_t, double>>::value()),
                Eq(std::numeric_limits<uint8_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int64_t, float>>::value()),
                Eq(std::numeric_limits<int64_t>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint64_t, float>>::value()),
                Eq(std::numeric_limits<uint64_t>::max()));
}

TYPED_TEST(CastLikeOpTest, MaxGoodUnchangedWithExplicitLimitOfHighestInTargetType) {
    // What all these test cases have in common is that the destination type is already the most
    // constraining factor.  Therefore, the only way to add an _explicit_ limit, which nevertheless
    // does _not_ constrain the answer, is to make that explicit limit equal to the implicit limit:
    // that is, the highest value of the destination type.

    EXPECT_THAT((MaxGood<Convert<TestFixture, int8_t, int8_t>, ImplicitLimits<int8_t>>::value()),
                Eq((MaxGood<Convert<TestFixture, int8_t, int8_t>>::value())));

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, uint16_t, uint16_t>, ImplicitLimits<uint16_t>>::value()),
        Eq((MaxGood<Convert<TestFixture, uint16_t, uint16_t>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, float>, ImplicitLimits<float>>::value()),
                Eq((MaxGood<Convert<TestFixture, float, float>>::value())));

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, uint32_t, int32_t>, ImplicitLimits<int32_t>>::value()),
        Eq((MaxGood<Convert<TestFixture, uint32_t, int32_t>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, double, float>, ImplicitLimits<float>>::value()),
                Eq((MaxGood<Convert<TestFixture, double, float>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, uint64_t>, ImplicitLimits<uint64_t>>::value()),
                Eq((MaxGood<Convert<TestFixture, float, uint64_t>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, int64_t>, ImplicitLimits<int64_t>>::value()),
                Eq((MaxGood<Convert<TestFixture, float, int64_t>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, double, int32_t>, ImplicitLimits<int32_t>>::value()),
                Eq((MaxGood<Convert<TestFixture, double, int32_t>>::value())));

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, double, uint32_t>, ImplicitLimits<uint32_t>>::value()),
        Eq((MaxGood<Convert<TestFixture, double, uint32_t>>::value())));

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, uint32_t, uint16_t>, ImplicitLimits<uint16_t>>::value()),
        Eq((MaxGood<Convert<TestFixture, uint32_t, uint16_t>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint32_t, int8_t>, ImplicitLimits<int8_t>>::value()),
                Eq((MaxGood<Convert<TestFixture, uint32_t, int8_t>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int64_t, int32_t>, ImplicitLimits<int32_t>>::value()),
                Eq((MaxGood<Convert<TestFixture, int64_t, int32_t>>::value())));

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, int64_t, uint32_t>, ImplicitLimits<uint32_t>>::value()),
        Eq((MaxGood<Convert<TestFixture, int64_t, uint32_t>>::value())));
}

TYPED_TEST(CastLikeOpTest, MaxGoodUnchangedWithExplicitLimitLessConstrainingThanExistingResult) {
    // In these cases, we are applying a non-trivial upper limit (i.e., it is lower than the
    // `max()` value), but it does not constrain the result enough to change it.

    struct DoubleLimitTwiceFloatMax : NoLowerLimit<double> {
        static constexpr double upper() {
            return static_cast<double>(std::numeric_limits<float>::max()) * 2.0;
        }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, double>, DoubleLimitTwiceFloatMax>::value()),
                Eq((MaxGood<Convert<TestFixture, float, double>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, double>, DoubleLimitTwiceFloatMax>::value()),
                Eq((MaxGood<Convert<TestFixture, int32_t, double>>::value())));

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, uint16_t, double>, DoubleLimitTwiceFloatMax>::value()),
        Eq((MaxGood<Convert<TestFixture, uint16_t, double>>::value())));

    struct FloatLimitHalfFloatMax : NoLowerLimit<float> {
        static constexpr float upper() { return std::numeric_limits<float>::max() / 2.0f; }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint64_t, float>, FloatLimitHalfFloatMax>::value()),
                Eq((MaxGood<Convert<TestFixture, uint64_t, float>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int64_t, float>, FloatLimitHalfFloatMax>::value()),
                Eq((MaxGood<Convert<TestFixture, int64_t, float>>::value())));

    struct SignedLimitHalfInt64Max : NoLowerLimit<int64_t> {
        static constexpr int64_t upper() { return std::numeric_limits<int64_t>::max() / 2; }
    };

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, uint32_t, int64_t>, SignedLimitHalfInt64Max>::value()),
        Eq((MaxGood<Convert<TestFixture, uint32_t, int64_t>>::value())));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, int64_t>, SignedLimitHalfInt64Max>::value()),
                Eq((MaxGood<Convert<TestFixture, int32_t, int64_t>>::value())));

    struct UnsignedLimitUint64MaxMinusTwo : NoLowerLimit<uint64_t> {
        static constexpr uint64_t upper() { return std::numeric_limits<uint64_t>::max() - 2; }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint32_t, uint64_t>,
                         UnsignedLimitUint64MaxMinusTwo>::value()),
                Eq((MaxGood<Convert<TestFixture, uint32_t, uint64_t>>::value())));

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, int32_t, uint64_t>, UnsignedLimitUint64MaxMinusTwo>::value()),
        Eq((MaxGood<Convert<TestFixture, int32_t, uint64_t>>::value())));

    EXPECT_THAT(
        (MaxGood<Convert<TestFixture, int64_t, uint64_t>, UnsignedLimitUint64MaxMinusTwo>::value()),
        Eq((MaxGood<Convert<TestFixture, int64_t, uint64_t>>::value())));
}

TYPED_TEST(CastLikeOpTest, MaxGoodCappedByExplicitFloatLimit) {
    struct FloatUpperLimitOne : NoLowerLimit<float> {
        static constexpr float upper() { return 1.0f; }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, int16_t, float>, FloatUpperLimitOne>::value()),
                SameTypeAndValue(int16_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint16_t, float>, FloatUpperLimitOne>::value()),
                SameTypeAndValue(uint16_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int64_t, float>, FloatUpperLimitOne>::value()),
                SameTypeAndValue(int64_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint64_t, float>, FloatUpperLimitOne>::value()),
                SameTypeAndValue(uint64_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, float>, FloatUpperLimitOne>::value()),
                SameTypeAndValue(1.0f));

    EXPECT_THAT((MaxGood<Convert<TestFixture, double, float>, FloatUpperLimitOne>::value()),
                SameTypeAndValue(1.0));
}

TYPED_TEST(CastLikeOpTest, MaxGoodCappedByExplicitDoubleLimit) {
    struct DoubleUpperLimitOne : NoLowerLimit<double> {
        static constexpr double upper() { return 1.0; }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, double>, DoubleUpperLimitOne>::value()),
                SameTypeAndValue(1.0f));
}

TYPED_TEST(CastLikeOpTest, MaxGoodCappedByExplicitU64Limit) {
    struct U64UpperLimitOne : NoLowerLimit<uint64_t> {
        static constexpr uint64_t upper() { return 1; }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint32_t, uint64_t>, U64UpperLimitOne>::value()),
                SameTypeAndValue(uint32_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, uint64_t>, U64UpperLimitOne>::value()),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint64_t, uint64_t>, U64UpperLimitOne>::value()),
                SameTypeAndValue(uint64_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int64_t, uint64_t>, U64UpperLimitOne>::value()),
                SameTypeAndValue(int64_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, uint64_t>, U64UpperLimitOne>::value()),
                SameTypeAndValue(1.0f));
}

TYPED_TEST(CastLikeOpTest, MaxGoodCappedByExplicitI64Limit) {
    struct I64UpperLimitOne : NoLowerLimit<int64_t> {
        static constexpr int64_t upper() { return 1; }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint32_t, int64_t>, I64UpperLimitOne>::value()),
                SameTypeAndValue(uint32_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, int64_t>, I64UpperLimitOne>::value()),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint64_t, int64_t>, I64UpperLimitOne>::value()),
                SameTypeAndValue(uint64_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, int64_t, int64_t>, I64UpperLimitOne>::value()),
                SameTypeAndValue(int64_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, float, int64_t>, I64UpperLimitOne>::value()),
                SameTypeAndValue(1.0f));
}

TYPED_TEST(CastLikeOpTest, MaxGoodCappedByExplicitI16Limit) {
    struct I16UpperLimitOne : NoLowerLimit<int16_t> {
        static constexpr int16_t upper() { return 1; }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, int16_t>, I16UpperLimitOne>::value()),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint32_t, int16_t>, I16UpperLimitOne>::value()),
                SameTypeAndValue(uint32_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, double, int16_t>, I16UpperLimitOne>::value()),
                SameTypeAndValue(1.0));
}

TYPED_TEST(CastLikeOpTest, MaxGoodCappedByExplicitU16Limit) {
    struct U16UpperLimitOne : NoLowerLimit<uint16_t> {
        static constexpr uint16_t upper() { return 1; }
    };

    EXPECT_THAT((MaxGood<Convert<TestFixture, int32_t, uint16_t>, U16UpperLimitOne>::value()),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, uint32_t, uint16_t>, U16UpperLimitOne>::value()),
                SameTypeAndValue(uint32_t{1}));

    EXPECT_THAT((MaxGood<Convert<TestFixture, double, uint16_t>, U16UpperLimitOne>::value()),
                SameTypeAndValue(1.0));
}

TYPED_TEST(CastLikeOpTest, MaxGoodForComplexOfTProvidesAnswerAsT) {
    EXPECT_THAT((MaxGood<Convert<TestFixture, std::complex<float>, std::complex<double>>>::value()),
                SameTypeAndValue(std::numeric_limits<float>::max()));

    EXPECT_THAT((MaxGood<Convert<TestFixture, std::complex<double>, std::complex<float>>>::value()),
                SameTypeAndValue(static_cast<double>(std::numeric_limits<float>::max())));
}

//
// Limits that need not contain zero.
//

TYPED_TEST(CastLikeOpTest, LimitsWithinSourceRangeAreUsedDirectly) {
    expect_safe_range(Convert<TestFixture, int16_t, int8_t>{},
                      IntegerLimits<int8_t, 5, 100>{},
                      int16_t{5},
                      int16_t{100});
    expect_safe_range(Convert<TestFixture, int16_t, int8_t>{},
                      IntegerLimits<int8_t, -100, -5>{},
                      int16_t{-100},
                      int16_t{-5});
    expect_safe_range(Convert<TestFixture, uint16_t, uint8_t>{},
                      IntegerLimits<uint8_t, 5, 100>{},
                      uint16_t{5},
                      uint16_t{100});
}

TYPED_TEST(CastLikeOpTest, LimitsPartlyOutsideSourceRangeAreClampedToSourceRange) {
    expect_safe_range(Convert<TestFixture, int8_t, int16_t>{},
                      IntegerLimits<int16_t, 5, 200>{},
                      int8_t{5},
                      int8_t{127});
    expect_safe_range(Convert<TestFixture, int8_t, int16_t>{},
                      IntegerLimits<int16_t, -200, -5>{},
                      int8_t{-128},
                      int8_t{-5});
    expect_safe_range(Convert<TestFixture, int8_t, uint16_t>{},
                      IntegerLimits<uint16_t, 5, 200>{},
                      int8_t{5},
                      int8_t{127});
}

TYPED_TEST(CastLikeOpTest, NoSafeInputIfLimitsEntirelyOutsideSourceRange) {
    expect_no_safe_input(Convert<TestFixture, int8_t, int16_t>{},
                         IntegerLimits<int16_t, 200, 300>{});
    expect_no_safe_input(Convert<TestFixture, int8_t, int16_t>{},
                         IntegerLimits<int16_t, -300, -200>{});
    expect_no_safe_input(Convert<TestFixture, uint8_t, int16_t>{},
                         IntegerLimits<int16_t, -200, -5>{});
    expect_no_safe_input(Convert<TestFixture, int8_t, uint16_t>{},
                         IntegerLimits<uint16_t, 200, 300>{});
}

TYPED_TEST(CastLikeOpTest, NoSafeInputIfLimitsAreInverted) {
    expect_no_safe_input(Convert<TestFixture, int32_t, int16_t>{}, IntegerLimits<int16_t, 6, 5>{});
}

TYPED_TEST(CastLikeOpTest, FloatLimitsRoundInwardForIntegralSource) {
    struct Limits2Point5To7Point5 {
        static constexpr double lower() { return 2.5; }
        static constexpr double upper() { return 7.5; }
    };
    expect_safe_range(
        Convert<TestFixture, int32_t, double>{}, Limits2Point5To7Point5{}, int32_t{3}, int32_t{7});

    struct LimitsMinus7Point5ToMinus2Point5 {
        static constexpr double lower() { return -7.5; }
        static constexpr double upper() { return -2.5; }
    };
    expect_safe_range(Convert<TestFixture, int32_t, double>{},
                      LimitsMinus7Point5ToMinus2Point5{},
                      int32_t{-7},
                      int32_t{-3});

    struct Limits2Point25To2Point75 {
        static constexpr double lower() { return 2.25; }
        static constexpr double upper() { return 2.75; }
    };
    expect_no_safe_input(Convert<TestFixture, int32_t, double>{}, Limits2Point25To2Point75{});

    struct LimitsAboveInt32 {
        static constexpr double lower() { return 3e9; }
        static constexpr double upper() { return 4e9; }
    };
    expect_no_safe_input(Convert<TestFixture, int32_t, double>{}, LimitsAboveInt32{});

    // 127.5 is within the range that `int8_t` covers, but no `int8_t` value is as big.
    struct LimitsJustAboveInt8Max {
        static constexpr double lower() { return 127.5; }
        static constexpr double upper() { return 200.0; }
    };
    expect_no_safe_input(Convert<TestFixture, int8_t, double>{}, LimitsJustAboveInt8Max{});
}

TYPED_TEST(CastLikeOpTest, IntegralLimitsRoundInwardForFloatingPointSource) {
    // Above 2^24, `float` can only represent even integers.
    constexpr auto TWO_TO_THE_24 = get_value<int32_t>(pow<24>(mag<2>()));

    using Limits1To3AboveTwoToThe24 = IntegerLimits<int32_t, TWO_TO_THE_24 + 1, TWO_TO_THE_24 + 3>;
    expect_safe_range(Convert<TestFixture, float, int32_t>{},
                      Limits1To3AboveTwoToThe24{},
                      static_cast<float>(TWO_TO_THE_24 + 2),
                      static_cast<float>(TWO_TO_THE_24 + 2));

    using LimitsOnlyOddInteger = IntegerLimits<int32_t, TWO_TO_THE_24 + 1, TWO_TO_THE_24 + 1>;
    expect_no_safe_input(Convert<TestFixture, float, int32_t>{}, LimitsOnlyOddInteger{});
}

TYPED_TEST(CastLikeOpTest, FloatingPointLimitsRoundInwardForNarrowerFloatingPointSource) {
    // `float` rounds 0.1 and 0.2 up, so the upper limit needs a step down.
    static_assert(static_cast<double>(0.1f) > 0.1, "Test premise: `float` rounds 0.1 up");
    static_assert(static_cast<double>(0.2f) > 0.2, "Test premise: `float` rounds 0.2 up");
    struct Limits0Point1To0Point2 {
        static constexpr double lower() { return 0.1; }
        static constexpr double upper() { return 0.2; }
    };
    expect_safe_range(Convert<TestFixture, float, double>{},
                      Limits0Point1To0Point2{},
                      0.1f,
                      std::nextafter(0.2f, 0.0f));

    // `float` rounds 0.7 and 0.9 down, so the lower limit needs a step up.
    static_assert(static_cast<double>(0.7f) < 0.7, "Test premise: `float` rounds 0.7 down");
    static_assert(static_cast<double>(0.9f) < 0.9, "Test premise: `float` rounds 0.9 down");
    struct Limits0Point7To0Point9 {
        static constexpr double lower() { return 0.7; }
        static constexpr double upper() { return 0.9; }
    };
    expect_safe_range(Convert<TestFixture, float, double>{},
                      Limits0Point7To0Point9{},
                      std::nextafter(0.7f, 1.0f),
                      0.9f);
}

TYPED_TEST(CastLikeOpTest, NoSafeInputIfFloatLimitsOutsideNarrowerFloatRange) {
    struct LimitsAboveFloat {
        static constexpr double lower() { return 1e300; }
        static constexpr double upper() { return 1e301; }
    };
    expect_no_safe_input(Convert<TestFixture, float, double>{}, LimitsAboveFloat{});

    struct LimitsBelowFloat {
        static constexpr double lower() { return -1e301; }
        static constexpr double upper() { return -1e300; }
    };
    expect_no_safe_input(Convert<TestFixture, float, double>{}, LimitsBelowFloat{});

    // These limits lie between two adjacent `float` values.
    struct LimitsBetweenFloats {
        static constexpr double lower() { return 0.10000000001; }
        static constexpr double upper() { return 0.10000000002; }
    };
    expect_no_safe_input(Convert<TestFixture, float, double>{}, LimitsBetweenFloats{});
}

// Check that the bounds are tight, using `std::nextafter` as an independent reference.  `MinGood`
// must be the smallest value of `T` that is at least the lower limit, and `MaxGood` must be the
// largest value of `T` that is at most the upper limit.
//
// We compare in `double`, so every value of `T`, and both limits, must be exact in `double`.
template <typename T>
T value_just_below(T x, IfIntegral) {
    return static_cast<T>(x - 1);
}
template <typename T>
T value_just_below(T x, IfNotIntegral) {
    return std::nextafter(x, std::numeric_limits<T>::lowest());
}
template <typename T>
T value_just_above(T x, IfIntegral) {
    return static_cast<T>(x + 1);
}
template <typename T>
T value_just_above(T x, IfNotIntegral) {
    return std::nextafter(x, std::numeric_limits<T>::max());
}

template <typename T, typename U, typename Limits>
void expect_cast_bounds_are_tight() {
    static_assert(std::numeric_limits<T>::digits <= std::numeric_limits<double>::digits,
                  "Values of T must be exact in double");

    using Op = StaticCast<T, U>;
    const T min_good = MinGood<Op, Limits>::value();
    const T max_good = MaxGood<Op, Limits>::value();
    const auto lower = static_cast<double>(Limits::lower());
    const auto upper = static_cast<double>(Limits::upper());

    ASSERT_THAT(min_good, Le(max_good)) << "Expected some safe input";

    EXPECT_THAT(static_cast<double>(min_good), Ge(lower));
    if (min_good != std::numeric_limits<T>::lowest()) {
        EXPECT_THAT(static_cast<double>(value_just_below(min_good, IntegralityTag<T>{})),
                    Lt(lower));
    }

    EXPECT_THAT(static_cast<double>(max_good), Le(upper));
    if (max_good != std::numeric_limits<T>::max()) {
        EXPECT_THAT(static_cast<double>(value_just_above(max_good, IntegralityTag<T>{})),
                    Gt(upper));
    }
}

TEST(StaticCast, BoundsAreTightForFloatSourceAndDoubleLimits) {
    struct A {
        static constexpr double lower() { return 0.1; }
        static constexpr double upper() { return 0.2; }
    };
    expect_cast_bounds_are_tight<float, double, A>();

    struct B {
        static constexpr double lower() { return -0.9; }
        static constexpr double upper() { return -0.7; }
    };
    expect_cast_bounds_are_tight<float, double, B>();

    // Within the range of subnormal `float` values.
    struct C {
        static constexpr double lower() { return -1e-40; }
        static constexpr double upper() { return 3e-41; }
    };
    expect_cast_bounds_are_tight<float, double, C>();

    struct D {
        static constexpr double lower() { return 1e38; }
        static constexpr double upper() { return 3e38; }
    };
    expect_cast_bounds_are_tight<float, double, D>();

    struct E {
        static constexpr double lower() { return -3.3e38; }
        static constexpr double upper() { return 1e-50; }
    };
    expect_cast_bounds_are_tight<float, double, E>();
}

TEST(StaticCast, BoundsAreTightForFloatSourceAndIntegralLimits) {
    expect_cast_bounds_are_tight<float, int32_t, IntegerLimits<int32_t, 16'777'217, 16'777'219>>();
    expect_cast_bounds_are_tight<float,
                                 int32_t,
                                 IntegerLimits<int32_t, -2'147'483'647, 2'147'483'647>>();
    expect_cast_bounds_are_tight<float,
                                 int32_t,
                                 IntegerLimits<int32_t, -1'000'000'007, -999'999'937>>();
    expect_cast_bounds_are_tight<float, uint32_t, IntegerLimits<uint32_t, 5, 4'000'000'001>>();
    expect_cast_bounds_are_tight<double, int32_t, IntegerLimits<int32_t, -5, 7>>();
}

TEST(StaticCast, BoundsAreTightForIntegralSourceAndFloatingPointLimits) {
    struct A {
        static constexpr double lower() { return -0.5; }
        static constexpr double upper() { return 0.5; }
    };
    expect_cast_bounds_are_tight<int16_t, double, A>();
    expect_cast_bounds_are_tight<uint8_t, double, A>();

    struct B {
        static constexpr double lower() { return 0.5; }
        static constexpr double upper() { return 254.5; }
    };
    expect_cast_bounds_are_tight<uint8_t, double, B>();
    expect_cast_bounds_are_tight<int8_t, double, B>();

    struct C {
        static constexpr double lower() { return -2'147'483'648.5; }
        static constexpr double upper() { return 2'147'483'647.5; }
    };
    expect_cast_bounds_are_tight<int32_t, double, C>();

    struct D {
        static constexpr float lower() { return -40'000.5f; }
        static constexpr float upper() { return -1.25f; }
    };
    expect_cast_bounds_are_tight<int16_t, float, D>();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MultiplyTypeBy` section:

//
// `MinGood<MultiplyTypeBy>`:
//

TEST(MultiplyTypeBy, MinGoodForUnlimitedUnsignedIsZero) {
    EXPECT_THAT(min_good_value(after_promoting<uint8_t>(multiply_type_by<int>(mag<1>()))),
                SameTypeAndValue(uint8_t{0}));

    EXPECT_THAT(min_good_value(after_promoting<uint16_t>(multiply_type_by<int>(mag<123>()))),
                SameTypeAndValue(uint16_t{0}));

    EXPECT_THAT(min_good_value(multiply_type_by<uint32_t>(mag<1>() / mag<234>())),
                SameTypeAndValue(uint32_t{0}));

    EXPECT_THAT(min_good_value(multiply_type_by<uint64_t>(-mag<1>())),
                SameTypeAndValue(uint64_t{0}));

    EXPECT_THAT(min_good_value(multiply_type_by<uint64_t>(-mag<543>())),
                SameTypeAndValue(uint64_t{0}));

    EXPECT_THAT(min_good_value(multiply_type_by<uint64_t>(-mag<1>() / mag<2>())),
                SameTypeAndValue(uint64_t{0}));
}

TEST(MultiplyTypeBy, MinGoodForUnlimitedSignedTimesPosIntIsLowerLimitDivByMag) {
    // Lower limit: -2^31.
    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(1_mag)),
                SameTypeAndValue(std::numeric_limits<int32_t>::lowest()));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(pow<30>(2_mag))),
                SameTypeAndValue(int32_t{-2}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(pow<30>(2_mag) + 1_mag)),
                SameTypeAndValue(int32_t{-1}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(pow<31>(2_mag) - 1_mag)),
                SameTypeAndValue(int32_t{-1}));
}

TEST(MultiplyTypeBy, MinGoodForUnlimitedSignedTimesNegativeIntIsUpperLimitDivByMag) {
    // Upper limit: 2^31 - 1.
    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(-1_mag)),
                SameTypeAndValue(int32_t{-std::numeric_limits<int32_t>::max()}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(-(pow<30>(2_mag) - 1_mag))),
                SameTypeAndValue(int32_t{-2}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(-pow<30>(2_mag))),
                SameTypeAndValue(int32_t{-1}));
}

TEST(MultiplyTypeBy, MinGoodForUnlimitedFloatTimesPosIrrationalBiggerThanOneIsLowerLimitDivByMag) {
    EXPECT_THAT(min_good_value(multiply_type_by<float>(PI)),
                FloatEq(std::numeric_limits<float>::lowest() / get_value<float>(PI)));
}

TEST(MultiplyTypeBy, MinGoodForUnlimitedFloatTimesNegIrrationalBiggerThanOneIsUpperLimitDivByMag) {
    EXPECT_THAT(min_good_value(multiply_type_by<float>(-PI)),
                FloatEq(std::numeric_limits<float>::max() / get_value<float>(-PI)));
}

TEST(MultiplyTypeBy, MinGoodForUnlimitedFloatTimesPosIrrationalSmallerThanOneIsLowerLimit) {
    constexpr auto m = mag<1>() / PI;
    EXPECT_THAT(min_good_value(multiply_type_by<float>(m)),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));
}

TEST(MultiplyTypeBy, MinGoodForUnlimitedFloatTimesNegIrrationalSmallerThanOneIsNegUpperLimit) {
    constexpr auto m = -mag<1>() / PI;
    EXPECT_THAT(min_good_value(multiply_type_by<float>(m)),
                SameTypeAndValue(-std::numeric_limits<float>::max()));
}

TEST(MultiplyTypeBy, MinGoodForUnlimitedIntTimesPosIrrationalIsZeroAsAPlaceholder) {
    // We can't even compute the overflow boundary for this kind of operation yet, so just return an
    // extremely conservative result of 0.
    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(PI)), SameTypeAndValue(int32_t{0}));
}

TEST(MultiplyTypeBy, MinGoodForSignedTimesPosIntIsLowerLimitDivByMag) {
    struct I32LowerLimitMinus24 : NoUpperLimit<int32_t> {
        static constexpr int32_t lower() { return -24; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(mag<1>()), I32LowerLimitMinus24{}),
                SameTypeAndValue(int32_t{-24}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(mag<8>()), I32LowerLimitMinus24{}),
                SameTypeAndValue(int32_t{-3}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(mag<24>()), I32LowerLimitMinus24{}),
                SameTypeAndValue(int32_t{-1}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(mag<25>()), I32LowerLimitMinus24{}),
                SameTypeAndValue(int32_t{0}));
}

TEST(MultiplyTypeBy, MinGoodForSignedTimesNegIntIsUpperLimitDivByMag) {
    struct I32UpperLimit24 : NoLowerLimit<int32_t> {
        static constexpr int32_t upper() { return 24; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(-mag<1>()), I32UpperLimit24{}),
                SameTypeAndValue(int32_t{-24}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(-mag<8>()), I32UpperLimit24{}),
                SameTypeAndValue(int32_t{-3}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(-mag<24>()), I32UpperLimit24{}),
                SameTypeAndValue(int32_t{-1}));

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(-mag<25>()), I32UpperLimit24{}),
                SameTypeAndValue(int32_t{0}));
}

TEST(MultiplyTypeBy, MinGoodForFloatTimesPosIntIsLowerLimitDivByMag) {
    struct FloatLowerLimitMinus64 : NoUpperLimit<float> {
        static constexpr float lower() { return -64.0f; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<float>(mag<1>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(-64.0f));

    EXPECT_THAT(min_good_value(multiply_type_by<float>(mag<8>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(-8.0f));

    EXPECT_THAT(min_good_value(multiply_type_by<float>(mag<64>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(-1.0f));

    EXPECT_THAT(min_good_value(multiply_type_by<float>(mag<128>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(-0.5f));
}

TEST(MultiplyTypeBy, MinGoodForFloatTimesNegIntIsUpperLimitDivByMag) {
    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<float>(-mag<1>()), FloatUpperLimit64{}),
                SameTypeAndValue(-64.0f));

    EXPECT_THAT(min_good_value(multiply_type_by<float>(-mag<8>()), FloatUpperLimit64{}),
                SameTypeAndValue(-8.0f));

    EXPECT_THAT(min_good_value(multiply_type_by<float>(-mag<64>()), FloatUpperLimit64{}),
                SameTypeAndValue(-1.0f));

    EXPECT_THAT(min_good_value(multiply_type_by<float>(-mag<128>()), FloatUpperLimit64{}),
                SameTypeAndValue(-0.5f));
}

TEST(MultiplyTypeBy, MinGoodForFloatTimesPosIrrationalBiggerThanOneIsLowerLimitDivByMag) {
    struct FloatLowerLimitMinus64 : NoUpperLimit<float> {
        static constexpr float lower() { return -64.0f; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<float>(PI), FloatLowerLimitMinus64{}),
                FloatEq(-64.0f / get_value<float>(PI)));
}

TEST(MultiplyTypeBy, MinGoodForFloatTimesNegIrrationalBiggerThanOneIsUpperLimitDivByMag) {
    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<float>(-PI), FloatUpperLimit64{}),
                FloatEq(64.0f / get_value<float>(-PI)));
}

TEST(MultiplyTypeBy, MinGoodForFloatTimesPosIrrationalSmallerThanOneIsClampedLowerLimit) {
    struct FloatLowerLimitMinus64 : NoUpperLimit<float> {
        static constexpr float lower() { return -64.0f; }
    };

    constexpr auto m_no_clamping = mag<1>() / PI;
    EXPECT_THAT(min_good_value(multiply_type_by<float>(m_no_clamping), FloatLowerLimitMinus64{}),
                FloatEq(-64.0f / get_value<float>(m_no_clamping)));

    constexpr auto m_clamping = mag<16>() * PI / highest_floating_point_as_mag<float>();
    ASSERT_THAT(is_positive(m_clamping), IsTrue());
    EXPECT_THAT(min_good_value(multiply_type_by<float>(m_clamping), FloatLowerLimitMinus64{}),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));
}

TEST(MultiplyTypeBy, MinGoodForFloatTimesNegIrrationalSmallerThanOneIsClampedUpperLimit) {
    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };

    constexpr auto m_no_clamping = -mag<1>() / PI;
    EXPECT_THAT(min_good_value(multiply_type_by<float>(m_no_clamping), FloatUpperLimit64{}),
                FloatEq(64.0f / get_value<float>(m_no_clamping)));

    constexpr auto m_clamping = mag<16>() * PI / lowest_floating_point_as_mag<float>();
    ASSERT_THAT(is_positive(m_clamping), IsFalse());
    EXPECT_THAT(min_good_value(multiply_type_by<float>(m_clamping), FloatUpperLimit64{}),
                SameTypeAndValue(-std::numeric_limits<float>::max()));
}

TEST(MultiplyTypeBy, MinGoodForUnsignedRespectsLowerLimitAboveZero) {
    struct U8LowerLimit5 : NoUpperLimit<uint8_t> {
        static constexpr uint8_t lower() { return 5; }
    };

    // `1 * 3` is below the limit, but `2 * 3` is not.
    EXPECT_THAT(
        min_good_value(after_promoting<uint8_t>(multiply_type_by<int>(mag<3>())), U8LowerLimit5{}),
        SameTypeAndValue(uint8_t{2}));
}

TEST(MultiplyTypeBy, MinGoodForSignedTimesNegIntRespectsUpperLimitBelowZero) {
    struct I8UpperLimitMinus5 : NoLowerLimit<int8_t> {
        static constexpr int8_t upper() { return -5; }
    };

    // `1 * (-3)` is above the limit, but `2 * (-3)` is not.
    EXPECT_THAT(min_good_value(after_promoting<int8_t>(multiply_type_by<int>(-mag<3>())),
                               I8UpperLimitMinus5{}),
                SameTypeAndValue(int8_t{2}));
}

TEST(MultiplyTypeBy, MinGoodForFloatTimesSmallFactorRespectsLowerLimitAboveZero) {
    struct FloatLowerLimit5 : NoUpperLimit<float> {
        static constexpr float lower() { return 5.0f; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<float>(mag<1>() / mag<4>()), FloatLowerLimit5{}),
                SameTypeAndValue(20.0f));
}

TEST(MultiplyTypeBy, NoSafeInputForUnsignedTimesNegativeIfLimitsExcludeZero) {
    struct U32LowerLimit5 : NoUpperLimit<uint32_t> {
        static constexpr uint32_t lower() { return 5; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<uint32_t>(-mag<3>()), U32LowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<uint32_t>::max()));
    EXPECT_THAT(max_good_value(multiply_type_by<uint32_t>(-mag<3>()), U32LowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<uint32_t>::lowest()));
}

TEST(MultiplyTypeBy, OnlyZeroIsSafeIfFactorIsTooBigToFit) {
    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(pow<31>(2_mag))),
                SameTypeAndValue(int32_t{0}));
    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(pow<31>(2_mag))),
                SameTypeAndValue(int32_t{0}));
}

TEST(MultiplyTypeBy, NoSafeInputIfLimitsExcludeZeroAndFactorIsTooBigToFit) {
    struct I32LowerLimit5 : NoUpperLimit<int32_t> {
        static constexpr int32_t lower() { return 5; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(pow<31>(2_mag)), I32LowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::max()));
    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(pow<31>(2_mag)), I32LowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::lowest()));
}

TEST(MultiplyTypeBy, NoSafeInputIfLimitsExcludeZeroForIntTimesIrrationalPlaceholder) {
    struct I32LowerLimit5 : NoUpperLimit<int32_t> {
        static constexpr int32_t lower() { return 5; }
    };

    EXPECT_THAT(min_good_value(multiply_type_by<int32_t>(PI), I32LowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::max()));
    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(PI), I32LowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::lowest()));
}

TEST(MultiplyTypeBy, NoSafeInputIfFloatTimesTinyFactorCannotReachLowerLimit) {
    struct FloatLowerLimit64 : NoUpperLimit<float> {
        static constexpr float lower() { return 64.0f; }
    };

    // Even the highest `float` times this factor is less than 64.
    constexpr auto m = mag<16>() * PI / highest_floating_point_as_mag<float>();
    EXPECT_THAT(min_good_value(multiply_type_by<float>(m), FloatLowerLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::max()));
    EXPECT_THAT(max_good_value(multiply_type_by<float>(m), FloatLowerLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));
}

TEST(MultiplyTypeBy, MinGoodForComplexOfTProvidesAnswerAsT) {
    EXPECT_THAT(min_good_value(multiply_type_by<std::complex<int32_t>>(mag<12>())),
                SameTypeAndValue(min_good_value(multiply_type_by<int32_t>(mag<12>()))));
}

//
// `MaxGood<MultiplyTypeBy>`:
//

TEST(MultiplyTypeBy, MaxGoodForUnlimitedUnsignedTimesNegativeIsZero) {
    EXPECT_THAT(max_good_value(multiply_type_by<uint32_t>(-mag<1>())),
                SameTypeAndValue(uint32_t{0}));

    EXPECT_THAT(max_good_value(multiply_type_by<uint64_t>(-mag<123>())),
                SameTypeAndValue(uint64_t{0}));

    EXPECT_THAT(max_good_value(multiply_type_by<uint32_t>(-mag<1>() / mag<234>())),
                SameTypeAndValue(uint32_t{0}));
}

TEST(MultiplyTypeBy, MaxGoodForUnlimitedUnsignedTimesPosIntIsUpperLimitDivByMag) {
    // Upper limit: 2^32 - 1.
    EXPECT_THAT(max_good_value(multiply_type_by<uint32_t>(1_mag)),
                SameTypeAndValue(std::numeric_limits<uint32_t>::max()));

    EXPECT_THAT(max_good_value(multiply_type_by<uint32_t>(pow<31>(2_mag) - 1_mag)),
                SameTypeAndValue(uint32_t{2}));

    EXPECT_THAT(max_good_value(multiply_type_by<uint32_t>(pow<31>(2_mag))),
                SameTypeAndValue(uint32_t{1}));

    EXPECT_THAT(max_good_value(multiply_type_by<uint32_t>(pow<32>(2_mag) - 1_mag)),
                SameTypeAndValue(uint32_t{1}));
}

TEST(MultiplyTypeBy, MaxGoodForUnlimitedSignedTimesPosIntIsUpperLimitDivByMag) {
    // Upper limit: 2^31 - 1.
    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(1_mag)),
                SameTypeAndValue(std::numeric_limits<int32_t>::max()));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(pow<30>(2_mag) - 1_mag)),
                SameTypeAndValue(int32_t{2}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(pow<30>(2_mag))),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(pow<31>(2_mag) - 1_mag)),
                SameTypeAndValue(int32_t{1}));
}

TEST(MultiplyTypeBy, MaxGoodForUnlimitedSignedTimesNegIntIsLowerLimitDivByMag) {
    // Lower limit: -2^31.
    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-1_mag)),
                SameTypeAndValue(std::numeric_limits<int32_t>::max()));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-2_mag)),
                SameTypeAndValue(int32_t{1 << 30}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-pow<30>(2_mag))),
                SameTypeAndValue(int32_t{2}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-(pow<30>(2_mag) + 1_mag))),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-(pow<31>(2_mag) - 1_mag))),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-pow<31>(2_mag))),
                SameTypeAndValue(int32_t{1}));
}

TEST(MultiplyTypeBy, MaxGoodForUnlimitedFloatTimesPosIrrationalBiggerThanOneIsUpperLimitDivByMag) {
    EXPECT_THAT(max_good_value(multiply_type_by<float>(PI)),
                FloatEq(std::numeric_limits<float>::max() / get_value<float>(PI)));
}

TEST(MultiplyTypeBy, MaxGoodForUnlimitedFloatTimesNegIrrationalBiggerThanOneIsLowerLimitDivByMag) {
    EXPECT_THAT(max_good_value(multiply_type_by<float>(-PI)),
                FloatEq(std::numeric_limits<float>::lowest() / get_value<float>(-PI)));
}

TEST(MultiplyTypeBy, MaxGoodForUnlimitedFloatTimesPosIrrationalSmallerThanOneIsUpperLimit) {
    constexpr auto m = mag<1>() / PI;
    EXPECT_THAT(max_good_value(multiply_type_by<float>(m)),
                SameTypeAndValue(std::numeric_limits<float>::max()));
}

TEST(MultiplyTypeBy, MaxGoodForUnlimitedFloatTimesNegIrrationalSmallerThanOneIsNegLowerLimit) {
    constexpr auto m = -mag<1>() / PI;
    EXPECT_THAT(max_good_value(multiply_type_by<float>(m)),
                SameTypeAndValue(-std::numeric_limits<float>::lowest()));
}

TEST(MultiplyTypeBy, MaxGoodForSignedTimesPosIntIsUpperLimitDivByMag) {
    struct I32UpperLimit24 : NoLowerLimit<int32_t> {
        static constexpr int32_t upper() { return 24; }
    };

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(mag<1>()), I32UpperLimit24{}),
                SameTypeAndValue(int32_t{24}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(mag<8>()), I32UpperLimit24{}),
                SameTypeAndValue(int32_t{3}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(mag<24>()), I32UpperLimit24{}),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(mag<25>()), I32UpperLimit24{}),
                SameTypeAndValue(int32_t{0}));
}

TEST(MultiplyTypeBy, MaxGoodForSignedTimesNegIntIsLowerLimitDivByMag) {
    struct I32LowerLimitMinus24 : NoUpperLimit<int32_t> {
        static constexpr int32_t lower() { return -24; }
    };

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-mag<1>()), I32LowerLimitMinus24{}),
                SameTypeAndValue(int32_t{24}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-mag<8>()), I32LowerLimitMinus24{}),
                SameTypeAndValue(int32_t{3}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-mag<24>()), I32LowerLimitMinus24{}),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(-mag<25>()), I32LowerLimitMinus24{}),
                SameTypeAndValue(int32_t{0}));
}

TEST(MultiplyTypeBy, MaxGoodForSignedTimesNumericLimitsLowestIsZeroIfNontrivialLowerLimit) {
    // Use the most liberal nontrivial lower limit imaginable.
    struct I32LowerLimitOfNegativeUpperLimit : NoUpperLimit<int32_t> {
        static constexpr int32_t lower() { return -std::numeric_limits<int32_t>::max(); }
    };

    constexpr auto I32_LOWEST =
        -mag<static_cast<uint64_t>(std::numeric_limits<int32_t>::max()) + 1u>();

    // To ensure test validity, make sure we get a nonzero value if the limits are trivial.
    ASSERT_THAT(max_good_value(multiply_type_by<int32_t>(I32_LOWEST)),
                SameTypeAndValue(int32_t{1}));

    EXPECT_THAT(
        max_good_value(multiply_type_by<int32_t>(I32_LOWEST), I32LowerLimitOfNegativeUpperLimit{}),
        SameTypeAndValue(int32_t{0}));
}

TEST(MultiplyTypeBy, MaxGoodForUnlimitedIntTimesPosIrrationalIsZeroAsAPlaceholder) {
    // We can't even compute the overflow boundary for this kind of operation yet, so just return an
    // extremely conservative result of 0.
    EXPECT_THAT(max_good_value(multiply_type_by<int32_t>(PI)), SameTypeAndValue(int32_t{0}));
}

TEST(MultiplyTypeBy, MaxGoodForFloatTimesPosIntIsUpperLimitDivByMag) {
    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };

    EXPECT_THAT(max_good_value(multiply_type_by<float>(mag<1>()), FloatUpperLimit64{}),
                SameTypeAndValue(64.0f));

    EXPECT_THAT(max_good_value(multiply_type_by<float>(mag<8>()), FloatUpperLimit64{}),
                SameTypeAndValue(8.0f));

    EXPECT_THAT(max_good_value(multiply_type_by<float>(mag<64>()), FloatUpperLimit64{}),
                SameTypeAndValue(1.0f));

    EXPECT_THAT(max_good_value(multiply_type_by<float>(mag<128>()), FloatUpperLimit64{}),
                SameTypeAndValue(0.5f));
}

TEST(MultiplyTypeBy, MaxGoodForFloatTimesNegIntIsLowerLimitDivByMag) {
    struct FloatLowerLimitMinus64 : NoUpperLimit<float> {
        static constexpr float lower() { return -64.0f; }
    };

    EXPECT_THAT(max_good_value(multiply_type_by<float>(-mag<1>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(64.0f));

    EXPECT_THAT(max_good_value(multiply_type_by<float>(-mag<8>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(8.0f));

    EXPECT_THAT(max_good_value(multiply_type_by<float>(-mag<64>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(1.0f));

    EXPECT_THAT(max_good_value(multiply_type_by<float>(-mag<128>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(0.5f));
}

TEST(MultiplyTypeBy, MaxGoodForFloatTimesPosIrrationalBiggerThanOneIsUpperLimitDivByMag) {
    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };

    EXPECT_THAT(max_good_value(multiply_type_by<float>(PI), FloatUpperLimit64{}),
                FloatEq(64.0f / get_value<float>(PI)));
}

TEST(MultiplyTypeBy, MaxGoodForFloatTimesNegIrrationalBiggerThanOneIsLowerLimitDivByMag) {
    struct FloatLowerLimitMinus64 : NoUpperLimit<float> {
        static constexpr float lower() { return -64.0f; }
    };

    EXPECT_THAT(max_good_value(multiply_type_by<float>(-PI), FloatLowerLimitMinus64{}),
                FloatEq(-64.0f / get_value<float>(-PI)));
}

TEST(MultiplyTypeBy, MaxGoodForFloatTimesPosIrrationalSmallerThanOneIsClampedUpperLimit) {
    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };

    constexpr auto m_no_clamping = mag<1>() / PI;
    EXPECT_THAT(max_good_value(multiply_type_by<float>(m_no_clamping), FloatUpperLimit64{}),
                FloatEq(64.0f / get_value<float>(m_no_clamping)));

    constexpr auto m_clamping = mag<16>() * PI / highest_floating_point_as_mag<float>();
    ASSERT_THAT(is_positive(m_clamping), IsTrue());
    EXPECT_THAT(max_good_value(multiply_type_by<float>(m_clamping), FloatUpperLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::max()));
}

TEST(MultiplyTypeBy, MaxGoodForFloatTimesNegIrrationalSmallerThanOneIsClampedLowerLimit) {
    struct FloatLowerLimitMinus64 : NoUpperLimit<float> {
        static constexpr float lower() { return -64.0f; }
    };

    constexpr auto m_no_clamping = -mag<1>() / PI;
    EXPECT_THAT(max_good_value(multiply_type_by<float>(m_no_clamping), FloatLowerLimitMinus64{}),
                FloatEq(-64.0f / get_value<float>(m_no_clamping)));

    constexpr auto m_clamping = mag<16>() * PI / lowest_floating_point_as_mag<float>();
    ASSERT_THAT(is_positive(m_clamping), IsFalse());
    EXPECT_THAT(max_good_value(multiply_type_by<float>(m_clamping), FloatLowerLimitMinus64{}),
                SameTypeAndValue(-std::numeric_limits<float>::lowest()));
}

TEST(MultiplyTypeBy, MaxGoodForSignedRespectsUpperLimitBelowZero) {
    struct I8UpperLimitMinus5 : NoLowerLimit<int8_t> {
        static constexpr int8_t upper() { return -5; }
    };

    // `-1 * 3` is above the limit, but `-2 * 3` is not.
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(multiply_type_by<int>(mag<3>())),
                               I8UpperLimitMinus5{}),
                SameTypeAndValue(int8_t{-2}));
    EXPECT_THAT(min_good_value(after_promoting<int8_t>(multiply_type_by<int>(mag<3>())),
                               I8UpperLimitMinus5{}),
                SameTypeAndValue(int8_t{-42}));
}

TEST(MultiplyTypeBy, MaxGoodForSignedTimesNegIntRespectsLowerLimitAboveZero) {
    struct I8LowerLimit5 : NoUpperLimit<int8_t> {
        static constexpr int8_t lower() { return 5; }
    };

    // `-1 * (-3)` is below the limit, but `-2 * (-3)` is not.
    EXPECT_THAT(
        max_good_value(after_promoting<int8_t>(multiply_type_by<int>(-mag<3>())), I8LowerLimit5{}),
        SameTypeAndValue(int8_t{-2}));
    EXPECT_THAT(
        min_good_value(after_promoting<int8_t>(multiply_type_by<int>(-mag<3>())), I8LowerLimit5{}),
        SameTypeAndValue(int8_t{-42}));
}

TEST(MultiplyTypeBy, MaxGoodForFloatTimesSmallNegativeFactorRespectsLowerLimitAboveZero) {
    struct FloatLowerLimit5 : NoUpperLimit<float> {
        static constexpr float lower() { return 5.0f; }
    };

    EXPECT_THAT(max_good_value(multiply_type_by<float>(-mag<1>() / mag<4>()), FloatLowerLimit5{}),
                SameTypeAndValue(-20.0f));
    EXPECT_THAT(min_good_value(multiply_type_by<float>(-mag<1>() / mag<4>()), FloatLowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));
}

TEST(MultiplyTypeBy, MaxGoodForComplexOfTProvidesAnswerAsT) {
    EXPECT_THAT(max_good_value(multiply_type_by<std::complex<int32_t>>(mag<12>())),
                SameTypeAndValue(max_good_value(multiply_type_by<int32_t>(mag<12>()))));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `DivideTypeByInteger` section:

//
// `MinGood<DivideTypeByInteger>`:
//

TEST(DivideTypeByInteger, MinGoodForUnlimitedUnsignedIsZero) {
    EXPECT_THAT(min_good_value(after_promoting<uint8_t>(divide_type_by_integer<int>(mag<1>()))),
                SameTypeAndValue(uint8_t{0}));

    EXPECT_THAT(min_good_value(after_promoting<uint16_t>(divide_type_by_integer<int>(mag<123>()))),
                SameTypeAndValue(uint16_t{0}));
}

TEST(DivideTypeByInteger, MinGoodForUnsignedRespectsLowerLimitAboveZero) {
    struct U8LowerLimit5 : NoUpperLimit<uint8_t> {
        static constexpr uint8_t lower() { return 5; }
    };

    EXPECT_THAT(min_good_value(after_promoting<uint8_t>(divide_type_by_integer<int>(mag<3>())),
                               U8LowerLimit5{}),
                SameTypeAndValue(uint8_t{15}));
}

TEST(DivideTypeByInteger, MinGoodForSignedDivByMinusOneExcludesLowest) {
    // `lowest / -1` would be `max + 1`.
    EXPECT_THAT(min_good_value(divide_type_by_integer<int32_t>(-mag<1>())),
                SameTypeAndValue(-std::numeric_limits<int32_t>::max()));
}

TEST(DivideTypeByInteger, NoSafeInputMakesMinGoodHighestAndMaxGoodLowest) {
    // Only `lowest / -1` could give `lowest`, and that overflows.  So no input is safe.
    struct I32OnlyLowest {
        static constexpr int32_t lower() { return std::numeric_limits<int32_t>::lowest(); }
        static constexpr int32_t upper() { return std::numeric_limits<int32_t>::lowest(); }
    };

    EXPECT_THAT(min_good_value(divide_type_by_integer<int32_t>(-mag<1>()), I32OnlyLowest{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::max()));
    EXPECT_THAT(max_good_value(divide_type_by_integer<int32_t>(-mag<1>()), I32OnlyLowest{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::lowest()));
}

TEST(DivideTypeByInteger, NoSafeInputIfLimitsExcludeZeroAndDivisorIsTooBigToFit) {
    // Dividing by 2^31 always gives 0 for `int32_t`.
    struct I32LowerLimit5 : NoUpperLimit<int32_t> {
        static constexpr int32_t lower() { return 5; }
    };

    EXPECT_THAT(min_good_value(divide_type_by_integer<int32_t>(pow<31>(2_mag)), I32LowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::max()));
    EXPECT_THAT(max_good_value(divide_type_by_integer<int32_t>(pow<31>(2_mag)), I32LowerLimit5{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::lowest()));
}

TEST(DivideTypeByInteger, EveryInputIsSafeIfLimitsTouchZeroAndDivisorIsTooBigToFit) {
    // Dividing by 2^31 always gives 0 for `int32_t`, so a limit of exactly 0 excludes no input.
    // (Note that _multiplying_ by a factor too big to fit would make every nonzero input unsafe.)
    EXPECT_THAT(min_good_value(divide_type_by_integer<int32_t>(pow<31>(2_mag)),
                               LowerLimitOfZero<int32_t>{}),
                SameTypeAndValue(std::numeric_limits<int32_t>::lowest()));

    struct I32UpperLimitOfZero : NoLowerLimit<int32_t> {
        static constexpr int32_t upper() { return 0; }
    };
    EXPECT_THAT(
        max_good_value(divide_type_by_integer<int32_t>(pow<31>(2_mag)), I32UpperLimitOfZero{}),
        SameTypeAndValue(std::numeric_limits<int32_t>::max()));
}

TEST(DivideTypeByInteger, MinGoodForSignedDivByPosIntIsCappedLowerLimitTimesMagInv) {
    struct I8LowerLimitMinus16 : NoUpperLimit<int8_t> {
        static constexpr int8_t lower() { return -16; }
    };

    // Integer division truncates toward zero, so the quotient stays at the limit for inputs up to
    // (divisor - 1) beyond the limit times the divisor.
    EXPECT_THAT(min_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<2>())),
                               I8LowerLimitMinus16{}),
                SameTypeAndValue(int8_t{-33}));

    EXPECT_THAT(min_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<8>())),
                               I8LowerLimitMinus16{}),
                SameTypeAndValue(int8_t{-128}));

    // Clamped case.
    EXPECT_THAT(min_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<9>())),
                               I8LowerLimitMinus16{}),
                SameTypeAndValue(int8_t{-128}));
}

TEST(DivideTypeByInteger, MinGoodForSignedDivByNegativeIntIsCappedUpperLimitTimesMagInv) {
    struct I8UpperLimit16 : NoLowerLimit<int8_t> {
        static constexpr int8_t upper() { return 16; }
    };

    // Integer division truncates toward zero, so the quotient stays at the limit for inputs up to
    // (divisor - 1) beyond the limit times the divisor.
    EXPECT_THAT(min_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(-mag<2>())),
                               I8UpperLimit16{}),
                SameTypeAndValue(int8_t{-33}));

    EXPECT_THAT(min_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(-mag<8>())),
                               I8UpperLimit16{}),
                SameTypeAndValue(int8_t{-128}));

    // Clamped case.
    EXPECT_THAT(min_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(-mag<9>())),
                               I8UpperLimit16{}),
                SameTypeAndValue(int8_t{-128}));
}

TEST(DivideTypeByInteger, MinGoodForFloatDivByPosIntIsCappedLowerLimitTimesMagInv) {
    struct FloatLowerLimitMinus64 : NoUpperLimit<float> {
        static constexpr float lower() { return -64.0f; }
    };

    EXPECT_THAT(min_good_value(divide_type_by_integer<float>(mag<2>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(-128.0f));

    EXPECT_THAT(min_good_value(divide_type_by_integer<float>(mag<8>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(-512.0f));

    // Clamped cases.
    constexpr auto m = highest_floating_point_as_mag<float>() / mag<64>();
    ASSERT_THAT(is_integer(m), IsTrue());
    EXPECT_THAT(
        min_good_value(divide_type_by_integer<float>(m / mag<2>()), FloatLowerLimitMinus64{}),
        SameTypeAndValue(std::numeric_limits<float>::lowest() / 2.0f));
    EXPECT_THAT(min_good_value(divide_type_by_integer<float>(m), FloatLowerLimitMinus64{}),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));
    EXPECT_THAT(
        min_good_value(divide_type_by_integer<float>(m * mag<2>()), FloatLowerLimitMinus64{}),
        SameTypeAndValue(std::numeric_limits<float>::lowest()));
}

TEST(DivideTypeByInteger, MinGoodForFloatDivByNegIntIsCappedUpperLimitTimesMagInv) {
    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };

    EXPECT_THAT(min_good_value(divide_type_by_integer<float>(-mag<2>()), FloatUpperLimit64{}),
                SameTypeAndValue(-128.0f));

    EXPECT_THAT(min_good_value(divide_type_by_integer<float>(-mag<8>()), FloatUpperLimit64{}),
                SameTypeAndValue(-512.0f));

    // Clamped cases.
    constexpr auto m = lowest_floating_point_as_mag<float>() / mag<64>();
    ASSERT_THAT(is_integer(m), IsTrue());
    EXPECT_THAT(min_good_value(divide_type_by_integer<float>(m / mag<2>()), FloatUpperLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::lowest() / 2.0f));
    EXPECT_THAT(min_good_value(divide_type_by_integer<float>(m), FloatUpperLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));
    EXPECT_THAT(min_good_value(divide_type_by_integer<float>(m * mag<2>()), FloatUpperLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::lowest()));
}

TEST(DivideTypeByInteger, MinGoodForComplexOfTProvidesAnswerAsT) {
    EXPECT_THAT(min_good_value(divide_type_by_integer<std::complex<int32_t>>(mag<12>())),
                SameTypeAndValue(min_good_value(divide_type_by_integer<int32_t>(mag<12>()))));
}

//
// `MaxGood<DivideTypeByInteger>`:
//

TEST(DivideTypeByInteger, MaxGoodForUnsignedDivByNegIntIsOneLessThanAbsOfDivisor) {
    // Every positive quotient becomes negative, which overflows an unsigned type.  But integer
    // division truncates toward zero, so the inputs below `|M|` all give a quotient of zero.
    EXPECT_THAT(max_good_value(divide_type_by_integer<uint32_t>(-mag<1>())),
                SameTypeAndValue(uint32_t{0}));

    EXPECT_THAT(max_good_value(divide_type_by_integer<uint32_t>(-mag<123>())),
                SameTypeAndValue(uint32_t{122}));
}

TEST(DivideTypeByInteger, MaxGoodForUnlimitedUnsignedDivByPosIntIsUpperLimit) {
    EXPECT_THAT(max_good_value(after_promoting<uint8_t>(divide_type_by_integer<int>(mag<1>()))),
                SameTypeAndValue(uint8_t{255}));

    EXPECT_THAT(max_good_value(after_promoting<uint8_t>(divide_type_by_integer<int>(mag<2>()))),
                SameTypeAndValue(uint8_t{255}));

    EXPECT_THAT(max_good_value(after_promoting<uint8_t>(divide_type_by_integer<int>(mag<8>()))),
                SameTypeAndValue(uint8_t{255}));

    EXPECT_THAT(max_good_value(after_promoting<uint8_t>(divide_type_by_integer<int>(mag<255>()))),
                SameTypeAndValue(uint8_t{255}));
}

TEST(DivideTypeByInteger, MaxGoodForIntDivByTooBigNumberIsUpperLimitOfType) {
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<128>()))),
                SameTypeAndValue(int8_t{127}));

    struct Int8UpperLimit50 : NoLowerLimit<int8_t> {
        static constexpr int8_t upper() { return 50; }
    };
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<128>())),
                               Int8UpperLimit50{}),
                SameTypeAndValue(int8_t{127}));
}

TEST(DivideTypeByInteger, MaxGoodForFloatDivByTooBigNumberIsUpperLimitOfType) {
    constexpr auto m = pow<40>(mag<10>());
    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(m)),
                SameTypeAndValue(std::numeric_limits<float>::max()));

    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };
    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(m), FloatUpperLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::max()));
}

TEST(DivideTypeByInteger, MaxGoodForUnlimitedSignedDivNegIntIsClampedLowerLimit) {
    EXPECT_THAT(max_good_value(divide_type_by_integer<int>(-mag<12>())),
                SameTypeAndValue(std::numeric_limits<int>::max()));
}

TEST(DivideTypeByInteger, MaxGoodForSignedDivByPosIntIsCappedUpperLimitTimesMagInv) {
    struct I8UpperLimit16 : NoLowerLimit<int8_t> {
        static constexpr int8_t upper() { return 16; }
    };

    // Integer division truncates toward zero, so the quotient stays at the limit for inputs up to
    // (divisor - 1) beyond the limit times the divisor.
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<2>())),
                               I8UpperLimit16{}),
                SameTypeAndValue(int8_t{33}));

    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<7>())),
                               I8UpperLimit16{}),
                SameTypeAndValue(int8_t{118}));

    // Clamped cases.
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<8>())),
                               I8UpperLimit16{}),
                SameTypeAndValue(int8_t{127}));
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<9>())),
                               I8UpperLimit16{}),
                SameTypeAndValue(int8_t{127}));
}

TEST(DivideTypeByInteger, MaxGoodForSignedDivByNegativeIntIsCappedLowerLimitTimesMagInv) {
    struct I8LowerLimitMinus16 : NoUpperLimit<int8_t> {
        static constexpr int8_t lower() { return -16; }
    };

    // Integer division truncates toward zero, so the quotient stays at the limit for inputs up to
    // (divisor - 1) beyond the limit times the divisor.
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(-mag<2>())),
                               I8LowerLimitMinus16{}),
                SameTypeAndValue(int8_t{33}));

    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(-mag<7>())),
                               I8LowerLimitMinus16{}),
                SameTypeAndValue(int8_t{118}));

    // Clamped cases.
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(-mag<8>())),
                               I8LowerLimitMinus16{}),
                SameTypeAndValue(int8_t{127}));
    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(-mag<9>())),
                               I8LowerLimitMinus16{}),
                SameTypeAndValue(int8_t{127}));
}

TEST(DivideTypeByInteger, MaxGoodForFloatDivByPosIntIsCappedUpperLimitTimesMagInv) {
    struct FloatUpperLimit64 : NoLowerLimit<float> {
        static constexpr float upper() { return 64.0f; }
    };

    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(mag<2>()), FloatUpperLimit64{}),
                SameTypeAndValue(128.0f));

    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(mag<8>()), FloatUpperLimit64{}),
                SameTypeAndValue(512.0f));

    // Clamped cases.
    constexpr auto m = highest_floating_point_as_mag<float>() / mag<64>();
    ASSERT_THAT(is_integer(m), IsTrue());
    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(m / mag<2>()), FloatUpperLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::max() / 2.0f));
    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(m), FloatUpperLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::max()));
    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(m * mag<2>()), FloatUpperLimit64{}),
                SameTypeAndValue(std::numeric_limits<float>::max()));
}

TEST(DivideTypeByInteger, MaxGoodForFloatDivByNegIntIsCappedLowerLimitTimesMagInv) {
    struct FloatLowerLimitMinus64 : NoUpperLimit<float> {
        static constexpr float lower() { return -64.0f; }
    };

    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(-mag<2>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(128.0f));

    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(-mag<8>()), FloatLowerLimitMinus64{}),
                SameTypeAndValue(512.0f));

    // Clamped cases.
    constexpr auto m = lowest_floating_point_as_mag<float>() / mag<64>();
    ASSERT_THAT(is_integer(m), IsTrue());
    EXPECT_THAT(
        max_good_value(divide_type_by_integer<float>(m / mag<2>()), FloatLowerLimitMinus64{}),
        SameTypeAndValue(std::numeric_limits<float>::max() / 2.0f));
    EXPECT_THAT(max_good_value(divide_type_by_integer<float>(m), FloatLowerLimitMinus64{}),
                SameTypeAndValue(std::numeric_limits<float>::max()));
    EXPECT_THAT(
        max_good_value(divide_type_by_integer<float>(m * mag<2>()), FloatLowerLimitMinus64{}),
        SameTypeAndValue(std::numeric_limits<float>::max()));
}

TEST(DivideTypeByInteger, MaxGoodForSignedRespectsUpperLimitBelowZero) {
    struct I8UpperLimitMinus5 : NoLowerLimit<int8_t> {
        static constexpr int8_t upper() { return -5; }
    };

    EXPECT_THAT(max_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<3>())),
                               I8UpperLimitMinus5{}),
                SameTypeAndValue(int8_t{-15}));
    EXPECT_THAT(min_good_value(after_promoting<int8_t>(divide_type_by_integer<int>(mag<3>())),
                               I8UpperLimitMinus5{}),
                SameTypeAndValue(int8_t{-128}));
}

TEST(DivideTypeByInteger, MaxGoodForComplexOfTProvidesAnswerAsT) {
    EXPECT_THAT(max_good_value(divide_type_by_integer<std::complex<int32_t>>(mag<12>())),
                SameTypeAndValue(max_good_value(divide_type_by_integer<int32_t>(mag<12>()))));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AddToType` section:
//
// `x + M` is within the limits exactly when `x` is within the limits minus `M`.

TEST(AddToType, AddingPositiveToUnlimitedTypeLowersMaxGood) {
    expect_safe_range(add_to_type<int32_t>(mag<10>()),
                      std::numeric_limits<int32_t>::lowest(),
                      std::numeric_limits<int32_t>::max() - 10);
    expect_safe_range(
        add_to_type<uint32_t>(mag<10>()), uint32_t{0}, std::numeric_limits<uint32_t>::max() - 10u);
}

TEST(AddToType, AddingNegativeToUnlimitedTypeRaisesMinGood) {
    expect_safe_range(add_to_type<int32_t>(-mag<10>()),
                      std::numeric_limits<int32_t>::lowest() + 10,
                      std::numeric_limits<int32_t>::max());

    // `x - 10` would wrap around for any unsigned `x` below 10.
    expect_safe_range(
        add_to_type<uint32_t>(-mag<10>()), uint32_t{10}, std::numeric_limits<uint32_t>::max());
}

TEST(AddToType, LimitsExcludingZeroAreShiftedByMinusM) {
    expect_safe_range(add_to_type<int32_t>(mag<10>()), IntegerLimits<int32_t, 5, 200>{}, -5, 190);
    expect_safe_range(
        add_to_type<int32_t>(mag<10>()), IntegerLimits<int32_t, -200, -5>{}, -210, -15);
    expect_safe_range(add_to_type<int32_t>(-mag<10>()), IntegerLimits<int32_t, 5, 200>{}, 15, 210);
    expect_safe_range(add_to_type<uint32_t>(-mag<10>()),
                      IntegerLimits<uint32_t, 5, 200>{},
                      uint32_t{15},
                      uint32_t{210});
}

TEST(AddToType, ShiftedLimitsBeyondRangeOfTypeAreClamped) {
    // The lower limit minus 100 is below the range, so every input is big enough.
    expect_safe_range(add_to_type<int32_t>(mag<100>()),
                      IntegerLimits<int32_t, -2'147'483'600, 0>{},
                      std::numeric_limits<int32_t>::lowest(),
                      int32_t{-100});

    // The upper limit plus 100 is above the range, so every input is small enough.
    expect_safe_range(add_to_type<int32_t>(-mag<100>()),
                      IntegerLimits<int32_t, 0, 2'147'483'600>{},
                      int32_t{100},
                      std::numeric_limits<int32_t>::max());
}

TEST(AddToType, NoSafeInputIfShiftedLimitsAreEntirelyOutsideRangeOfType) {
    expect_no_safe_input(add_to_type<int32_t>(mag<100>()),
                         IntegerLimits<int32_t, -2'147'483'648, -2'147'483'600>{});
    expect_no_safe_input(add_to_type<int32_t>(-mag<100>()),
                         IntegerLimits<int32_t, 2'147'483'600, 2'147'483'647>{});

    // `x + 10` can't be below 10 for any unsigned `x`.
    expect_no_safe_input(add_to_type<uint32_t>(mag<10>()), IntegerLimits<uint32_t, 0, 9>{});
}

TEST(AddToType, NoSafeInputIfAbsOfMagnitudeIsTooBigToFit) {
    expect_no_safe_input(add_to_type<int32_t>(mag<3'000'000'000>()), ImplicitLimits<int32_t>{});
    expect_no_safe_input(add_to_type<uint32_t>(-mag<5'000'000'000>()), ImplicitLimits<uint32_t>{});
}

TEST(AddToType, NoSafeInputIfAbsOfMagnitudeCannotBeRepresented) {
    // This is conservative: really, `x + (-2^31)` is fine for any non-negative `x`.  But
    // `AddToType` adds or subtracts `Abs<M>`, and `2^31` doesn't fit in `int32_t`, so it can't
    // compute the result for any input.  (The value `-2^31` itself does fit.)
    expect_no_safe_input(add_to_type<int32_t>(-pow<31>(2_mag)), ImplicitLimits<int32_t>{});
}

TEST(AddToType, LimitsAreShiftedForFloatingPointTypes) {
    expect_safe_range(
        add_to_type<double>(mag<3>() / mag<2>()), IntegerLimits<double, 0, 10>{}, -1.5, 8.5);
    expect_safe_range(
        add_to_type<double>(-mag<3>() / mag<2>()), IntegerLimits<double, 0, 10>{}, 1.5, 11.5);
}

TEST(AddToType, AddingMagnitudeNearHighestFloatLeavesNoRoomAbove) {
    // `x + (max / 2)` overflows for `x` above `max / 2`.
    constexpr auto HALF_MAX = highest_floating_point_as_mag<float>() / mag<2>();
    expect_safe_range(add_to_type<float>(HALF_MAX),
                      std::numeric_limits<float>::lowest(),
                      std::numeric_limits<float>::max() / 2.0f);
    expect_safe_range(add_to_type<float>(-HALF_MAX),
                      std::numeric_limits<float>::lowest() / 2.0f,
                      std::numeric_limits<float>::max());
}

TEST(AddToType, MinGoodAndMaxGoodForComplexOfTProvidesAnswerAsT) {
    EXPECT_THAT(min_good_value(add_to_type<std::complex<int32_t>>(-mag<12>())),
                SameTypeAndValue(min_good_value(add_to_type<int32_t>(-mag<12>()))));
    EXPECT_THAT(max_good_value(add_to_type<std::complex<int32_t>>(mag<12>())),
                SameTypeAndValue(max_good_value(add_to_type<int32_t>(mag<12>()))));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `OpSequence` section:

//
// `MinGood<OpSequence>`:
//

TEST(OpSequence, MinGoodForSequenceOfSingleOpIsMinGoodForThatOp) {
    auto expect_min_good_for_sequence_of_only_this_is_min_good_for_this = [](auto op) {
        EXPECT_THAT(min_good_value(op_sequence(op)), SameTypeAndValue(min_good_value(op)));
    };

    expect_min_good_for_sequence_of_only_this_is_min_good_for_this(
        after_promoting<uint8_t>(multiply_type_by<int>(mag<1>())));

    expect_min_good_for_sequence_of_only_this_is_min_good_for_this(StaticCast<int16_t, float>{});
}

TEST(OpSequence, MinGoodForDivideThenNarrowIsLimitsOfTypeIfDivisorIsBigEnough) {
    constexpr auto div_op = after_promoting<int16_t>(divide_type_by_integer<int>(mag<1000>()));
    EXPECT_THAT(min_good_value(op_sequence(div_op, static_cast_output_type_to<int8_t>(div_op))),
                SameTypeAndValue(std::numeric_limits<int16_t>::min()));
}

TEST(OpSequence, MinGoodForDivideThenNarrowIsScaledUpDestinationBoundIfDivisorIsSmallEnough) {
    // Integer division truncates toward zero: `-1289 / 10` is `-128`, which fits in `int8_t`.
    constexpr auto div_op = after_promoting<int16_t>(divide_type_by_integer<int>(mag<10>()));
    EXPECT_THAT(min_good_value(op_sequence(div_op, static_cast_output_type_to<int8_t>(div_op))),
                SameTypeAndValue(int16_t{-1289}));
}

TEST(OpSequence, MinGoodOfStaticCastSequenceIsMostConstrainingType) {
    EXPECT_THAT(min_good_value(op_sequence(StaticCast<int64_t, float>{},
                                           StaticCast<float, int32_t>{},
                                           StaticCast<int32_t, int16_t>{},
                                           StaticCast<int16_t, double>{})),
                SameTypeAndValue(static_cast<int64_t>(std::numeric_limits<int16_t>::min())));
}

TEST(OpSequence, MinGoodIsZeroIfUnsignedTypeFoundOnBothSidesOfNegativeMultiplication) {
    constexpr auto mul_op = after_promoting<int16_t>(multiply_type_by<int>(-mag<1>() / mag<234>()));
    EXPECT_THAT(min_good_value(op_sequence(StaticCast<int64_t, float>{},
                                           StaticCast<float, uint32_t>{},
                                           StaticCast<uint32_t, int16_t>{},
                                           mul_op,
                                           static_cast_output_type_to<double>(mul_op),
                                           StaticCast<double, uint8_t>{},
                                           StaticCast<uint8_t, int32_t>{})),
                SameTypeAndValue(int64_t{0}));
}

//
// `MaxGood<OpSequence>`:
//

TEST(OpSequence, MaxGoodForSequenceOfSingleOpIsMaxGoodForThatOp) {
    auto expect_max_good_for_sequence_of_only_this_is_max_good_for_this = [](auto op) {
        EXPECT_THAT(max_good_value(op_sequence(op)), SameTypeAndValue(max_good_value(op)));
    };

    expect_max_good_for_sequence_of_only_this_is_max_good_for_this(
        after_promoting<uint8_t>(multiply_type_by<int>(mag<1>())));

    expect_max_good_for_sequence_of_only_this_is_max_good_for_this(StaticCast<int16_t, float>{});
}

TEST(OpSequence, MaxGoodForDivideThenNarrowIsLimitsOfTypeIfDivisorIsBigEnough) {
    constexpr auto div_op = after_promoting<uint16_t>(divide_type_by_integer<int>(mag<1000>()));
    EXPECT_THAT(max_good_value(op_sequence(div_op, static_cast_output_type_to<uint8_t>(div_op))),
                SameTypeAndValue(std::numeric_limits<uint16_t>::max()));
}

TEST(OpSequence, MaxGoodForDivideThenNarrowIsScaledDownDestinationBoundIfDivisorIsSmallEnough) {
    // Integer division truncates toward zero: `2559 / 10` is `255`, which fits in `uint8_t`.
    constexpr auto div_op = after_promoting<uint16_t>(divide_type_by_integer<int>(mag<10>()));
    EXPECT_THAT(max_good_value(op_sequence(div_op, static_cast_output_type_to<uint8_t>(div_op))),
                SameTypeAndValue(uint16_t{2559}));
}

TEST(OpSequence, MaxGoodOfStaticCastSequenceIsMostConstrainingType) {
    EXPECT_THAT(max_good_value(op_sequence(StaticCast<int64_t, float>{},
                                           StaticCast<float, uint32_t>{},
                                           StaticCast<uint32_t, int16_t>{},
                                           StaticCast<int16_t, double>{})),
                SameTypeAndValue(static_cast<int64_t>(std::numeric_limits<int16_t>::max())));
}

TEST(OpSequence, MaxGoodIsDivisorMinusOneIfUnsignedTypeFoundOnBothSidesOfNegativeDivision) {
    // The unsigned type after the division makes every negative quotient overflow.  Integer
    // division truncates toward zero, so the quotient is zero (not negative) up to `233 / -234`.
    constexpr auto div_op = after_promoting<int16_t>(divide_type_by_integer<int>(-mag<234>()));
    EXPECT_THAT(max_good_value(op_sequence(StaticCast<int64_t, float>{},
                                           StaticCast<float, uint32_t>{},
                                           StaticCast<uint32_t, int16_t>{},
                                           div_op,
                                           static_cast_output_type_to<double>(div_op),
                                           StaticCast<double, uint8_t>{},
                                           StaticCast<uint8_t, int32_t>{})),
                SameTypeAndValue(int64_t{233}));
}

TEST(OpSequence, DividingByTooBigNumberResetsTheLimitToTheMax) {
    // We are multiplying a promotable integer type by a rational magnitude, whose denominator is
    // too big to fit even in the promoted type.  Steps are:
    //
    // 1. Static cast to the promoted type.
    // 2. Multiply by numerator.
    // 3. Divide by (huge) denominator.
    // 4. Static cast back to the original type.
    //
    // Step 4 imposes a limit of the max of the (tiny) original type.  But in dividing by the (huge)
    // denominator in step 3, _every_ value will end up in the range of the destination type
    // (because they'll all be trivial: 0), so the limit should expand to be the max of the promoted
    // type.  We can tell the difference because step 2 multiplies by an integer, whose effect on
    // the _limit_ is to _divide_ by that integer.  The key is to make sure we're dividing that
    // expanded limit, and not the tiny limit of the original type.
    EXPECT_THAT(max_good_value(op_sequence(StaticCast<int8_t, int>{},
                                           multiply_type_by<int>(mag<3>()),
                                           divide_type_by_integer<int>(pow<400>(mag<10>())),
                                           StaticCast<int, int8_t>{})),
                SameTypeAndValue(std::numeric_limits<int8_t>::max()));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CanOverflowBelow` section:

TEST(CanOverflowBelow, TrueIfValueCanBeSmallEnoughToGoOutsideBounds) {
    EXPECT_THAT(can_overflow_below(multiply_type_by<int32_t>(mag<2>())), IsTrue());
}

TEST(CanOverflowBelow, TrueForOverflowableStdComplex) {
    EXPECT_THAT(can_overflow_below(multiply_type_by<std::complex<int8_t>>(mag<2>())), IsTrue());
}

TEST(CanOverflowBelow, FalseIfValueCannotBeSmallEnoughToGoOutsideBounds) {
    EXPECT_THAT(can_overflow_below(after_promoting<uint8_t>(multiply_type_by<int>(mag<8>()))),
                IsFalse());
    EXPECT_THAT(can_overflow_below(multiply_type_by<double>(mag<1>() / PI)), IsFalse());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CanOverflowAbove` section:

TEST(CanOverflowAbove, TrueIfValueCanBeBigEnoughToGoOutsideBounds) {
    EXPECT_THAT(can_overflow_above(multiply_type_by<int32_t>(mag<2>())), IsTrue());
}

TEST(CanOverflowAbove, TrueForOverflowableStdComplex) {
    EXPECT_THAT(can_overflow_above(multiply_type_by<std::complex<int8_t>>(mag<2>())), IsTrue());
}

TEST(CanOverflowAbove, FalseIfValueCannotBeBigEnoughToGoOutsideBounds) {
    EXPECT_THAT(can_overflow_above(after_promoting<uint8_t>(divide_type_by_integer<int>(mag<8>()))),
                IsFalse());
    EXPECT_THAT(can_overflow_above(multiply_type_by<double>(-mag<1>() / PI)), IsFalse());
}

}  // namespace
}  // namespace auimpl
}  // namespace au

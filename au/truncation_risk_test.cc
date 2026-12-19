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

#include "au/truncation_risk.hh"

#include <complex>
#include <cstdint>
#include <limits>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

using ::au::au_literals::operator""_mag;
using ::testing::Eq;
using ::testing::IsFalse;
using ::testing::IsTrue;
using ::testing::StaticAssertTypeEq;

namespace au {
namespace auimpl {
namespace {

constexpr auto PI = Magnitude<Pi>{};

// A minimal non-arithmetic rep.  We can't assess overflow or truncation risk for such types in
// general, but an _integer multiple_ is always exact, so it should carry no truncation risk.
struct NonArithmetic {
    int value;
};

template <typename T, typename M>
using ValueTimesIntIsNotInteger = ValueTimesRatioIsNotInteger<T, M>;

template <typename T, typename M>
using ValueDivIntIsNotInteger = ValueTimesRatioIsNotInteger<T, MagInverse<M>>;

// The (signed) numerator and denominator of a rational magnitude, as `int64_t`.
template <typename M>
constexpr int64_t numerator_of(M) {
    return (IsPositive<M>::value ? 1 : -1) * get_value<int64_t>(Abs<Numerator<M>>{});
}
template <typename M>
constexpr int64_t denominator_of(M) {
    return get_value<int64_t>(Denominator<M>{});
}

// Check `Risk::would_value_truncate(x)` against `is_truncated(x)` for every `x` in `[lo, hi]`.
template <typename Risk, typename T, typename F>
void expect_risk_matches_for_inputs(F is_truncated, T lo, T hi) {
    for (int64_t i = static_cast<int64_t>(lo); i <= static_cast<int64_t>(hi); ++i) {
        const auto x = static_cast<T>(i);
        EXPECT_THAT(Risk::would_value_truncate(x), Eq(is_truncated(i))) << "x = " << i;
    }
}

// Check `ValueTimesRatioPlusOffsetIsNotInteger<T, M, B>` against exact integer arithmetic, for
// every `x` in `[lo, hi]`.  (`lo` and `hi` must be small enough that the arithmetic can't
// overflow.)
template <typename T, typename M, typename B>
void expect_affine_risk_matches_exact_arithmetic(M m, B b, T lo, T hi) {
    const int64_t mn = numerator_of(m);
    const int64_t md = denominator_of(m);
    const int64_t bn = numerator_of(b);
    const int64_t bd = denominator_of(b);

    // `x * (mn / md) + (bn / bd)` is `(x * mn * bd + bn * md) / (md * bd)`.
    expect_risk_matches_for_inputs<ValueTimesRatioPlusOffsetIsNotInteger<T, M, B>>(
        [&](int64_t x) { return (x * mn * bd + bn * md) % (md * bd) != 0; }, lo, hi);
}

// Check every value of `T` (which must be at most 16 bits).
template <typename T, typename M, typename B>
void expect_affine_risk_matches_exact_arithmetic_for_all_inputs(M m, B b) {
    expect_affine_risk_matches_exact_arithmetic<T>(
        m, b, std::numeric_limits<T>::lowest(), std::numeric_limits<T>::max());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `TruncationRiskFor` section:

//
// `StaticCast` section:
//

TEST(TruncationRiskFor, StaticCastArithToArithFloatAssumedToNeverTruncate) {
    StaticAssertTypeEq<TruncationRiskFor<StaticCast<int16_t, float>>, NoTruncationRisk<int16_t>>();

    StaticAssertTypeEq<TruncationRiskFor<StaticCast<uint16_t, double>>,
                       NoTruncationRisk<uint16_t>>();

    StaticAssertTypeEq<TruncationRiskFor<StaticCast<float, double>>, NoTruncationRisk<float>>();

    StaticAssertTypeEq<TruncationRiskFor<StaticCast<long double, float>>,
                       NoTruncationRisk<long double>>();
}

TEST(TruncationRiskFor, StaticCastArithIntToArithAssumedToNeverTruncate) {
    StaticAssertTypeEq<TruncationRiskFor<StaticCast<int, int16_t>>, NoTruncationRisk<int>>();
    StaticAssertTypeEq<TruncationRiskFor<StaticCast<int16_t, int>>, NoTruncationRisk<int16_t>>();
    StaticAssertTypeEq<TruncationRiskFor<StaticCast<int, int8_t>>, NoTruncationRisk<int>>();
    StaticAssertTypeEq<TruncationRiskFor<StaticCast<uint8_t, int>>, NoTruncationRisk<uint8_t>>();
    StaticAssertTypeEq<TruncationRiskFor<StaticCast<uint64_t, float>>,
                       NoTruncationRisk<uint64_t>>();
}

TEST(TruncationRiskFor, StaticCastArithFloatToArithIntRisksNonIntegerValues) {
    StaticAssertTypeEq<TruncationRiskFor<StaticCast<float, int>>, ValueIsNotInteger<float>>();

    StaticAssertTypeEq<TruncationRiskFor<StaticCast<double, uint16_t>>,
                       ValueIsNotInteger<double>>();
}

//
// `ImplicitConversion` section:
//

TEST(TruncationRiskFor, ImplicitConversionArithToArithFloatAssumedToNeverTruncate) {
    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<int16_t, float>>,
                       NoTruncationRisk<int16_t>>();

    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<uint16_t, double>>,
                       NoTruncationRisk<uint16_t>>();

    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<float, double>>,
                       NoTruncationRisk<float>>();

    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<long double, float>>,
                       NoTruncationRisk<long double>>();
}

TEST(TruncationRiskFor, ImplicitConversionArithIntToArithAssumedToNeverTruncate) {
    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<int, int16_t>>,
                       NoTruncationRisk<int>>();
    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<int16_t, int>>,
                       NoTruncationRisk<int16_t>>();
    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<int, int8_t>>, NoTruncationRisk<int>>();
    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<uint8_t, int>>,
                       NoTruncationRisk<uint8_t>>();
    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<uint64_t, float>>,
                       NoTruncationRisk<uint64_t>>();
}

TEST(TruncationRiskFor, ImplicitConversionArithFloatToArithIntRisksNonIntegerValues) {
    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<float, int>>,
                       ValueIsNotInteger<float>>();

    StaticAssertTypeEq<TruncationRiskFor<ImplicitConversion<double, uint16_t>>,
                       ValueIsNotInteger<double>>();
}

//
// `MultiplyTypeBy` section:
//

TEST(TruncationRiskFor, MultiplyAnythingByIntNeverTruncates) {
    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<int16_t, decltype(mag<2>())>>,
                       NoTruncationRisk<int16_t>>();

    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<uint32_t, decltype(-mag<1>())>>,
                       NoTruncationRisk<uint32_t>>();

    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<float, decltype(mag<3000>())>>,
                       NoTruncationRisk<float>>();
}

TEST(TruncationRiskFor, MultiplyNonArithmeticByIntNeverTruncates) {
    // The identity factor (multiply by 1) is the case that arises for same-unit, same-rep
    // conversions of non-arithmetic reps (e.g. inside `au::max`/`au::min`).
    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<NonArithmetic, decltype(mag<1>())>>,
                       NoTruncationRisk<NonArithmetic>>();

    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<NonArithmetic, decltype(mag<1000>())>>,
                       NoTruncationRisk<NonArithmetic>>();
}

TEST(TruncationRiskFor, MultiplyNonArithmeticByNonIntegerCannotBeAssessed) {
    StaticAssertTypeEq<
        TruncationRiskFor<MultiplyTypeBy<NonArithmetic, decltype(mag<1>() / mag<2>())>>,
        CannotAssessTruncationRiskFor<NonArithmetic>>();

    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<NonArithmetic, decltype(sqrt(mag<2>()))>>,
                       CannotAssessTruncationRiskFor<NonArithmetic>>();
}

TEST(TruncationRiskFor, MultiplyFloatByInverseIntNeverTruncates) {
    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<float, decltype(mag<1>() / mag<2>())>>,
                       NoTruncationRisk<float>>();

    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<double, decltype(mag<1>() / mag<3456>())>>,
                       NoTruncationRisk<double>>();
}

TEST(TruncationRiskFor, MultiplyIntByIrrationalTruncatesForValueIsNotZero) {
    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<uint8_t, decltype(PI / mag<180>())>>,
                       ValueIsNotZero<uint8_t>>();

    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<int32_t, decltype(sqrt(mag<2>()))>>,
                       ValueIsNotZero<int32_t>>();
}

TEST(TruncationRiskFor, MultiplyFloatByIrrationalNeverTruncates) {
    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<float, decltype(PI / mag<180>())>>,
                       NoTruncationRisk<float>>();

    StaticAssertTypeEq<TruncationRiskFor<MultiplyTypeBy<double, decltype(sqrt(mag<2>()))>>,
                       NoTruncationRisk<double>>();
}

//
// `DivideTypeByInteger` section:
//

TEST(TruncationRiskFor, DividingFloatByIntNeverTruncates) {
    StaticAssertTypeEq<TruncationRiskFor<DivideTypeByInteger<float, decltype(mag<2>())>>,
                       NoTruncationRisk<float>>();

    StaticAssertTypeEq<TruncationRiskFor<DivideTypeByInteger<double, decltype(mag<3456>())>>,
                       NoTruncationRisk<double>>();
}

TEST(TruncationRiskFor, DivideIntByIntTruncatesNumbersNotDivisibleByIt) {
    StaticAssertTypeEq<TruncationRiskFor<DivideTypeByInteger<int16_t, decltype(mag<3>())>>,
                       ValueDivIntIsNotInteger<int16_t, decltype(mag<3>())>>();

    StaticAssertTypeEq<TruncationRiskFor<DivideTypeByInteger<uint32_t, decltype(mag<432>())>>,
                       ValueDivIntIsNotInteger<uint32_t, decltype(mag<432>())>>();
}

TEST(TruncationRiskFor, DivideIntByTooBigIntGivesValuesIsNotZero) {
    StaticAssertTypeEq<TruncationRiskFor<DivideTypeByInteger<uint8_t, decltype(mag<256>())>>,
                       ValueIsNotZero<uint8_t>>();
}

//
// `AddToType` section:
//

TEST(TruncationRiskFor, AddIntegerToIntegralNeverTruncates) {
    StaticAssertTypeEq<TruncationRiskFor<AddToType<int32_t, decltype(mag<3>())>>,
                       NoTruncationRisk<int32_t>>();

    StaticAssertTypeEq<TruncationRiskFor<AddToType<uint32_t, decltype(-mag<300>())>>,
                       NoTruncationRisk<uint32_t>>();
}

TEST(TruncationRiskFor, AddAnythingToFloatNeverTruncates) {
    StaticAssertTypeEq<TruncationRiskFor<AddToType<float, decltype(mag<1>() / mag<2>())>>,
                       NoTruncationRisk<float>>();

    StaticAssertTypeEq<TruncationRiskFor<AddToType<double, decltype(-PI)>>,
                       NoTruncationRisk<double>>();

    StaticAssertTypeEq<TruncationRiskFor<AddToType<double, decltype(mag<273>())>>,
                       NoTruncationRisk<double>>();
}

TEST(TruncationRiskFor, AddIntegerToNonArithmeticNeverTruncates) {
    StaticAssertTypeEq<TruncationRiskFor<AddToType<NonArithmetic, decltype(mag<3>())>>,
                       NoTruncationRisk<NonArithmetic>>();
}

TEST(TruncationRiskFor, AddNonIntegerToNonArithmeticCannotBeAssessed) {
    StaticAssertTypeEq<TruncationRiskFor<AddToType<NonArithmetic, decltype(mag<1>() / mag<2>())>>,
                       CannotAssessTruncationRiskFor<NonArithmetic>>();
}

TEST(TruncationRiskFor, UsesScalarTypeToAssessRiskOfAdd) {
    StaticAssertTypeEq<
        TruncationRiskFor<AddToType<std::complex<float>, decltype(mag<1>() / mag<2>())>>,
        NoTruncationRisk<float>>();
}

//
// `OpSequence` section:
//

TEST(TruncationRiskFor, OpSequenceOfOneOpHasRiskOfThatOp) {
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<StaticCast<int16_t, float>>>,
                       TruncationRiskFor<StaticCast<int16_t, float>>>();

    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<MultiplyTypeBy<int16_t, decltype(mag<1>() / mag<2>())>>>,
        TruncationRiskFor<MultiplyTypeBy<int16_t, decltype(mag<1>() / mag<2>())>>>();
}

TEST(TruncationRiskFor, StaticCastIntToFloatToIntNeverTruncates) {
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<StaticCast<int16_t, float>, StaticCast<float, int>>>,
        NoTruncationRisk<int16_t>>();

    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<StaticCast<uint32_t, double>, StaticCast<double, uint32_t>>>,
        NoTruncationRisk<uint32_t>>();
}

TEST(TruncationRiskFor, StaticCastFloatToIntBeforeNonRiskyOpIsValueIsNotInteger) {
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<StaticCast<float, int>,
                                                    MultiplyTypeBy<int, decltype(mag<2>())>>>,
                       ValueIsNotInteger<float>>();
}

TEST(TruncationRiskFor, MultiplyByIrrationalThenCastToIntIsValueIsNotZero) {
    StaticAssertTypeEq<
        TruncationRiskFor<
            OpSequence<MultiplyTypeBy<float, decltype(PI / mag<180>())>, StaticCast<float, int>>>,
        ValueIsNotZero<float>>();

    StaticAssertTypeEq<
        TruncationRiskFor<
            OpSequence<MultiplyTypeBy<double, decltype(sqrt(mag<2>()))>, StaticCast<double, int>>>,
        ValueIsNotZero<double>>();
}

TEST(TruncationRiskFor, MultiplyIntByIrrationalThenCastToFloatIsValueIsNotZero) {
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<MultiplyTypeBy<int, decltype(PI / mag<180>())>,
                                                    StaticCast<int, float>>>,
                       ValueIsNotZero<int>>();

    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<MultiplyTypeBy<uint32_t, decltype(sqrt(mag<2>()))>,
                                     StaticCast<uint32_t, float>>>,
        ValueIsNotZero<uint32_t>>();
}

TEST(TruncationRiskFor, CastIntToFloatThenMultiplyByIrrationalThenCastToAnotherFloatIsNoRisk) {
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<StaticCast<int16_t, float>,
                                     MultiplyTypeBy<float, decltype(PI / mag<180>())>,
                                     StaticCast<float, double>>>,
        NoTruncationRisk<int16_t>>();
}

TEST(TruncationRiskFor, MultiplyFloatByIntThenCastToIntHasExpectedRatio) {
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<MultiplyTypeBy<float, decltype(mag<3>())>,
                                                    StaticCast<float, int>>>,
                       ValueTimesIntIsNotInteger<float, decltype(mag<3>())>>();
}

TEST(TruncationRiskFor, CollectsDenominatorFactors) {
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<MultiplyTypeBy<float, decltype(mag<1>() / mag<2>())>,
                                     MultiplyTypeBy<float, decltype(mag<1>() / mag<3>())>,
                                     StaticCast<float, int>>>,
        ValueDivIntIsNotInteger<float, decltype(mag<6>())>>();
}

TEST(TruncationRiskFor, UsesScalarTypeToAssessRisk) {
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<
                           MultiplyTypeBy<std::complex<float>, decltype(mag<1>() / mag<2>())>,
                           MultiplyTypeBy<std::complex<float>, decltype(mag<1>() / mag<3>())>,
                           StaticCast<std::complex<float>, std::complex<int>>>>,
                       ValueDivIntIsNotInteger<float, decltype(mag<6>())>>();
}

TEST(TruncationRiskFor, IntMultiplyAddDivideIsValueTimesRatioPlusOffset) {
    // `(5x + 15) / 10` is `x / 2 + 3 / 2`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<MultiplyTypeBy<int, decltype(mag<5>())>,
                                                    AddToType<int, decltype(mag<15>())>,
                                                    DivideTypeByInteger<int, decltype(mag<10>())>>>,
                       ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                             decltype(mag<1>() / mag<2>()),
                                                             decltype(mag<3>() / mag<2>())>>();
}

TEST(TruncationRiskFor, MilliKelvinsToCelsiusIsValueTimesRatioPlusOffset) {
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<AddToType<int32_t, decltype(-mag<273'150>())>,
                                     DivideTypeByInteger<int32_t, decltype(mag<1'000>())>>>,
        ValueTimesRatioPlusOffsetIsNotInteger<int32_t,
                                              decltype(mag<1>() / mag<1'000>()),
                                              decltype(-mag<5'463>() / mag<20>())>>();
}

TEST(TruncationRiskFor, OffsetThatIsMultipleOfDivisorDropsOut) {
    // `(5x + 20) / 10` is `x / 2 + 2`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<MultiplyTypeBy<int, decltype(mag<5>())>,
                                                    AddToType<int, decltype(mag<20>())>,
                                                    DivideTypeByInteger<int, decltype(mag<10>())>>>,
                       ValueDivIntIsNotInteger<int, decltype(mag<2>())>>();

    // `(10x + 20) / 10` is `x + 2`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<MultiplyTypeBy<int, decltype(mag<10>())>,
                                                    AddToType<int, decltype(mag<20>())>,
                                                    DivideTypeByInteger<int, decltype(mag<10>())>>>,
                       NoTruncationRisk<int>>();
}

TEST(TruncationRiskFor, IntOffsetThatCanNeverGiveIntegerMeansEveryValueTruncates) {
    // `(5x + 3) / 10` is never an integer, because `5x + 3` is never a multiple of `5`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<MultiplyTypeBy<int, decltype(mag<5>())>,
                                                    AddToType<int, decltype(mag<3>())>,
                                                    DivideTypeByInteger<int, decltype(mag<10>())>>>,
                       EveryValueTruncates<int>>();
}

TEST(TruncationRiskFor, FloatMultiplyAddThenCastToIntIsValueTimesRatioPlusOffset) {
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<MultiplyTypeBy<float, decltype(mag<1>() / mag<2>())>,
                                     AddToType<float, decltype(mag<1>() / mag<4>())>,
                                     StaticCast<float, int>>>,
        ValueTimesRatioPlusOffsetIsNotInteger<float,
                                              decltype(mag<1>() / mag<2>()),
                                              decltype(mag<1>() / mag<4>())>>();
}

TEST(TruncationRiskFor, FloatAddIntegerThenCastToIntIsValueIsNotInteger) {
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<AddToType<double, decltype(mag<3>())>,
                                                    StaticCast<double, int>>>,
                       ValueIsNotInteger<double>>();
}

TEST(TruncationRiskFor, AddThenMultiplyByIrrationalThenCastToIntIsValueIsNot) {
    // `(x + 1) * pi` is an integer only if `x == -1`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<AddToType<double, decltype(mag<1>())>,
                                                    MultiplyTypeBy<double, Magnitude<Pi>>,
                                                    StaticCast<double, int>>>,
                       ValueIsNot<double, decltype(-mag<1>())>>();
}

TEST(TruncationRiskFor, MultiplyByIrrationalThenAddNonIntegerThenCastToIntEveryValueTruncates) {
    // `x * pi + 1/2` is never an integer for rational `x`.
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<MultiplyTypeBy<double, Magnitude<Pi>>,
                                     AddToType<double, decltype(mag<1>() / mag<2>())>,
                                     StaticCast<double, int>>>,
        EveryValueTruncates<double>>();
}

TEST(TruncationRiskFor, MultiplyByIrrationalThenAddIntegerThenCastToIntIsValueIsNotZero) {
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<MultiplyTypeBy<double, Magnitude<Pi>>,
                                                    AddToType<double, decltype(mag<3>())>,
                                                    StaticCast<double, int>>>,
                       ValueIsNotZero<double>>();
}

TEST(TruncationRiskFor, CastFloatToIntThenAddThenDivideKeepsOffsetRisk) {
    // The cast's own risk (`ValueIsNotInteger`) is smaller than the risk from the later steps.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<StaticCast<float, int>,
                                                    AddToType<int, decltype(mag<1>())>,
                                                    DivideTypeByInteger<int, decltype(mag<2>())>>>,
                       ValueTimesRatioPlusOffsetIsNotInteger<float,
                                                             decltype(mag<1>() / mag<2>()),
                                                             decltype(mag<1>() / mag<2>())>>();
}

TEST(TruncationRiskFor, TwoAddsSumTheirOffsets) {
    // `(x + 1 + 1) / 3`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<AddToType<int, decltype(mag<1>())>,
                                                    AddToType<int, decltype(mag<1>())>,
                                                    DivideTypeByInteger<int, decltype(mag<3>())>>>,
                       ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                             decltype(mag<1>() / mag<3>()),
                                                             decltype(mag<2>() / mag<3>())>>();

    // `int(x + 1/4 + 1/4)`.
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<AddToType<double, decltype(mag<1>() / mag<4>())>,
                                     AddToType<double, decltype(mag<1>() / mag<4>())>,
                                     StaticCast<double, int>>>,
        ValueTimesRatioPlusOffsetIsNotInteger<double,
                                              decltype(mag<1>()),
                                              decltype(mag<1>() / mag<2>())>>();
}

TEST(TruncationRiskFor, TwoAddsWithIntegerSumDropTheOffset) {
    // `(x + 1 + 2) / 3`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<AddToType<int, decltype(mag<1>())>,
                                                    AddToType<int, decltype(mag<2>())>,
                                                    DivideTypeByInteger<int, decltype(mag<3>())>>>,
                       ValueDivIntIsNotInteger<int, decltype(mag<3>())>>();

    // `int(x + 1/4 + 3/4)`.
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<AddToType<double, decltype(mag<1>() / mag<4>())>,
                                     AddToType<double, decltype(mag<3>() / mag<4>())>,
                                     StaticCast<double, int>>>,
        ValueIsNotInteger<double>>();
}

TEST(TruncationRiskFor, TwoAddsThatCancelDropTheOffset) {
    // `(x + 1 - 1) / 3`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<AddToType<int, decltype(mag<1>())>,
                                                    AddToType<int, decltype(-mag<1>())>,
                                                    DivideTypeByInteger<int, decltype(mag<3>())>>>,
                       ValueDivIntIsNotInteger<int, decltype(mag<3>())>>();

    // `int(x + 1/2 - 1/2)`.
    StaticAssertTypeEq<
        TruncationRiskFor<OpSequence<AddToType<double, decltype(mag<1>() / mag<2>())>,
                                     AddToType<double, decltype(-mag<1>() / mag<2>())>,
                                     StaticCast<double, int>>>,
        ValueIsNotInteger<double>>();
}

TEST(TruncationRiskFor, TwoAddsThenMultiplyByIrrationalSumsTheValueToAvoid) {
    // `int((x + 1 + 2) * pi)` is an integer only if `x == -3`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<AddToType<double, decltype(mag<1>())>,
                                                    AddToType<double, decltype(mag<2>())>,
                                                    MultiplyTypeBy<double, Magnitude<Pi>>,
                                                    StaticCast<double, int>>>,
                       ValueIsNot<double, decltype(-mag<3>())>>();

    // `int((x + 1 - 1) * pi)` is an integer only if `x == 0`.
    StaticAssertTypeEq<TruncationRiskFor<OpSequence<AddToType<double, decltype(mag<1>())>,
                                                    AddToType<double, decltype(-mag<1>())>,
                                                    MultiplyTypeBy<double, Magnitude<Pi>>,
                                                    StaticCast<double, int>>>,
                       ValueIsNotZero<double>>();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `WouldValueTruncate` section:

TEST(WouldValueTruncate, AlwaysFalseForNoTruncationRisk) {
    EXPECT_THAT(NoTruncationRisk<float>::would_value_truncate(3.1415f), IsFalse());
    EXPECT_THAT(NoTruncationRisk<int8_t>::would_value_truncate(int8_t{-128}), IsFalse());
}

TEST(WouldValueTruncate, OnlyFalseForZeroForValueIsNotZeroFloat) {
    EXPECT_THAT(ValueIsNotZero<float>::would_value_truncate(-1.23456e7f), IsTrue());
    EXPECT_THAT(ValueIsNotZero<float>::would_value_truncate(-9.87e-12f), IsTrue());

    EXPECT_THAT(ValueIsNotZero<float>::would_value_truncate(0.0f), IsFalse());

    EXPECT_THAT(ValueIsNotZero<float>::would_value_truncate(9.87e-12f), IsTrue());
    EXPECT_THAT(ValueIsNotZero<float>::would_value_truncate(1.23456e7f), IsTrue());
}

TEST(WouldValueTruncate, OnlyFalseForZeroForValueIsNotZeroInt) {
    EXPECT_THAT(ValueIsNotZero<int8_t>::would_value_truncate(int8_t{-128}), IsTrue());
    EXPECT_THAT(ValueIsNotZero<int8_t>::would_value_truncate(int8_t{-1}), IsTrue());

    EXPECT_THAT(ValueIsNotZero<int8_t>::would_value_truncate(int8_t{0}), IsFalse());

    EXPECT_THAT(ValueIsNotZero<int8_t>::would_value_truncate(int8_t{1}), IsTrue());
    EXPECT_THAT(ValueIsNotZero<int8_t>::would_value_truncate(int8_t{127}), IsTrue());
}

TEST(WouldValueTruncate, ValueTimesRatioIsNotIntegerUsesModOfDenominatorForIntegerTypes) {
    using IntDiv3IsNotInteger = ValueTimesRatioIsNotInteger<int, decltype(mag<2>() / mag<3>())>;

    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(-1000000), IsTrue());
    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(-999999), IsFalse());
    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(-999998), IsTrue());

    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(-1), IsTrue());
    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(0), IsFalse());
    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(1), IsTrue());

    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(2), IsTrue());
    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(3), IsFalse());
    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(4), IsTrue());

    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(299), IsTrue());
    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(300), IsFalse());
    EXPECT_THAT(IntDiv3IsNotInteger::would_value_truncate(301), IsTrue());
}

TEST(WouldValueTruncate, ValueTimesRatioIsNotIntegerDividesByDenominatorForFloatTypes) {
    using FloatTimesOneSeventhIsNotInteger =
        ValueTimesRatioIsNotInteger<float, decltype(mag<1>() / mag<7>())>;
    for (int i = 0; i < 1000; ++i) {
        const auto f = static_cast<float>(i) * 7.f;
        EXPECT_THAT(FloatTimesOneSeventhIsNotInteger::would_value_truncate(f), IsFalse())
            << "i = " << i << ", f = " << f;

        EXPECT_THAT(FloatTimesOneSeventhIsNotInteger::would_value_truncate(f - 1.f), IsTrue());
        EXPECT_THAT(FloatTimesOneSeventhIsNotInteger::would_value_truncate(f + 1.f), IsTrue());
    }
}

TEST(WouldValueTruncate, FalseForVeryBigFloatInputThatProducesIntegerAfterDividing) {
    using FloatInchesToMiles =
        TruncationRiskFor<OpSequence<MultiplyTypeBy<float, decltype(mag<1>() / mag<63360>())>,
                                     StaticCast<float, int>>>;
    EXPECT_THAT(FloatInchesToMiles::would_value_truncate(-2.47875092e+10f), IsFalse());
}

TEST(WouldValueTruncate, AlwaysTrueForEveryValueTruncates) {
    EXPECT_THAT(EveryValueTruncates<int>::would_value_truncate(0), IsTrue());
    EXPECT_THAT(EveryValueTruncates<double>::would_value_truncate(1.0), IsTrue());
}

TEST(WouldValueTruncate, ValueIsNotIsFalseOnlyForThatValue) {
    using ValueIsNot3 = ValueIsNot<int, decltype(mag<3>())>;
    EXPECT_THAT(ValueIsNot3::would_value_truncate(2), IsTrue());
    EXPECT_THAT(ValueIsNot3::would_value_truncate(3), IsFalse());
    EXPECT_THAT(ValueIsNot3::would_value_truncate(4), IsTrue());
    EXPECT_THAT(ValueIsNot3::would_value_truncate(-3), IsTrue());

    using ValueIsNotMinusOneHalf = ValueIsNot<double, decltype(-mag<1>() / mag<2>())>;
    EXPECT_THAT(ValueIsNotMinusOneHalf::would_value_truncate(-0.5), IsFalse());
    EXPECT_THAT(ValueIsNotMinusOneHalf::would_value_truncate(0.5), IsTrue());
    EXPECT_THAT(ValueIsNotMinusOneHalf::would_value_truncate(0.0), IsTrue());
}

TEST(WouldValueTruncate, ValueIsNotIsAlwaysTrueIfValueCannotBeRepresented) {
    using ValueIsNotMinus3 = ValueIsNot<uint8_t, decltype(-mag<3>())>;
    using ValueIsNot300 = ValueIsNot<int8_t, decltype(mag<300>())>;
    for (int i = 0; i <= 255; ++i) {
        EXPECT_THAT(ValueIsNotMinus3::would_value_truncate(static_cast<uint8_t>(i)), IsTrue());
    }
    for (int i = -128; i <= 127; ++i) {
        EXPECT_THAT(ValueIsNot300::would_value_truncate(static_cast<int8_t>(i)), IsTrue());
    }
}

TEST(ValuesWhereValueTimesRatioPlusOffsetIsInteger, GivesResidueModuloDenominatorOfRatio) {
    // `x * (3/2) + 1/2` is an integer exactly when `x` is odd.
    constexpr auto odd = values_where_value_times_ratio_plus_offset_is_integer(mag<3>() / mag<2>(),
                                                                               mag<1>() / mag<2>());
    EXPECT_THAT(odd.modulus, Eq(2u));
    EXPECT_THAT(odd.residue, Eq(1u));

    // `x * (-3/4) + 1/4` is an integer exactly when `3x - 1` is a multiple of 4: `x = 3, 7, ...`.
    constexpr auto three_mod_four = values_where_value_times_ratio_plus_offset_is_integer(
        -mag<3>() / mag<4>(), mag<1>() / mag<4>());
    EXPECT_THAT(three_mod_four.modulus, Eq(4u));
    EXPECT_THAT(three_mod_four.residue, Eq(3u));

    // `x * (5/6) - 1/3` is an integer exactly when `5x - 2` is a multiple of 6: `x = 4, 10, ...`.
    constexpr auto four_mod_six = values_where_value_times_ratio_plus_offset_is_integer(
        mag<5>() / mag<6>(), -mag<1>() / mag<3>());
    EXPECT_THAT(four_mod_six.modulus, Eq(6u));
    EXPECT_THAT(four_mod_six.residue, Eq(4u));
}

TEST(WouldValueTruncate, ValueTimesRatioPlusOffsetMatchesExactArithmeticForSmallTypes) {
    // Milli-Kelvins to Celsius: `x / 1000 - 273.15`.
    expect_affine_risk_matches_exact_arithmetic_for_all_inputs<int16_t>(0.001_mag, -273.15_mag);

    expect_affine_risk_matches_exact_arithmetic_for_all_inputs<int8_t>(mag<1>() / mag<2>(),
                                                                       mag<3>() / mag<2>());

    // `(2 - x) / 6`: negative ratio, positive offset.
    expect_affine_risk_matches_exact_arithmetic_for_all_inputs<uint8_t>(-mag<1>() / mag<6>(),
                                                                        mag<1>() / mag<3>());

    // `(5x - 21) / 12`: the numerator of the ratio is neither 1 nor a divisor of the denominator.
    expect_affine_risk_matches_exact_arithmetic_for_all_inputs<int16_t>(mag<5>() / mag<12>(),
                                                                        -mag<7>() / mag<4>());
    expect_affine_risk_matches_exact_arithmetic_for_all_inputs<uint16_t>(mag<5>() / mag<12>(),
                                                                         -mag<7>() / mag<4>());

    // `(3x + 1) / 7`: we need the inverse of `3`, modulo `7` (which is `5`, not `3`).
    expect_affine_risk_matches_exact_arithmetic_for_all_inputs<int16_t>(mag<3>() / mag<7>(),
                                                                        mag<1>() / mag<7>());

    // Both negative.
    expect_affine_risk_matches_exact_arithmetic_for_all_inputs<int16_t>(-mag<7>() / mag<9>(),
                                                                        -mag<2>() / mag<3>());

    // The denominator (1000) is too big for the type, but one input (100) still gives an integer.
    expect_affine_risk_matches_exact_arithmetic_for_all_inputs<int8_t>(mag<1>() / mag<1'000>(),
                                                                       -mag<1>() / mag<10>());
}

TEST(WouldValueTruncate, ValueTimesRatioPlusOffsetMatchesExactArithmeticForLargerTypes) {
    expect_affine_risk_matches_exact_arithmetic<int32_t>(
        mag<5>() / mag<12>(), -mag<7>() / mag<4>(), -100'000, 100'000);

    expect_affine_risk_matches_exact_arithmetic<uint64_t>(0.001_mag, -273.15_mag, 0u, 1'000'000u);
}

TEST(WouldValueTruncate, ValueTimesRatioPlusOffsetHandlesExtremeValues) {
    // `x / 3 + 1 / 3` is an integer when `x` is `2`, modulo `3`.
    //
    // For `int64_t`, `lowest()` is `-2^63`, which is `1`, modulo `3` (and `max()` is too).  For
    // `uint64_t`, `max()` is `2^64 - 1`, which is `0`, modulo `3`.
    using I64Risk = ValueTimesRatioPlusOffsetIsNotInteger<int64_t,
                                                          decltype(mag<1>() / mag<3>()),
                                                          decltype(mag<1>() / mag<3>())>;
    constexpr auto I64_LOWEST = std::numeric_limits<int64_t>::lowest();
    constexpr auto I64_MAX = std::numeric_limits<int64_t>::max();
    EXPECT_THAT(I64Risk::would_value_truncate(I64_LOWEST), IsTrue());
    EXPECT_THAT(I64Risk::would_value_truncate(I64_LOWEST + 1), IsFalse());
    EXPECT_THAT(I64Risk::would_value_truncate(I64_LOWEST + 2), IsTrue());
    EXPECT_THAT(I64Risk::would_value_truncate(I64_MAX - 2), IsFalse());
    EXPECT_THAT(I64Risk::would_value_truncate(I64_MAX), IsTrue());

    using U64Risk = ValueTimesRatioPlusOffsetIsNotInteger<uint64_t,
                                                          decltype(mag<1>() / mag<3>()),
                                                          decltype(mag<1>() / mag<3>())>;
    constexpr auto U64_MAX = std::numeric_limits<uint64_t>::max();
    EXPECT_THAT(U64Risk::would_value_truncate(U64_MAX), IsTrue());
    EXPECT_THAT(U64Risk::would_value_truncate(U64_MAX - 1u), IsFalse());
}

TEST(WouldValueTruncate, ValueTimesRatioPlusOffsetComputesResultForFloat) {
    // Inverse-integer ratio (computed by dividing).
    using HalfPlusQuarter = ValueTimesRatioPlusOffsetIsNotInteger<double,
                                                                  decltype(mag<1>() / mag<2>()),
                                                                  decltype(mag<1>() / mag<4>())>;
    EXPECT_THAT(HalfPlusQuarter::would_value_truncate(1.5), IsFalse());
    EXPECT_THAT(HalfPlusQuarter::would_value_truncate(-0.5), IsFalse());
    EXPECT_THAT(HalfPlusQuarter::would_value_truncate(1.0), IsTrue());
    EXPECT_THAT(HalfPlusQuarter::would_value_truncate(1.75), IsTrue());

    // General ratio (computed by multiplying).
    using ThreeQuartersPlusQuarter =
        ValueTimesRatioPlusOffsetIsNotInteger<double,
                                              decltype(mag<3>() / mag<4>()),
                                              decltype(mag<1>() / mag<4>())>;
    EXPECT_THAT(ThreeQuartersPlusQuarter::would_value_truncate(1.0), IsFalse());
    EXPECT_THAT(ThreeQuartersPlusQuarter::would_value_truncate(5.0), IsFalse());
    EXPECT_THAT(ThreeQuartersPlusQuarter::would_value_truncate(2.0), IsTrue());
    EXPECT_THAT(ThreeQuartersPlusQuarter::would_value_truncate(0.0), IsTrue());
}

TEST(WouldValueTruncate, SequenceWithAddMatchesExactArithmetic) {
    // `(7x + 3) / 12`.
    using Seq = OpSequence<StaticCast<uint8_t, int32_t>,
                           MultiplyTypeBy<int32_t, decltype(mag<7>())>,
                           AddToType<int32_t, decltype(mag<3>())>,
                           DivideTypeByInteger<int32_t, decltype(mag<12>())>>;
    expect_risk_matches_for_inputs<TruncationRiskFor<Seq>>(
        [](int64_t x) { return (7 * x + 3) % 12 != 0; }, uint8_t{0}, uint8_t{255});

    // `(x - 273150) / 1000`.
    using MilliKelvinsToCelsius = OpSequence<AddToType<int32_t, decltype(-mag<273'150>())>,
                                             DivideTypeByInteger<int32_t, decltype(mag<1'000>())>>;
    expect_risk_matches_for_inputs<TruncationRiskFor<MilliKelvinsToCelsius>>(
        [](int64_t x) { return (x - 273'150) % 1'000 != 0; }, -300'000, 300'000);
}

TEST(WouldValueTruncate, SequenceWithTwoAddsMatchesExactArithmetic) {
    // `((x + 5) * 3 - 6) / 4`, which is `(3x + 9) / 4`.
    using Seq = OpSequence<AddToType<int32_t, decltype(mag<5>())>,
                           MultiplyTypeBy<int32_t, decltype(mag<3>())>,
                           AddToType<int32_t, decltype(-mag<6>())>,
                           DivideTypeByInteger<int32_t, decltype(mag<4>())>>;
    expect_risk_matches_for_inputs<TruncationRiskFor<Seq>>(
        [](int64_t x) { return (3 * x + 9) % 4 != 0; }, -1'000, 1'000);
}

TEST(WouldValueTruncate, AssumedAlwaysTrueIfCannotAssessTruncationRisk) {
    using CannotAssessRisk = CannotAssessTruncationRiskFor<int>;

    EXPECT_THAT(CannotAssessRisk::would_value_truncate(0), IsTrue());
    EXPECT_THAT(CannotAssessRisk::would_value_truncate(1), IsTrue());
    EXPECT_THAT(CannotAssessRisk::would_value_truncate(-1), IsTrue());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `UpdateRisk` section:

TEST(UpdateRisk, StaticCastFloatToFloatPreservesRiskButChangesInputType) {
    StaticAssertTypeEq<UpdateRisk<StaticCast<float, double>, NoTruncationRisk<double>>,
                       NoTruncationRisk<float>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<double, float>, ValueIsNotInteger<float>>,
                       ValueIsNotInteger<double>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<long double, float>, ValueIsNotZero<float>>,
                       ValueIsNotZero<long double>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<float, long double>,
                                  ValueDivIntIsNotInteger<long double, decltype(mag<3>())>>,
                       ValueDivIntIsNotInteger<float, decltype(mag<3>())>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<long double, double>,
                                  ValueTimesIntIsNotInteger<double, decltype(mag<4>())>>,
                       ValueTimesIntIsNotInteger<long double, decltype(mag<4>())>>();

    StaticAssertTypeEq<
        UpdateRisk<StaticCast<float, double>,
                   ValueTimesRatioIsNotInteger<double, decltype(mag<3>() / mag<4>())>>,
        ValueTimesRatioIsNotInteger<float, decltype(mag<3>() / mag<4>())>>();
}

TEST(UpdateRisk, AnyOpBeforeCannotAssessTruncationRiskUpdatesInputType) {
    StaticAssertTypeEq<UpdateRisk<StaticCast<float, int>, CannotAssessTruncationRiskFor<int>>,
                       CannotAssessTruncationRiskFor<float>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(mag<2>())>, CannotAssessTruncationRiskFor<int>>,
        CannotAssessTruncationRiskFor<int>>();

    StaticAssertTypeEq<UpdateRisk<DivideTypeByInteger<float, decltype(mag<3>())>,
                                  CannotAssessTruncationRiskFor<float>>,
                       CannotAssessTruncationRiskFor<float>>();
}

TEST(UpdateRisk, AnyOpBeforeValueIsNotZeroIsValueIsNotZero) {
    StaticAssertTypeEq<UpdateRisk<StaticCast<float, int>, ValueIsNotZero<int>>,
                       ValueIsNotZero<float>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<int16_t, double>, ValueIsNotZero<double>>,
                       ValueIsNotZero<int16_t>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<uint16_t, int32_t>, ValueIsNotZero<int32_t>>,
                       ValueIsNotZero<uint16_t>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<double, float>, ValueIsNotZero<float>>,
                       ValueIsNotZero<double>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<int, decltype(mag<2>())>, ValueIsNotZero<int>>,
                       ValueIsNotZero<int>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<float, decltype(mag<2>())>, ValueIsNotZero<float>>,
                       ValueIsNotZero<float>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(mag<1>() / mag<4>())>, ValueIsNotZero<int>>,
        ValueIsNotZero<int>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<float, decltype(mag<1>() / mag<4>())>, ValueIsNotZero<float>>,
        ValueIsNotZero<float>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(PI / mag<180>())>, ValueIsNotZero<int>>,
        ValueIsNotZero<int>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<float, decltype(PI / mag<180>())>, ValueIsNotZero<float>>,
        ValueIsNotZero<float>>();

    StaticAssertTypeEq<
        UpdateRisk<DivideTypeByInteger<int, decltype(mag<2>())>, ValueIsNotZero<int>>,
        ValueIsNotZero<int>>();

    StaticAssertTypeEq<
        UpdateRisk<DivideTypeByInteger<float, decltype(mag<2>())>, ValueIsNotZero<float>>,
        ValueIsNotZero<float>>();
}

TEST(UpdateRisk, AnyOpBeforeNoTruncationRiskIsNoTruncationRisk) {
    StaticAssertTypeEq<UpdateRisk<StaticCast<float, int>, NoTruncationRisk<int>>,
                       NoTruncationRisk<float>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<int16_t, double>, NoTruncationRisk<double>>,
                       NoTruncationRisk<int16_t>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<uint16_t, int32_t>, NoTruncationRisk<int32_t>>,
                       NoTruncationRisk<uint16_t>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<double, float>, NoTruncationRisk<float>>,
                       NoTruncationRisk<double>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<int, decltype(mag<2>())>, NoTruncationRisk<int>>,
                       NoTruncationRisk<int>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<float, decltype(mag<2>())>, NoTruncationRisk<float>>,
        NoTruncationRisk<float>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(mag<1>() / mag<4>())>, NoTruncationRisk<int>>,
        NoTruncationRisk<int>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<float, decltype(mag<1>() / mag<4>())>, NoTruncationRisk<float>>,
        NoTruncationRisk<float>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(PI / mag<180>())>, NoTruncationRisk<int>>,
        NoTruncationRisk<int>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<float, decltype(PI / mag<180>())>, NoTruncationRisk<float>>,
        NoTruncationRisk<float>>();

    StaticAssertTypeEq<
        UpdateRisk<DivideTypeByInteger<int, decltype(mag<2>())>, NoTruncationRisk<int>>,
        NoTruncationRisk<int>>();

    StaticAssertTypeEq<
        UpdateRisk<DivideTypeByInteger<float, decltype(mag<2>())>, NoTruncationRisk<float>>,
        NoTruncationRisk<float>>();
}

TEST(UpdateRisk, StaticCastIntToFloatBeforeValueIsNotIntegerIsNoTruncationRisk) {
    StaticAssertTypeEq<UpdateRisk<StaticCast<int16_t, float>, ValueIsNotInteger<float>>,
                       NoTruncationRisk<int16_t>>();
}

TEST(UpdateRisk, MultiplyFloatByIntBeforeValueIsNotIntegerIsValuesNotSomeIntegerDividedBy) {
    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<float, decltype(mag<6>())>, ValueIsNotInteger<float>>,
        ValueTimesIntIsNotInteger<float, decltype(mag<6>())>>();
}

TEST(UpdateRisk, DivideFloatByIntBeforeValueIsNotIntegerIsValuesNotSomeIntegerTimes) {
    StaticAssertTypeEq<
        UpdateRisk<DivideTypeByInteger<float, decltype(mag<6>())>, ValueIsNotInteger<float>>,
        ValueDivIntIsNotInteger<float, decltype(mag<6>())>>();
}

TEST(UpdateRisk, MultiplyFloatByIrrationalBeforeValueTimesRatioIsNotIntegerIsValueIsNotZero) {
    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<float, decltype(PI / mag<180>())>, ValueIsNotInteger<float>>,
        ValueIsNotZero<float>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<double, decltype(sqrt(mag<2>()))>,
                                  ValueTimesIntIsNotInteger<double, decltype(mag<8>())>>,
                       ValueIsNotZero<double>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<long double, decltype(PI / mag<180>())>,
                                  ValueDivIntIsNotInteger<long double, decltype(mag<123>())>>,
                       ValueIsNotZero<long double>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<double, decltype(sqrt(mag<2>()))>,
                   ValueTimesRatioIsNotInteger<double, decltype(mag<3>() / mag<5>())>>,
        ValueIsNotZero<double>>();
}

TEST(UpdateRisk, StaticCastIntToFloatBeforeValueTimesIntIsNotIntegerIsNoTruncationRisk) {
    StaticAssertTypeEq<UpdateRisk<StaticCast<int16_t, float>,
                                  ValueTimesIntIsNotInteger<float, decltype(mag<23>())>>,
                       NoTruncationRisk<int16_t>>();
}

TEST(UpdateRisk, MultiplyFloatByIntBeforeValueTimesIntIsNotIntegerMultipliesFactor) {
    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<float, decltype(mag<6>())>,
                                  ValueTimesIntIsNotInteger<float, decltype(mag<9>())>>,
                       ValueTimesIntIsNotInteger<float, decltype(mag<54>())>>();
}

TEST(UpdateRisk, DivideFloatByIntBeforeValueTimesIntIsNotIntegerMakesFraction) {
    StaticAssertTypeEq<UpdateRisk<DivideTypeByInteger<float, decltype(mag<6>())>,
                                  ValueTimesIntIsNotInteger<float, decltype(mag<7>())>>,
                       ValueTimesRatioIsNotInteger<float, decltype(mag<7>() / mag<6>())>>();
}

TEST(UpdateRisk, StaticCastBeforeValueDivIntIsNotIntegerGivesSame) {
    StaticAssertTypeEq<
        UpdateRisk<StaticCast<int16_t, float>, ValueDivIntIsNotInteger<float, decltype(mag<23>())>>,
        ValueDivIntIsNotInteger<int16_t, decltype(mag<23>())>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<uint32_t, int64_t>,
                                  ValueDivIntIsNotInteger<int64_t, decltype(mag<123>())>>,
                       ValueDivIntIsNotInteger<uint32_t, decltype(mag<123>())>>();

    StaticAssertTypeEq<
        UpdateRisk<StaticCast<double, float>, ValueDivIntIsNotInteger<float, decltype(mag<456>())>>,
        ValueDivIntIsNotInteger<double, decltype(mag<456>())>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<float, int16_t>,
                                  ValueDivIntIsNotInteger<int16_t, decltype(mag<789>())>>,
                       ValueDivIntIsNotInteger<float, decltype(mag<789>())>>();
}

TEST(UpdateRisk, MultiplyIntByIntBeforeValueDivIntIsNotIntegerUpdatesRatio) {
    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<int16_t, decltype(mag<3>())>,
                                  ValueDivIntIsNotInteger<int16_t, decltype(mag<5>())>>,
                       ValueTimesRatioIsNotInteger<int16_t, decltype(mag<3>() / mag<5>())>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<uint32_t, decltype(mag<8>())>,
                                  ValueDivIntIsNotInteger<uint32_t, decltype(mag<12>())>>,
                       ValueTimesRatioIsNotInteger<uint32_t, decltype(mag<2>() / mag<3>())>>();
}

TEST(UpdateRisk,
     MultiplyIntByExactMultipleOfDivisorBeforeValueDivIntIsNotIntegerIsNoTruncationRisk) {
    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<uint64_t, decltype(mag<7>())>,
                                  ValueDivIntIsNotInteger<uint64_t, decltype(mag<7>())>>,
                       NoTruncationRisk<uint64_t>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<int, decltype(mag<10>())>,
                                  ValueDivIntIsNotInteger<int, decltype(mag<2>())>>,
                       NoTruncationRisk<int>>();
}

TEST(UpdateRisk, MultiplyFloatByIntBeforeValueDivIntIsNotIntegerUpdatesRatio) {
    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<float, decltype(mag<3>())>,
                                  ValueDivIntIsNotInteger<float, decltype(mag<5>())>>,
                       ValueTimesRatioIsNotInteger<float, decltype(mag<3>() / mag<5>())>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<double, decltype(mag<8>())>,
                                  ValueDivIntIsNotInteger<double, decltype(mag<12>())>>,
                       ValueTimesRatioIsNotInteger<double, decltype(mag<2>() / mag<3>())>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<long double, decltype(mag<7>())>,
                                  ValueDivIntIsNotInteger<long double, decltype(mag<7>())>>,
                       ValueIsNotInteger<long double>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<float, decltype(mag<10>())>,
                                  ValueDivIntIsNotInteger<float, decltype(mag<2>())>>,
                       ValueTimesIntIsNotInteger<float, decltype(mag<5>())>>();
}

TEST(UpdateRisk, AddBeforeRiskThatDoesNotDependOnValueLeavesItUnchanged) {
    StaticAssertTypeEq<UpdateRisk<AddToType<int, decltype(mag<1>())>, NoTruncationRisk<int>>,
                       NoTruncationRisk<int>>();

    StaticAssertTypeEq<
        UpdateRisk<AddToType<double, decltype(mag<1>())>, EveryValueTruncates<double>>,
        EveryValueTruncates<double>>();

    StaticAssertTypeEq<UpdateRisk<AddToType<uint32_t, decltype(mag<1>())>,
                                  CannotAssessTruncationRiskFor<uint32_t>>,
                       CannotAssessTruncationRiskFor<uint32_t>>();
}

TEST(UpdateRisk, AddBeforeValueIsNotZeroIsValueIsNotNegativeOfOffset) {
    StaticAssertTypeEq<UpdateRisk<AddToType<int, decltype(mag<5>())>, ValueIsNotZero<int>>,
                       ValueIsNot<int, decltype(-mag<5>())>>();

    StaticAssertTypeEq<
        UpdateRisk<AddToType<double, decltype(mag<1>() / mag<2>())>, ValueIsNotZero<double>>,
        ValueIsNot<double, decltype(-mag<1>() / mag<2>())>>();
}

TEST(UpdateRisk, AddIrrationalBeforeValueIsNotZeroMeansEveryValueTruncates) {
    StaticAssertTypeEq<UpdateRisk<AddToType<double, Magnitude<Pi>>, ValueIsNotZero<double>>,
                       EveryValueTruncates<double>>();
}

TEST(UpdateRisk, AddIrrationalBeforeValueTimesRatioIsNotIntegerMeansEveryValueTruncates) {
    StaticAssertTypeEq<UpdateRisk<AddToType<double, Magnitude<Pi>>, ValueIsNotInteger<double>>,
                       EveryValueTruncates<double>>();

    StaticAssertTypeEq<UpdateRisk<AddToType<float, decltype(sqrt(mag<2>()))>,
                                  ValueDivIntIsNotInteger<float, decltype(mag<3>())>>,
                       EveryValueTruncates<float>>();
}

TEST(UpdateRisk, AddBeforeValueTimesRatioIsNotIntegerAddsOffset) {
    StaticAssertTypeEq<UpdateRisk<AddToType<int, decltype(mag<3>())>,
                                  ValueDivIntIsNotInteger<int, decltype(mag<6>())>>,
                       ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                             decltype(mag<1>() / mag<6>()),
                                                             decltype(mag<1>() / mag<2>())>>();

    StaticAssertTypeEq<
        UpdateRisk<AddToType<double, decltype(mag<1>() / mag<2>())>, ValueIsNotInteger<double>>,
        ValueTimesRatioPlusOffsetIsNotInteger<double,
                                              decltype(mag<1>()),
                                              decltype(mag<1>() / mag<2>())>>();
}

TEST(UpdateRisk, AddBeforeValueTimesRatioIsNotIntegerDropsIntegerOffset) {
    StaticAssertTypeEq<UpdateRisk<AddToType<int, decltype(mag<12>())>,
                                  ValueDivIntIsNotInteger<int, decltype(mag<6>())>>,
                       ValueDivIntIsNotInteger<int, decltype(mag<6>())>>();

    StaticAssertTypeEq<
        UpdateRisk<AddToType<double, decltype(-mag<3>())>, ValueIsNotInteger<double>>,
        ValueIsNotInteger<double>>();
}

TEST(UpdateRisk, AddBeforeValueTimesRatioPlusOffsetSumsTheOffsets) {
    // `(x + 1) / 6 + 1/2` is `x / 6 + 2/3`.
    StaticAssertTypeEq<
        UpdateRisk<AddToType<int, decltype(mag<1>())>,
                   ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                         decltype(mag<1>() / mag<6>()),
                                                         decltype(mag<1>() / mag<2>())>>,
        ValueTimesRatioPlusOffsetIsNotInteger<int,
                                              decltype(mag<1>() / mag<6>()),
                                              decltype(mag<2>() / mag<3>())>>();

    // `(x + 1/4) * 2 + 1/4` is `x * 2 + 3/4`.
    StaticAssertTypeEq<
        UpdateRisk<AddToType<double, decltype(mag<1>() / mag<4>())>,
                   ValueTimesRatioPlusOffsetIsNotInteger<double,
                                                         decltype(mag<2>()),
                                                         decltype(mag<1>() / mag<4>())>>,
        ValueTimesRatioPlusOffsetIsNotInteger<double,
                                              decltype(mag<2>()),
                                              decltype(mag<3>() / mag<4>())>>();
}

TEST(UpdateRisk, AddBeforeValueTimesRatioPlusOffsetDropsIntegerSum) {
    // `(x + 3) / 6 + 1/2` is `x / 6 + 1`.
    StaticAssertTypeEq<
        UpdateRisk<AddToType<int, decltype(mag<3>())>,
                   ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                         decltype(mag<1>() / mag<6>()),
                                                         decltype(mag<1>() / mag<2>())>>,
        ValueDivIntIsNotInteger<int, decltype(mag<6>())>>();
}

TEST(UpdateRisk, AddBeforeValueTimesRatioPlusOffsetDropsZeroSum) {
    // `(x + 3) / 6 - 1/2` is `x / 6`.
    StaticAssertTypeEq<
        UpdateRisk<AddToType<int, decltype(mag<3>())>,
                   ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                         decltype(mag<1>() / mag<6>()),
                                                         decltype(-mag<1>() / mag<2>())>>,
        ValueDivIntIsNotInteger<int, decltype(mag<6>())>>();

    // `(x + 1/4) - 1/4` is `x`.
    StaticAssertTypeEq<
        UpdateRisk<AddToType<double, decltype(mag<1>() / mag<4>())>,
                   ValueTimesRatioPlusOffsetIsNotInteger<double,
                                                         decltype(mag<1>()),
                                                         decltype(-mag<1>() / mag<4>())>>,
        ValueIsNotInteger<double>>();
}

TEST(UpdateRisk, AddBeforeValueIsNotSubtractsTheOffset) {
    // `x + 1 != 3` means `x != 2`.
    StaticAssertTypeEq<
        UpdateRisk<AddToType<int, decltype(mag<1>())>, ValueIsNot<int, decltype(mag<3>())>>,
        ValueIsNot<int, decltype(mag<2>())>>();

    // `x + 1/2 != -1/4` means `x != -3/4`.
    StaticAssertTypeEq<UpdateRisk<AddToType<double, decltype(mag<1>() / mag<2>())>,
                                  ValueIsNot<double, decltype(-mag<1>() / mag<4>())>>,
                       ValueIsNot<double, decltype(-mag<3>() / mag<4>())>>();
}

TEST(UpdateRisk, AddBeforeValueIsNotGivesValueIsNotZeroWhenTheyCancel) {
    StaticAssertTypeEq<
        UpdateRisk<AddToType<int, decltype(mag<3>())>, ValueIsNot<int, decltype(mag<3>())>>,
        ValueIsNotZero<int>>();
}

TEST(UpdateRisk, StaticCastBeforeValueTimesRatioPlusOffsetChangesInputType) {
    using OneThird = decltype(mag<1>() / mag<3>());

    StaticAssertTypeEq<
        UpdateRisk<StaticCast<int16_t, int32_t>,
                   ValueTimesRatioPlusOffsetIsNotInteger<int32_t, OneThird, OneThird>>,
        ValueTimesRatioPlusOffsetIsNotInteger<int16_t, OneThird, OneThird>>();

    StaticAssertTypeEq<UpdateRisk<StaticCast<double, int>,
                                  ValueTimesRatioPlusOffsetIsNotInteger<int, OneThird, OneThird>>,
                       ValueTimesRatioPlusOffsetIsNotInteger<double, OneThird, OneThird>>();

    StaticAssertTypeEq<
        UpdateRisk<ImplicitConversion<int16_t, int32_t>,
                   ValueTimesRatioPlusOffsetIsNotInteger<int32_t, OneThird, OneThird>>,
        ValueTimesRatioPlusOffsetIsNotInteger<int16_t, OneThird, OneThird>>();
}

TEST(UpdateRisk, StaticCastIntToFloatBeforeValueTimesRatioPlusOffsetChecksForIntegerSolution) {
    // `x / 2 + 1 / 4` can never be an integer for integral `x`.
    StaticAssertTypeEq<
        UpdateRisk<StaticCast<int, double>,
                   ValueTimesRatioPlusOffsetIsNotInteger<double,
                                                         decltype(mag<1>() / mag<2>()),
                                                         decltype(mag<1>() / mag<4>())>>,
        EveryValueTruncates<int>>();

    // `x / 4 + 1 / 2` is an integer when `x` is `2`, modulo `4`.
    StaticAssertTypeEq<
        UpdateRisk<StaticCast<int, double>,
                   ValueTimesRatioPlusOffsetIsNotInteger<double,
                                                         decltype(mag<1>() / mag<4>()),
                                                         decltype(mag<1>() / mag<2>())>>,
        ValueTimesRatioPlusOffsetIsNotInteger<int,
                                              decltype(mag<1>() / mag<4>()),
                                              decltype(mag<1>() / mag<2>())>>();
}

TEST(UpdateRisk, StaticCastBeforeValueIsNotChecksWhetherValueCanBeMatched) {
    StaticAssertTypeEq<UpdateRisk<StaticCast<int, double>, ValueIsNot<double, decltype(mag<3>())>>,
                       ValueIsNot<int, decltype(mag<3>())>>();

    StaticAssertTypeEq<
        UpdateRisk<StaticCast<int, double>, ValueIsNot<double, decltype(mag<1>() / mag<2>())>>,
        EveryValueTruncates<int>>();

    StaticAssertTypeEq<
        UpdateRisk<ImplicitConversion<float, double>, ValueIsNot<double, decltype(mag<3>())>>,
        ValueIsNot<float, decltype(mag<3>())>>();
}

TEST(UpdateRisk, MultiplyByRationalBeforeValueTimesRatioPlusOffsetMultipliesRatio) {
    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(mag<3>())>,
                   ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                         decltype(mag<1>() / mag<6>()),
                                                         decltype(mag<1>() / mag<2>())>>,
        ValueTimesRatioPlusOffsetIsNotInteger<int,
                                              decltype(mag<1>() / mag<2>()),
                                              decltype(mag<1>() / mag<2>())>>();

    // `2x * (1 / 2) + 1 / 2` is `x + 1 / 2`, which is never an integer for integral `x`.
    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(mag<2>())>,
                   ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                         decltype(mag<1>() / mag<2>()),
                                                         decltype(mag<1>() / mag<2>())>>,
        EveryValueTruncates<int>>();
}

TEST(UpdateRisk, MultiplyByIrrationalBeforeValueTimesRatioPlusOffsetMeansEveryValueTruncates) {
    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<double, Magnitude<Pi>>,
                   ValueTimesRatioPlusOffsetIsNotInteger<double,
                                                         decltype(mag<1>()),
                                                         decltype(mag<1>() / mag<2>())>>,
        EveryValueTruncates<double>>();

    StaticAssertTypeEq<UpdateRisk<MultiplyTypeBy<double, Magnitude<Pi>>,
                                  ValueTimesRatioPlusOffsetIsNotInteger<double,
                                                                        decltype(mag<1>()),
                                                                        decltype(sqrt(mag<2>()))>>,
                       EveryValueTruncates<double>>();
}

TEST(UpdateRisk, DivideBeforeValueTimesRatioPlusOffsetDividesRatio) {
    StaticAssertTypeEq<
        UpdateRisk<DivideTypeByInteger<int, decltype(mag<3>())>,
                   ValueTimesRatioPlusOffsetIsNotInteger<int,
                                                         decltype(mag<1>() / mag<2>()),
                                                         decltype(mag<1>() / mag<2>())>>,
        ValueTimesRatioPlusOffsetIsNotInteger<int,
                                              decltype(mag<1>() / mag<6>()),
                                              decltype(mag<1>() / mag<2>())>>();
}

TEST(UpdateRisk, MultiplyBeforeValueIsNotDividesValue) {
    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(mag<2>())>, ValueIsNot<int, decltype(mag<6>())>>,
        ValueIsNot<int, decltype(mag<3>())>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<int, decltype(mag<4>())>, ValueIsNot<int, decltype(mag<6>())>>,
        EveryValueTruncates<int>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<double, Magnitude<Pi>>, ValueIsNot<double, decltype(mag<1>())>>,
        EveryValueTruncates<double>>();

    StaticAssertTypeEq<
        UpdateRisk<MultiplyTypeBy<double, Magnitude<Pi>>, ValueIsNot<double, Magnitude<Pi>>>,
        ValueIsNot<double, decltype(mag<1>())>>();
}

TEST(UpdateRisk, DivideBeforeValueIsNotMultipliesValue) {
    StaticAssertTypeEq<UpdateRisk<DivideTypeByInteger<int, decltype(mag<2>())>,
                                  ValueIsNot<int, decltype(mag<3>())>>,
                       ValueIsNot<int, decltype(mag<6>())>>();
}

}  // namespace
}  // namespace auimpl
}  // namespace au

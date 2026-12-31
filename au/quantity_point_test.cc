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

#include "au/quantity_point.hh"

#include "au/prefix.hh"
#include "au/testing.hh"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

namespace au {

using ::testing::DoubleNear;
using ::testing::Eq;
using ::testing::IsFalse;
using ::testing::IsTrue;
using ::testing::Not;
using ::testing::StaticAssertTypeEq;
using ::testing::StrEq;

namespace {

template <typename T>
std::string stream_to_string(const T &t) {
    std::ostringstream oss;
    oss << t;
    return oss.str();
}

}  // namespace

struct Meters : UnitImpl<Length> {};
constexpr QuantityMaker<Meters> meters{};
constexpr QuantityPointMaker<Meters> meters_pt{};

struct Inches : decltype(Centi<Meters>{} * mag<254>() / mag<100>()) {};
constexpr auto inches_pt = QuantityPointMaker<Inches>{};

struct Feet : decltype(Inches{} * mag<12>()) {};
constexpr auto feet_pt = QuantityPointMaker<Feet>{};

struct Kelvins : UnitImpl<Temperature> {
    static constexpr const char label[] = "K";
};
constexpr const char Kelvins::label[];
constexpr QuantityMaker<Kelvins> kelvins{};
constexpr QuantityPointMaker<Kelvins> kelvins_pt{};

struct Celsius : Kelvins {
    static constexpr auto origin() { return centi(kelvins)(273'15); }

    static constexpr const char label[] = "degC";
};
constexpr const char Celsius::label[];
constexpr QuantityMaker<Celsius> celsius_qty{};
constexpr QuantityPointMaker<Celsius> celsius_pt{};

struct AlternateCelsius : Kelvins {
    static constexpr auto origin() { return micro(kelvins)(273'150'000); }
};

struct CelsiusButWithConstantForOrigin : Kelvins {
    static constexpr auto origin() {
        using namespace ::au::au_literals;
        return make_constant(kelvins) * 273.15_mag;
    }
};
constexpr QuantityPointMaker<CelsiusButWithConstantForOrigin>
    celsius_but_with_constant_for_origin_pt{};

// A unit whose origin is a `Quantity` whose unit (integer Kelvins) cannot exactly hold 273.15 K.
// Subtracting this origin from a `Constant` origin of 273.15 K would naively convert the `Constant`
// to the `Quantity` type, but that conversion is not exact, so it must fail.
struct TruncatedCelsius : Kelvins {
    static constexpr auto origin() { return kelvins(273); }
};
constexpr QuantityPointMaker<TruncatedCelsius> truncated_celsius_pt{};

// A unit whose explicit `origin()` member is a `Quantity` of value 0.  This should be fully
// compatible with `Kelvins`, whose origin is implicitly `ZERO`.
struct KelvinsWithExplicitZeroOrigin : Kelvins {
    static constexpr auto origin() { return kelvins(0); }
};
constexpr QuantityPointMaker<KelvinsWithExplicitZeroOrigin> kelvins_with_explicit_zero_origin_pt{};

// This unit is identical to `Kelvins` in every way that the library uses to order units (dimension,
// magnitude, and origin), so we need a tiebreaker to avoid "distinct input types compare equal".
template <>
struct UnitOrderTiebreaker<KelvinsWithExplicitZeroOrigin> : std::integral_constant<int, 1> {};

TEST(Quantity, HasCorrectRepNamedAliases) {
    StaticAssertTypeEq<QuantityPointD<Meters>, QuantityPoint<Meters, double>>();
    StaticAssertTypeEq<QuantityPointF<Meters>, QuantityPoint<Meters, float>>();
    StaticAssertTypeEq<QuantityPointI<Meters>, QuantityPoint<Meters, int>>();
    StaticAssertTypeEq<QuantityPointU<Meters>, QuantityPoint<Meters, unsigned int>>();
    StaticAssertTypeEq<QuantityPointI8<Meters>, QuantityPoint<Meters, int8_t>>();
    StaticAssertTypeEq<QuantityPointU8<Meters>, QuantityPoint<Meters, uint8_t>>();
    StaticAssertTypeEq<QuantityPointI16<Meters>, QuantityPoint<Meters, int16_t>>();
    StaticAssertTypeEq<QuantityPointU16<Meters>, QuantityPoint<Meters, uint16_t>>();
    StaticAssertTypeEq<QuantityPointI32<Meters>, QuantityPoint<Meters, int32_t>>();
    StaticAssertTypeEq<QuantityPointU32<Meters>, QuantityPoint<Meters, uint32_t>>();
    StaticAssertTypeEq<QuantityPointI64<Meters>, QuantityPoint<Meters, int64_t>>();
    StaticAssertTypeEq<QuantityPointU64<Meters>, QuantityPoint<Meters, uint64_t>>();
}

TEST(QuantityPoint, HasExpectedDiffType) {
    StaticAssertTypeEq<QuantityPointI32<Kelvins>::Diff, QuantityI32<Kelvins>>();
    StaticAssertTypeEq<QuantityPointF<Celsius>::Diff, QuantityF<Celsius>>();
}

TEST(QuantityPoint, CanImplicitlyConstructDoubleFromIntButNotViceVersa) {
    EXPECT_THAT((std::is_convertible<QuantityPointI32<Celsius>, QuantityPointD<Celsius>>::value),
                IsTrue());
    EXPECT_THAT((std::is_convertible<QuantityPointD<Celsius>, QuantityPointI32<Celsius>>::value),
                IsFalse());
}

TEST(QuantityPoint, CanImplicitlyConstructWithNonintegerOffsetIffDestinationIsFloatingPoint) {
    EXPECT_THAT((std::is_convertible<QuantityPointI32<Celsius>, QuantityPointI32<Kelvins>>::value),
                IsFalse());

    EXPECT_THAT((std::is_convertible<QuantityPointI32<Celsius>, QuantityPointD<Kelvins>>::value),
                IsTrue());

    // Also works for ints if the destination unit evenly divides both offset and initial diff.
    EXPECT_THAT(
        (std::is_convertible<QuantityPointI32<Celsius>, QuantityPointI32<Milli<Kelvins>>>::value),
        IsTrue());
}

TEST(QuantityPoint, ImplicitConstructionsAreCorrect) {
    constexpr QuantityPointD<Celsius> temp = celsius_pt(20);
    EXPECT_THAT(temp, SameTypeAndValue(celsius_pt(20.)));

    constexpr QuantityPointI32<Milli<Kelvins>> zero_celsius_as_mK = celsius_pt(0);
    EXPECT_THAT(zero_celsius_as_mK, SameTypeAndValue(milli(kelvins_pt)(273'150)));
}

TEST(QuantityPoint, CanProvidePolicyToConstructor) {
    constexpr auto temp = QuantityPointI<Kelvins>{celsius_pt(20), ignore(TRUNCATION_RISK)};
    EXPECT_THAT(temp, SameTypeAndValue(kelvins_pt(293)));
}

struct Combo {
    QuantityPointD<Meters> x;
    QuantityPointD<Centi<Meters>> y;
};

void overload_that_takes_a_quantity_point_or_a_combo(Combo) {}
void overload_that_takes_a_quantity_point_or_a_combo(QuantityPointD<Meters>) {}

TEST(QuantityPoint, PolicyConstructorDoesNotCreateAmbiguities) {
    overload_that_takes_a_quantity_point_or_a_combo({meters_pt(1.0), centi(meters_pt)(1.0)});
}

// See: https://github.com/aurora-opensource/au/issues/762
int overload_across_dimensions(QuantityPointD<Meters>) { return 1; }
int overload_across_dimensions(QuantityPointD<Celsius>) { return 2; }

TEST(QuantityPoint, CanFormOverloadSetAcrossDimensionsWithCustomOrigin) {
    EXPECT_THAT(overload_across_dimensions(meters_pt(1.0)), Eq(1));
    EXPECT_THAT(overload_across_dimensions(celsius_pt(1.0)), Eq(2));
}

TEST(QuantityPoint, CanCreateAndRetrieveValue) {
    constexpr auto p = celsius_pt(3);
    EXPECT_THAT(p.in(Celsius{}), SameTypeAndValue(3));
}

TEST(QuantityPoint, CanRetrieveInSameUnitEvenForVerySmallRep) {
    EXPECT_THAT(celsius_pt(int8_t{20}).in(celsius_pt), SameTypeAndValue(int8_t{20}));
}

TEST(QuantityPoint, CanGetValueInDifferentUnits) {
    constexpr auto p = meters_pt(3);
    EXPECT_THAT(p.in(centi(meters_pt)), SameTypeAndValue(300));
}

// Regression test: a bitfield (packed member) cannot bind to a non-const reference, so the point
// maker and `make_quantity_point` must accept it via their `const T&` overload.  This once failed
// to compile.
TEST(QuantityPointMaker, WorksOnBitfieldMembers) {
    struct Packed {
        int value : 20;
    };
    Packed p{5};

    EXPECT_THAT(meters_pt(p.value), SameTypeAndValue(meters_pt(5)));
    EXPECT_THAT(make_quantity_point<Meters>(p.value), SameTypeAndValue(meters_pt(5)));
}

TEST(QuantityPoint, IntermediateTypeIsSignedIfExplicitRepIsSigned) {
    EXPECT_THAT(milli(kelvins_pt)(0u).as<int>(celsius_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(celsius_pt(-273)));
}

TEST(QuantityPoint, CanConstructExpected) {
    using Com = CommonPointUnit<Kelvins, Celsius>;
    QuantityPointI<Com> pt{celsius_pt(0)};
    EXPECT_THAT(pt, Eq((kelvins_pt / mag<20>())(273'15 / 5)));
}

TEST(QuantityPoint, SupportsDirectAccessWithSameUnit) {
    auto p = celsius_pt(3);
    ++(p.data_in(Celsius{}));
    EXPECT_THAT(p, Eq(celsius_pt(4)));
}

TEST(QuantityPoint, SupportsDirectConstAccessWithSameUnit) {
    const auto p = meters_pt(3.5);
    EXPECT_THAT(static_cast<const void *>(&p.data_in(Meters{})), Eq(static_cast<const void *>(&p)));
}

TEST(QuantityPoint, DataInSupportsConstexprAccess) {
    constexpr auto p = kelvins_pt(3).data_in(kelvins_pt);
    static_assert(p == 3, "QuantityPoint::data_in should support constexpr access");
    EXPECT_THAT(p, SameTypeAndValue(3));
}

TEST(QuantityPoint, DataInSupportsConstexprAccessOnConstObject) {
    constexpr auto p = milli(meters_pt)(3.5);
    constexpr auto v = p.data_in(Micro<Kilo<Meters>>{});
    static_assert(v == 3.5, "data_in should support constexpr access on const objects");
    EXPECT_THAT(v, SameTypeAndValue(3.5));
}

TEST(QuantityPoint, SupportsDirectAccessWithEquivalentUnit) {
    auto p = kelvins_pt(3);
    ++(p.data_in(Micro<Mega<Kelvins>>{}));
    EXPECT_THAT(p, Eq(kelvins_pt(4)));

    // Uncomment to test compile time failure:
    // ++(p.data_in(Celsius{}));
}

TEST(QuantityPoint, SupportsDirectConstAccessWithEquivalentUnit) {
    const auto p = milli(meters_pt)(3.5);
    EXPECT_THAT(static_cast<const void *>(&p.data_in(Micro<Kilo<Meters>>{})),
                Eq(static_cast<const void *>(&p)));

    // Uncomment to test compile time failure:
    // EXPECT_THAT(static_cast<const void *>(&p.data_in(Micro<Meters>{})),
    //             Eq(static_cast<const void *>(&p)));
}

TEST(QuantityPoint, SupportsDirectAccessWithQuantityMakerOfSameUnit) {
    auto p = meters_pt(3);
    ++(p.data_in(meters_pt));
    EXPECT_THAT(p, Eq(meters_pt(4)));
}

TEST(QuantityPoint, SupportsDirectConstAccessWithQuantityMakerOfSameUnit) {
    const auto p = celsius_pt(3.5);
    EXPECT_THAT(static_cast<const void *>(&p.data_in(celsius_pt)),
                Eq(static_cast<const void *>(&p)));
}

TEST(QuantityPoint, SupportsDirectAccessWithQuantityMakerOfEquivalentUnit) {
    auto p = kelvins_pt(3);
    ++(p.data_in(micro(mega(kelvins_pt))));
    EXPECT_THAT(p, Eq(kelvins_pt(4)));

    // Uncomment to test compile time failure:
    // ++(p.data_in(micro(kelvins_pt)));
}

TEST(QuantityPoint, SupportsDirectConstAccessWithQuantityMakerOfEquivalentUnit) {
    const auto p = milli(meters_pt)(3.5);
    EXPECT_THAT(static_cast<const void *>(&p.data_in(micro(kilo(meters_pt)))),
                Eq(static_cast<const void *>(&p)));

    // Uncomment to test compile time failure:
    // EXPECT_THAT(static_cast<const void*>(&p.data_in(meters_pt)), Eq(static_cast<const
    // void*>(&p)));
}

TEST(QuantityPoint, HasDefaultConstructor) {
    // All we are permitted to do with a default-constructed value is to assign to it.  However, the
    // default constructor must _exist_, so we can use it with, e.g., `std::atomic`.
    QuantityPointF<Celsius> qp;
    qp = celsius_pt(4.5f);
    EXPECT_THAT(qp.in(celsius_pt), Eq(4.5f));
}

TEST(QuantityPoint, InHandlesUnitsWithNonzeroOffset) {
    constexpr auto room_temperature = kelvins_pt(293.15);
    EXPECT_THAT(room_temperature.in(Celsius{}), DoubleNear(20, 1e-12));
}

TEST(QuantityPoint, InHandlesIntegerRepInUnitsWithNonzeroOffset) {
    constexpr auto room_temperature = celsius_pt(20);
    EXPECT_THAT(room_temperature.in(celsius_pt), Eq(20));
}

TEST(QuantityPoint, CanRequestOutputRepWhenCallingIn) {
    EXPECT_THAT(celsius_pt(5.2).in<int>(Celsius{}, ignore(TRUNCATION_RISK)), Eq(5));
}

TEST(QuantityPoint, CanCastToUnitWithDifferentMagnitude) {
    EXPECT_THAT(centi(meters_pt)(75).as(meters_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(meters_pt(0)));

    EXPECT_THAT(centi(meters_pt)(75.0).as(meters_pt), SameTypeAndValue(meters_pt(0.75)));
}

TEST(QuantityPoint, CanCastToUnitWithDifferentOrigin) {
    EXPECT_THAT(celsius_pt(10.).as(kelvins_pt), IsNear(kelvins_pt(283.15), nano(kelvins)(1)));
    EXPECT_THAT(celsius_pt(10).as(Kelvins{}, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(kelvins_pt(283)));
}

TEST(QuantityPoint, AsCanProvideConversionPolicy) {
    EXPECT_THAT(celsius_pt(10).as(kelvins_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(kelvins_pt(283)));
    EXPECT_THAT(deci(celsius_pt)(10'9).as(kelvins_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(kelvins_pt(284)));
}

TEST(QuantityPoint, AsWithExplicitRepCanProvideConversionPolicy) {
    EXPECT_THAT(celsius_pt(10.86).as<int>(kelvins_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(kelvins_pt(284)));
}

TEST(QuantityPoint, InCanProvideConversionPolicy) {
    EXPECT_THAT(celsius_pt(10).in(kelvins_pt, ignore(TRUNCATION_RISK)), SameTypeAndValue(283));
    EXPECT_THAT(deci(celsius_pt)(10'9).in(kelvins_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(284));
}

TEST(QuantityPoint, InWithExplicitRepCanProvideConversionPolicy) {
    EXPECT_THAT(celsius_pt(10.86).in<int>(kelvins_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(284));
}

TEST(QuantityPoint, AsRepChangesRepNotUnit) {
    EXPECT_THAT(meters_pt(25).as<double>(), SameTypeAndValue(meters_pt(25.)));
    EXPECT_THAT(celsius_pt(10).as<float>(), SameTypeAndValue(celsius_pt(10.0f)));
}

TEST(QuantityPoint, AsRepAcceptsConversionRiskPolicyArgument) {
    EXPECT_THAT(meters_pt(3.14).as<int>(ignore(TRUNCATION_RISK)), SameTypeAndValue(meters_pt(3)));

    EXPECT_THAT(celsius_pt(int16_t{20}).as<int8_t>(ignore(OVERFLOW_RISK)),
                SameTypeAndValue(celsius_pt(int8_t{20})));
}

TEST(QuantityPoint, AsRepSupportsConstexpr) {
    constexpr auto p_int = meters_pt(1);
    constexpr auto p_double = p_int.as<double>();
    EXPECT_THAT(p_double, SameTypeAndValue(meters_pt(1.0)));
}

TEST(QuantityPoint, AsRepProducesExpectedTypeAndValue) {
    auto result = feet_pt(5).as<double>();
    StaticAssertTypeEq<decltype(result), QuantityPoint<Feet, double>>();
    EXPECT_THAT(result, SameTypeAndValue(feet_pt(5.0)));
}

TEST(QuantityPoint, AsRepWithIgnoreAllRisksIsEquivalentToRepCast) {
    constexpr auto p = meters_pt(25);
    EXPECT_THAT(p.as<float>(ignore(ALL_RISKS)), SameTypeAndValue(rep_cast<float>(p)));

    constexpr auto length = feet_pt(3.14);
    EXPECT_THAT(length.as<int>(ignore(ALL_RISKS)), SameTypeAndValue(rep_cast<int>(length)));
}

TEST(QuantityPoint, HandlesConversionWithSignedSourceAndUnsignedDestination) {
    EXPECT_THAT(celsius_pt(int16_t{-5}).as<uint16_t>(kelvins_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(kelvins_pt(uint16_t{268})));
}

TEST(QuantityPoint, AsWithPolicyParameterWillForceLossyConversion) {
    // Truncation.
    EXPECT_THAT(inches_pt(30).as(feet_pt, ignore(TRUNCATION_RISK)), SameTypeAndValue(feet_pt(2)));

    // Unsigned overflow.
    ASSERT_THAT(static_cast<uint8_t>(30 * 12), Eq(104));
    EXPECT_THAT(feet_pt(uint8_t{30}).as(inches_pt, ignore(OVERFLOW_RISK)),
                SameTypeAndValue(inches_pt(uint8_t{104})));
}

TEST(QuantityPoint, AsWithExplicitRepSetsOutputType) {
    // Ignored truncation risk.
    EXPECT_THAT(inches_pt(30).as<std::size_t>(feet_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(feet_pt(std::size_t{2})));

    // Exact answer for floating point destination type.
    EXPECT_THAT(inches_pt(30).as<float>(feet_pt), SameTypeAndValue(feet_pt(2.5f)));

    // Ignored unsigned overflow risk.
    ASSERT_THAT(static_cast<uint8_t>(30 * 12), Eq(104));
    EXPECT_THAT(feet_pt(30).as<uint8_t>(inches_pt, ignore(OVERFLOW_RISK)),
                SameTypeAndValue(inches_pt(uint8_t{104})));
}

TEST(QuantityPoint, AsWithSameRepKeepsInputRepType) {
    EXPECT_THAT(feet_pt(uint8_t{30}).as<SameRep>(inches_pt, ignore(OVERFLOW_RISK)),
                SameTypeAndValue(inches_pt(uint8_t{104})));

    EXPECT_THAT(inches_pt(30.0).as<SameRep>(feet_pt), SameTypeAndValue(feet_pt(2.5)));
}

TEST(QuantityPoint, InWithSameRepKeepsInputRepType) {
    EXPECT_THAT(feet_pt(uint8_t{30}).in<SameRep>(inches_pt, ignore(OVERFLOW_RISK)),
                SameTypeAndValue(uint8_t{104}));

    EXPECT_THAT(inches_pt(30.0).in<SameRep>(feet_pt), SameTypeAndValue(2.5));
}

TEST(QuantityPoint, InWithPolicyParameterWillForceLossyConversion) {
    // Truncation.
    EXPECT_THAT(inches_pt(30).in(feet_pt, ignore(TRUNCATION_RISK)), SameTypeAndValue(2));

    // Unsigned overflow.
    ASSERT_THAT(static_cast<uint8_t>(30 * 12), Eq(104));
    EXPECT_THAT(feet_pt(uint8_t{30}).in(inches_pt, ignore(OVERFLOW_RISK)),
                SameTypeAndValue(uint8_t{104}));
}

TEST(QuantityPoint, InWithExplicitRepSetsOutputType) {
    // Ignored truncation risk.
    EXPECT_THAT(inches_pt(30).in<std::size_t>(feet_pt, ignore(TRUNCATION_RISK)),
                SameTypeAndValue(std::size_t{2}));

    // Exact answer for floating point destination type.
    EXPECT_THAT(inches_pt(30).in<float>(feet_pt), SameTypeAndValue(2.5f));

    // Ignored unsigned overflow risk.
    ASSERT_THAT(static_cast<uint8_t>(30 * 12), Eq(104));
    EXPECT_THAT(feet_pt(30).in<uint8_t>(inches_pt, ignore(OVERFLOW_RISK)),
                SameTypeAndValue(uint8_t{104}));
}

TEST(QuantityPoint, AsWithExplicitRepPerformsConversionInWidestType) {
    constexpr QuantityPointU32<Milli<Kelvins>> temp = milli(kelvins_pt)(313'150u);
    EXPECT_THAT(temp.as<uint16_t>(deci(kelvins_pt), ignore(TRUNCATION_RISK)),
                SameTypeAndValue(deci(kelvins_pt)(uint16_t{3131})));
}

TEST(QuantityPoint, ComparisonsWorkAsExpected) {
    constexpr auto x = meters_pt(3);

    EXPECT_THAT(x, ConsistentlyGreaterThan(meters_pt(2)));
    EXPECT_THAT(x, ConsistentlyEqualTo(meters_pt(3)));
    EXPECT_THAT(x, ConsistentlyLessThan(meters_pt(4)));
}

TEST(QuantityPoint, SubtractionYieldsDiffT) {
    constexpr auto diff = kelvins_pt(5) - kelvins_pt(3);
    EXPECT_THAT(diff, SameTypeAndValue(kelvins(2)));
}

TEST(QuantityPoint, CanAddDiffTFromLeft) {
    constexpr auto two_kelvins_hotter = kelvins(2) + kelvins_pt(5);
    EXPECT_THAT(two_kelvins_hotter, SameTypeAndValue(kelvins_pt(7)));
}

TEST(QuantityPoint, CanAddDiffTFromRight) {
    constexpr auto two_kelvins_hotter = kelvins_pt(5) + kelvins(2);
    EXPECT_THAT(two_kelvins_hotter, SameTypeAndValue(kelvins_pt(7)));
}

TEST(QuantityPoint, CanSubtractDiffTFromRight) {
    constexpr auto two_kelvins_cooler = kelvins_pt(5) - kelvins(2);
    EXPECT_THAT(two_kelvins_cooler, SameTypeAndValue(kelvins_pt(3)));
}

TEST(QuantityPoint, ShortHandAdditionAssignmentWorks) {
    auto d = kelvins_pt(1.25);
    d += kelvins(2.75);
    EXPECT_THAT(d, Eq(kelvins_pt(4.)));
}

TEST(QuantityPoint, ShortHandAdditionHasReferenceCharacter) {
    auto d = kelvins_pt(1);
    (d += kelvins(1234)) = kelvins_pt(3);
    EXPECT_THAT(d, Eq(kelvins_pt(3)));
}

TEST(QuantityPoint, ShortHandSubtractionAssignmentWorks) {
    auto d = kelvins_pt(4.75);
    d -= kelvins(2.75);
    EXPECT_THAT(d, Eq(kelvins_pt(2.)));
}

TEST(QuantityPoint, ShortHandSubtractionHasReferenceCharacter) {
    auto d = kelvins_pt(4);
    (d -= kelvins(1234)) = kelvins_pt(3);
    EXPECT_THAT(d, Eq(kelvins_pt(3)));
}

TEST(QuantityPoint, MixedUnitAdditionUsesCommonDenominator) {
    EXPECT_THAT(meters_pt(2) + centi(meters)(3), PointEquivalent(centi(meters_pt)(203)));
    EXPECT_THAT(centi(meters)(2) + meters_pt(3), PointEquivalent(centi(meters_pt)(302)));
}

TEST(QuantityPoint, MixedUnitAdditionWithQuantityDoesNotConsiderOrigin) {
    EXPECT_THAT(celsius_pt(20) + kelvins(5), PointEquivalent(celsius_pt(25)));
    EXPECT_THAT(celsius_qty(20) + kelvins_pt(5), PointEquivalent(kelvins_pt(25)));
}

TEST(QuantityPoint, MixedUnitSubtractionUsesCommonDenominator) {
    EXPECT_THAT(meters_pt(2) - centi(meters)(3), PointEquivalent(centi(meters_pt)(197)));
    EXPECT_THAT(meters_pt(2) - centi(meters_pt)(3), QuantityEquivalent(centi(meters)(197)));
}

TEST(QuantityPoint, MixedUnitSubtractionWithQuantityDoesNotConsiderOrigin) {
    EXPECT_THAT(celsius_pt(20) - kelvins(5), PointEquivalent(celsius_pt(15)));
}

TEST(QuantityPoint, MixedUnitsWithIdenticalNonzeroOriginDontGetSubdivided) {
    constexpr auto diff = kilo(celsius_pt)(1) - celsius_qty(900);
    EXPECT_THAT(diff, PointEquivalent(celsius_pt(100)));

    // Just to leave no doubt: the centi-celsius units of the origin should _not_ influence the
    // units in which the result is expressed (although we _should_ compare _equal_ to that result).
    constexpr auto right_answer_wrong_units = centi(celsius_pt)(10000);
    ASSERT_THAT(diff, Eq(right_answer_wrong_units));
    EXPECT_THAT(diff, Not(PointEquivalent(right_answer_wrong_units)));
}

TEST(QuantityPoint, MixedUnitAndRepDifferenceUsesCommonPointType) {
    // The point of this test case is to construct two `QuantityPoint` types whose common type is
    // neither of them.
    //
    // It forces us to write a disambiguating overload for subtraction between two different
    // `QuantityPoint` types.
    constexpr auto rep_wins = kilo(meters_pt)(0.5);
    constexpr auto unit_wins = meters_pt(400);

    EXPECT_THAT(rep_wins - unit_wins, QuantityEquivalent(meters(100.0)));
}

TEST(QuantityPoint, CommonPointUnitLabel) {
    EXPECT_THAT(stream_to_string(celsius_pt(0) - kelvins_pt(0)),
                AnyOf(StrEq("5463 EQUIV{[(1 / 20) K], [(1 / 5463) (@(0 degC) - @(0 K))]}"),
                      StrEq("5463 EQUIV{[(1 / 5463) (@(0 degC) - @(0 K))], [(1 / 20) K]}")));
}

TEST(QuantityPoint, CanCompareUnitsWithDifferentOrigins) {
    EXPECT_THAT(celsius_pt(0), ConsistentlyGreaterThan(kelvins_pt(273)));
    EXPECT_THAT(celsius_pt(0), ConsistentlyEqualTo(milli(kelvins_pt)(273'150)));
    EXPECT_THAT(celsius_pt(0), ConsistentlyLessThan(kelvins_pt(274)));
}

TEST(QuantityPoint, ComparisonsWithNegativeUnitHaveAppropriatelyReversedResults) {
    constexpr auto neg_celsius_pt = celsius_pt * (-mag<1>());
    constexpr auto neg_kelvins_pt = kelvins_pt * (-mag<1>());

    EXPECT_THAT(neg_celsius_pt(1), ConsistentlyLessThan(neg_celsius_pt(0)));

    EXPECT_THAT(celsius_pt(0), ConsistentlyGreaterThan(neg_kelvins_pt(-273)));
    EXPECT_THAT(celsius_pt(0), ConsistentlyLessThan(neg_kelvins_pt(-274)));

    EXPECT_THAT(neg_celsius_pt(1), ConsistentlyEqualTo(milli(neg_kelvins_pt)(-272'150)));
}

TEST(QuantityPoint, ComparisonsWithMixedSignednessIntegralTypesAreCorrect) {
    EXPECT_THAT(celsius_pt(-1), ConsistentlyLessThan(celsius_pt(1u)));
}

TEST(QuantityPoint, AddingPosUnitQuantityToNegUnitPointGivesPosUnitPoint) {
    constexpr auto neg_celsius_pt = celsius_pt * (-mag<1>());
    EXPECT_THAT(neg_celsius_pt(40) + celsius_qty(15), PointEquivalent(celsius_pt(-25)));
}

TEST(QuantityPoint, CanSubtractIntegralInputsWithNonintegralOriginDifference) {
    EXPECT_THAT(celsius_pt(0) - kelvins_pt(273), Eq(centi(kelvins)(15)));
}

TEST(QuantityPoint, InheritsOverflowSafetySurfaceFromUnderlyingQuantityTypes) {
    // This should fail to compile with a warning about a "dangerous conversion".  Here is why.
    //
    // - The maximum `int16_t` value is 32,767.
    // - The common point-unit of `Celsius` and `Kelvins` is _at most_ (1/20)K; so, we are
    //   guaranteed to be multiplying by at least 20.
    // - The safety surface kicks in if we would overflow a value of 2,047.
    // - To be able to multiply any value of up to 2,047 by a number at least 20 without
    //   overflowing, we need to be able to store 40,940.  This can't fit inside of a `int16_t`;
    //   hence, dangerous conversion.

    // UNCOMMENT THE FOLLOWING LINE TO TEST:
    // ASSERT_THAT(celsius_pt(static_cast<int16_t>(20)) < kelvins_pt(static_cast<int16_t>(293)),
    // IsFalse());

    // It so happens that moving from `int16_t` to `uint16_t` would give us enough room to make the
    // test compile (and pass).
    ASSERT_THAT(celsius_pt(static_cast<uint16_t>(20)) < kelvins_pt(static_cast<uint16_t>(293)),
                IsFalse());

    // Note also that the failure is explicitly due to the influence of the origin _difference_.
    // For _quantities_, rather than quantity _points_, this would work just fine, as the following
    // test shows.
    ASSERT_THAT(celsius_qty(static_cast<int16_t>(20)) < kelvins(static_cast<int16_t>(293)),
                IsTrue());
}

TEST(QuantityPoint, PreservesRep) {
    EXPECT_THAT(celsius_pt(static_cast<uint16_t>(0)).in(kelvins_pt / mag<20>()),
                SameTypeAndValue(static_cast<uint16_t>(27'315 / 5)));
}

TEST(QuantityPoint, SupportsUnitWithConstantForOrigin) {
    EXPECT_THAT(celsius_but_with_constant_for_origin_pt(0).as(centi(kelvins_pt)),
                SameTypeAndValue(centi(kelvins_pt)(273'15)));
}

TEST(QuantityPoint, SupportsConstantOriginThatCannotConvertToOtherQuantityOrigin) {
    EXPECT_THAT(celsius_but_with_constant_for_origin_pt(0) - truncated_celsius_pt(0),
                Eq(centi(kelvins)(15)));
}

TEST(OriginDisplacement, IdenticallyZeroForOriginsThatCompareEqual) {
    EXPECT_THAT(origin_displacement(Celsius{}, AlternateCelsius{}), SameTypeAndValue(ZERO));
}

TEST(OriginDisplacement, IdenticallyZeroForExplicitZeroQuantityOriginAndImplicitOrigin) {
    EXPECT_THAT(origin_displacement(Kelvins{}, KelvinsWithExplicitZeroOrigin{}),
                SameTypeAndValue(ZERO));
    EXPECT_THAT(origin_displacement(KelvinsWithExplicitZeroOrigin{}, Kelvins{}),
                SameTypeAndValue(ZERO));
}

TEST(QuantityPoint, ExplicitZeroQuantityOriginInteroperatesWithImplicitOrigin) {
    EXPECT_THAT(kelvins_with_explicit_zero_origin_pt(5).as(kelvins_pt),
                SameTypeAndValue(kelvins_pt(5)));
    EXPECT_THAT(kelvins_pt(5).as(kelvins_with_explicit_zero_origin_pt),
                SameTypeAndValue(kelvins_with_explicit_zero_origin_pt(5)));
    EXPECT_THAT(kelvins_with_explicit_zero_origin_pt(5) - kelvins_pt(3), Eq(kelvins(2)));
    EXPECT_THAT(kelvins_with_explicit_zero_origin_pt(5), Eq(kelvins_pt(5)));
}

TEST(OriginDisplacement, GivesDisplacementFromFirstToSecond) {
    EXPECT_THAT(origin_displacement(Kelvins{}, Celsius{}), Eq(milli(kelvins)(273'150)));
    EXPECT_THAT(origin_displacement(Celsius{}, Kelvins{}), Eq(milli(kelvins)(-273'150)));
}

TEST(OriginDisplacement, FunctionalInterfaceHandlesInstancesCorrectly) {
    EXPECT_THAT(origin_displacement(kelvins_pt, celsius_pt), Eq(milli(kelvins)(273'150)));
    EXPECT_THAT(origin_displacement(celsius_pt, kelvins_pt), Eq(milli(kelvins)(-273'150)));
}

TEST(QuantityPointMaker, CanApplyPrefix) {
    EXPECT_THAT(centi(kelvins_pt)(12), SameTypeAndValue(make_quantity_point<Centi<Kelvins>>(12)));
}

TEST(QuantityPointMaker, CanScaleByMagnitude) {
    StaticAssertTypeEq<decltype(kelvins_pt * mag<5>()),
                       QuantityPointMaker<decltype(Kelvins{} * mag<5>())>>();
    StaticAssertTypeEq<decltype(kelvins_pt / mag<5>()),
                       QuantityPointMaker<decltype(Kelvins{} / mag<5>())>>();
}

TEST(QuantityPointMaker, CanScaleByMagnitudeOnTheLeft) {
    StaticAssertTypeEq<decltype(mag<5>() * kelvins_pt), decltype(kelvins_pt * mag<5>())>();
}

template <typename U, typename R>
struct NumericLimitsForQuantityPoint {
    using P = QuantityPoint<U, R>;

    // To validly extend std::numeric_limits<T>, we must define all members declared static
    // constexpr in the primary template.
    //
    // Source for rule: https://en.cppreference.com/w/cpp/language/extending_std
    // List of members: https://en.cppreference.com/w/cpp/types/numeric_limits
    static void parity() {
        EXPECT_THAT(std::numeric_limits<P>::is_specialized, IsTrue());

        EXPECT_THAT(std::numeric_limits<P>::is_signed, Eq(std::numeric_limits<R>::is_signed));
        EXPECT_THAT(std::numeric_limits<P>::is_integer, Eq(std::numeric_limits<R>::is_integer));
        EXPECT_THAT(std::numeric_limits<P>::is_exact, Eq(std::numeric_limits<R>::is_exact));
        EXPECT_THAT(std::numeric_limits<P>::has_infinity, Eq(std::numeric_limits<R>::has_infinity));
        EXPECT_THAT(std::numeric_limits<P>::has_quiet_NaN,
                    Eq(std::numeric_limits<R>::has_quiet_NaN));
        EXPECT_THAT(std::numeric_limits<P>::has_signaling_NaN,
                    Eq(std::numeric_limits<R>::has_signaling_NaN));
        EXPECT_THAT(std::numeric_limits<P>::has_denorm, Eq(std::numeric_limits<R>::has_denorm));
        EXPECT_THAT(std::numeric_limits<P>::has_denorm_loss,
                    Eq(std::numeric_limits<R>::has_denorm_loss));
        EXPECT_THAT(std::numeric_limits<P>::round_style, Eq(std::numeric_limits<R>::round_style));
        EXPECT_THAT(std::numeric_limits<P>::is_iec559, Eq(std::numeric_limits<R>::is_iec559));
        EXPECT_THAT(std::numeric_limits<P>::is_bounded, Eq(std::numeric_limits<R>::is_bounded));
        EXPECT_THAT(std::numeric_limits<P>::is_modulo, Eq(std::numeric_limits<R>::is_modulo));
        EXPECT_THAT(std::numeric_limits<P>::digits, Eq(std::numeric_limits<R>::digits));
        EXPECT_THAT(std::numeric_limits<P>::digits10, Eq(std::numeric_limits<R>::digits10));
        EXPECT_THAT(std::numeric_limits<P>::max_digits10, Eq(std::numeric_limits<R>::max_digits10));
        EXPECT_THAT(std::numeric_limits<P>::radix, Eq(std::numeric_limits<R>::radix));
        EXPECT_THAT(std::numeric_limits<P>::min_exponent, Eq(std::numeric_limits<R>::min_exponent));
        EXPECT_THAT(std::numeric_limits<P>::min_exponent10,
                    Eq(std::numeric_limits<R>::min_exponent10));
        EXPECT_THAT(std::numeric_limits<P>::max_exponent, Eq(std::numeric_limits<R>::max_exponent));
        EXPECT_THAT(std::numeric_limits<P>::max_exponent10,
                    Eq(std::numeric_limits<R>::max_exponent10));
        EXPECT_THAT(std::numeric_limits<P>::traps, Eq(std::numeric_limits<R>::traps));
        EXPECT_THAT(std::numeric_limits<P>::tinyness_before,
                    Eq(std::numeric_limits<R>::tinyness_before));
    }
};

TEST(NumericLimits, MemberVariablesSetCorrectlyForQuantityPointSpecializationInt) {
    NumericLimitsForQuantityPoint<Meters, int>::parity();
}

TEST(NumericLimits, MemberVariablesSetCorrectlyForQuantityPointSpecializationUint32T) {
    NumericLimitsForQuantityPoint<Kelvins, uint32_t>::parity();
}

TEST(NumericLimits, MemberVariablesSetCorrectlyForQuantityPointSpecializationFloat) {
    NumericLimitsForQuantityPoint<Celsius, float>::parity();
}

TEST(NumericLimits, ProvidesLimitsForQuantityPoint) {
    using nl1 = std::numeric_limits<QuantityPoint<Meters, int>>;
    EXPECT_THAT(nl1::max(), Eq(meters_pt(std::numeric_limits<int>::max())));
    EXPECT_THAT(nl1::lowest(), Eq(meters_pt(std::numeric_limits<int>::lowest())));
    EXPECT_THAT(nl1::min(), Eq(meters_pt(std::numeric_limits<int>::min())));
    EXPECT_THAT(nl1::epsilon(), Eq(meters_pt(std::numeric_limits<int>::epsilon())));
    EXPECT_THAT(nl1::round_error(), Eq(meters_pt(std::numeric_limits<int>::round_error())));
    EXPECT_THAT(nl1::infinity(), Eq(meters_pt(std::numeric_limits<int>::infinity())));
    EXPECT_THAT(nl1::denorm_min(), Eq(meters_pt(std::numeric_limits<int>::denorm_min())));

    using nl2 = std::numeric_limits<QuantityPoint<Celsius, float>>;
    EXPECT_THAT(nl2::max(), Eq(celsius_pt(std::numeric_limits<float>::max())));
    EXPECT_THAT(nl2::lowest(), Eq(celsius_pt(std::numeric_limits<float>::lowest())));
    EXPECT_THAT(nl2::min(), Eq(celsius_pt(std::numeric_limits<float>::min())));
    EXPECT_THAT(nl2::epsilon(), Eq(celsius_pt(std::numeric_limits<float>::epsilon())));
    EXPECT_THAT(nl2::round_error(), Eq(celsius_pt(std::numeric_limits<float>::round_error())));
    EXPECT_THAT(nl2::infinity(), Eq(celsius_pt(std::numeric_limits<float>::infinity())));
    EXPECT_THAT(nl2::denorm_min(), Eq(celsius_pt(std::numeric_limits<float>::denorm_min())));

    // `quiet_NaN` and `signaling_NaN` are hard to test with `Eq`, because NaN != NaN.
}

TEST(NumericLimits, InsensitiveToCvQualificationForQuantityPoint) {
    using P = QuantityPoint<Celsius, float>;

    EXPECT_THAT(std::numeric_limits<P>::max(), Eq(std::numeric_limits<const P>::max()));
    EXPECT_THAT(std::numeric_limits<P>::max(), Eq(std::numeric_limits<volatile P>::max()));
    EXPECT_THAT(std::numeric_limits<P>::max(), Eq(std::numeric_limits<const volatile P>::max()));

    EXPECT_THAT(std::numeric_limits<P>::lowest(), Eq(std::numeric_limits<const P>::lowest()));
    EXPECT_THAT(std::numeric_limits<P>::lowest(), Eq(std::numeric_limits<volatile P>::lowest()));
    EXPECT_THAT(std::numeric_limits<P>::lowest(),
                Eq(std::numeric_limits<const volatile P>::lowest()));

    EXPECT_THAT(std::numeric_limits<P>::min(), Eq(std::numeric_limits<const P>::min()));
    EXPECT_THAT(std::numeric_limits<P>::min(), Eq(std::numeric_limits<volatile P>::min()));
    EXPECT_THAT(std::numeric_limits<P>::min(), Eq(std::numeric_limits<const volatile P>::min()));

    EXPECT_THAT(std::numeric_limits<P>::epsilon(), Eq(std::numeric_limits<const P>::epsilon()));
    EXPECT_THAT(std::numeric_limits<P>::epsilon(), Eq(std::numeric_limits<volatile P>::epsilon()));
    EXPECT_THAT(std::numeric_limits<P>::epsilon(),
                Eq(std::numeric_limits<const volatile P>::epsilon()));

    EXPECT_THAT(std::numeric_limits<P>::round_error(),
                Eq(std::numeric_limits<const P>::round_error()));
    EXPECT_THAT(std::numeric_limits<P>::round_error(),
                Eq(std::numeric_limits<volatile P>::round_error()));
    EXPECT_THAT(std::numeric_limits<P>::round_error(),
                Eq(std::numeric_limits<const volatile P>::round_error()));

    EXPECT_THAT(std::numeric_limits<P>::infinity(), Eq(std::numeric_limits<const P>::infinity()));
    EXPECT_THAT(std::numeric_limits<P>::infinity(),
                Eq(std::numeric_limits<volatile P>::infinity()));
    EXPECT_THAT(std::numeric_limits<P>::infinity(),
                Eq(std::numeric_limits<const volatile P>::infinity()));

    EXPECT_THAT(std::numeric_limits<P>::denorm_min(),
                Eq(std::numeric_limits<const P>::denorm_min()));
    EXPECT_THAT(std::numeric_limits<P>::denorm_min(),
                Eq(std::numeric_limits<volatile P>::denorm_min()));
    EXPECT_THAT(std::numeric_limits<P>::denorm_min(),
                Eq(std::numeric_limits<const volatile P>::denorm_min()));
}

TEST(NumericLimits, UsableInConstantExpressionsForQuantityPoint) {
    constexpr auto p = std::numeric_limits<QuantityPoint<Meters, int>>::max();
    static_assert(p == meters_pt(std::numeric_limits<int>::max()), "");
}

}  // namespace au

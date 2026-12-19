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

#include "au/abstract_operations.hh"

#include "au/testing.hh"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

using ::testing::StaticAssertTypeEq;

namespace au {
namespace auimpl {
namespace {

////////////////////////////////////////////////////////////////////////////////////////////////////
// Overload tag section:

TEST(SignednessTag, IsIfSignedForSignedTypes) {
    StaticAssertTypeEq<SignednessTag<int8_t>, IfSigned>();
    StaticAssertTypeEq<SignednessTag<int64_t>, IfSigned>();
    StaticAssertTypeEq<SignednessTag<float>, IfSigned>();
}

TEST(SignednessTag, IsIfUnsignedForUnsignedTypes) {
    StaticAssertTypeEq<SignednessTag<uint8_t>, IfUnsigned>();
    StaticAssertTypeEq<SignednessTag<uint64_t>, IfUnsigned>();
}

TEST(IntegralityTag, IsIfIntegralForIntegralTypes) {
    StaticAssertTypeEq<IntegralityTag<int16_t>, IfIntegral>();
    StaticAssertTypeEq<IntegralityTag<uint32_t>, IfIntegral>();
}

TEST(IntegralityTag, IsIfNotIntegralForFloatingPointTypes) {
    StaticAssertTypeEq<IntegralityTag<float>, IfNotIntegral>();
    StaticAssertTypeEq<IntegralityTag<double>, IfNotIntegral>();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `StaticCast` section:

TEST(StaticCast, HasExpectedInputAndOutputTypes) {
    StaticAssertTypeEq<OpInput<StaticCast<int16_t, float>>, int16_t>();
    StaticAssertTypeEq<OpOutput<StaticCast<int16_t, float>>, float>();
}

TEST(StaticCast, PerformsStaticCast) {
    EXPECT_THAT((StaticCast<int16_t, float>::apply_to(int16_t{123})), SameTypeAndValue(123.0f));
}

TEST(StaticCast, WithInputTypeChangesSourceTypeButKeepsDestinationType) {
    StaticAssertTypeEq<WithInputType<int64_t, StaticCast<int16_t, float>>,
                       StaticCast<int64_t, float>>();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `ImplicitConversion` section:

TEST(ImplicitConversion, HasExpectedInputAndOutputTypes) {
    StaticAssertTypeEq<OpInput<ImplicitConversion<int16_t, double>>, int16_t>();
    StaticAssertTypeEq<OpOutput<ImplicitConversion<int16_t, double>>, double>();
}

TEST(ImplicitConversion, PerformsImplicitConversion) {
    EXPECT_THAT((ImplicitConversion<int16_t, double>::apply_to(int16_t{123})),
                SameTypeAndValue(123.0));
    EXPECT_THAT((ImplicitConversion<float, double>::apply_to(1.25f)), SameTypeAndValue(1.25));
}

TEST(ImplicitConversion, WithInputTypeChangesSourceTypeButKeepsDestinationType) {
    StaticAssertTypeEq<WithInputType<float, ImplicitConversion<int16_t, double>>,
                       ImplicitConversion<float, double>>();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MultiplyTypeBy` section:

TEST(MultiplyTypeBy, InputTypeIsTypeParameter) {
    StaticAssertTypeEq<OpInput<MultiplyTypeBy<int64_t, decltype(mag<2>())>>, int64_t>();
    StaticAssertTypeEq<OpInput<MultiplyTypeBy<uint32_t, decltype(mag<3>() / mag<4>())>>,
                       uint32_t>();
}

TEST(MultiplyTypeBy, OutputTypeIsResultOfMultiplication) {
    StaticAssertTypeEq<OpOutput<MultiplyTypeBy<int64_t, decltype(mag<2>())>>, int64_t>();
    StaticAssertTypeEq<OpOutput<MultiplyTypeBy<double, decltype(mag<3>() / mag<4>())>>, double>();
}

TEST(MultiplyTypeBy, IntegerTypeCanBeMultipliedByIntegerMag) {
    EXPECT_THAT((MultiplyTypeBy<int32_t, decltype(mag<2>())>::apply_to(int32_t{3})),
                SameTypeAndValue(int32_t{6}));
}

TEST(MultiplyTypeBy, IdentityMagnitudeAcceptsUnpromotedType) {
    // Multiplying by the identity does no arithmetic, so it doesn't need a promoted input.
    StaticAssertTypeEq<OpOutput<MultiplyTypeBy<int8_t, Magnitude<>>>, int8_t>();
    EXPECT_THAT((MultiplyTypeBy<int8_t, Magnitude<>>::apply_to(int8_t{3})),
                SameTypeAndValue(int8_t{3}));
}

TEST(MultiplyTypeBy, WithInputTypeChangesTypeButKeepsMagnitude) {
    StaticAssertTypeEq<WithInputType<int64_t, MultiplyTypeBy<int16_t, decltype(-mag<2>())>>,
                       MultiplyTypeBy<int64_t, decltype(-mag<2>())>>();
    StaticAssertTypeEq<WithInputType<double, MultiplyTypeBy<int, Magnitude<>>>,
                       MultiplyTypeBy<double, Magnitude<>>>();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `DivideTypeByInteger` section:

TEST(DivideTypeByInteger, InputTypeIsTypeParameter) {
    StaticAssertTypeEq<OpInput<DivideTypeByInteger<int64_t, decltype(mag<2>())>>, int64_t>();
    StaticAssertTypeEq<OpInput<DivideTypeByInteger<uint32_t, decltype(mag<3>() / mag<4>())>>,
                       uint32_t>();
}

TEST(DivideTypeByInteger, OutputTypeIsResultOfDivision) {
    StaticAssertTypeEq<OpOutput<DivideTypeByInteger<int64_t, decltype(mag<2>())>>, int64_t>();
    StaticAssertTypeEq<OpOutput<DivideTypeByInteger<double, decltype(mag<3>() / mag<4>())>>,
                       double>();
}

TEST(DivideTypeByInteger, IntegerTypeCanBeDividedByIntegerMag) {
    EXPECT_THAT((DivideTypeByInteger<uint32_t, decltype(mag<3>())>::apply_to(uint32_t{16})),
                SameTypeAndValue(uint32_t{5}));
}

TEST(DivideTypeByInteger, WithInputTypeChangesTypeButKeepsMagnitude) {
    StaticAssertTypeEq<WithInputType<int64_t, DivideTypeByInteger<uint8_t, decltype(-mag<3>())>>,
                       DivideTypeByInteger<int64_t, decltype(-mag<3>())>>();
}

TEST(DivideTypeByInteger, IntegerTypeDividedByIntegerTooBigToRepresentGivesZero) {
    EXPECT_THAT((DivideTypeByInteger<uint32_t, decltype(pow<32>(mag<2>()))>::apply_to(uint32_t{1})),
                SameTypeAndValue(uint32_t{0}));
}

TEST(DivideTypeByInteger, IntegerTypeDividedByIntegerMagGreaterThanDividendGivesZero) {
    EXPECT_THAT((DivideTypeByInteger<uint32_t, decltype(mag<2>())>::apply_to(uint32_t{1})),
                SameTypeAndValue(uint32_t{0}));

    EXPECT_THAT((DivideTypeByInteger<int, decltype(mag<2025>())>::apply_to(int{2024})),
                SameTypeAndValue(int{0}));
}

TEST(DivideTypeByInteger, FloatingPointTypeDividedByNumberTooBigToRepresentGivesZero) {
    EXPECT_THAT((DivideTypeByInteger<float, decltype(-pow<40>(mag<10>()))>::apply_to(float{1.0f})),
                SameTypeAndValue(0.0f));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AddToType` section:

TEST(AddToType, InputTypeIsTypeParameter) {
    StaticAssertTypeEq<OpInput<AddToType<int64_t, decltype(mag<2>())>>, int64_t>();
    StaticAssertTypeEq<OpInput<AddToType<uint32_t, decltype(-mag<273>())>>, uint32_t>();
}

TEST(AddToType, OutputTypeIsResultOfAddition) {
    StaticAssertTypeEq<OpOutput<AddToType<int64_t, decltype(mag<2>())>>, int64_t>();
    StaticAssertTypeEq<OpOutput<AddToType<uint32_t, decltype(-mag<273>())>>, uint32_t>();
    StaticAssertTypeEq<OpOutput<AddToType<float, decltype(mag<2>())>>, float>();
}

TEST(AddToType, AddsPositiveMagnitude) {
    EXPECT_THAT((AddToType<int32_t, decltype(mag<2>())>::apply_to(int32_t{3})),
                SameTypeAndValue(int32_t{5}));
    EXPECT_THAT((AddToType<double, decltype(mag<273>())>::apply_to(1.5)), SameTypeAndValue(274.5));
}

TEST(AddToType, AddsNegativeMagnitude) {
    EXPECT_THAT((AddToType<int, decltype(-mag<273>())>::apply_to(300)), SameTypeAndValue(27));
    EXPECT_THAT((AddToType<int, decltype(-mag<273>())>::apply_to(200)), SameTypeAndValue(-73));
    EXPECT_THAT((AddToType<double, decltype(-mag<273>())>::apply_to(1.5)),
                SameTypeAndValue(-271.5));
}

TEST(AddToType, FloatingPointTypeCanAddNonIntegerMagnitude) {
    EXPECT_THAT((AddToType<double, decltype(mag<1>() / mag<4>())>::apply_to(1.5)),
                SameTypeAndValue(1.75));
    EXPECT_THAT((AddToType<double, decltype(-mag<1>() / mag<4>())>::apply_to(1.5)),
                SameTypeAndValue(1.25));
}

TEST(AddToType, AddsNegativeMagnitudeToUnsignedTypeWhenResultIsNonnegative) {
    EXPECT_THAT((AddToType<uint32_t, decltype(-mag<273>())>::apply_to(uint32_t{300})),
                SameTypeAndValue(uint32_t{27}));
}

TEST(AddToType, WithInputTypeChangesTypeButKeepsMagnitude) {
    StaticAssertTypeEq<WithInputType<int64_t, AddToType<uint8_t, decltype(-mag<273>())>>,
                       AddToType<int64_t, decltype(-mag<273>())>>();
}

TEST(AddToType, CanBeUsedInOpSequence) {
    // To add to a small type, we promote it explicitly first.
    EXPECT_THAT((OpSequence<StaticCast<int16_t, PromotedType<int16_t>>,
                            AddToType<PromotedType<int16_t>, decltype(-mag<273>())>,
                            StaticCast<PromotedType<int16_t>, int16_t>>::apply_to(int16_t{300})),
                SameTypeAndValue(int16_t{27}));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `OpSequence` section:

TEST(OpSequence, InputTypeIsInputTypeOfFirstOperation) {
    StaticAssertTypeEq<OpInput<OpSequence<MultiplyTypeBy<uint32_t, decltype(mag<3>() / mag<4>())>>>,
                       uint32_t>();

    StaticAssertTypeEq<OpInput<OpSequence<StaticCast<int16_t, uint16_t>,
                                          MultiplyTypeBy<uint16_t, decltype(mag<2>())>>>,
                       int16_t>();
}

TEST(OpSequence, OutputTypeIsOutputTypeOfLastOperation) {
    StaticAssertTypeEq<
        OpOutput<OpSequence<MultiplyTypeBy<uint32_t, decltype(mag<3>() / mag<4>())>>>,
        uint32_t>();

    StaticAssertTypeEq<OpOutput<OpSequence<StaticCast<int16_t, uint16_t>,
                                           MultiplyTypeBy<uint16_t, decltype(mag<2>())>,
                                           StaticCast<uint16_t, double>>>,
                       double>();
}

TEST(OpSequence, AppliesOperationsInSequence) {
    EXPECT_THAT((OpSequence<StaticCast<float, int>,
                            MultiplyTypeBy<int, decltype(mag<3>())>,
                            StaticCast<int, double>>::apply_to(2.9f)),
                SameTypeAndValue(6.0));
}

TEST(OpSequence, EliminatesRedundantOperations) {
    StaticAssertTypeEq<
        OpSequence<StaticCast<int, float>,
                   OpSequence<OpSequence<OpSequence<>>>,
                   OpSequence<MultiplyTypeBy<float, decltype(mag<2>())>>,
                   OpSequence<>>,
        OpSequence<StaticCast<int, float>, MultiplyTypeBy<float, decltype(mag<2>())>>>();
}

TEST(OpSequence, WithInputTypeOfSingleOpSequenceChangesThatOp) {
    StaticAssertTypeEq<WithInputType<float, OpSequence<MultiplyTypeBy<int, decltype(mag<2>())>>>,
                       OpSequence<MultiplyTypeBy<float, decltype(mag<2>())>>>();
}

TEST(OpSequence, WithInputTypeFlowsThroughOpsUntilACastFixesTheType) {
    using Original = OpSequence<MultiplyTypeBy<int, decltype(mag<2>())>,
                                DivideTypeByInteger<int, decltype(mag<3>())>,
                                StaticCast<int, int8_t>,
                                MultiplyTypeBy<int8_t, decltype(mag<5>())>>;

    // The new input type flows through multiply and divide, and stops at the cast, whose
    // destination type is fixed.  Every op after the cast is unchanged.
    StaticAssertTypeEq<WithInputType<int64_t, Original>,
                       OpSequence<MultiplyTypeBy<int64_t, decltype(mag<2>())>,
                                  DivideTypeByInteger<int64_t, decltype(mag<3>())>,
                                  StaticCast<int64_t, int8_t>,
                                  MultiplyTypeBy<int8_t, decltype(mag<5>())>>>();
}

TEST(OpSequence, WithInputTypeUpdatesLaterInputTypesToMatchNewOutputTypes) {
    // `int16_t * 2` gives `int`, but `double * 2` gives `double`: the next op must take `double`.
    StaticAssertTypeEq<
        WithInputType<
            double,
            OpSequence<MultiplyTypeBy<int16_t, decltype(mag<2>())>, StaticCast<int, float>>>,
        OpSequence<MultiplyTypeBy<double, decltype(mag<2>())>, StaticCast<double, float>>>();
}

}  // namespace
}  // namespace auimpl
}  // namespace au

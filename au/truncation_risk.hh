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

#include <cstdint>

#include "au/abstract_operations.hh"
#include "au/config.hh"
#include "au/utility/mod.hh"
#include "au/zero.hh"

namespace au {
namespace auimpl {

template <typename Op>
struct TruncationRiskForImpl;
template <typename Op>
using TruncationRiskFor = typename TruncationRiskForImpl<Op>::type;

// The class of a risk orders it among the others, so we can find the biggest risk in a sequence.
//
// NOTE: we give each risk type its own class, even where the "size" of the risk doesn't really
// suggest an ordering, so that two different risk types can never compare equal.
template <int N>
struct TruncationRiskClass {
    static constexpr int truncation_risk_class() { return N; }
};

template <typename T>
struct NoTruncationRisk : TruncationRiskClass<0> {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &) { return false; }
};

template <typename T, typename M>
struct ValueTimesRatioIsNotIntegerImpl;
template <typename T, typename M>
struct ValueTimesRatioIsNotInteger : ValueTimesRatioIsNotIntegerImpl<T, M>,
                                     TruncationRiskClass<10> {};

template <typename T>
using ValueIsNotInteger = ValueTimesRatioIsNotInteger<T, Magnitude<>>;

// The risk that `x * M + B` is not an integer, where `B` is a non-integer `Magnitude`.
//
// This is what `ValueTimesRatioIsNotInteger` becomes when we pass it back through an `AddToType`.
template <typename T, typename M, typename B>
struct ValueTimesRatioPlusOffsetIsNotIntegerImpl;
template <typename T, typename M, typename B>
struct ValueTimesRatioPlusOffsetIsNotInteger : ValueTimesRatioPlusOffsetIsNotIntegerImpl<T, M, B>,
                                               TruncationRiskClass<11> {};

template <typename T>
struct ValueIsNotZero : TruncationRiskClass<20> {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &x) { return x != T{0}; }
};

// The risk that `x` is not equal to the `Magnitude` `V`.
//
// This is what `ValueIsNotZero` becomes when we pass it back through an `AddToType`.
//
// Its class (21) is right next to that of `ValueIsNotZero` (20), because it generalizes that risk
// to any value.  (They can't share a class: see `TruncationRiskClass`.)
template <typename T, typename V, MagRepresentationOutcome VOutcome>
struct ValueIsNotImpl;
template <typename T, typename V>
struct ValueIsNot : ValueIsNotImpl<T, V, get_value_result<T>(V{}).outcome>,
                    TruncationRiskClass<21> {};

// The "risk" that every value truncates.  This is not an assessment failure: we know that no input
// can produce an exact result (say, because the last step adds `0.5` before converting to `int`).
//
// Its class (999) puts it above every real risk, because no input can survive it.  But it stays
// just below `CannotAssessTruncationRiskFor` (1000), so that an assessment failure elsewhere in a
// sequence is never hidden.
template <typename T>
struct EveryValueTruncates : TruncationRiskClass<999> {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &) { return true; }
};

template <typename T>
struct CannotAssessTruncationRiskFor : TruncationRiskClass<1000> {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &) { return true; }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// IMPLEMENTATION DETAILS (`truncation_risk.hh`):
////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////
// `StaticCast<T, U>` section:

// (A) -> (A)
template <typename T, typename U>
struct TruncationRiskForStaticCastFromArithmeticToArithmetic
    : std::conditional<stdx::conjunction<std::is_floating_point<T>, std::is_integral<U>>::value,
                       ValueIsNotInteger<T>,
                       NoTruncationRisk<T>> {};

// (A) -> (X)
template <typename T, typename U>
struct TruncationRiskForStaticCastFromArithmetic
    : std::conditional_t<std::is_arithmetic<U>::value,
                         TruncationRiskForStaticCastFromArithmeticToArithmetic<T, U>,
                         stdx::type_identity<CannotAssessTruncationRiskFor<T>>> {};

// (X) -> (X)
template <typename T, typename U>
struct TruncationRiskForStaticCastAssumingScalar
    : std::conditional_t<std::is_arithmetic<T>::value,
                         TruncationRiskForStaticCastFromArithmetic<T, U>,
                         stdx::type_identity<CannotAssessTruncationRiskFor<T>>> {};

template <typename T, typename U>
struct TruncationRiskForImpl<StaticCast<T, U>>
    : TruncationRiskForStaticCastAssumingScalar<RealPart<T>, RealPart<U>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `TruncationRiskFor<ImplicitConversion<T, U>>` section:

template <typename T, typename U>
struct TruncationRiskForImpl<ImplicitConversion<T, U>> : TruncationRiskForImpl<StaticCast<T, U>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MultiplyTypeBy<T, M>` section:

template <typename T, typename M>
struct TruncationRiskForMultiplyArithmeticByIrrational
    : std::conditional<std::is_integral<T>::value, ValueIsNotZero<T>, NoTruncationRisk<T>> {};

template <typename T, typename M>
struct TruncationRiskForMultiplyByIrrational
    : std::conditional_t<std::is_arithmetic<T>::value,
                         TruncationRiskForMultiplyArithmeticByIrrational<T, M>,
                         stdx::type_identity<CannotAssessTruncationRiskFor<T>>> {};

template <typename T, typename M>
struct TruncationRiskForMultiplyArithmeticByRationalNontrivialDenominator
    : std::conditional<(get_value_result<RealPart<T>>(Denominator<M>{}).outcome ==
                        MagRepresentationOutcome::kErrCannotFit),
                       ValueIsNotZero<T>,
                       ValueTimesRatioIsNotInteger<T, M>> {};

template <typename T, typename M>
struct TruncationRiskForMultiplyArithmeticByRational
    : std::conditional_t<stdx::disjunction<IsInteger<M>, std::is_floating_point<T>>::value,
                         stdx::type_identity<NoTruncationRisk<T>>,
                         TruncationRiskForMultiplyArithmeticByRationalNontrivialDenominator<T, M>> {
};

template <typename T, typename M>
struct TruncationRiskForMultiplyByRational
    : std::conditional_t<std::is_arithmetic<T>::value,
                         TruncationRiskForMultiplyArithmeticByRational<T, M>,
                         stdx::type_identity<CannotAssessTruncationRiskFor<T>>> {};

template <typename T, typename M>
struct TruncationRiskForMultiplyByRationalOrIrrational
    : std::conditional_t<IsRational<M>::value,
                         TruncationRiskForMultiplyByRational<T, M>,
                         TruncationRiskForMultiplyByIrrational<T, M>> {};

// We assume that multiplying by an integer magnitude can never truncate, for any rep.
template <typename T, typename M>
struct TruncationRiskForMultiplyByAssumingScalar
    : std::conditional_t<IsInteger<M>::value,
                         stdx::type_identity<NoTruncationRisk<T>>,
                         TruncationRiskForMultiplyByRationalOrIrrational<T, M>> {};

template <typename T, typename M>
struct TruncationRiskForImpl<MultiplyTypeBy<T, M>>
    : TruncationRiskForMultiplyByAssumingScalar<RealPart<T>, M> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `DivideTypeByInteger<T, M>` section:

template <typename T, typename M>
struct TruncationRiskForDivideNonArithmeticByInteger
    : stdx::type_identity<CannotAssessTruncationRiskFor<T>> {};

template <typename T, typename M>
struct TruncationRiskForDivideIntegralByInteger
    : std::conditional<(get_value_result<T>(M{}).outcome ==
                        MagRepresentationOutcome::kErrCannotFit),
                       ValueIsNotZero<T>,
                       ValueTimesRatioIsNotInteger<T, MagInverse<M>>> {};

template <typename T, typename M>
struct TruncationRiskForDivideArithmeticByInteger
    : std::conditional_t<std::is_floating_point<T>::value,
                         stdx::type_identity<NoTruncationRisk<T>>,
                         TruncationRiskForDivideIntegralByInteger<T, M>> {};

template <typename T, typename M>
struct TruncationRiskForDivideByIntAssumingScalar
    : std::conditional_t<std::is_arithmetic<T>::value,
                         TruncationRiskForDivideArithmeticByInteger<T, M>,
                         TruncationRiskForDivideNonArithmeticByInteger<T, M>> {};

template <typename T, typename M>
struct TruncationRiskForImpl<DivideTypeByInteger<T, M>>
    : TruncationRiskForDivideByIntAssumingScalar<RealPart<T>, M> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AddToType<T, M>` section:

// The op can't add a non-integer to an integral type, so it would never be built.
template <typename T, typename M>
struct TruncationRiskForAddToIntegral : stdx::type_identity<NoTruncationRisk<T>> {
    static_assert(IsInteger<M>::value,
                  "Internal library error: cannot add a non-integer to an integral type");
};

// As with `MultiplyTypeBy`, we assume that adding an integer can never truncate, for any rep.
template <typename T, typename M>
struct TruncationRiskForAddToNonArithmetic
    : std::conditional<IsInteger<M>::value, NoTruncationRisk<T>, CannotAssessTruncationRiskFor<T>> {
};

template <typename T, typename M>
struct TruncationRiskForAddToTypeAssumingScalar
    : std::conditional_t<std::is_integral<T>::value,
                         TruncationRiskForAddToIntegral<T, M>,
                         std::conditional_t<std::is_floating_point<T>::value,
                                            stdx::type_identity<NoTruncationRisk<T>>,
                                            TruncationRiskForAddToNonArithmetic<T, M>>> {};

template <typename T, typename M>
struct TruncationRiskForImpl<AddToType<T, M>>
    : TruncationRiskForAddToTypeAssumingScalar<RealPart<T>, M>,
      RequirePromotedInput<AddToType<T, M>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `OpSequence<...>` section:

// A little helper to simplify instances of `ValueTimesRatioIsNotInteger` that turn out to be
// trivial (because their type is integral, so they can never produce truncating values).
template <typename T, typename M>
struct ReduceValueTimesRatioIsNotIntegerImpl
    : std::conditional<stdx::conjunction<IsInteger<M>, std::is_integral<T>>::value,
                       NoTruncationRisk<T>,
                       ValueTimesRatioIsNotInteger<T, M>> {};
template <typename T, typename M>
using ReduceValueTimesRatioIsNotInteger =
    typename ReduceValueTimesRatioIsNotIntegerImpl<T, M>::type;

// Whether every number we need for the integral runtime check of `x * M + B` fits in a `uint64_t`.
template <typename M, typename B>
struct CanComputeResidueForValueTimesRatioPlusOffset
    : stdx::bool_constant<(representable_in<uint64_t>(Abs<Numerator<M>>{}) &&
                           representable_in<uint64_t>(Denominator<M>{}) &&
                           representable_in<uint64_t>(Abs<Numerator<B>>{}))> {};

// For an integral `x` (and rational `M`), `x * M` is a multiple of `1 / Denominator<M>`.  So `x * M
// + B` can only be an integer if `B` is rational, and its denominator divides `Denominator<M>`.
template <typename T, typename M, typename B>
struct ReduceValueTimesRatioPlusOffsetIsNotIntegerForIntegral
    : std::conditional<
          stdx::negation<
              stdx::conjunction<IsRational<B>,
                                IsInteger<MagQuotient<Denominator<M>, Denominator<B>>>>>::value,
          EveryValueTruncates<T>,
          std::conditional_t<CanComputeResidueForValueTimesRatioPlusOffset<M, B>::value,
                             ValueTimesRatioPlusOffsetIsNotInteger<T, M, B>,
                             CannotAssessTruncationRiskFor<T>>> {
    static_assert(IsRational<M>::value, "Internal library error: integral types need rational M");
};

// Every representable floating point value is rational.  So with a rational `M` and an irrational
// `B`, the ideal value of `x * M + B` is never an integer.  The computed value might happen to
// round to one, but floating point is inexact (see `docs/discussion/concepts/truncation.md`): we
// don't count on rounding error to land exactly on an integer.
template <typename T, typename M, typename B>
struct ReduceValueTimesRatioPlusOffsetIsNotIntegerForFloat
    : std::conditional<IsRational<B>::value,
                       ValueTimesRatioPlusOffsetIsNotInteger<T, M, B>,
                       EveryValueTruncates<T>> {
    static_assert(IsRational<M>::value, "Internal library error: expected rational M");
};

// A helper to simplify instances of `ValueTimesRatioPlusOffsetIsNotInteger`.  An integer offset
// can't change whether the result is an integer, so we drop it.
template <typename T, typename M, typename B>
struct ReduceValueTimesRatioPlusOffsetIsNotIntegerImpl
    : std::conditional_t<
          IsInteger<B>::value,
          ReduceValueTimesRatioIsNotIntegerImpl<T, M>,
          std::conditional_t<
              std::is_integral<T>::value,
              ReduceValueTimesRatioPlusOffsetIsNotIntegerForIntegral<T, M, B>,
              std::conditional_t<std::is_floating_point<T>::value,
                                 ReduceValueTimesRatioPlusOffsetIsNotIntegerForFloat<T, M, B>,
                                 stdx::type_identity<CannotAssessTruncationRiskFor<T>>>>> {};

// A zero offset (say, from two offsets that cancel) is the same as no offset.
template <typename T, typename M>
struct ReduceValueTimesRatioPlusOffsetIsNotIntegerImpl<T, M, Zero>
    : ReduceValueTimesRatioIsNotIntegerImpl<T, M> {};
template <typename T, typename M, typename B>
using ReduceValueTimesRatioPlusOffsetIsNotInteger =
    typename ReduceValueTimesRatioPlusOffsetIsNotIntegerImpl<T, M, B>::type;

// A helper to simplify instances of `ValueIsNot`.  Every value of an arithmetic type is rational,
// and every value of an integral type is an integer, so some `V` can never be matched.
template <typename T, typename V>
struct ReduceValueIsNotImpl
    : std::conditional<
          std::is_arithmetic<T>::value,
          std::conditional_t<
              stdx::disjunction<
                  stdx::negation<IsRational<V>>,
                  stdx::conjunction<std::is_integral<T>, stdx::negation<IsInteger<V>>>>::value,
              EveryValueTruncates<T>,
              ValueIsNot<T, V>>,
          CannotAssessTruncationRiskFor<T>> {};
// "Value is not zero" has its own risk type.
template <typename T>
struct ReduceValueIsNotImpl<T, Zero> : std::conditional<std::is_arithmetic<T>::value,
                                                        ValueIsNotZero<T>,
                                                        CannotAssessTruncationRiskFor<T>> {};
template <typename T, typename V>
using ReduceValueIsNot = typename ReduceValueIsNotImpl<T, V>::type;

//
// `UpdateRisk<Op, Risk>` adapts a "downstream" risk to the "upstream" interface.
//
// At minimum, this updates the input type to `OpInput<Op>`.  But it may also tweak the parameters
// (e.g., for `ValuesNotSomeIntegerTimes`), or even change the risk type entirely.
//
template <typename Op, typename Risk>
struct UpdateRiskImpl;
template <typename Op, typename Risk>
using UpdateRisk = typename UpdateRiskImpl<Op, Risk>::type;

template <template <class> class Risk, typename T, typename U>
struct UpdateRiskImpl<StaticCast<T, U>, Risk<RealPart<U>>>
    : stdx::type_identity<Risk<RealPart<T>>> {};

template <template <class> class Risk, typename T, typename U>
struct UpdateRiskImpl<ImplicitConversion<T, U>, Risk<RealPart<U>>>
    : UpdateRiskImpl<StaticCast<T, U>, Risk<RealPart<U>>> {};

template <typename T, typename U, typename M>
struct UpdateRiskImpl<StaticCast<T, U>, ValueTimesRatioIsNotInteger<RealPart<U>, M>>
    : std::conditional<stdx::conjunction<IsInteger<M>, std::is_integral<T>>::value,
                       NoTruncationRisk<RealPart<T>>,
                       ReduceValueTimesRatioIsNotInteger<RealPart<T>, M>> {};

template <typename T, typename U, typename M>
struct UpdateRiskImpl<ImplicitConversion<T, U>, ValueTimesRatioIsNotInteger<RealPart<U>, M>>
    : UpdateRiskImpl<StaticCast<T, U>, ValueTimesRatioIsNotInteger<RealPart<U>, M>> {};

template <template <class> class Risk, typename T, typename M>
struct UpdateRiskImpl<MultiplyTypeBy<T, M>, Risk<RealPart<T>>>
    : stdx::type_identity<Risk<RealPart<T>>> {};

template <template <class> class Risk, typename T, typename M>
struct UpdateRiskImpl<DivideTypeByInteger<T, M>, Risk<RealPart<T>>>
    : stdx::type_identity<Risk<RealPart<T>>> {};

template <typename T, typename M1, typename M2>
struct UpdateRiskImpl<MultiplyTypeBy<T, M1>, ValueTimesRatioIsNotInteger<RealPart<T>, M2>>
    : std::conditional<IsRational<M1>::value,
                       ReduceValueTimesRatioIsNotInteger<RealPart<T>, MagProduct<M1, M2>>,
                       ValueIsNotZero<RealPart<T>>> {};

template <typename T, typename M1, typename M2>
struct UpdateRiskImpl<DivideTypeByInteger<T, M1>, ValueTimesRatioIsNotInteger<RealPart<T>, M2>>
    : stdx::type_identity<ReduceValueTimesRatioIsNotInteger<RealPart<T>, MagQuotient<M2, M1>>> {};

//
// `UpdateRisk` for `ValueTimesRatioPlusOffsetIsNotInteger` and `ValueIsNot`, through the ops
// other than `AddToType`.  As with the other risks, we treat a cast as preserving the value, and
// integer division as exact: the risk of the division itself covers the inputs where it isn't.
//

template <typename T, typename U, typename M, typename B>
struct UpdateRiskImpl<StaticCast<T, U>, ValueTimesRatioPlusOffsetIsNotInteger<RealPart<U>, M, B>>
    : ReduceValueTimesRatioPlusOffsetIsNotIntegerImpl<RealPart<T>, M, B> {};

template <typename T, typename U, typename M, typename B>
struct UpdateRiskImpl<ImplicitConversion<T, U>,
                      ValueTimesRatioPlusOffsetIsNotInteger<RealPart<U>, M, B>>
    : UpdateRiskImpl<StaticCast<T, U>, ValueTimesRatioPlusOffsetIsNotInteger<RealPart<U>, M, B>> {};

template <typename T, typename U, typename V>
struct UpdateRiskImpl<StaticCast<T, U>, ValueIsNot<RealPart<U>, V>>
    : ReduceValueIsNotImpl<RealPart<T>, V> {};

template <typename T, typename U, typename V>
struct UpdateRiskImpl<ImplicitConversion<T, U>, ValueIsNot<RealPart<U>, V>>
    : UpdateRiskImpl<StaticCast<T, U>, ValueIsNot<RealPart<U>, V>> {};

// Multiplying by an irrational `K` means every value truncates.  In exact math, `x * K + B` could
// still be an integer for some irrational `B`, but in practice `K` and `B` have already been
// rounded to the nearest value of the type, so we don't treat this as a real possibility.
template <typename T, typename K, typename M, typename B>
struct UpdateRiskImpl<MultiplyTypeBy<T, K>,
                      ValueTimesRatioPlusOffsetIsNotInteger<RealPart<T>, M, B>>
    : std::conditional_t<
          IsRational<K>::value,
          ReduceValueTimesRatioPlusOffsetIsNotIntegerImpl<RealPart<T>, MagProduct<K, M>, B>,
          stdx::type_identity<EveryValueTruncates<RealPart<T>>>> {};

template <typename T, typename K, typename M, typename B>
struct UpdateRiskImpl<DivideTypeByInteger<T, K>,
                      ValueTimesRatioPlusOffsetIsNotInteger<RealPart<T>, M, B>>
    : ReduceValueTimesRatioPlusOffsetIsNotIntegerImpl<RealPart<T>, MagQuotient<M, K>, B> {};

template <typename T, typename K, typename V>
struct UpdateRiskImpl<MultiplyTypeBy<T, K>, ValueIsNot<RealPart<T>, V>>
    : ReduceValueIsNotImpl<RealPart<T>, MagQuotient<V, K>> {};

template <typename T, typename K, typename V>
struct UpdateRiskImpl<DivideTypeByInteger<T, K>, ValueIsNot<RealPart<T>, V>>
    : ReduceValueIsNotImpl<RealPart<T>, MagProduct<V, K>> {};

//
// `UpdateRisk` through `AddToType<T, C>`.
//

// Risks that don't depend on the value (no risk, every value truncates, or can't assess) pass
// through unchanged.
template <template <class> class Risk, typename T, typename C>
struct UpdateRiskImpl<AddToType<T, C>, Risk<RealPart<T>>> : stdx::type_identity<Risk<RealPart<T>>> {
};

// `x + C != 0` means `x != -C`.
template <typename T, typename C>
struct UpdateRiskImpl<AddToType<T, C>, ValueIsNotZero<RealPart<T>>>
    : ReduceValueIsNotImpl<RealPart<T>, decltype(-C{})> {};

// `(x + C) * M` is `x * M + (C * M)`.
template <typename T, typename C, typename M>
struct UpdateRiskImpl<AddToType<T, C>, ValueTimesRatioIsNotInteger<RealPart<T>, M>>
    : ReduceValueTimesRatioPlusOffsetIsNotIntegerImpl<RealPart<T>, M, MagProduct<C, M>> {};

// `(x + C) * M + B` is `x * M + (C * M + B)`.
//
// `MagSum` produces a compiler error if it can't compute the sum (say, a rational plus an
// irrational).  That's better than `CannotAssessTruncationRiskFor`, whose runtime check would
// flag every value.  If the offsets cancel, the sum is `Zero`, which the reduce helper handles.
template <typename T, typename C, typename M, typename B>
struct UpdateRiskImpl<AddToType<T, C>, ValueTimesRatioPlusOffsetIsNotInteger<RealPart<T>, M, B>>
    : ReduceValueTimesRatioPlusOffsetIsNotIntegerImpl<RealPart<T>, M, MagSum<MagProduct<C, M>, B>> {
};

// `x + C != V` means `x != V - C`.  (If that's `Zero`, the reduce helper gives `ValueIsNotZero`.)
template <typename T, typename C, typename V>
struct UpdateRiskImpl<AddToType<T, C>, ValueIsNot<RealPart<T>, V>>
    : ReduceValueIsNotImpl<RealPart<T>, MagSum<V, decltype(-C{})>> {};

//
// `BiggestRiskImpl<Risk1, Risk2>` is a helper that computes the "biggest" risk between two risks.
//

template <typename Risk1, typename Risk2>
struct TruncationRisks {};

template <typename Risk1, typename Risk2>
struct OrderByTruncationRiskClass
    : stdx::bool_constant<(Risk1::truncation_risk_class() < Risk2::truncation_risk_class())> {};

template <typename Risk>
struct DenominatorOfRatioImpl : stdx::type_identity<Magnitude<>> {};
template <typename T, typename M>
struct DenominatorOfRatioImpl<ValueTimesRatioIsNotInteger<T, M>>
    : stdx::type_identity<Denominator<M>> {};
template <typename T, typename M, typename B>
struct DenominatorOfRatioImpl<ValueTimesRatioPlusOffsetIsNotInteger<T, M, B>>
    : stdx::type_identity<Denominator<M>> {};
template <typename Risk>
using DenominatorOfRatio = typename DenominatorOfRatioImpl<Risk>::type;

template <typename Risk1, typename Risk2>
struct OrderByDenominatorOfRatio
    : stdx::bool_constant<(get_value<uint64_t>(DenominatorOfRatio<Risk1>{}) <
                           get_value<uint64_t>(DenominatorOfRatio<Risk2>{}))> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `ValueIsNot` section:

// If `T` can't represent `V` (say, it's too big, or negative for an unsigned `T`), then no value
// can equal it.
template <typename T, typename V, MagRepresentationOutcome VOutcome>
struct ValueIsNotImpl {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &) { return true; }
};

template <typename T, typename V>
struct ValueIsNotImpl<T, V, MagRepresentationOutcome::kOk> {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &value) {
        return value != get_value<T>(V{});
    }
};

}  // namespace auimpl

// Must be in `::au` namespace:
template <typename Risk1, typename Risk2>
struct InOrderFor<auimpl::TruncationRisks, Risk1, Risk2>
    : LexicographicTotalOrdering<Risk1,
                                 Risk2,
                                 auimpl::OrderByTruncationRiskClass,
                                 auimpl::OrderByDenominatorOfRatio> {};

namespace auimpl {

template <typename Risk1, typename Risk2>
struct BiggestRiskImpl
    : std::conditional<InOrderFor<TruncationRisks, Risk1, Risk2>::value, Risk2, Risk1> {};

//
// Full `TruncationRiskFor` implementation for `OpSequence<Op>`:
//

template <typename Op>
struct TruncationRiskForImpl<OpSequenceImpl<Op>> : TruncationRiskForImpl<Op> {};

template <typename Op, typename... Ops>
struct TruncationRiskForImpl<OpSequenceImpl<Op, Ops...>>
    : BiggestRiskImpl<UpdateRisk<Op, TruncationRiskFor<OpSequenceImpl<Ops...>>>,
                      TruncationRiskFor<Op>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `ValueTimesRatioIsNotInteger` section:

template <typename T, typename M>
struct ValueTimesRatioIsNotIntegerImplForIntWhereDenominatorDoesNotFit {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &value) {
        return value != T{0};
    }
};

template <typename T, typename M>
struct ValueTimesRatioIsNotIntegerImplForIntWhereDenominatorFits {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &value) {
        return (value % get_value<RealPart<T>>(Denominator<M>{})) != T{0};
    }
};

template <typename T, typename M>
struct ValueTimesRatioIsNotIntegerImplForInt
    : std::conditional_t<get_value_result<RealPart<T>>(Denominator<M>{}).outcome ==
                             MagRepresentationOutcome::kErrCannotFit,
                         ValueTimesRatioIsNotIntegerImplForIntWhereDenominatorDoesNotFit<T, M>,
                         ValueTimesRatioIsNotIntegerImplForIntWhereDenominatorFits<T, M>> {};

// `value * M`, for a floating point `value`.  If `M` is the inverse of an integer, we divide by
// that integer instead.
template <typename T, typename M>
struct MultiplyFloatByRatioGeneric {
    static AU_DEVICE_FUNC constexpr auto apply_to(const T &value) {
        return value * get_value<RealPart<T>>(M{});
    }
};

template <typename T, typename M>
struct MultiplyFloatByRatioViaDivideByInteger {
    static AU_DEVICE_FUNC constexpr auto apply_to(const T &value) {
        return value / get_value<RealPart<T>>(MagInverse<M>{});
    }
};

template <typename T, typename M>
struct MultiplyFloatByRatio : std::conditional_t<IsInteger<MagInverse<M>>::value,
                                                 MultiplyFloatByRatioViaDivideByInteger<T, M>,
                                                 MultiplyFloatByRatioGeneric<T, M>> {};

template <typename T, typename M>
struct ValueTimesRatioIsNotIntegerImplForFloat {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &value) {
        const auto result = MultiplyFloatByRatio<T, M>::apply_to(value);
        return std::trunc(result) != result;
    }
};

template <typename T, typename M>
struct ValueTimesRatioIsNotIntegerImpl
    : std::conditional_t<std::is_integral<T>::value,
                         ValueTimesRatioIsNotIntegerImplForInt<T, M>,
                         ValueTimesRatioIsNotIntegerImplForFloat<T, M>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `ValueTimesRatioPlusOffsetIsNotInteger` section:

// A set of integers: those congruent to `residue`, modulo `modulus`.
struct Congruence {
    uint64_t modulus;
    uint64_t residue;
};

// The integers `x` for which `x * M + B` is an integer.
//
// Preconditions: `M` and `B` are rational, and the denominator of `B` divides the denominator of
// `M`.
//
// Write `M = +-p / q` and `B = +-r / s`, in lowest terms.  Multiplying through by `q`, we need
// `x * +-p + +-k` to be a multiple of `q`, where `k = r * (q / s)`.  Since `p` and `q` are coprime,
// `p` has an inverse modulo `q`, and we can solve for `x`.
template <typename M, typename B>
constexpr Congruence values_where_value_times_ratio_plus_offset_is_integer(M, B) {
    static_assert(IsRational<M>::value, "Internal library error: expected rational M");
    static_assert(IsRational<B>::value, "Internal library error: expected rational B");
    static_assert(IsInteger<MagQuotient<Denominator<M>, Denominator<B>>>::value,
                  "Internal library error: denominator of B must divide denominator of M");

    const uint64_t p = get_value<uint64_t>(Abs<Numerator<M>>{});
    const uint64_t q = get_value<uint64_t>(Denominator<M>{});
    const uint64_t r = get_value<uint64_t>(Abs<Numerator<B>>{});
    const uint64_t s = get_value<uint64_t>(Denominator<B>{});

    const uint64_t k = mul_mod(r % q, (q / s) % q, q);
    const uint64_t c = mul_mod(k, inverse_mod(p, q), q);

    // If the signs are the same, we need `x * p == -k`; otherwise, `x * p == k`.
    const bool are_signs_same = (IsPositive<M>::value == IsPositive<B>::value);
    return Congruence{q, are_signs_same ? sub_mod(0u, c, q) : c};
}

// `x mod n`, in `[0, n)`.  (C++'s `%` gives a negative result for negative `x`.)
template <typename T>
AU_DEVICE_FUNC constexpr uint64_t nonnegative_remainder(const T &x, uint64_t n, IfUnsigned) {
    return static_cast<uint64_t>(x) % n;
}
template <typename T>
AU_DEVICE_FUNC constexpr uint64_t nonnegative_remainder(const T &x, uint64_t n, IfSigned) {
    // For negative `x`, we negate `x + 1` rather than `x`, so that we can't overflow.
    return (x < T{0}) ? (n - 1u - static_cast<uint64_t>(-(x + T{1})) % n)
                      : (static_cast<uint64_t>(x) % n);
}

template <typename T, typename M, typename B>
struct ValueTimesRatioPlusOffsetIsNotIntegerImplForInt {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &value) {
        constexpr auto NON_TRUNCATING_VALUES =
            values_where_value_times_ratio_plus_offset_is_integer(M{}, B{});
        return nonnegative_remainder(value, NON_TRUNCATING_VALUES.modulus, SignednessTag<T>{}) !=
               NON_TRUNCATING_VALUES.residue;
    }
};

template <typename T, typename M, typename B>
struct ValueTimesRatioPlusOffsetIsNotIntegerImplForFloat {
    static AU_DEVICE_FUNC constexpr bool would_value_truncate(const T &value) {
        const auto result =
            MultiplyFloatByRatio<T, M>::apply_to(value) + get_value<RealPart<T>>(B{});
        return std::trunc(result) != result;
    }
};

template <typename T, typename M, typename B>
struct ValueTimesRatioPlusOffsetIsNotIntegerImpl
    : std::conditional_t<std::is_integral<T>::value,
                         ValueTimesRatioPlusOffsetIsNotIntegerImplForInt<T, M, B>,
                         ValueTimesRatioPlusOffsetIsNotIntegerImplForFloat<T, M, B>> {
    static_assert(std::is_arithmetic<T>::value,
                  "Internal library error: this risk should only be produced for arithmetic types");
};

}  // namespace auimpl
}  // namespace au

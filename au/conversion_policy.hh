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

#include <limits>

#include "au/config.hh"
#include "au/conversion_strategy.hh"
#include "au/magnitude.hh"
#include "au/operators.hh"
#include "au/overflow_boundary.hh"
#include "au/stdx/type_traits.hh"
#include "au/stdx/utility.hh"
#include "au/truncation_risk.hh"
#include "au/unit_of_measure.hh"

namespace au {

//
// Conversion risk section.
//
// End users can use the constants `OVERFLOW_RISK` and `TRUNCATION_RISK`.  They can combine them as
// flags with `|`.  And they can pass either of these (or the result of `|`) to either
// `check_for()` or `ignore()`.  The result of these functions is a risk _policy_, which can be
// passed as a second argument to conversion functions to control which checks are performed.
//

namespace auimpl {
enum class ConversionRisk : uint8_t {
    // We use `kCamelCase` instead of UPPER_CASE because `OVERFLOW` is the name of a macro that
    // exists in the wild in some versions of glibc's `math.h`.  (This is also the Google C++ style
    // guide convention for enumerators.)
    kOverflow = (1u << 0u),
    kTruncation = (1u << 1u),
};

template <typename T>
struct CheckTheseRisks;

template <uint8_t RiskFlags>
struct RiskSet {
    static_assert(RiskFlags <= 3u, "Invalid risk flags");

    template <uint8_t OtherFlags>
    AU_DEVICE_FUNC constexpr RiskSet<RiskFlags | OtherFlags> operator|(RiskSet<OtherFlags>) const {
        return {};
    }

    AU_DEVICE_FUNC constexpr uint8_t flags() const { return RiskFlags; }

    friend AU_DEVICE_FUNC constexpr CheckTheseRisks<RiskSet<RiskFlags>> check_for(RiskSet) {
        return {};
    }
    friend AU_DEVICE_FUNC constexpr CheckTheseRisks<RiskSet<3u - RiskFlags>> ignore(RiskSet) {
        return {};
    }
};

template <uint8_t RiskFlags>
struct CheckTheseRisks<RiskSet<RiskFlags>> {
    AU_DEVICE_FUNC constexpr bool should_check(ConversionRisk risk) const {
        return (RiskFlags & static_cast<uint8_t>(risk)) != 0u;
    }

    // Remove risks from the checked set.
    template <uint8_t OtherFlags>
    AU_DEVICE_FUNC constexpr CheckTheseRisks<RiskSet<RiskFlags & ~OtherFlags>> but_ignoring(
        RiskSet<OtherFlags>) const {
        return {};
    }

    // Add risks to the checked set.
    template <uint8_t OtherFlags>
    AU_DEVICE_FUNC constexpr CheckTheseRisks<RiskSet<RiskFlags | OtherFlags>> but_also_checking_for(
        RiskSet<OtherFlags>) const {
        return {};
    }
};

AU_DEVICE_VAR constexpr auto OVERFLOW_RISK =
    RiskSet<static_cast<uint8_t>(ConversionRisk::kOverflow)>{};
AU_DEVICE_VAR constexpr auto TRUNCATION_RISK =
    RiskSet<static_cast<uint8_t>(ConversionRisk::kTruncation)>{};

}  // namespace auimpl

AU_DEVICE_VAR constexpr auto OVERFLOW_RISK = auimpl::OVERFLOW_RISK;
AU_DEVICE_VAR constexpr auto TRUNCATION_RISK = auimpl::TRUNCATION_RISK;
AU_DEVICE_VAR constexpr auto ALL_RISKS = OVERFLOW_RISK | TRUNCATION_RISK;

// `IsConversionRiskPolicy<T>` checks whether `T` is a conversion risk policy type.  For now, this
// boils down to being a specialization of `CheckTheseRisks` on some `RiskSet`.
//
// Although we have no such plans at present, it's conceivable that we could create more general
// conversion risk policy types later.  If we do, this trait will still be authoritatively correct.
template <typename T>
struct IsConversionRiskPolicy : std::false_type {};
template <uint8_t RiskFlags>
struct IsConversionRiskPolicy<auimpl::CheckTheseRisks<auimpl::RiskSet<RiskFlags>>>
    : std::true_type {};

//
// "Main" conversion policy section.
//

namespace auimpl {
// Chosen so as to allow populating a `QuantityI32<Hertz>` with an input in MHz, and a
// `QuantityI16<U>` (where `U` is `Celsius / 16_mag`, a sensor unit we have seen) with an input in
// degrees Celsius.
constexpr auto OVERFLOW_THRESHOLD = mag<2'047>();

// `SettingPureRealFromMixedReal<A, B>` tests whether `A` is a pure real type, _and_ `B` is a type
// that has a real _part_, but is not purely real (call it a "mixed-real" type).
//
// The point is to guard against situations where we're _implicitly_ converting a "mixed-real" type
// (i.e., typically a complex number) to a pure real type.
template <typename Rep, typename SourceRep>
struct SettingPureRealFromMixedReal
    : stdx::conjunction<stdx::negation<std::is_same<SourceRep, RealPart<SourceRep>>>,
                        std::is_same<Rep, RealPart<Rep>>> {};

template <typename T>
AU_DEVICE_FUNC constexpr bool meets_threshold(T x) {
    constexpr auto threshold_result = get_value_result<T>(OVERFLOW_THRESHOLD);
    static_assert(threshold_result.outcome == MagRepresentationOutcome::kErrCannotFit ||
                      threshold_result.outcome == MagRepresentationOutcome::kOk,
                  "Overflow threshold must be a valid representation");
    const auto threshold = (threshold_result.outcome == MagRepresentationOutcome::kErrCannotFit)
                               ? std::numeric_limits<T>::max()
                               : threshold_result.value;
    if (Less{}(x, T{0})) {
        x = T{0} - x;
    }
    return x >= threshold;
}

// Check overflow risk from above.
template <bool CanOverflowAbove, typename Op>
struct OverflowAboveRiskAcceptablyLowImpl
    : stdx::bool_constant<meets_threshold(MaxGood<Op>::value())> {};
template <typename Op>
struct OverflowAboveRiskAcceptablyLowImpl<false, Op> : std::true_type {};

template <typename Op>
struct OverflowAboveRiskAcceptablyLow
    : OverflowAboveRiskAcceptablyLowImpl<CanOverflowAbove<Op>::value, Op> {};

// Check overflow risk, using "overflow above" risk only.
//
// We currently do not check the risk for overflowing _below_, because it is overwhelmingly common
// in practice for people to initialize an unsigned integer variable with a constant of a signed
// type whose value is known to be positive.  While we would love to be able to prevent implicit
// signed to unsigned conversions --- and, while our overflow detection machinery can easily do so
// --- we simply cannot afford to break that many _valid_ use cases to catch those invalid ones.
//
// That said, the _runtime_ overflow checkers _do_ check both above and below.
template <typename Op>
struct OverflowRiskAcceptablyLow : OverflowAboveRiskAcceptablyLow<Op> {};

// Check truncation risk.
template <typename Op>
struct TruncationRiskAcceptablyLow
    : std::is_same<TruncationRiskFor<Op>, NoTruncationRisk<RealPart<OpInput<Op>>>> {};

template <typename Op>
struct ConversionRiskAcceptablyLow
    : stdx::conjunction<OverflowRiskAcceptablyLow<Op>, TruncationRiskAcceptablyLow<Op>> {};

template <typename Rep, typename ScaleFactor, typename SourceRep>
struct PermitAsCarveOutForIntegerPromotion
    : stdx::conjunction<std::is_same<Abs<ScaleFactor>, Magnitude<>>,
                        std::is_integral<Rep>,
                        std::is_integral<SourceRep>,
                        std::is_same<SourceRep, PromotedType<Rep>>,
                        stdx::disjunction<IsPositive<ScaleFactor>, std::is_signed<Rep>>,
                        std::is_assignable<Rep &, SourceRep>> {};
// `void` means "no explicit rep" (the implicit-rep `.in()`/`.as()` path).  The carve-out is
// irrelevant there, but `in_impl` checks it unconditionally, so we need a valid instantiation.
template <typename ScaleFactor, typename SourceRep>
struct PermitAsCarveOutForIntegerPromotion<void, ScaleFactor, SourceRep> : std::false_type {};

template <typename CastStrategy,
          typename Rep,
          typename ScaleFactor,
          typename SourceRep,
          bool = HasConversionRep<SourceRep, Rep>::value>
struct PassesConversionRiskCheck
    : stdx::disjunction<
          PermitAsCarveOutForIntegerPromotion<Rep, ScaleFactor, SourceRep>,
          ConversionRiskAcceptablyLow<
              ConversionForRepsAndFactor<CastStrategy, SourceRep, Rep, ScaleFactor>>> {};

// If the reps have no common type, the conversion arithmetic can't even be formed, so the
// conversion is simply not permitted.  (This keeps the check SFINAE-friendly for reps like distinct
// Eigen expression templates, rather than hard-erroring deep inside `std::common_type`.)
template <typename CastStrategy, typename Rep, typename ScaleFactor, typename SourceRep>
struct PassesConversionRiskCheck<CastStrategy, Rep, ScaleFactor, SourceRep, false>
    : std::false_type {};

template <typename CastStrategy, typename Rep, typename ScaleFactor, typename SourceRep>
using ImplicitConversionPolicy =
    stdx::conjunction<PassesConversionRiskCheck<CastStrategy, Rep, ScaleFactor, SourceRep>,
                      stdx::negation<SettingPureRealFromMixedReal<Rep, SourceRep>>>;

}  // namespace auimpl

template <typename Rep, typename ScaleFactor>
struct ImplicitRepPermitted
    : auimpl::ImplicitConversionPolicy<

          // NOTE: pardon the confusing terminology!  Seeing `ImplicitConversionPolicy`, one might
          // expect to see `UseImplicitConversion` rather than `UseStaticCast` (because of the word
          // "implicit" showing up in both cases).  But this template (`ImplicitRepPermitted`)
          // applies to our `.in` and `.as` functions, which always use `static_cast`.  The
          // "implicit conversion" referred to by `UseImplicitConversion` is only used for the
          // (implicit) _constructor_.
          auimpl::UseStaticCast,

          Rep,
          ScaleFactor,
          Rep> {};

template <typename Rep, typename SourceUnitSlot, typename TargetUnitSlot>
AU_DEVICE_FUNC constexpr bool implicit_rep_permitted_from_source_to_target(SourceUnitSlot,
                                                                           TargetUnitSlot) {
    using SourceUnit = AssociatedUnit<SourceUnitSlot>;
    using TargetUnit = AssociatedUnit<TargetUnitSlot>;
    static_assert(HasSameDimension<SourceUnit, TargetUnit>::value,
                  "Can only convert same-dimension units");

    return ImplicitRepPermitted<Rep, UnitRatio<SourceUnit, TargetUnit>>::value;
}

template <typename Unit, typename Rep>
struct ConstructionPolicy {
    // Note: it's tempting to use the UnitRatio trait here, but we can't, because it produces a
    // hard error for units with different dimensions.  This is for good reason: magnitude ratios
    // are meaningless unless the dimension is the same.  UnitRatio is the user-facing tool, so we
    // build in this hard error for safety.  Here, we need a soft error, so we do the dimension
    // check manually below.
    template <typename SourceUnit>
    using ScaleFactor = MagQuotient<auimpl::MagT<SourceUnit>, auimpl::MagT<Unit>>;

    template <typename SourceUnit, typename SourceRep>
    using PermitImplicitFrom =
        stdx::conjunction<HasSameDimension<Unit, SourceUnit>,
                          auimpl::ImplicitConversionPolicy<auimpl::UseImplicitConversion,
                                                           Rep,
                                                           ScaleFactor<SourceUnit>,
                                                           SourceRep>>;
};

}  // namespace au

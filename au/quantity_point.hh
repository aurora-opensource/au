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
#include <type_traits>
#include <utility>

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
#include <compare>
#endif

#include "au/config.hh"
#include "au/constant.hh"
#include "au/fwd.hh"
#include "au/quantity.hh"
#include "au/stdx/type_traits.hh"
#include "au/utility/type_traits.hh"

namespace au {

// `QuantityPoint`: an _affine space type_ modeling points on a line.
//
// For a quick primer on affine space types, see: http://videocortex.io/2018/Affine-Space-Types/
//
// By "modeling points", we mean that `QuantityPoint` instances cannot be added to each other, and
// cannot be multiplied.  However, they can be subtracted: the difference between two
// `QuantityPoint` instances (of the same Unit) is a `Quantity` of that unit.  We can also add a
// `Quantity` to a `QuantityPoint`, and vice versa; the result is a new `QuantityPoint`.
//
// Key motivating examples include _mile markers_ (effectively `QuantityPoint<Miles, T>`), and
// _absolute temperature measurements_ (e.g., `QuantityPoint<Celsius, T>`).  This type is also
// analogous to `std::chrono::time_point`, in the same way that `Quantity` is analogous to
// `std::chrono::duration`.

// Make a Quantity of the given Unit, which has this value as measured in the Unit.
// lvalue: copy.  (Never move something the caller still owns; also the only thing that works for a
// packed field, which can't bind to a non-const reference.)
template <typename UnitT, typename T>
AU_DEVICE_FUNC constexpr auto make_quantity_point(const T &value) {
    return QuantityPointMaker<UnitT>{}(value);
}

// rvalue: move.
template <typename UnitT,
          typename T,
          typename = std::enable_if_t<!std::is_lvalue_reference<T>::value>>
AU_DEVICE_FUNC constexpr auto make_quantity_point(T &&value) {
    return QuantityPointMaker<UnitT>{}(std::move(value));
}

// Trait to check whether two QuantityPoint types are exactly equivalent.
template <typename P1, typename P2>
struct AreQuantityPointTypesEquivalent;

namespace auimpl {
template <typename FromRep, typename ToRep>
struct IntermediateRep;
}  // namespace auimpl

// Some units have an "origin".  This is not meaningful by itself, but its difference w.r.t. the
// "origin" of another unit of the same Dimension _is_ meaningful.  This type trait provides access
// to that difference.
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr auto origin_displacement(U1, U2) {
    return make_constant(auimpl::ComputeOriginDisplacementUnit<AssociatedUnitForPoints<U1>,
                                                               AssociatedUnitForPoints<U2>>{});
}

template <typename U1, typename U2>
using OriginDisplacement = decltype(origin_displacement(U1{}, U2{}));

// QuantityPoint implementation and API elaboration.
template <typename UnitT, typename RepT>
class QuantityPoint {
    // Q: When should we enable IMPLICIT construction from another QuantityPoint type?
    // A: EXACTLY WHEN our own Diff type can be IMPLICITLY constructed from BOTH the target's Diff
    //    type AND the offset between our Units' zero points.
    //
    // In other words, there are two ways to fail implicit convertibility.
    //
    //   1. Their Diff type might not work with our Rep.  Examples:
    //      BAD: QuantityPoint<Milli<Meters>, int> -> QuantityPoint<Meters, int>
    //      OK : QuantityPoint<Kilo<Meters> , int> -> QuantityPoint<Meters, int>
    //
    //   2. Their zero point might be offset from ours by a non-representable amount.  Examples:
    //      BAD: QuantityPoint<Celsius, int> -> QuantityPoint<Kelvins, int>
    //      OK : QuantityPoint<Celsius, int> -> QuantityPoint<Kelvins, double>
    //      OK : QuantityPoint<Celsius, int> -> QuantityPoint<Milli<Kelvins>, int>
    template <typename OtherUnit,
              typename OtherRep,
              std::enable_if_t<HasSameDimension<UnitT, OtherUnit>::value, int> = 0>
    static constexpr bool should_enable_implicit_construction_from() {
        using Com = CommonUnit<OtherUnit, auimpl::ComputeOriginDisplacementUnit<UnitT, OtherUnit>>;
        return std::is_convertible<Quantity<Com, OtherRep>, QuantityPoint::Diff>::value;
    }
    template <typename OtherUnit,
              typename OtherRep,
              std::enable_if_t<!HasSameDimension<UnitT, OtherUnit>::value, int> = 0>
    static constexpr bool should_enable_implicit_construction_from() {
        return false;
    }

    // This machinery exists to give us a conditionally explicit constructor, using SFINAE to select
    // the explicit or implicit version (https://stackoverflow.com/a/26949793/15777264).  If we had
    // C++20, we could use the `explicit(bool)` feature, making this code simpler and faster.
    template <bool ImplicitOk, typename OtherUnit, typename OtherRep>
    using EnableIfImplicitOkIs = std::enable_if_t<
        ImplicitOk ==
        QuantityPoint::should_enable_implicit_construction_from<OtherUnit, OtherRep>()>;

 public:
    using Rep = RepT;
    using Unit = UnitT;
    static constexpr Unit unit{};
    using Diff = Quantity<Unit, Rep>;

    // The default constructor produces a QuantityPoint whose value is default constructed.  It
    // exists to give you an object you can assign to.  The main motivating factor for including
    // this is to support `std::atomic`, which requires its types to be default-constructible.
    AU_DEVICE_FUNC constexpr QuantityPoint() noexcept : x_{} {}

    template <typename OtherUnit,
              typename OtherRep,
              typename Enable = EnableIfImplicitOkIs<true, OtherUnit, OtherRep>>
    AU_DEVICE_FUNC constexpr QuantityPoint(
        const QuantityPoint<OtherUnit, OtherRep> &other)  // NOLINT(runtime/explicit)
        : QuantityPoint{other.template as<Rep>(unit)} {}

    template <typename OtherUnit,
              typename OtherRep,
              typename Enable = EnableIfImplicitOkIs<false, OtherUnit, OtherRep>,
              typename ThisUnusedTemplateParameterDistinguishesUsFromTheAboveConstructor = void>
    // Deleted: use `.as<NewRep>(new_unit)` to force a cast.
    constexpr explicit QuantityPoint(const QuantityPoint<OtherUnit, OtherRep> &other) = delete;

    // Construct from another QuantityPoint with an explicit conversion risk policy.
    template <typename OtherUnit,
              typename OtherRep,
              typename RiskPolicyT,
              std::enable_if_t<IsConversionRiskPolicy<RiskPolicyT>::value, int> = 0>
    AU_DEVICE_FUNC constexpr QuantityPoint(const QuantityPoint<OtherUnit, OtherRep> &other,
                                           RiskPolicyT policy)
        : QuantityPoint{other.template as<Rep>(Unit{}, policy)} {}

    // The notion of "0" is *not* unambiguous for point types, because different scales can make
    // different decisions about what point is labeled as "0".
    constexpr QuantityPoint(Zero) = delete;

    // `p.as<Rep>()`, or `p.as<Rep>(risk_policy)`
    template <typename NewRep,
              typename RiskPolicyT = decltype(check_for(ALL_RISKS)),
              std::enable_if_t<IsConversionRiskPolicy<RiskPolicyT>::value, int> = 0>
    AU_DEVICE_FUNC constexpr auto as(RiskPolicyT policy = RiskPolicyT{}) const {
        using ActualRep = auimpl::ResolveSameRep<Rep, NewRep>;
        return make_quantity_point<Unit>(in_impl<ActualRep>(Unit{}, policy));
    }

    // `p.as<Rep>(new_unit)`, or `p.as<Rep>(new_unit, risk_policy)`
    template <typename NewRep,
              typename NewUnit,
              typename RiskPolicyT = decltype(check_for(ALL_RISKS)),
              std::enable_if_t<!IsConversionRiskPolicy<NewUnit>::value, int> = 0>
    AU_DEVICE_FUNC constexpr auto as(NewUnit u, RiskPolicyT policy = RiskPolicyT{}) const {
        using ActualRep = auimpl::ResolveSameRep<Rep, NewRep>;
        return make_quantity_point<AssociatedUnitForPoints<NewUnit>>(in_impl<ActualRep>(u, policy));
    }

    // `p.as(new_unit)`, or `p.as(new_unit, risk_policy)`
    template <typename NewUnit, typename RiskPolicyT = decltype(check_for(ALL_RISKS))>
    AU_DEVICE_FUNC constexpr auto as(NewUnit u, RiskPolicyT policy = RiskPolicyT{}) const {
        return make_quantity_point<AssociatedUnitForPoints<NewUnit>>(in_impl<Rep>(u, policy));
    }

    template <typename NewRep,
              typename NewUnit,
              typename RiskPolicyT = decltype(check_for(ALL_RISKS))>
    AU_DEVICE_FUNC constexpr auto in(NewUnit u, RiskPolicyT policy = RiskPolicyT{}) const {
        using ActualRep = auimpl::ResolveSameRep<Rep, NewRep>;
        return in_impl<ActualRep>(u, policy);
    }

    template <typename NewUnit, typename RiskPolicyT = decltype(check_for(ALL_RISKS))>
    AU_DEVICE_FUNC constexpr Rep in(NewUnit u, RiskPolicyT policy = RiskPolicyT{}) const {
        return in_impl<Rep>(u, policy);
    }

    // Direct access to the underlying value member, with any Point-equivalent Unit.
    //
    // Mutable access:
    template <typename UnitSlot>
    AU_DEVICE_FUNC constexpr Rep &data_in(UnitSlot) {
        static_assert(AreUnitsPointEquivalent<AssociatedUnitForPoints<UnitSlot>, Unit>::value,
                      "Can only access value via Point-equivalent unit");
        return x_.data_in(AssociatedUnitForPoints<UnitSlot>{});
    }
    // Const access:
    template <typename UnitSlot>
    AU_DEVICE_FUNC constexpr const Rep &data_in(UnitSlot) const {
        static_assert(AreUnitsPointEquivalent<AssociatedUnitForPoints<UnitSlot>, Unit>::value,
                      "Can only access value via Point-equivalent unit");
        return x_.data_in(AssociatedUnitForPoints<UnitSlot>{});
    }

    // Comparison operators.
    AU_DEVICE_FUNC constexpr friend bool operator==(const QuantityPoint &a,
                                                    const QuantityPoint &b) {
        return a.x_ == b.x_;
    }
    AU_DEVICE_FUNC constexpr friend bool operator!=(const QuantityPoint &a,
                                                    const QuantityPoint &b) {
        return a.x_ != b.x_;
    }
    AU_DEVICE_FUNC constexpr friend bool operator>=(const QuantityPoint &a,
                                                    const QuantityPoint &b) {
        return a.x_ >= b.x_;
    }
    AU_DEVICE_FUNC constexpr friend bool operator>(const QuantityPoint &a, const QuantityPoint &b) {
        return a.x_ > b.x_;
    }
    AU_DEVICE_FUNC constexpr friend bool operator<=(const QuantityPoint &a,
                                                    const QuantityPoint &b) {
        return a.x_ <= b.x_;
    }
    AU_DEVICE_FUNC constexpr friend bool operator<(const QuantityPoint &a, const QuantityPoint &b) {
        return a.x_ < b.x_;
    }

    // Subtraction between two QuantityPoint types.
    AU_DEVICE_FUNC constexpr friend auto operator-(const QuantityPoint &a, const QuantityPoint &b) {
        return a.x_ - b.x_;
    }

    // Left and right addition of a Diff.
    AU_DEVICE_FUNC constexpr friend auto operator+(const Diff &d, const QuantityPoint &p) {
        return QuantityPoint{d + p.x_};
    }
    AU_DEVICE_FUNC constexpr friend auto operator+(const QuantityPoint &p, const Diff &d) {
        return QuantityPoint{p.x_ + d};
    }

    // Right subtraction of a Diff.
    AU_DEVICE_FUNC constexpr friend auto operator-(const QuantityPoint &p, const Diff &d) {
        return QuantityPoint{p.x_ - d};
    }

    // Short-hand addition assignment.
    AU_DEVICE_FUNC constexpr QuantityPoint &operator+=(Diff diff) {
        x_ += diff;
        return *this;
    }

    // Short-hand subtraction assignment.
    AU_DEVICE_FUNC constexpr QuantityPoint &operator-=(Diff diff) {
        x_ -= diff;
        return *this;
    }

    // Permit this factory functor to access our private constructor.
    //
    // We allow this because it explicitly names the unit at the callsite, even if people refer to
    // this present Quantity type by an alias that omits the unit.  This preserves Unit Safety and
    // promotes callsite readability.
    friend struct QuantityPointMaker<Unit>;

 private:
    template <typename OtherRep, typename OtherPointUnitSlot, typename RiskPolicyT>
    AU_DEVICE_FUNC constexpr OtherRep in_impl(OtherPointUnitSlot, RiskPolicyT policy) const {
        using OtherUnit = AssociatedUnitForPoints<OtherPointUnitSlot>;
        using OriginDisplacementUnit = auimpl::ComputeOriginDisplacementUnit<Unit, OtherUnit>;
        using Common = CommonUnit<Unit, OtherUnit, OriginDisplacementUnit>;

        using CalcRep = typename auimpl::IntermediateRep<Rep, OtherRep>::type;

        Quantity<Common, CalcRep> intermediate_result = rep_cast<CalcRep>(
            x_.template as<CalcRep>(Common{}, policy) + origin_displacement(OtherUnit{}, unit));
        return intermediate_result.template in<OtherRep>(OtherUnit{}, policy);
    }

    AU_DEVICE_FUNC constexpr explicit QuantityPoint(Diff x) : x_{std::move(x)} {}

    Diff x_;
};

template <typename Unit>
struct QuantityPointMaker {
    static constexpr auto unit = Unit{};

    // lvalue: copy.  (Never move something the caller still owns; also the only thing that works
    // for a packed field, which can't bind to a non-const reference.)
    template <typename T, typename Rep = auimpl::NormalizeRep<std::decay_t<T>>>
    AU_DEVICE_FUNC constexpr auto operator()(const T &value) const {
        return QuantityPoint<Unit, Rep>{make_quantity<Unit>(value)};
    }

    // rvalue: move.
    template <typename T,
              typename Rep = auimpl::NormalizeRep<std::decay_t<T>>,
              typename = std::enable_if_t<!std::is_lvalue_reference<T>::value>>
    AU_DEVICE_FUNC constexpr auto operator()(T &&value) const {
        return QuantityPoint<Unit, Rep>{make_quantity<Unit>(std::move(value))};
    }

    template <typename U, typename R>
    AU_DEVICE_FUNC constexpr void operator()(Quantity<U, R>) const {
        constexpr bool is_not_a_quantity = auimpl::AlwaysFalse<U, R>::value;
        static_assert(is_not_a_quantity, "Input to QuantityPointMaker is a Quantity");
    }

    template <typename U, typename R>
    AU_DEVICE_FUNC constexpr void operator()(QuantityPoint<U, R>) const {
        constexpr bool is_not_already_a_quantity_point = auimpl::AlwaysFalse<U, R>::value;
        static_assert(is_not_already_a_quantity_point,
                      "Input to QuantityPointMaker is already a QuantityPoint");
    }

    template <typename... BPs>
    AU_DEVICE_FUNC constexpr auto operator*(Magnitude<BPs...> m) const {
        return QuantityPointMaker<decltype(unit * m)>{};
    }

    template <typename... BPs>
    AU_DEVICE_FUNC constexpr auto operator/(Magnitude<BPs...> m) const {
        return QuantityPointMaker<decltype(unit / m)>{};
    }

    // Note: there is no `(M / maker)` counterpart, because inverting a point unit is meaningless.
    template <typename... BPs>
    friend AU_DEVICE_FUNC constexpr auto operator*(Magnitude<BPs...> m, QuantityPointMaker) {
        return QuantityPointMaker<decltype(m * unit)>{};
    }
};

template <typename U>
struct AssociatedUnitForPointsImpl<QuantityPointMaker<U>> : stdx::type_identity<U> {};
template <typename U>
struct AppropriateAssociatedUnitImpl<QuantityPoint, U> : AssociatedUnitForPointsImpl<U> {};
template <typename... Us>
struct AppropriateCommonUnitImpl<QuantityPoint, Us...> : ComputeCommonPointUnit<Us...> {};

// Provide nicer error messages when users try passing a `QuantityPoint` to a unit slot.
template <typename U, typename R>
struct AssociatedUnitImpl<QuantityPoint<U, R>> {
    static_assert(
        auimpl::AlwaysFalse<U, R>::value,
        "Cannot pass QuantityPoint to a unit slot (see: "
        "https://aurora-opensource.github.io/au/main/troubleshooting/#quantity-to-unit-slot)");
};
template <typename U, typename R>
struct AssociatedUnitForPointsImpl<QuantityPoint<U, R>> {
    static_assert(
        auimpl::AlwaysFalse<U, R>::value,
        "Cannot pass QuantityPoint to a unit slot (see: "
        "https://aurora-opensource.github.io/au/main/troubleshooting/#quantity-to-unit-slot)");
};

// Type trait to detect whether two QuantityPoint types are equivalent.
//
// In this library, QuantityPoint types are "equivalent" exactly when they use the same Rep, and are
// based on point-equivalent units.
template <typename U1, typename U2, typename R1, typename R2>
struct AreQuantityPointTypesEquivalent<QuantityPoint<U1, R1>, QuantityPoint<U2, R2>>
    : stdx::conjunction<std::is_same<R1, R2>, AreUnitsPointEquivalent<U1, U2>> {};

// Cast QuantityPoint to a different underlying type.
template <typename NewRep, typename Unit, typename Rep>
AU_DEVICE_FUNC constexpr auto rep_cast(QuantityPoint<Unit, Rep> q) {
    return q.template as<NewRep>(Unit{}, ignore(ALL_RISKS));
}

namespace auimpl {
template <typename X, typename Y, typename Func>
AU_DEVICE_FUNC constexpr auto using_common_point_unit(X x, Y y, Func f) {
    using R = std::common_type_t<typename X::Rep, typename Y::Rep>;
    constexpr auto u = CommonPointUnit<typename X::Unit, typename Y::Unit>{};
    return f(rep_cast<R>(x).as(u), rep_cast<R>(y).as(u));
}

template <typename Op, typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto convert_and_compare(const QuantityPoint<U1, R1> &p1,
                                                  const QuantityPoint<U2, R2> &p2) {
    using U = CommonPointUnit<U1, U2>;
    using ComRep1 = auimpl::CommonTypeButPreserveIntSignedness<R1, R2>;
    using ComRep2 = auimpl::CommonTypeButPreserveIntSignedness<R2, R1>;
    return auimpl::SignAwareComparison<UnitSign<U>, Op>{}(
        p1.template in<ComRep1>(U{}, check_for(ALL_RISKS)),
        p2.template in<ComRep2>(U{}, check_for(ALL_RISKS)));
}
}  // namespace auimpl

// Comparison functions for compatible QuantityPoint types.
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator<(const QuantityPoint<U1, R1> &p1,
                                        const QuantityPoint<U2, R2> &p2) {
    return auimpl::convert_and_compare<auimpl::Less>(p1, p2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator>(const QuantityPoint<U1, R1> &p1,
                                        const QuantityPoint<U2, R2> &p2) {
    return auimpl::convert_and_compare<auimpl::Greater>(p1, p2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator<=(const QuantityPoint<U1, R1> &p1,
                                         const QuantityPoint<U2, R2> &p2) {
    return auimpl::convert_and_compare<auimpl::LessEqual>(p1, p2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator>=(const QuantityPoint<U1, R1> &p1,
                                         const QuantityPoint<U2, R2> &p2) {
    return auimpl::convert_and_compare<auimpl::GreaterEqual>(p1, p2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator==(const QuantityPoint<U1, R1> &p1,
                                         const QuantityPoint<U2, R2> &p2) {
    return auimpl::convert_and_compare<auimpl::Equal>(p1, p2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator!=(const QuantityPoint<U1, R1> &p1,
                                         const QuantityPoint<U2, R2> &p2) {
    return auimpl::convert_and_compare<auimpl::NotEqual>(p1, p2);
}

namespace auimpl {
// Another subtlety arises when we mix QuantityPoint and Quantity in adding or subtracting.  We
// actually don't want to use `CommonPointUnit`, because this is too restrictive if the units have
// different origins.  Imagine adding a `Quantity<Kelvins>` to a `QuantityPoint<Celsius>`---we
// wouldn't want this to subdivide the unit of measure to satisfy an additive relative offset which
// we will never actually use!
//
// The solution is to set the (unused!) origin of the `Quantity` unit to the same as the
// `QuantityPoint` unit.  Once we do, everything flows simply from there.
//
// This utility should be used for every overload below which combines a `QuantityPoint` with a
// `Quantity`.
template <typename Target, typename U>
AU_DEVICE_FUNC constexpr auto borrow_origin(U u) {
    return Target{} * unit_ratio(u, Target{});
}
}  // namespace auimpl

// Addition and subtraction functions for compatible QuantityPoint types.
template <typename UnitP, typename UnitQ, typename RepP, typename RepQ>
AU_DEVICE_FUNC constexpr auto operator+(const QuantityPoint<UnitP, RepP> &p,
                                        const Quantity<UnitQ, RepQ> &q) {
    constexpr auto new_unit_q = auimpl::borrow_origin<UnitP>(UnitQ{});
    return auimpl::using_common_point_unit(p, q.as(new_unit_q), auimpl::plus);
}
template <typename UnitQ, typename UnitP, typename RepQ, typename RepP>
AU_DEVICE_FUNC constexpr auto operator+(const Quantity<UnitQ, RepQ> &q,
                                        const QuantityPoint<UnitP, RepP> &p) {
    constexpr auto new_unit_q = auimpl::borrow_origin<UnitP>(UnitQ{});
    return auimpl::using_common_point_unit(q.as(new_unit_q), p, auimpl::plus);
}
template <typename UnitP, typename UnitQ, typename R1, typename RepQ>
AU_DEVICE_FUNC constexpr auto operator-(const QuantityPoint<UnitP, R1> &p,
                                        const Quantity<UnitQ, RepQ> &q) {
    constexpr auto new_unit_q = auimpl::borrow_origin<UnitP>(UnitQ{});
    return auimpl::using_common_point_unit(p, q.as(new_unit_q), auimpl::minus);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator-(const QuantityPoint<U1, R1> &p1,
                                        const QuantityPoint<U2, R2> &p2) {
    return auimpl::using_common_point_unit(p1, p2, auimpl::minus);
}

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC constexpr auto operator<=>(const QuantityPoint<U1, R1> &lhs,
                                          const QuantityPoint<U2, R2> &rhs) {
    return auimpl::convert_and_compare<auimpl::ThreeWayCompare>(lhs, rhs);
}
#endif

namespace auimpl {

// We simply want a version of `std::make_signed_t` that won't choke on non-integral types.
template <typename T>
struct MakeSigned : std::conditional<std::is_integral<T>::value, std::make_signed_t<T>, T> {};

// If the destination is a signed integer, we want to ensure we do our
// computations in a signed type.  Otherwise, just use the common type for our
// intermediate computations.
template <typename CommonT, bool IsDestinationSigned>
struct IntermediateRepImpl
    : std::conditional_t<stdx::conjunction<std::is_integral<CommonT>,
                                           stdx::bool_constant<IsDestinationSigned>>::value,
                         MakeSigned<CommonT>,
                         stdx::type_identity<CommonT>> {};

template <typename FromRep, typename ToRep>
struct IntermediateRep
    : IntermediateRepImpl<std::common_type_t<FromRep, ToRep>, std::is_signed<ToRep>::value> {};

}  // namespace auimpl

//
// Formatter implementation for fmtlib or `std::format`.
//
// Works similarly to `QuantityFormatter`, but wraps the output in `@(...)` to indicate that this
// is a point (absolute value) rather than a quantity (difference).
//
// To use with fmtlib, add this template specialization to a file that includes both
// `"au/quantity_point.hh"`, and `"fmt/format.h"`:
//
//    namespace fmt {
//    template <typename U, typename R>
//    struct formatter<::au::QuantityPoint<U, R>>
//        : ::au::QuantityPointFormatter<U, R, ::fmt::formatter> {};
//    }  // namespace fmt
//
// Then, include that file any time you want to format a `QuantityPoint`.
//
template <typename U, typename R, template <class...> class Formatter>
struct QuantityPointFormatter : QuantityFormatter<U, R, Formatter> {
    template <typename FormatContext>
    constexpr auto format(const au::QuantityPoint<U, R> &p, FormatContext &ctx) const {
        auto const_char_formatter = Formatter<const char *>{};
        const_char_formatter.format("@(", ctx);
        this->value_format.format(p.data_in(U{}), ctx);
        const_char_formatter.format(" ", ctx);
        return this->write_and_pad(unit_label(U{}), sizeof(unit_label(U{})), ctx, ')');
    }
};

}  // namespace au

namespace std {
/// `numeric_limits` specialization for `QuantityPoint`.  The default implementation default
/// constructs the scalar, which would return the obviously-wrong value of 0 for max().
///
/// This lives in the same file as `QuantityPoint` itself, so that no translation unit can ever see
/// `QuantityPoint` without also seeing this specialization (which would be an ODR violation risk).
///
/// Source for rule: https://en.cppreference.com/w/cpp/language/extending_std
/// List of members: https://en.cppreference.com/w/cpp/types/numeric_limits
template <typename U, typename R>
struct numeric_limits<au::QuantityPoint<U, R>> {
    static constexpr bool is_specialized = true;
    static constexpr bool is_integer = numeric_limits<R>::is_integer;
    static constexpr bool is_signed = numeric_limits<R>::is_signed;
    static constexpr bool is_exact = numeric_limits<R>::is_exact;
    static constexpr bool has_infinity = numeric_limits<R>::has_infinity;
    static constexpr bool has_quiet_NaN = numeric_limits<R>::has_quiet_NaN;
    static constexpr bool has_signaling_NaN = numeric_limits<R>::has_signaling_NaN;
    static constexpr bool has_denorm = numeric_limits<R>::has_denorm;
    static constexpr bool has_denorm_loss = numeric_limits<R>::has_denorm_loss;
    static constexpr float_round_style round_style = numeric_limits<R>::round_style;
    static constexpr bool is_iec559 = numeric_limits<R>::is_iec559;
    static constexpr bool is_bounded = numeric_limits<R>::is_bounded;
    static constexpr bool is_modulo = numeric_limits<R>::is_modulo;
    static constexpr int digits = numeric_limits<R>::digits;
    static constexpr int digits10 = numeric_limits<R>::digits10;
    static constexpr int max_digits10 = numeric_limits<R>::max_digits10;
    static constexpr int radix = numeric_limits<R>::radix;
    static constexpr int min_exponent = numeric_limits<R>::min_exponent;
    static constexpr int min_exponent10 = numeric_limits<R>::min_exponent10;
    static constexpr int max_exponent = numeric_limits<R>::max_exponent;
    static constexpr int max_exponent10 = numeric_limits<R>::max_exponent10;
    static constexpr bool traps = numeric_limits<R>::traps;
    static constexpr bool tinyness_before = numeric_limits<R>::tinyness_before;

    static constexpr au::QuantityPoint<U, R> max() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::max());
    }

    static constexpr au::QuantityPoint<U, R> lowest() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::lowest());
    }

    static constexpr au::QuantityPoint<U, R> min() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::min());
    }

    static constexpr au::QuantityPoint<U, R> epsilon() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::epsilon());
    }

    static constexpr au::QuantityPoint<U, R> round_error() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::round_error());
    }

    static constexpr au::QuantityPoint<U, R> infinity() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::infinity());
    }

    static constexpr au::QuantityPoint<U, R> quiet_NaN() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::quiet_NaN());
    }

    static constexpr au::QuantityPoint<U, R> signaling_NaN() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::signaling_NaN());
    }

    static constexpr au::QuantityPoint<U, R> denorm_min() {
        return au::make_quantity_point<U>(std::numeric_limits<R>::denorm_min());
    }
};

// Specialize for cv-qualified QuantityPoint types by inheriting from bare QuantityPoint
// implementation.
template <typename U, typename R>
struct numeric_limits<const au::QuantityPoint<U, R>> : numeric_limits<au::QuantityPoint<U, R>> {};
template <typename U, typename R>
struct numeric_limits<volatile au::QuantityPoint<U, R>> : numeric_limits<au::QuantityPoint<U, R>> {
};
template <typename U, typename R>
struct numeric_limits<const volatile au::QuantityPoint<U, R>>
    : numeric_limits<au::QuantityPoint<U, R>> {};

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::is_specialized;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::is_integer;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::is_signed;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::is_exact;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::has_infinity;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::has_quiet_NaN;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::has_signaling_NaN;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::has_denorm;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::has_denorm_loss;

template <typename U, typename R>
constexpr float_round_style numeric_limits<au::QuantityPoint<U, R>>::round_style;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::is_iec559;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::is_bounded;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::is_modulo;

template <typename U, typename R>
constexpr int numeric_limits<au::QuantityPoint<U, R>>::digits;

template <typename U, typename R>
constexpr int numeric_limits<au::QuantityPoint<U, R>>::digits10;

template <typename U, typename R>
constexpr int numeric_limits<au::QuantityPoint<U, R>>::max_digits10;

template <typename U, typename R>
constexpr int numeric_limits<au::QuantityPoint<U, R>>::radix;

template <typename U, typename R>
constexpr int numeric_limits<au::QuantityPoint<U, R>>::min_exponent;

template <typename U, typename R>
constexpr int numeric_limits<au::QuantityPoint<U, R>>::min_exponent10;

template <typename U, typename R>
constexpr int numeric_limits<au::QuantityPoint<U, R>>::max_exponent;

template <typename U, typename R>
constexpr int numeric_limits<au::QuantityPoint<U, R>>::max_exponent10;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::traps;

template <typename U, typename R>
constexpr bool numeric_limits<au::QuantityPoint<U, R>>::tinyness_before;

}  // namespace std

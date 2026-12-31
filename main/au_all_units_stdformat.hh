// Copyright 2026 Aurora Operations, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//    http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <ostream>
#include <ratio>
#include <type_traits>
#include <utility>

// Version identifier: 0.6.0-base-91-g394bbc7f
// <iostream> support: INCLUDED
// <format> support: INCLUDED
// List of included units:
//   amperes
//   arcminutes
//   arcseconds
//   astronomical_units
//   bars
//   becquerel
//   bits
//   bytes
//   candelas
//   celsius
//   coulombs
//   days
//   degrees
//   fahrenheit
//   farads
//   fathoms
//   feet
//   football_fields
//   furlongs
//   grams
//   grays
//   henries
//   hertz
//   hours
//   inches
//   joules
//   katals
//   kelvins
//   knots
//   liters
//   lumens
//   lux
//   meters
//   miles
//   minutes
//   moles
//   nautical_miles
//   newtons
//   ohms
//   pascals
//   percent
//   pounds_force
//   pounds_mass
//   radians
//   rankine
//   revolutions
//   seconds
//   siemens
//   slugs
//   standard_gravity
//   steradians
//   tesla
//   unos
//   us_gallons
//   us_pints
//   us_quarts
//   volts
//   watts
//   webers
//   yards
// List of included unit literals:
//   amperes
//   arcminutes
//   arcseconds
//   astronomical_units
//   bars
//   becquerel
//   bits
//   bytes
//   candelas
//   celsius
//   coulombs
//   days
//   degrees
//   fahrenheit
//   farads
//   fathoms
//   feet
//   football_fields
//   furlongs
//   grams
//   grays
//   henries
//   hertz
//   hours
//   inches
//   joules
//   katals
//   kelvins
//   knots
//   liters
//   lumens
//   lux
//   meters
//   miles
//   minutes
//   moles
//   nautical_miles
//   newtons
//   ohms
//   pascals
//   percent
//   pounds_force
//   pounds_mass
//   radians
//   rankine
//   revolutions
//   seconds
//   siemens
//   slugs
//   standard_gravity
//   steradians
//   tesla
//   unos
//   us_gallons
//   us_pints
//   us_quarts
//   volts
//   watts
//   webers
//   yards
// List of included constants:
//   AVOGADRO_CONSTANT
//   BOLTZMANN_CONSTANT
//   CESIUM_HYPERFINE_TRANSITION_FREQUENCY
//   ELEMENTARY_CHARGE
//   LUMINOUS_EFFICACY_540_TERAHERTZ
//   PLANCK_CONSTANT
//   REDUCED_PLANCK_CONSTANT
//   SPEED_OF_LIGHT
//   STANDARD_GRAVITY


namespace au {
namespace stdx {

// Source: adapted from (https://en.cppreference.com/w/cpp/types/type_identity).
template <class T>
struct type_identity {
    using type = T;
};

// Source: adapted from (https://en.cppreference.com/w/cpp/types/integral_constant).
template <bool B>
using bool_constant = std::integral_constant<bool, B>;

// Source: adapted from (https://en.cppreference.com/w/cpp/types/conjunction).
template <class...>
struct conjunction : std::true_type {};
template <class B>
struct conjunction<B> : B {};
template <class B, class... Bn>
struct conjunction<B, Bn...> : std::conditional_t<bool(B::value), conjunction<Bn...>, B> {};

// Source: adapted from (https://en.cppreference.com/w/cpp/types/disjunction).
template <class...>
struct disjunction : std::false_type {};
template <class B>
struct disjunction<B> : B {};
template <class B, class... Bn>
struct disjunction<B, Bn...> : std::conditional_t<bool(B::value), B, disjunction<Bn...>> {};

// Source: adapted from (https://en.cppreference.com/w/cpp/types/negation).
template <class B>
struct negation : stdx::bool_constant<!static_cast<bool>(B::value)> {};

// Source: adapted from (https://en.cppreference.com/w/cpp/types/remove_cvref).
template <class T>
struct remove_cvref {
    typedef std::remove_cv_t<std::remove_reference_t<T>> type;
};
template <class T>
using remove_cvref_t = typename remove_cvref<T>::type;

// Source: adapted from (https://en.cppreference.com/w/cpp/types/void_t).
template <class...>
using void_t = void;

}  // namespace stdx
}  // namespace au


namespace au {

struct Zero;

struct SameRep;

template <typename B, std::intmax_t N>
struct Pow;

template <typename B, std::intmax_t N, std::intmax_t D>
struct RatioPow;

template <typename... BPs>
struct Dimension;

template <typename... BPs>
struct Magnitude;

struct Negative;

template <typename UnitT>
struct QuantityMaker;

template <typename Unit>
struct SingularNameFor;

template <typename UnitT>
struct QuantityPointMaker;

template <typename UnitT, typename RepT>
class Quantity;

//
// Machinery for forward-declaring a unit product.
//
// To use, make an alias with the correct unit powers in the correct order, in the `_fwd.hh` file.
// In the `.hh` file, call `is_forward_declared_unit_valid(...)` (defined in `unit_of_measure.hh`)
// on an instance of that alias.
//
template <typename... UnitPowers>
struct UnitProductPack;
template <typename... UnitPowers>
struct ForwardDeclareUnitProduct {
    using unit_type = UnitProductPack<UnitPowers...>;
};

//
// Machinery for forward-declaring a unit power.
//
// To use, make an alias with the same unit and power(s) that `UnitPower` would produce, in the
// `_fwd.hh` file.  In the `.hh` file, call `is_forward_declared_unit_valid(...)` (defined in
// `unit_of_measure.hh`) on that alias.
//
template <typename U, std::intmax_t N, std::intmax_t D = 1>
struct ForwardDeclareUnitPow {
    using unit_type = RatioPow<U, N, D>;
};
template <typename U, std::intmax_t N>
struct ForwardDeclareUnitPow<U, N, 1> {
    using unit_type = Pow<U, N>;
};

//
// Quantity aliases to set a particular Rep.
//
// This presents a less cumbersome interface for end users.
//
template <typename UnitT>
using QuantityD = Quantity<UnitT, double>;
template <typename UnitT>
using QuantityF = Quantity<UnitT, float>;
template <typename UnitT>
using QuantityI = Quantity<UnitT, int>;
template <typename UnitT>
using QuantityU = Quantity<UnitT, unsigned int>;
template <typename Unit>
using QuantityZ = Quantity<Unit, std::size_t>;
template <typename UnitT>
using QuantityI8 = Quantity<UnitT, int8_t>;
template <typename UnitT>
using QuantityU8 = Quantity<UnitT, uint8_t>;
template <typename UnitT>
using QuantityI16 = Quantity<UnitT, int16_t>;
template <typename UnitT>
using QuantityU16 = Quantity<UnitT, uint16_t>;
template <typename UnitT>
using QuantityI32 = Quantity<UnitT, int32_t>;
template <typename UnitT>
using QuantityU32 = Quantity<UnitT, uint32_t>;
template <typename UnitT>
using QuantityI64 = Quantity<UnitT, int64_t>;
template <typename UnitT>
using QuantityU64 = Quantity<UnitT, uint64_t>;

template <typename T>
struct CorrespondingQuantity;

template <typename UnitT, typename RepT>
class QuantityPoint;

//
// QuantityPoint aliases to set a particular Rep.
//
// This presents a less cumbersome interface for end users.
//
template <typename UnitT>
using QuantityPointD = QuantityPoint<UnitT, double>;
template <typename UnitT>
using QuantityPointF = QuantityPoint<UnitT, float>;
template <typename UnitT>
using QuantityPointI = QuantityPoint<UnitT, int>;
template <typename UnitT>
using QuantityPointU = QuantityPoint<UnitT, unsigned int>;
template <typename UnitT>
using QuantityPointI8 = QuantityPoint<UnitT, int8_t>;
template <typename UnitT>
using QuantityPointU8 = QuantityPoint<UnitT, uint8_t>;
template <typename UnitT>
using QuantityPointI16 = QuantityPoint<UnitT, int16_t>;
template <typename UnitT>
using QuantityPointU16 = QuantityPoint<UnitT, uint16_t>;
template <typename UnitT>
using QuantityPointI32 = QuantityPoint<UnitT, int32_t>;
template <typename UnitT>
using QuantityPointU32 = QuantityPoint<UnitT, uint32_t>;
template <typename UnitT>
using QuantityPointI64 = QuantityPoint<UnitT, int64_t>;
template <typename UnitT>
using QuantityPointU64 = QuantityPoint<UnitT, uint64_t>;

template <typename Unit>
struct Constant;

template <typename Unit>
struct SymbolFor;

template <template <class U> class Prefix>
struct PrefixApplier;

// SI Prefixes.
template <typename U>
struct Quetta;
template <typename U>
struct Ronna;
template <typename U>
struct Yotta;
template <typename U>
struct Zetta;
template <typename U>
struct Exa;
template <typename U>
struct Peta;
template <typename U>
struct Tera;
template <typename U>
struct Giga;
template <typename U>
struct Mega;
template <typename U>
struct Kilo;
template <typename U>
struct Hecto;
template <typename U>
struct Deka;
template <typename U>
struct Deci;
template <typename U>
struct Centi;
template <typename U>
struct Milli;
template <typename U>
struct Micro;
template <typename U>
struct Nano;
template <typename U>
struct Pico;
template <typename U>
struct Femto;
template <typename U>
struct Atto;
template <typename U>
struct Zepto;
template <typename U>
struct Yocto;
template <typename U>
struct Ronto;
template <typename U>
struct Quecto;

// Binary Prefixes.
template <typename U>
struct Yobi;
template <typename U>
struct Zebi;
template <typename U>
struct Exbi;
template <typename U>
struct Pebi;
template <typename U>
struct Tebi;
template <typename U>
struct Gibi;
template <typename U>
struct Mebi;
template <typename U>
struct Kibi;

}  // namespace au

//
// Version macros for the Au library.
//
// These serve two purposes.  First, they let downstream code detect that Au has been included at
// all (for example, to `#error` if it has _not_ been): any Au header transitively includes this
// one, so `#if defined(AU_VERSION)` will be true whenever any part of Au is in scope.  Second, they
// let downstream code detect _which version_ of Au is present, which is useful for writing code
// that must support multiple Au versions during a migration.
//
// The individual components are available as `AU_VERSION_MAJOR`, `AU_VERSION_MINOR`, and
// `AU_VERSION_PATCH`.  For convenience, `AU_VERSION` combines them into a single integer that
// increases monotonically with the version, so that ordinary integer comparisons work:
//
//     #if AU_VERSION < AU_VERSION_NUMBER(0, 5, 1)
//         // ... code for Au older than 0.5.1 ...
//     #endif
//
// IMPORTANT (release model): these numbers are a contract for _tagged releases_ only.  On a tagged
// release, `AU_VERSION` names exactly the feature set of that release, so version comparisons are
// sound _release to release_ --- both "is the feature added in `X.Y.Z` present?" (`>=`) and "does
// this predate the breaking change in `X.Y.Z`?" (`<`).  On `main`, these macros name the _most
// recent release_ (the version declared in `MODULE.bazel`), and `main` is re-bumped to match
// _every_ release it contains (patches included; see `RELEASE.md`).
//
// Do NOT use these macros to select behavior against a `main` checkout.  Because `main`'s number
// lags the changes that have actually landed on it since the last release, such a check is
// unreliable --- and the two directions fail differently: an additive `>=` check merely
// under-reports (a safe false negative), but a breaking-change `<` check can silently report the
// _old_ behavior on a `main` commit that already has the _new_ one (an unsafe false positive).
// Version-gate behavior only against tagged releases.
//
// For detecting a _specific_ change robustly --- including on `main`, or to distinguish two changes
// that ship in the same release --- introduce a dedicated per-feature macro in the same commit that
// makes the change, rather than reaching for `AU_VERSION`.
//
// This header is generated from `au/version.hh.in`, which every build system (and
// `tools/bin/make-single-file`) fills in with the version declared in `MODULE.bazel`.
//

#define AU_VERSION_MAJOR 0
#define AU_VERSION_MINOR 6
#define AU_VERSION_PATCH 1

// Combine major/minor/patch components into a single monotonically increasing integer.  Each
// component gets three decimal digits, so components must be strictly less than 1000.
#define AU_VERSION_NUMBER(major, minor, patch) ((major) * 1000000 + (minor) * 1000 + (patch))

#define AU_VERSION AU_VERSION_NUMBER(AU_VERSION_MAJOR, AU_VERSION_MINOR, AU_VERSION_PATCH)



namespace au {
namespace auimpl {

//
// A constexpr-compatible string constant class of a given size.
//
// The point is to make it easy to build up compile-time strings by using "join" and "concatenate"
// operations.
//
// Beware that this is not one type, but a family of types, one for each length!  If you're in a
// context where you can't use `auto` (say, because you're making a member variable), you'll need to
// know the length in order to name the type.
//
template <std::size_t Strlen>
class StringConstant;

//
// `as_string_constant()`: Create StringConstant<N>, of correct length, corresponding to the input.
//
// Possible inputs include char-arrays, or `StringConstant` (for which this is the identity).
//
template <std::size_t N>
constexpr StringConstant<N - 1> as_string_constant(const char (&c_string)[N]) {
    return {c_string};
}
template <std::size_t N>
constexpr StringConstant<N> as_string_constant(const StringConstant<N> &x) {
    return x;
}

//
// Create StringConstant which concatenates all arguments.
//
// Each argument will be treated as a StringConstant.  The final length will automatically be
// computed from the lengths of the inputs.
//
template <typename... Ts>
constexpr auto concatenate(const Ts &...ts);

//
// Join arbitrarily many arguments into a new StringConstant, using the first argument as separator.
//
// Each argument will be treated as a StringConstant.  The final length will automatically be
// computed from the lengths of the inputs.
//
// As usual for the join algorithm, the separator will not appear in the output unless there are at
// least two arguments (apart from the separator) being joined.
//
template <typename SepT, typename... StringTs>
constexpr auto join_by(const SepT &sep, const StringTs &...ts);

//
// Wrap a StringConstant in parentheses () if the supplied template param is true.
//
template <bool Enable, typename StringT>
constexpr auto parens_if(const StringT &s);

//
// A constexpr-compatible utility to generate compile-time string representations of integers.
//
// `IToA<N>::value` is a `StringConstant<Len>` of whatever appropriate length `Len` is needed to
// represent `N`.  This includes handling the negative sign (if any).
//
template <int64_t N>
struct IToA;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Implementation details below.
////////////////////////////////////////////////////////////////////////////////////////////////////

// The absolute value of a signed integer, as an unsigned integer.
//
// This handles the special case where the lowest `int64_t` cannot be directly negated: it would be
// too big to fit into `int64_t`.
template <typename S>
constexpr std::make_unsigned_t<S> abs_as_unsigned(S x) {
    static_assert(stdx::conjunction<std::is_integral<S>, std::is_signed<S>>::value,
                  "Only designed for signed integral types");
    using U = std::make_unsigned_t<S>;
    constexpr auto SMAX = static_cast<U>(std::numeric_limits<S>::max());
    constexpr auto UMAX = std::numeric_limits<U>::max();

    auto result = static_cast<U>(x);
    return (result > SMAX) ? static_cast<U>(UMAX - result + 1u) : result;
}

// The string-length needed to hold a representation of this unsigned integer.
constexpr std::size_t string_size_unsigned(uint64_t x) {
    std::size_t digits = 1;
    while (x > 9) {
        x /= 10;
        ++digits;
    }
    return digits;
}

// The string-length needed to hold a representation of this integer.
constexpr std::size_t string_size(int64_t x) {
    std::size_t sign_length = 0u;
    if (x < 0) {
        ++sign_length;
    }
    return string_size_unsigned(abs_as_unsigned(x)) + sign_length;
}

// The sum of the template parameters.
template <std::size_t... Ns>
constexpr std::size_t sum() {
    std::size_t result{0};
    std::size_t values[] = {0u, Ns...};  // Dummy `0u` avoids empty array.
    for (std::size_t i = 0; i < sizeof...(Ns); ++i) {
        result += values[i + 1u];  // "+ 1u" to skip the dummy value.
    }
    return result;
}

template <std::size_t Strlen>
class StringConstant {
 public:
    constexpr StringConstant(const char (&c_string)[Strlen + 1])
        : StringConstant{c_string, std::make_index_sequence<Strlen>{}} {}

    static constexpr std::size_t length = Strlen;

    // Get a C-string representation of this constant.
    //
    // (Note that the constructors have guaranteed a correct placement of the '\0'.)
    constexpr const char *c_str() const { return data_array_; }
    constexpr operator const char *() const { return c_str(); }

    // Get a (sizeof()-compatible) char array reference to the data.
    constexpr auto char_array() const -> const char (&)[Strlen + 1] { return data_array_; }

    // The string-length of this string (i.e., NOT including the null terminator).
    constexpr std::size_t size() const { return Strlen; }

    // Whether this string is empty (i.e., has size zero).
    constexpr bool empty() const { return size() == 0u; }

    // Join multiple `StringConstant<Ns>` inputs, using `*this` as the separator.
    template <std::size_t... Ns>
    constexpr auto join(const StringConstant<Ns> &...items) const {
        constexpr std::size_t N =
            sum<Ns...>() + Strlen * (sizeof...(items) > 0 ? (sizeof...(items) - 1) : 0);
        char result[N + 1]{'\0'};
        join_impl(result, items...);
        return StringConstant<N>{result};
    }

 private:
    // This would be unsafe if called with arbitrary pointers and/or integer sequences.  However,
    // this is a private constructor of this class, called only by its public constructor(s), and we
    // know they satisfy the conditions needed to call this function safely.
    template <std::size_t... Is>
    constexpr StringConstant(const char *data, std::index_sequence<Is...>)
        : data_array_{data[Is]..., '\0'} {
        (void)data;  // Suppress unused-var error when `Is` is empty in platform-independent way.
    }

    // Base case for the join algorithm.
    constexpr void join_impl(char *) const {}

    // Recursive case for the join algorithm.
    template <std::size_t N, std::size_t... Ns>
    constexpr void join_impl(char *out_iter,
                             const StringConstant<N> &head,
                             const StringConstant<Ns> &...tail) const {
        // Definitely copy data from the head element.
        //
        // The `static_cast<int>` incantation mollifies certain "helpful" compilers, which notice
        // that the comparison is always false when `Strlen` is `0`, and disregard best practices
        // for generic programming by failing the build for this.
        for (std::size_t i = 0; static_cast<int>(i) < static_cast<int>(N); ++i) {
            *out_iter++ = head.c_str()[i];
        }

        // If there are tail elements, copy out the separator, and recurse.
        if (sizeof...(tail) > 0) {
            // The `static_cast<int>` incantation mollifies certain "helpful" compilers, which
            // notice that the comparison is always false when `Strlen` is `0`, and disregard best
            // practices for generic programming by failing the build for this.
            for (std::size_t i = 0; static_cast<int>(i) < static_cast<int>(Strlen); ++i) {
                *out_iter++ = data_array_[i];
            }
            join_impl(out_iter, tail...);
        }
    }

    // Data storage for the string constant.
    const char data_array_[Strlen + 1];
};

template <std::size_t Strlen>
constexpr std::size_t StringConstant<Strlen>::length;

template <typename... Ts>
constexpr auto concatenate(const Ts &...ts) {
    return join_by("", ts...);
}

template <typename SepT, typename... StringTs>
constexpr auto join_by(const SepT &sep, const StringTs &...ts) {
    return as_string_constant(sep).join(as_string_constant(ts)...);
}

template <uint64_t N>
struct UIToA {
 private:
    static constexpr auto print_to_array() {
        char data[length + 1u] = {'\0'};

        uint64_t num = N;
        std::size_t i = length - 1;
        do {
            data[i--] = '0' + static_cast<char>(num % 10u);
            num /= 10u;
        } while (num > 0u);

        return StringConstant<length>{data};
    }

 public:
    static constexpr std::size_t length = string_size_unsigned(N);

    static constexpr StringConstant<length> value = print_to_array();
};

// Definitions for UIToA<N>::value.  (Needed to prevent linker errors.)
template <uint64_t N>
constexpr std::size_t UIToA<N>::length;
template <uint64_t N>
constexpr StringConstant<UIToA<N>::length> UIToA<N>::value;

template <bool IsPositive>
struct SignIfPositiveIs {
    static constexpr StringConstant<0> value() { return StringConstant<0>{""}; }
};
template <>
struct SignIfPositiveIs<false> {
    static constexpr StringConstant<1> value() { return StringConstant<1>{"-"}; }
};

template <int64_t N>
struct IToA {
    static constexpr std::size_t length = string_size(N);

    static constexpr StringConstant<length> value =
        concatenate(SignIfPositiveIs<(N >= 0)>::value(), UIToA<abs_as_unsigned(N)>::value);
};

// Definitions for IToA<N>::value.  (Needed to prevent linker errors.)
template <int64_t N>
constexpr std::size_t IToA<N>::length;
template <int64_t N>
constexpr StringConstant<IToA<N>::length> IToA<N>::value;

template <bool Enable, char Open = '(', char Close = ')'>
struct WrapIf;

template <char Open, char Close>
struct WrapIf<true, Open, Close> {
    static constexpr StringConstant<1> open() {
        const char arr[2] = {Open, '\0'};
        return StringConstant<1>{arr};
    }
    static constexpr StringConstant<1> close() {
        const char arr[2] = {Close, '\0'};
        return StringConstant<1>{arr};
    }
};

template <char Open, char Close>
struct WrapIf<false, Open, Close> {
    static constexpr StringConstant<0> open() { return as_string_constant(""); }
    static constexpr StringConstant<0> close() { return as_string_constant(""); }
};

template <bool Enable, char Open = '(', char Close = ')', typename StringT>
constexpr auto wrap_if(const StringT &s) {
    return concatenate(
        WrapIf<Enable, Open, Close>::open(), s, WrapIf<Enable, Open, Close>::close());
}

template <bool Enable, typename StringT>
constexpr auto parens_if(const StringT &s) {
    return wrap_if<Enable, '(', ')'>(s);
}

template <bool Enable, typename StringT>
constexpr auto brackets_if(const StringT &s) {
    return wrap_if<Enable, '[', ']'>(s);
}

template <std::size_t N>
constexpr auto as_char_array(const char (&x)[N]) -> const char (&)[N] {
    return x;
}

template <std::size_t N>
constexpr auto as_char_array(const StringConstant<N> &x) -> const char (&)[N + 1] {
    return x.char_array();
}

}  // namespace auimpl
}  // namespace au


namespace au {
namespace auimpl {

// (a + b) % n
//
// Precondition: (a < n).
// Precondition: (b < n).
constexpr uint64_t add_mod(uint64_t a, uint64_t b, uint64_t n) {
    if (a >= n - b) {
        return a - (n - b);
    } else {
        return a + b;
    }
}

// (a - b) % n
//
// Precondition: (a < n).
// Precondition: (b < n).
constexpr uint64_t sub_mod(uint64_t a, uint64_t b, uint64_t n) {
    if (a >= b) {
        return a - b;
    } else {
        return n - (b - a);
    }
}

// (a * b) % n, computed without ever overflowing `uint64_t`.
//
// This is a portable fallback for `mul_mod` (below), used when no wider integer type is available.
// It reduces the product in "negative space", splitting `b` into chunks small enough that every
// intermediate product fits in a `uint64_t` and recursing on a strictly smaller problem.  The
// recursion is bounded to `O(log b)` depth (after the first step, each level at least halves `b`),
// which is what makes it cheap enough to use during compile-time prime factorization (see
// https://github.com/aurora-opensource/au/issues/328).
//
// Precondition: (a < n).
// Precondition: (b < n).
constexpr uint64_t mul_mod_via_chunking(uint64_t a, uint64_t b, uint64_t n) {
    // Start by trying the simplest case, where everything "fits".
    if (b == 0u || a < std::numeric_limits<uint64_t>::max() / b) {
        return (a * b) % n;
    }

    // We know the "negative" result is smaller, because we've taken as many copies of `a` as will
    // fit into `n`.  So, do the reduced calculation in "negative space", and then transform the
    // result back at the end.
    uint64_t chunk_size = n / a;
    uint64_t num_chunks = b / chunk_size;
    uint64_t negative_chunk = n - (a * chunk_size);  // == n % a  (but this should be cheaper)
    uint64_t chunk_result = n - mul_mod_via_chunking(negative_chunk, num_chunks, n);

    // Compute the leftover.  (We don't need to recurse, because we know it will fit.)
    uint64_t leftover = b - num_chunks * chunk_size;
    uint64_t leftover_result = (a * leftover) % n;

    return add_mod(chunk_result, leftover_result, n);
}

// (a * b) % n
//
// Precondition: (a < n).
// Precondition: (b < n).
constexpr uint64_t mul_mod(uint64_t a, uint64_t b, uint64_t n) {
#if defined(__SIZEOF_INT128__)
    // If the compiler provides a 128-bit integer type, we can form the full-width product and
    // reduce it in a single step.  This is dramatically cheaper at compile time than the portable
    // fallback, which matters because `mul_mod` dominates the cost of compile-time prime
    // factorization (see https://github.com/aurora-opensource/au/issues/328).
    return static_cast<uint64_t>((static_cast<__uint128_t>(a) * static_cast<__uint128_t>(b)) % n);
#else
    // No wider integer type is available (e.g. MSVC), so fall back to the portable algorithm.
    return mul_mod_via_chunking(a, b, n);
#endif
}

// (a / 2) % n
//
// Precondition: (a < n).
// Precondition: (n is odd).
//
// If `a` is even, this is of course simply `a / 2` (because `(a < n)` as a precondition).
// Otherwise, we give the result one would obtain by first adding `n` (guaranteeing an even number,
// since `n` is also odd as a precondition), and _then_ dividing by `2`.
constexpr uint64_t half_mod_odd(uint64_t a, uint64_t n) {
    return (a / 2u) + ((a % 2u == 0u) ? 0u : (n / 2u + 1u));
}

// (base ^ exp) % n
constexpr uint64_t pow_mod(uint64_t base, uint64_t exp, uint64_t n) {
    uint64_t result = 1u;
    base %= n;

    while (exp > 0u) {
        if (exp % 2u == 1u) {
            result = mul_mod(result, base, n);
        }

        exp /= 2u;
        base = mul_mod(base, base, n);
    }

    return result;
}

// The inverse of `a`, modulo `n`: the `x` in `[0, n)` for which `(a * x) % n == 1 % n`.
//
// Precondition: (n > 0).
// Precondition: (a and n are coprime).
//
// This is the extended Euclidean algorithm.  Each `r` is a remainder in the usual algorithm for
// `gcd(n, a)`, and each `s` is a value for which `(s * a) % n == r % n`.  We keep each `s` reduced
// modulo `n`, so that it fits in a `uint64_t`.  At the end, `r_prev` is the gcd (which is 1 by
// precondition), so `s_prev` is the inverse.
constexpr uint64_t inverse_mod(uint64_t a, uint64_t n) {
    uint64_t r_prev = n;
    uint64_t r = a % n;
    uint64_t s_prev = 0u;
    uint64_t s = 1u % n;

    while (r != 0u) {
        const uint64_t quotient = r_prev / r;

        const uint64_t r_next = r_prev - quotient * r;
        r_prev = r;
        r = r_next;

        const uint64_t s_next = sub_mod(s_prev, mul_mod(quotient % n, s, n), n);
        s_prev = s;
        s = s_next;
    }

    return s_prev;
}

}  // namespace auimpl
}  // namespace au


namespace au {

////////////////////////////////////////////////////////////////////////////////////////////////////
// Generic mathematical convenience functions.
//
// The reason these exist is to be able to make unit expressions easier to read in common cases.
// They also work for dimensions and magnitudes.

//
// This section works around an error:
//
//    warning: use of function template name with no prior declaration in function call with
//    explicit template arguments is a C++20 extension [-Wc++20-extensions]
//
// We work around it by providing declarations, even though those declarations are never used.
//
namespace no_prior_declaration_workaround {
struct Dummy;
}  // namespace no_prior_declaration_workaround
template <std::intmax_t N>
auto root(no_prior_declaration_workaround::Dummy);
template <std::intmax_t N>
auto pow(no_prior_declaration_workaround::Dummy);

// Make "inverse" an alias for "pow<-1>" when the latter exists (for anything).
template <typename T>
constexpr auto inverse(T x) -> decltype(pow<-1>(x)) {
    return pow<-1>(x);
}
template <typename T>
using Inverse = decltype(inverse(std::declval<T>()));

// Make "squared" an alias for "pow<2>" when the latter exists (for anything).
template <typename T>
constexpr auto squared(T x) -> decltype(pow<2>(x)) {
    return pow<2>(x);
}
template <typename T>
using Squared = decltype(squared(std::declval<T>()));

// Make "cubed" an alias for "pow<3>" when the latter exists (for anything).
template <typename T>
constexpr auto cubed(T x) -> decltype(pow<3>(x)) {
    return pow<3>(x);
}
template <typename T>
using Cubed = decltype(cubed(std::declval<T>()));

// Make "sqrt" an alias for "root<2>" when the latter exists (for anything).
template <typename T>
constexpr auto sqrt(T x) -> decltype(root<2>(x)) {
    return root<2>(x);
}
template <typename T>
using Sqrt = decltype(sqrt(std::declval<T>()));

// Make "cbrt" an alias for "root<3>" when the latter exists (for anything).
template <typename T>
constexpr auto cbrt(T x) -> decltype(root<3>(x)) {
    return root<3>(x);
}
template <typename T>
using Cbrt = decltype(cbrt(std::declval<T>()));

}  // namespace au



namespace au {
namespace stdx {
namespace experimental {

////////////////////////////////////////////////////////////////////////////////////////////////////
// `nonesuch`: adapted from (https://en.cppreference.com/w/cpp/experimental/nonesuch).

struct nonesuch {
    ~nonesuch() = delete;
    nonesuch(nonesuch const &) = delete;
    void operator=(nonesuch const &) = delete;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `is_detected` and friends: adapted from
// (https://en.cppreference.com/w/cpp/experimental/is_detected).

namespace auimpl {
template <class Default, class AlwaysVoid, template <class...> class Op, class... Args>
struct detector {
    using value_t = std::false_type;
    using type = Default;
};

template <class Default, template <class...> class Op, class... Args>
struct detector<Default, stdx::void_t<Op<Args...>>, Op, Args...> {
    using value_t = std::true_type;
    using type = Op<Args...>;
};

}  // namespace auimpl

template <template <class...> class Op, class... Args>
using is_detected = typename auimpl::detector<nonesuch, void, Op, Args...>::value_t;

template <template <class...> class Op, class... Args>
using detected_t = typename auimpl::detector<nonesuch, void, Op, Args...>::type;

template <class Default, template <class...> class Op, class... Args>
using detected_or = auimpl::detector<Default, void, Op, Args...>;

template <class Default, template <class...> class Op, class... Args>
using detected_or_t = typename detected_or<Default, Op, Args...>::type;

}  // namespace experimental
}  // namespace stdx
}  // namespace au

namespace au {

struct Seconds;

}  // namespace au

namespace au {

struct Joules;

}  // namespace au

namespace au {

struct StandardGravity;

}  // namespace au

namespace au {

struct Hertz;

}  // namespace au

namespace au {

struct Moles;

}  // namespace au

namespace au {

struct Coulombs;

}  // namespace au

namespace au {

struct Kelvins;

}  // namespace au

namespace au {

struct Watts;

}  // namespace au

namespace au {

struct Lumens;

}  // namespace au

namespace au {

struct Meters;

}  // namespace au

namespace au {

struct Lux;

}  // namespace au

namespace au {

struct NauticalMiles;

}  // namespace au

namespace au {

struct Candelas;

}  // namespace au

namespace au {

struct Inches;

}  // namespace au

namespace au {

struct Bars;

}  // namespace au

namespace au {

struct Minutes;

}  // namespace au

namespace au {

struct Amperes;

}  // namespace au

namespace au {

struct Unos;

}  // namespace au

namespace au {

struct Newtons;

}  // namespace au

namespace au {

struct Rankine;

}  // namespace au

namespace au {

struct Arcminutes;

}  // namespace au

namespace au {

struct Grays;

}  // namespace au

namespace au {

struct Arcseconds;

}  // namespace au

namespace au {

struct Volts;

}  // namespace au

namespace au {

struct Slugs;

}  // namespace au

namespace au {

struct Siemens;

}  // namespace au

namespace au {

struct Revolutions;

}  // namespace au

namespace au {

struct Becquerel;

}  // namespace au

namespace au {

struct Yards;

}  // namespace au

namespace au {

struct Radians;

}  // namespace au

namespace au {

struct USPints;

}  // namespace au

namespace au {

struct Bytes;

}  // namespace au

namespace au {

struct Katals;

}  // namespace au

namespace au {

struct Pascals;

}  // namespace au

namespace au {

struct Liters;

}  // namespace au

namespace au {

struct Bits;

}  // namespace au

namespace au {

struct PoundsMass;

}  // namespace au

namespace au {

struct Ohms;

}  // namespace au

namespace au {

struct Percent;

}  // namespace au

namespace au {

struct Days;

}  // namespace au

namespace au {

struct Tesla;

}  // namespace au

namespace au {

struct USQuarts;

}  // namespace au

namespace au {

struct Steradians;

}  // namespace au

namespace au {

struct PoundsForce;

}  // namespace au

namespace au {

struct Grams;

}  // namespace au

namespace au {

struct FootballFields;

}  // namespace au

namespace au {

struct Degrees;

}  // namespace au

namespace au {

struct Knots;

}  // namespace au

namespace au {

struct Webers;

}  // namespace au

namespace au {

struct AstronomicalUnits;

}  // namespace au

namespace au {

struct Furlongs;

}  // namespace au

namespace au {

struct Feet;

}  // namespace au

namespace au {

struct Farads;

}  // namespace au

namespace au {

struct Henries;

}  // namespace au

namespace au {

struct USGallons;

}  // namespace au

namespace au {

struct Miles;

}  // namespace au

namespace au {

struct Hours;

}  // namespace au

namespace au {

struct Fahrenheit;

}  // namespace au

namespace au {

struct Fathoms;

}  // namespace au

namespace au {

struct Celsius;

}  // namespace au



namespace au {
namespace auimpl {

template <typename PackT, typename T>
struct PrependImpl;
template <typename PackT, typename T>
using Prepend = typename PrependImpl<PackT, T>::type;

template <template <class> class Condition, template <class...> class Pack, typename... Ts>
struct IncludeInPackIfImpl;
template <template <class> class Condition, template <class...> class Pack, typename... Ts>
using IncludeInPackIf = typename IncludeInPackIfImpl<Condition, Pack, Ts...>::type;

template <typename T, typename Pack>
struct DropAllImpl;
template <typename T, typename Pack>
using DropAll = typename DropAllImpl<T, Pack>::type;

template <template <class...> class Pack, typename... Ts>
struct FlattenAsImpl;
template <template <class...> class Pack, typename... Ts>
using FlattenAs = typename FlattenAsImpl<Pack, Ts...>::type;

template <typename T, typename U>
struct SameTypeIgnoringCvref : std::is_same<stdx::remove_cvref_t<T>, stdx::remove_cvref_t<U>> {};

template <typename T, typename U>
constexpr bool same_type_ignoring_cvref(T, U) {
    return SameTypeIgnoringCvref<T, U>::value;
}

template <typename... Ts>
struct AlwaysFalse : std::false_type {};

//
// `TypeIdentityIf<Condition, T>` is `T` when `Condition<T>` holds, and a substitution failure when
// it doesn't: a way to constrain an overload through its return type.
//
template <bool Condition, typename T>
struct TypeIdentityIfImpl;
template <template <typename> class Condition, typename T>
using TypeIdentityIf = typename TypeIdentityIfImpl<Condition<T>::value, T>::type;

template <typename R1, typename R2>
struct CommonTypeButPreserveIntSignednessImpl;
template <typename R1, typename R2>
using CommonTypeButPreserveIntSignedness =
    typename CommonTypeButPreserveIntSignednessImpl<R1, R2>::type;

//
// `PromotedType<T>` is the result type for arithmetic operations involving `T`.  Of course, this is
// normally just `T`, but integer promotion for small integral types can change this.
//
template <typename T>
struct PromotedTypeImpl;
template <typename T>
using PromotedType = typename PromotedTypeImpl<T>::type;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Implementation details below.
////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////
// `TypeIdentityIf` implementation.

struct NoTypeMember {};
template <bool Condition, typename T>
struct TypeIdentityIfImpl : NoTypeMember {};
template <typename T>
struct TypeIdentityIfImpl<true, T> : stdx::type_identity<T> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `PrependImpl` implementation.

template <template <typename...> class Pack, typename T, typename... Us>
struct PrependImpl<Pack<Us...>, T> {
    using type = Pack<T, Us...>;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `IncludeInPackIf` implementation.

// Helper: change the pack.  This lets us do our work in one kind of pack, and then swap it out for
// another pack at the end.
template <template <class...> class NewPack, typename PackT>
struct ChangePackToImpl;
template <template <class...> class NewPack, typename PackT>
using ChangePackTo = typename ChangePackToImpl<NewPack, PackT>::type;
template <template <class...> class NewPack, template <class...> class OldPack, typename... Ts>
struct ChangePackToImpl<NewPack, OldPack<Ts...>> : stdx::type_identity<NewPack<Ts...>> {};

// A generic typelist with no constraints on members or ordering.  Intended as a type to hold
// intermediate work.
template <typename... Ts>
struct GenericTypeList;

template <template <class> class Condition, typename PackT>
struct ListMatchingTypesImpl;
template <template <class> class Condition, typename PackT>
using ListMatchingTypes = typename ListMatchingTypesImpl<Condition, PackT>::type;

// Base case:
template <template <class> class Condition>
struct ListMatchingTypesImpl<Condition, GenericTypeList<>>
    : stdx::type_identity<GenericTypeList<>> {};

// Recursive case:
template <template <class> class Condition, typename H, typename... Ts>
struct ListMatchingTypesImpl<Condition, GenericTypeList<H, Ts...>>
    : std::conditional<Condition<H>::value,
                       Prepend<ListMatchingTypes<Condition, GenericTypeList<Ts...>>, H>,
                       ListMatchingTypes<Condition, GenericTypeList<Ts...>>> {};

template <template <class> class Condition, template <class...> class Pack, typename... Ts>
struct IncludeInPackIfImpl
    : stdx::type_identity<
          ChangePackTo<Pack, ListMatchingTypes<Condition, GenericTypeList<Ts...>>>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `DropAll` implementation.

// Base case.
template <typename T, template <class...> class Pack>
struct DropAllImpl<T, Pack<>> : stdx::type_identity<Pack<>> {};

// Recursive case:
template <typename T, template <class...> class Pack, typename H, typename... Ts>
struct DropAllImpl<T, Pack<H, Ts...>>
    : std::conditional<std::is_same<T, H>::value,
                       DropAll<T, Pack<Ts...>>,
                       auimpl::Prepend<DropAll<T, Pack<Ts...>>, H>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `FlattenAs` implementation.

template <typename P1, typename P2>
struct ConcatImpl;
template <typename P1, typename P2>
using Concat = typename ConcatImpl<P1, P2>::type;

template <template <class...> class Pack, typename... T1s, typename... T2s>
struct ConcatImpl<Pack<T1s...>, Pack<T2s...>> : stdx::type_identity<Pack<T1s..., T2s...>> {};

template <template <class...> class Pack, typename ResultPack, typename... Ts>
struct FlattenAsImplHelper;

template <template <class...> class Pack, typename ResultPack>
struct FlattenAsImplHelper<Pack, ResultPack> : stdx::type_identity<ResultPack> {};

// Skip empty packs.
template <template <class...> class Pack, typename ResultPack, typename... Us>
struct FlattenAsImplHelper<Pack, ResultPack, Pack<>, Us...>
    : FlattenAsImplHelper<Pack, ResultPack, Us...> {};

template <template <class...> class Pack,
          typename ResultPack,
          typename T,
          typename... Ts,
          typename... Us>
struct FlattenAsImplHelper<Pack, ResultPack, Pack<T, Ts...>, Us...>
    : FlattenAsImplHelper<Pack, ResultPack, T, Pack<Ts...>, Us...> {};

template <template <class...> class Pack, typename ResultPack, typename T, typename... Us>
struct FlattenAsImplHelper<Pack, ResultPack, T, Us...>
    : FlattenAsImplHelper<Pack, Concat<ResultPack, Pack<T>>, Us...> {};

template <template <class...> class Pack, typename... Ts>
struct FlattenAsImpl : FlattenAsImplHelper<Pack, Pack<>, Ts...> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CommonTypeButPreserveIntSignedness` implementation.

// `CopySignednessIfIntType<X, T>` has a `type` member that is always `T`, unless `T` is an integral
// type: in which case, it's the signed version of `T` if `X` is signed, and the unsigned version of
// `T` if `X` is unsigned.
template <typename SignednessSource, typename T, bool IsTIntegral>
struct CopySignednessIfIntTypeHelper;
template <typename SignednessSource, typename T>
struct CopySignednessIfIntTypeHelper<SignednessSource, T, true>
    : std::conditional<std::is_unsigned<SignednessSource>::value,
                       std::make_unsigned_t<T>,
                       std::make_signed_t<T>> {};
template <typename SignednessSource, typename T>
struct CopySignednessIfIntTypeHelper<SignednessSource, T, false> : stdx::type_identity<T> {};

template <typename SignednessSource, typename T>
struct CopySignednessIfIntType
    : CopySignednessIfIntTypeHelper<SignednessSource, T, std::is_integral<T>::value> {};

template <typename R1, typename R2>
struct CommonTypeButPreserveIntSignednessImpl
    : CopySignednessIfIntType<R1, std::common_type_t<R1, R2>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `PromotedType<T>` implementation.

template <typename T>
struct PromotedArithmeticTypeImpl {
    using type = decltype(std::declval<T>() * std::declval<T>());

    static_assert(std::is_same<type, typename PromotedArithmeticTypeImpl<type>::type>::value,
                  "We explicitly assume that promoted types are not again promotable");
};

template <typename T>
struct PromotedTypeImpl : std::conditional_t<std::is_arithmetic<T>::value,
                                             PromotedArithmeticTypeImpl<T>,
                                             stdx::type_identity<T>> {};

}  // namespace auimpl
}  // namespace au

// Make the version macros (`AU_VERSION`, etc.) available anywhere `config.hh` reaches --- which is
// effectively the entire library, since the core machinery includes this header.

//
// Device/GPU support (CUDA, HIP)
//
// AU_DEVICE_FUNC: marks functions as callable from both host and device.
// AU_DEVICE_VAR: marks constexpr variables as accessible from device code.
//
// Note: AU_DEVICE_FUNC uses __CUDACC__ / __HIPCC__ (compiler detection) because functions need
// the annotation during both host and device compilation passes.
//
// AU_DEVICE_VAR uses __CUDA_ARCH__ / __HIP_DEVICE_COMPILE__ (device pass detection) because
// __device__ on a variable makes it device-only, which would break host code. By only applying
// __device__ during the device compilation pass, the same variable is visible to both host and
// device code.
//
// Defining `AU_INLINE_VARIABLES` (requires C++17) makes AU_DEVICE_VAR declare the library's
// namespace-scoped `constexpr` variables as `inline`, giving them external linkage.  The C++
// module interface (`au.cppm`) defines this before including the library, because an exported
// using-declaration may not name an entity with internal linkage.
//

#if defined(AU_INLINE_VARIABLES) && !defined(__cpp_inline_variables)
#error "AU_INLINE_VARIABLES requires C++17 or later (inline variables)"
#endif

#if defined(__CUDACC__) || defined(__HIPCC__)
#define AU_DEVICE_FUNC __host__ __device__
#else
#define AU_DEVICE_FUNC
#endif

#if defined(__CUDA_ARCH__) || defined(__HIP_DEVICE_COMPILE__)
#define AU_DEVICE_VAR __device__
#elif defined(AU_INLINE_VARIABLES)
#define AU_DEVICE_VAR inline
#else
#define AU_DEVICE_VAR
#endif



namespace au {
namespace auimpl {

//
// The possible results of a probable prime test.
//
enum class PrimeResult {
    kComposite,
    kProbablyPrime,
    kBadInput,
};

//
// Decompose a number by factoring out all powers of 2: `n = 2^power_of_two * odd_remainder`.
//
struct NumberDecomposition {
    uint64_t power_of_two;
    uint64_t odd_remainder;
};

//
// Express any positive `n` as `(2^s * d)`, where `d` is odd.
//
// Preconditions: `n` is positive.
constexpr NumberDecomposition decompose(uint64_t n) {
    NumberDecomposition result{0u, n};
    while (result.odd_remainder % 2u == 0u) {
        result.odd_remainder /= 2u;
        ++result.power_of_two;
    }
    return result;
}

//
// Perform a Miller-Rabin primality test on `n` using base `a`.
//
// Preconditions: `n` is odd, and at least as big as `a + 2`.  Also, `2` is the smallest allowable
// value for `a`.  We will return `kBadInput` if these preconditions are violated.  Otherwise, we
// will return `kProbablyPrime` for all prime inputs, and also all composite inputs which are
// pseudoprime to base `a`, returning `kComposite` for all other inputs (which are definitely known
// to be composite).
//
constexpr PrimeResult miller_rabin(std::size_t a, uint64_t n) {
    if (a < 2u || n < a + 2u || n % 2u == 0u) {
        return PrimeResult::kBadInput;
    }

    const auto params = decompose(n - 1u);
    const auto &s = params.power_of_two;
    const auto &d = params.odd_remainder;

    uint64_t x = pow_mod(a, d, n);
    if (x == 1u) {
        return PrimeResult::kProbablyPrime;
    }

    const auto minus_one = n - 1u;
    for (auto r = 0u; r < s; ++r) {
        if (x == minus_one) {
            return PrimeResult::kProbablyPrime;
        }
        x = mul_mod(x, x, n);
    }
    return PrimeResult::kComposite;
}

//
// Test whether the number is a perfect square.
//
constexpr bool is_perfect_square(uint64_t n) {
    if (n < 2u) {
        return true;
    }

    uint64_t prev = n / 2u;
    while (true) {
        const uint64_t curr = (prev + n / prev) / 2u;
        if (curr * curr == n) {
            return true;
        }
        if (curr >= prev) {
            return false;
        }
        prev = curr;
    }
}

constexpr uint64_t gcd(uint64_t a, uint64_t b) {
    while (b != 0u) {
        const auto remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

// Map `true` onto `1`, and `false` onto `0`.
//
// The conversions `true` -> `1` and `false` -> `0` are guaranteed by the standard.  This is a
// branchless implementation, which should generally be faster.
constexpr int bool_sign(bool x) { return x - (!x); }

//
// The Jacobi symbol (a/n) is defined for odd positive `n` and any integer `a` as the product of the
// Legendre symbols (a/p) for all prime factors `p` of n.  There are several rules that make this
// easier to calculate, including:
//
//  1. (a/n) = (b/n) whenever (a % n) == (b % n).
//
//  2. (2a/n) = (a/n) if n is congruent to 1 or 7 (mod 8), and -(a/n) if n is congruent to 3 or 5.
//
//  3. (1/n) = 1 for all n.
//
//  4. (a/n) = 0 whenever a and n have a nontrivial common factor.
//
//  5. (a/n) = (n/a) * (-1)^x if a and n are both odd, positive, and coprime.  Here, x is 0 if
//     either a or n is congruent to 1 (mod 4), and 1 otherwise.
//
constexpr int jacobi_symbol_positive_numerator(uint64_t a, uint64_t n, int start) {
    int result = start;

    while (a != 0u) {
        // Handle even numbers in the "numerator".
        const uint64_t rem_8 = n % 8u;
        const int sign_for_even = bool_sign(rem_8 == 1u || rem_8 == 7u);
        while (a % 2u == 0u) {
            a /= 2u;
            result *= sign_for_even;
        }

        // `jacobi_symbol(1, n)` is `1` for all `n`.
        if (a == 1u) {
            return result;
        }

        // `jacobi_symbol(a, n)` is `0` whenever `a` and `n` have a common factor.
        if (gcd(a, n) != 1u) {
            return 0;
        }

        // At this point, `a` and `n` are odd, positive, and coprime.  We can use the reciprocity
        // relationship to "flip" them, and modular arithmetic to reduce them.

        // First, compute the sign change from the flip.
        result *= bool_sign((a % 4u == 1u) || (n % 4u == 1u));

        // Now, do the flip-and-reduce.
        const uint64_t new_a = n % a;
        n = a;
        a = new_a;
    }
    return 0;
}
constexpr int jacobi_symbol(int64_t raw_a, uint64_t n) {
    // Degenerate case: n = 1.
    if (n == 1u) {
        return 1;
    }

    // Starting conditions: transform `a` to strictly non-negative values, setting `result` to the
    // sign we pick up from this operation (if any).
    int result = bool_sign((raw_a >= 0) || (n % 4u == 1u));
    auto a = static_cast<uint64_t>(raw_a * bool_sign(raw_a >= 0)) % n;

    // Delegate to an implementation which can only handle positive numbers.
    return jacobi_symbol_positive_numerator(a, n, result);
}

// The "D" parameter in the Strong Lucas probable prime test.
//
// Default construction produces the first value to try according to Selfridge's parameter
// selection.  Calling `increment()` on this will successively produce the next parameter to try.
struct LucasDParameter {
    uint64_t mag = 5u;
    bool is_positive = true;

    friend constexpr int as_int(const LucasDParameter &D) {
        return bool_sign(D.is_positive) * static_cast<int>(D.mag);
    }
    friend constexpr void increment(LucasDParameter &D) {
        D.mag += 2u;
        D.is_positive = !D.is_positive;
    }
};

//
// The first `D` in the infinite sequence {5, -7, 9, -11, ...} whose Jacobi symbol is (-1) is the
// `D` we want to use for the Strong Lucas Probable Prime test.
//
// Requires that `n` is *not* a perfect square.
//
constexpr LucasDParameter find_first_D_with_jacobi_symbol_neg_one(uint64_t n) {
    LucasDParameter D{};
    while (jacobi_symbol(as_int(D), n) != -1) {
        increment(D);
    }
    return D;
}

//
// Elements of the Lucas sequence.
//
// The default values give the first element (i.e., k=1) of the sequence.
//
struct LucasSequenceElement {
    uint64_t U = 1u;
    uint64_t V = 1u;
};

// Produce the Lucas element whose index is twice the input element's index.
constexpr LucasSequenceElement double_strong_lucas_index(const LucasSequenceElement &element,
                                                         uint64_t n,
                                                         LucasDParameter D) {
    const auto &U = element.U;
    const auto &V = element.V;

    uint64_t V_squared = mul_mod(V, V, n);
    uint64_t D_U_squared = mul_mod(D.mag, mul_mod(U, U, n), n);
    uint64_t V2 =
        D.is_positive ? add_mod(V_squared, D_U_squared, n) : sub_mod(V_squared, D_U_squared, n);
    V2 = half_mod_odd(V2, n);

    return LucasSequenceElement{
        mul_mod(U, V, n),
        V2,
    };
}

// Find the next element in the Lucas sequence, using parameters for strong Lucas probable primes.
constexpr LucasSequenceElement increment_strong_lucas_index(const LucasSequenceElement &element,
                                                            uint64_t n,
                                                            LucasDParameter D) {
    const auto &U = element.U;
    const auto &V = element.V;

    auto U2 = half_mod_odd(add_mod(U, V, n), n);

    const auto D_U = mul_mod(D.mag, U, n);
    auto V2 = D.is_positive ? add_mod(V, D_U, n) : sub_mod(V, D_U, n);
    V2 = half_mod_odd(V2, n);

    return LucasSequenceElement{U2, V2};
}

// Compute the strong Lucas sequence element at index `i`.
constexpr LucasSequenceElement find_strong_lucas_element(uint64_t i,
                                                         uint64_t n,
                                                         LucasDParameter D) {
    LucasSequenceElement element{};

    bool bits[64] = {};
    std::size_t n_bits = 0u;
    while (i > 1u) {
        bits[n_bits++] = (i & 1u);
        i >>= 1;
    }

    for (std::size_t j = n_bits; j > 0u; --j) {
        element = double_strong_lucas_index(element, n, D);
        if (bits[j - 1u]) {
            element = increment_strong_lucas_index(element, n, D);
        }
    }

    return element;
}

//
// Perform a strong Lucas primality test on `n`.
//
constexpr PrimeResult strong_lucas(uint64_t n) {
    if (n < 2u || n % 2u == 0u) {
        return PrimeResult::kBadInput;
    }

    if (is_perfect_square(n)) {
        return PrimeResult::kComposite;
    }

    const auto D = find_first_D_with_jacobi_symbol_neg_one(n);

    const auto params = decompose(n + 1u);
    const auto &s = params.power_of_two;
    const auto &d = params.odd_remainder;

    auto element = find_strong_lucas_element(d, n, D);
    if (element.U == 0u) {
        return PrimeResult::kProbablyPrime;
    }

    for (std::size_t i = 0u; i < s; ++i) {
        if (element.V == 0u) {
            return PrimeResult::kProbablyPrime;
        }
        element = double_strong_lucas_index(element, n, D);
    }

    return PrimeResult::kComposite;
}

//
// Perform the Baillie-PSW test for primality.
//
// Returns `kBadInput` for any number less than 2, `kComposite` for any larger number that is
// _known_ to be composite, and `kProbablyPrime` for any larger number that is deemed "probably
// prime", which includes all prime numbers.
//
// Actually, the Baillie-PSW test is known to be completely accurate for all 64-bit numbers;
// therefore, since our input type is `uint64_t`, the output will be `kProbablyPrime` if and only if
// the input is prime.
//
constexpr PrimeResult baillie_psw(uint64_t n) {
    if (n < 2u) {
        return PrimeResult::kBadInput;
    }
    if (n < 4u) {
        return PrimeResult::kProbablyPrime;
    }
    if (n % 2u == 0u) {
        return PrimeResult::kComposite;
    }

    if (miller_rabin(2u, n) == PrimeResult::kComposite) {
        return PrimeResult::kComposite;
    }

    return strong_lucas(n);
}

}  // namespace auimpl
}  // namespace au



namespace au {
namespace stdx {

// Source: adapted from (https://en.cppreference.com/w/cpp/utility/intcmp).
//
// For C++14 compatibility, we needed to change `if constexpr` to SFINAE.
template <typename T, typename U, typename Enable = void>
struct CmpEqualImpl;
template <class T, class U>
AU_DEVICE_FUNC constexpr bool cmp_equal(T t, U u) noexcept {
    return CmpEqualImpl<T, U>{}(t, u);
}

// Source: adapted from (https://en.cppreference.com/w/cpp/utility/intcmp).
template <class T, class U>
AU_DEVICE_FUNC constexpr bool cmp_not_equal(T t, U u) noexcept {
    return !cmp_equal(t, u);
}

// Source: adapted from (https://en.cppreference.com/w/cpp/utility/intcmp).
//
// For C++14 compatibility, we needed to change `if constexpr` to SFINAE.
template <typename T, typename U, typename Enable = void>
struct CmpLessImpl;
template <class T, class U>
AU_DEVICE_FUNC constexpr bool cmp_less(T t, U u) noexcept {
    return CmpLessImpl<T, U>{}(t, u);
}

// Source: adapted from (https://en.cppreference.com/w/cpp/utility/intcmp).
template <class T, class U>
AU_DEVICE_FUNC constexpr bool cmp_greater(T t, U u) noexcept {
    return cmp_less(u, t);
}

// Source: adapted from (https://en.cppreference.com/w/cpp/utility/intcmp).
template <class T, class U>
AU_DEVICE_FUNC constexpr bool cmp_less_equal(T t, U u) noexcept {
    return !cmp_greater(t, u);
}

// Source: adapted from (https://en.cppreference.com/w/cpp/utility/intcmp).
template <class T, class U>
AU_DEVICE_FUNC constexpr bool cmp_greater_equal(T t, U u) noexcept {
    return !cmp_less(t, u);
}

// Source: adapted from (https://en.cppreference.com/w/cpp/utility/in_range).
template <class R, class T>
AU_DEVICE_FUNC constexpr bool in_range(T t) noexcept {
    return cmp_greater_equal(t, std::numeric_limits<R>::min()) &&
           cmp_less_equal(t, std::numeric_limits<R>::max());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Implementation details below.
////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T, typename U>
struct CmpEqualImpl<T, U, std::enable_if_t<std::is_signed<T>::value == std::is_signed<U>::value>> {
    AU_DEVICE_FUNC constexpr bool operator()(T t, U u) { return t == u; }
};

template <typename T, typename U>
struct CmpEqualImpl<T, U, std::enable_if_t<std::is_signed<T>::value && !std::is_signed<U>::value>> {
    AU_DEVICE_FUNC constexpr bool operator()(T t, U u) {
        return t < 0 ? false : std::make_unsigned_t<T>(t) == u;
    }
};

template <typename T, typename U>
struct CmpEqualImpl<T, U, std::enable_if_t<!std::is_signed<T>::value && std::is_signed<U>::value>> {
    AU_DEVICE_FUNC constexpr bool operator()(T t, U u) {
        return u < 0 ? false : t == std::make_unsigned_t<U>(u);
    }
};

template <typename T, typename U>
struct CmpLessImpl<T, U, std::enable_if_t<std::is_signed<T>::value == std::is_signed<U>::value>> {
    AU_DEVICE_FUNC constexpr bool operator()(T t, U u) { return t < u; }
};

template <typename T, typename U>
struct CmpLessImpl<T, U, std::enable_if_t<std::is_signed<T>::value && !std::is_signed<U>::value>> {
    AU_DEVICE_FUNC constexpr bool operator()(T t, U u) {
        return t < 0 ? true : std::make_unsigned_t<T>(t) < u;
    }
};

template <typename T, typename U>
struct CmpLessImpl<T, U, std::enable_if_t<!std::is_signed<T>::value && std::is_signed<U>::value>> {
    AU_DEVICE_FUNC constexpr bool operator()(T t, U u) {
        return u < 0 ? false : t < std::make_unsigned_t<U>(u);
    }
};

}  // namespace stdx
}  // namespace au



// Products of base powers are the foundation of au.  We use them for:
//
//   - The Dimension of a Unit.
//   - The Magnitude of a Unit.
//   - Making *compound* Units (products of powers, e.g., m^1 * s^(-2)).

namespace au {

// A base type B raised to an integer exponent N.
template <typename B, std::intmax_t N>
struct Pow;

// A base type B raised to a rational exponent (N/D).
template <typename B, std::intmax_t N, std::intmax_t D>
struct RatioPow;

// Type trait for the "base" of a type, interpreted as a base power.
//
// Any type can act as a base, with an implicit power of 1.  `Pow<B, N>` can represent integer
// powers of a base type `B`, and `RatioPow<B, N, D>` can represent rational powers of `B` (where
// the power is `(N/D)`).
template <typename T>
struct BaseImpl : stdx::type_identity<T> {};
template <typename T>
using Base = typename BaseImpl<T>::type;
template <typename T>
using BaseT [[deprecated("Use `Base` instead (without the `T` suffix).")]] = Base<T>;

// Type trait for the rational exponent of a type, interpreted as a base power.
template <typename T>
struct ExpImpl : stdx::type_identity<std::ratio<1>> {};
template <typename T>
using Exp = typename ExpImpl<T>::type;
template <typename T>
using ExpT [[deprecated("Use `Exp` instead (without the `T` suffix).")]] = Exp<T>;

// Type trait for treating an arbitrary type as a given type of pack.
//
// This should be the identity for anything that is already a pack of this type, and otherwise
// should wrap it in this type of pack.
template <template <class... Ts> class Pack, typename T>
struct AsPackImpl : stdx::type_identity<Pack<T>> {};
template <template <class... Ts> class Pack, typename T>
using AsPack = typename AsPackImpl<Pack, T>::type;
template <template <class... Ts> class Pack, typename T>
using AsPackT [[deprecated("Use `AsPack` instead (without the `T` suffix).")]] = AsPack<Pack, T>;

// Type trait to remove a Pack enclosing a single item.
//
// Defined only if T is Pack<Ts...> for some typelist.  Always the identity, unless sizeof...(Ts) is
// exactly 1, in which case, it returns the (sole) element.
template <template <class... Ts> class Pack, typename T>
struct UnpackIfSoloImpl;
template <template <class... Ts> class Pack, typename T>
using UnpackIfSolo = typename UnpackIfSoloImpl<Pack, T>::type;
template <template <class... Ts> class Pack, typename T>
using UnpackIfSoloT [[deprecated("Use `UnpackIfSolo` instead (without the `T` suffix).")]] =
    UnpackIfSolo<Pack, T>;

// Trait to define whether two types are in order, based on the total ordering for some pack.
//
// Each pack should individually define its desired total ordering.  For these implementations,
// prefer to inherit from LexicographicTotalOrdering (below), because it guards against the most
// common way to fail to achieve a strict total ordering (namely, by having two types which are not
// identical nevertheless compare equal).
template <template <class...> class Pack, typename A, typename B>
struct InOrderFor;

// A strict total ordering which combines strict partial orderings serially, using the first which
// distinguishes A and B.
template <typename A, typename B, template <class, class> class... Orderings>
struct LexicographicTotalOrdering;

// A (somewhat arbitrary) total ordering on _packs themselves_.
//
// Built on top of the total ordering for the _bases_ of the packs.
template <typename T, typename U>
struct InStandardPackOrder;

// Insert an element in a list, using the ordering for a specific (possibly different) pack.
//
// A precondition is that the list must already be sorted by the given ordering.
template <template <class...> class PackForOrdering, typename T, typename ListT>
struct InsertUsingOrderingForImpl;
template <template <class...> class PackForOrdering, typename T, typename ListT>
using InsertUsingOrderingFor = typename InsertUsingOrderingForImpl<PackForOrdering, T, ListT>::type;

// Sort a type list using the ordering for a specific (possibly different) pack.
template <template <class...> class PackForOrdering, typename ListT>
struct SortAsImpl;
template <template <class...> class PackForOrdering, typename ListT>
using SortAs = typename SortAsImpl<PackForOrdering, ListT>::type;

// Make a List of deduplicated, sorted types.
//
// The result will always be List<...>, and the elements will be sorted according to the total
// ordering for List, with duplicates removed.  It will be "flattened" in that any elements which
// are already `List<Ts...>` will be effectively replaced by `Ts...`.
//
// A precondition for `FlatDedupedTypeList` is that any inputs which are already of type
// `List<...>`, respect the _ordering_ for `List`, with no duplicates.  Otherwise, behaviour is
// undefined.  (This precondition will automatically be satisfied if *every* instance of `List<...>`
// arises as the result of a call to `FlatDedupedTypeList<...>`.)
template <template <class...> class List, typename... Ts>
struct FlatDedupedTypeListImpl;
template <template <class...> class List, typename... Ts>
using FlatDedupedTypeList = typename FlatDedupedTypeListImpl<List, AsPack<List, Ts>...>::type;
template <template <class...> class List, typename... Ts>
using FlatDedupedTypeListT
    [[deprecated("Use `FlatDedupedTypeList` instead (without the `T` suffix).")]] =
        FlatDedupedTypeList<List, Ts...>;

namespace auimpl {
// Express a base power in its simplest form (base alone if power is 1, or Pow if exp is integral).
template <typename T>
struct SimplifyBasePowersImpl;
template <typename T>
using SimplifyBasePowers = typename SimplifyBasePowersImpl<T>::type;
}  // namespace auimpl

// Compute the product between two power packs.
template <template <class...> class Pack, typename... Ts>
struct PackProductImpl;
template <template <class...> class Pack, typename... Ts>
using PackProduct = auimpl::SimplifyBasePowers<typename PackProductImpl<Pack, Ts...>::type>;

// Compute a rational power of a pack.
template <template <class...> class Pack, typename T, typename E>
struct PackPowerImpl;
template <template <class...> class Pack,
          typename T,
          std::intmax_t ExpNum,
          std::intmax_t ExpDen = 1>
using PackPower =
    auimpl::SimplifyBasePowers<typename PackPowerImpl<Pack, T, std::ratio<ExpNum, ExpDen>>::type>;

// Compute the inverse of a power pack.
template <template <class...> class Pack, typename T>
using PackInverse = PackPower<Pack, T, -1>;

// Compute the quotient of two power packs.
template <template <class...> class Pack, typename T, typename U>
using PackQuotient = PackProduct<Pack, T, PackInverse<Pack, U>>;

namespace auimpl {
// Pull out all of the elements in a Pack whose exponents are positive.
template <typename T>
struct NumeratorPartImpl;
template <typename T>
using NumeratorPart = typename NumeratorPartImpl<T>::type;

// Pull out all of the elements in a Pack whose exponents are negative.
template <typename T>
struct DenominatorPartImpl;
template <typename T>
using DenominatorPart = typename DenominatorPartImpl<T>::type;
}  // namespace auimpl

// A validator for a pack of Base Powers.
//
// `IsValidPack<Pack, T>::value` is `true` iff `T` is an instance of the variadic `Pack<...>`, and
// its parameters fulfill all of the appropriate type traits, namely:
//
// - `AreBasesInOrder<Pack, T>`
template <template <class...> class Pack, typename T>
struct IsValidPack;

// Assuming that `T` is an instance of `Pack<BPs...>`, validates that every consecutive pair from
// `Base<BPs>...` satisfies the strict total ordering `InOrderFor<Pack, ...>` for `Pack`.
template <template <class...> class Pack, typename T>
struct AreBasesInOrder;

// Assuming that `T` is an instance of `Pack<BPs...>`, validates that every consecutive pair from
// `BPs...` satisfies the strict total ordering `InOrderFor<Pack, ...>` for `Pack`.
//
// This is very similar to AreBasesInOrder, but is intended for packs that _don't_ represent
// products-of-powers.
template <template <class...> class Pack, typename T>
struct AreElementsInOrder;

// Assuming `T` is an instance of `Pack<BPs...>`, validates that `Exp<BPs>...` is always nonzero.
template <template <class...> class Pack, typename T>
struct AreAllPowersNonzero;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Implementation details below.
////////////////////////////////////////////////////////////////////////////////////////////////////

// These forward declarations and traits go here to enable us to treat Pow and RatioPow (below) as
// full-fledged "Units".  A "Unit" is any type U where `DimT<U>` gives a valid Dimension, and
// `MagT<U>` gives a valid Magnitude.  Even though we can't define Dimension and Magnitude precisely
// in this file, we'll take advantage of the fact that we know they're going to be parameter packs.

template <typename... BPs>
struct Dimension;

template <typename... BPs>
struct Magnitude;

namespace auimpl {

// The default dimension, `DimT<U>`, of a type `U`, is the `::Dim` typedef (or `void` if none).
//
// Users can customize by specializing `DimImpl<U>` and setting the `type` member variable.
template <typename U>
using DimMemberT = typename U::Dim;
template <typename U>
struct DimImpl : stdx::experimental::detected_or<void, DimMemberT, U> {};
template <typename U>
using DimT = typename DimImpl<U>::type;

// The default magnitude, `MagT<U>`, of a type `U`, is the `::Mag` typedef (or `void` if none).
//
// Users can customize by specializing `MagImpl<U>` and setting the `type` member variable.
template <typename U>
using MagMemberT = typename U::Mag;
template <typename U>
struct MagImpl : stdx::experimental::detected_or<void, MagMemberT, U> {};
template <typename U>
using MagT = typename MagImpl<U>::type;

}  // namespace auimpl

////////////////////////////////////////////////////////////////////////////////////////////////////
// `Pow` implementation.

template <typename B, std::intmax_t N>
struct Pow {
    // TODO(#40): Clean up relationship between Dim/Mag and Pow, if compile times are OK.
    using Dim = PackPower<Dimension, AsPack<Dimension, auimpl::DimT<B>>, N>;
    using Mag = PackPower<Magnitude, AsPack<Magnitude, auimpl::MagT<B>>, N>;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `RatioPow` implementation.

// A base type B raised to a rational exponent (N/D).
template <typename B, std::intmax_t N, std::intmax_t D>
struct RatioPow {
    // TODO(#40): Clean up relationship between Dim/Mag and RatioPow, if compile times are OK.
    using Dim = PackPower<Dimension, AsPack<Dimension, auimpl::DimT<B>>, N, D>;
    using Mag = PackPower<Magnitude, AsPack<Magnitude, auimpl::MagT<B>>, N, D>;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `Base` implementation.

template <typename T, std::intmax_t N>
struct BaseImpl<Pow<T, N>> : stdx::type_identity<T> {};

template <typename T, std::intmax_t N, std::intmax_t D>
struct BaseImpl<RatioPow<T, N, D>> : stdx::type_identity<T> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `Exp` implementation.

template <typename T, std::intmax_t N>
struct ExpImpl<Pow<T, N>> : stdx::type_identity<std::ratio<N>> {};

template <typename T, std::intmax_t N, std::intmax_t D>
struct ExpImpl<RatioPow<T, N, D>> : stdx::type_identity<std::ratio<N, D>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AsPack` implementation.

template <template <class... Ts> class Pack, typename... Ts>
struct AsPackImpl<Pack, Pack<Ts...>> : stdx::type_identity<Pack<Ts...>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `UnpackIfSolo` implementation.

// Null pack case: do not unpack.
template <template <class... Ts> class Pack>
struct UnpackIfSoloImpl<Pack, Pack<>> : stdx::type_identity<Pack<>> {};

// Non-null pack case: unpack only if there is nothing after the head element.
template <template <class... Ts> class Pack, typename T, typename... Ts>
struct UnpackIfSoloImpl<Pack, Pack<T, Ts...>>
    : std::conditional<(sizeof...(Ts) == 0u), T, Pack<T, Ts...>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `LexicographicTotalOrdering` implementation.

// Base case: if there is no ordering, then the inputs are not in order.
template <typename A, typename B>
struct LexicographicTotalOrdering<A, B> : std::false_type {
    // LexicographicTotalOrdering is for strict total orderings only.  If two types compare equal,
    // then they must be the same type; otherwise, we have not created a strict total ordering among
    // all types being used in some pack.
    static_assert(std::is_same<A, B>::value,
                  "Broken strict total ordering: distinct input types compare equal");
};

// Recursive case.
template <typename A,
          typename B,
          template <class, class>
          class PrimaryOrdering,
          template <class, class>
          class... Tiebreakers>
struct LexicographicTotalOrdering<A, B, PrimaryOrdering, Tiebreakers...> :

    // Short circuit for when the inputs are the same.
    //
    // This can prevent us from instantiating a tiebreaker which doesn't exist for a given type.
    std::conditional_t<
        (std::is_same<A, B>::value),
        std::false_type,

        // If A and B are properly ordered by the primary criterion, they are definitely ordered.
        std::conditional_t<(PrimaryOrdering<A, B>::value),
                           std::true_type,

                           // If B and A are properly ordered by the primary criterion, then A and B
                           // are definitely _not_ properly ordered.
                           std::conditional_t<(PrimaryOrdering<B, A>::value),
                                              std::false_type,

                                              // Fall back to the remaining orderings as
                                              // tiebreakers.
                                              LexicographicTotalOrdering<A, B, Tiebreakers...>>>> {
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `InStandardPackOrder` implementation.

namespace auimpl {
// Helper: check that the lead bases are in order.
template <typename T, typename U>
struct LeadBasesInOrder;
template <template <class...> class P, typename H1, typename... T1, typename H2, typename... T2>
struct LeadBasesInOrder<P<H1, T1...>, P<H2, T2...>> : InOrderFor<P, Base<H1>, Base<H2>> {};

// Helper: check that the lead exponents are in order.
template <typename T, typename U>
struct LeadExpsInOrder;
template <template <class...> class P, typename H1, typename... T1, typename H2, typename... T2>
struct LeadExpsInOrder<P<H1, T1...>, P<H2, T2...>>
    : stdx::bool_constant<(std::ratio_subtract<Exp<H1>, Exp<H2>>::num < 0)> {};

// Helper: apply InStandardPackOrder to tails.
template <typename T, typename U>
struct TailsInStandardPackOrder;
template <template <class...> class P, typename H1, typename... T1, typename H2, typename... T2>
struct TailsInStandardPackOrder<P<H1, T1...>, P<H2, T2...>>
    : InStandardPackOrder<P<T1...>, P<T2...>> {};
}  // namespace auimpl

// Base case: left pack is null.
template <template <class...> class P, typename... Ts>
struct InStandardPackOrder<P<>, P<Ts...>> : stdx::bool_constant<(sizeof...(Ts) > 0)> {};

// Base case: right pack (only) is null.
template <template <class...> class P, typename H, typename... T>
struct InStandardPackOrder<P<H, T...>, P<>> : std::false_type {};

// Recursive case: try ordering the heads, and fall back to the tails.
template <template <class...> class P, typename H1, typename... T1, typename H2, typename... T2>
struct InStandardPackOrder<P<H1, T1...>, P<H2, T2...>>
    : LexicographicTotalOrdering<P<H1, T1...>,
                                 P<H2, T2...>,
                                 auimpl::LeadBasesInOrder,
                                 auimpl::LeadExpsInOrder,
                                 auimpl::TailsInStandardPackOrder> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `InsertUsingOrderingFor` implementation.

// Base case.
template <template <class...> class PackForOrdering, typename T, template <class...> class Pack>
struct InsertUsingOrderingForImpl<PackForOrdering, T, Pack<>> : stdx::type_identity<Pack<T>> {};

// Recursive case: simply prepend if it's already in order, or else recurse past the first element,
// and then prepend the old first element.
template <template <class...> class PackForOrdering,
          typename T,
          template <class...>
          class Pack,
          typename U,
          typename... Us>
struct InsertUsingOrderingForImpl<PackForOrdering, T, Pack<U, Us...>>
    : std::conditional<
          InOrderFor<PackForOrdering, T, U>::value,
          Pack<T, U, Us...>,
          auimpl::Prepend<InsertUsingOrderingFor<PackForOrdering, T, Pack<Us...>>, U>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `SortAs` implementation.

// Base case.
template <template <class...> class PackForOrdering, template <class...> class Pack>
struct SortAsImpl<PackForOrdering, Pack<>> : stdx::type_identity<Pack<>> {};

// Recursive case.
template <template <class...> class PackForOrdering,
          template <class...>
          class Pack,
          typename T,
          typename... Ts>
struct SortAsImpl<PackForOrdering, Pack<T, Ts...>>
    : stdx::type_identity<
          InsertUsingOrderingFor<PackForOrdering, T, SortAs<PackForOrdering, Pack<Ts...>>>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `FlatDedupedTypeList` implementation.

// 0-ary trivial case:
template <template <class...> class List>
struct FlatDedupedTypeListImpl<List> : stdx::type_identity<List<>> {};

// 1-ary Base case: a list with a single element is already done.
//
// (We explicitly assumed that any `List<...>` inputs would already be in sorted order.)
template <template <class...> class List, typename... Ts>
struct FlatDedupedTypeListImpl<List, List<Ts...>> : stdx::type_identity<List<Ts...>> {};

// 2-ary base case: if we exhaust elements in the second list, the first list is the answer.
//
// (Again: this relies on the explicit assumption that any `List<...>` inputs are already in order.)
template <template <class...> class List, typename... Ts>
struct FlatDedupedTypeListImpl<List, List<Ts...>, List<>> : stdx::type_identity<List<Ts...>> {};

// 2-ary recursive case, single-element head.
//
// This use case also serves as the core "insertion logic", inserting `T` into the proper place
// within `List<H, Ts...>`.
template <template <class...> class List, typename T, typename H, typename... Ts>
struct FlatDedupedTypeListImpl<List, List<T>, List<H, Ts...>> :

    // If the candidate element exactly equals the head, disregard it (de-dupe!).
    std::conditional<
        (std::is_same<T, H>::value),
        List<H, Ts...>,

        // If the candidate element is strictly before the head, prepend it.
        std::conditional_t<(InOrderFor<List, T, H>::value),
                           List<T, H, Ts...>,

                           // If we're here, we know the candidate comes after the head.  So, try
                           // inserting it (recursively) in the tail, and then prepend the old Head
                           // (because we know it comes first).
                           auimpl::Prepend<FlatDedupedTypeList<List, List<T>, List<Ts...>>, H>>> {};

// 2-ary recursive case, multi-element head: insert head of second element, and recurse.
template <template <class...> class List,
          typename H1,
          typename N1,
          typename... T1,
          typename H2,
          typename... T2>
struct FlatDedupedTypeListImpl<List, List<H1, N1, T1...>, List<H2, T2...>>
    : FlatDedupedTypeListImpl<List,
                              // Put H2 first so we can use single-element-head case from above.
                              FlatDedupedTypeList<List, List<H2>, List<H1, N1, T1...>>,
                              List<T2...>> {};

// N-ary case, multi-element head: peel off tail-of-head, and recurse.
//
// Note that this also handles the 2-ary case where the head list has more than one element.
template <template <class...> class List, typename L1, typename L2, typename L3, typename... Ls>
struct FlatDedupedTypeListImpl<List, L1, L2, L3, Ls...>
    : FlatDedupedTypeListImpl<List, FlatDedupedTypeList<List, L1, L2>, L3, Ls...> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `PackProduct` implementation.

// 0-ary case:
template <template <class...> class Pack>
struct PackProductImpl<Pack> : stdx::type_identity<Pack<>> {};

// 1-ary case:
template <template <class...> class Pack, typename... Ts>
struct PackProductImpl<Pack, Pack<Ts...>> : stdx::type_identity<Pack<Ts...>> {};

// 2-ary Base case: two null packs.
template <template <class...> class Pack>
struct PackProductImpl<Pack, Pack<>, Pack<>> : stdx::type_identity<Pack<>> {};

// 2-ary Base case: only left pack is null.
template <template <class...> class Pack, typename T, typename... Ts>
struct PackProductImpl<Pack, Pack<>, Pack<T, Ts...>> : stdx::type_identity<Pack<T, Ts...>> {};

// 2-ary Base case: only right pack is null.
template <template <class...> class Pack, typename T, typename... Ts>
struct PackProductImpl<Pack, Pack<T, Ts...>, Pack<>> : stdx::type_identity<Pack<T, Ts...>> {};

namespace auimpl {
template <typename B, typename E1, typename E2>
struct ComputeRationalPowerImpl {
    using E = std::ratio_add<E1, E2>;
    using type = RatioPow<B, E::num, E::den>;
};
template <typename B, typename E1, typename E2>
using ComputeRationalPower = typename ComputeRationalPowerImpl<B, E1, E2>::type;
}  // namespace auimpl

// 2-ary Recursive case: two non-null packs.
//
// We compute which case applies first, and only then instantiate the (single) recursive product we
// need.  Using `std::conditional` directly would instantiate every branch's recursive product.
namespace auimpl {
template <int BaseH1CmpBaseH2, typename ExpH1SumExpH2, typename Pack1, typename Pack2>
struct PackProductCase;

// Case where H1's base unambiguously comes before H2's base.
template <typename ExpSum,
          template <typename...>
          class P,
          typename H1,
          typename... T1,
          typename H2,
          typename... T2>
struct PackProductCase<1, ExpSum, P<H1, T1...>, P<H2, T2...>>
    : stdx::type_identity<Prepend<typename PackProductImpl<P, P<T1...>, P<H2, T2...>>::type, H1>> {
};

// Case where H2's base unambiguously comes before H1's base.
template <typename ExpSum,
          template <typename...>
          class P,
          typename H1,
          typename... T1,
          typename H2,
          typename... T2>
struct PackProductCase<-1, ExpSum, P<H1, T1...>, P<H2, T2...>>
    : stdx::type_identity<Prepend<typename PackProductImpl<P, P<H1, T1...>, P<T2...>>::type, H2>> {
};

//
// Cases below are where the bases have the same _position_.  Assume they really _are_ the same
// (because `InOrderFor` will verify this if it uses `LexicographicTotalOrdering`), and add the
// exponents.
//

// Case where the exponents add to a nonzero value, so combine the terms.
template <typename ExpSum,
          template <typename...>
          class P,
          typename H1,
          typename... T1,
          typename H2,
          typename... T2>
struct PackProductCase<0, ExpSum, P<H1, T1...>, P<H2, T2...>>
    : stdx::type_identity<Prepend<typename PackProductImpl<P, P<T1...>, P<T2...>>::type,
                                  ComputeRationalPower<Base<H1>, Exp<H1>, Exp<H2>>>> {};

// Case where the exponents add to zero, so omit the term.
template <template <class...> class P, typename H1, typename... T1, typename H2, typename... T2>
struct PackProductCase<0, std::ratio<0>, P<H1, T1...>, P<H2, T2...>>
    : PackProductImpl<P, P<T1...>, P<T2...>> {};
}  // namespace auimpl

// Finally, implement the non-trivial 2-ary recursive case, by just calling the right helper.
template <template <class...> class P, typename H1, typename... T1, typename H2, typename... T2>
struct PackProductImpl<P, P<H1, T1...>, P<H2, T2...>>
    : auimpl::PackProductCase<(InOrderFor<P, Base<H1>, Base<H2>>::value -
                               InOrderFor<P, Base<H2>, Base<H1>>::value),
                              std::ratio_add<Exp<H1>, Exp<H2>>,
                              P<H1, T1...>,
                              P<H2, T2...>> {};

// N-ary case, N > 2: recurse.
template <template <class...> class P,
          typename... T1s,
          typename... T2s,
          typename... T3s,
          typename... Ps>
struct PackProductImpl<P, P<T1s...>, P<T2s...>, P<T3s...>, Ps...>
    : PackProductImpl<P, P<T1s...>, PackProduct<P, P<T2s...>, P<T3s...>, Ps...>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `PackPower` implementation.

namespace auimpl {
template <typename T, typename E>
using MultiplyExpFor = std::ratio_multiply<Exp<T>, E>;
}

template <template <class...> class P, typename... Ts, typename E>
struct PackPowerImpl<P, P<Ts...>, E>
    : std::conditional<(E::num == 0),
                       P<>,
                       P<RatioPow<Base<Ts>,
                                  auimpl::MultiplyExpFor<Ts, E>::num,
                                  auimpl::MultiplyExpFor<Ts, E>::den>...>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `IsValidPack` implementation.

namespace auimpl {
template <template <class...> class Pack, typename T>
struct IsPackOf : std::false_type {};

template <template <class...> class Pack, typename... Ts>
struct IsPackOf<Pack, Pack<Ts...>> : std::true_type {};
}  // namespace auimpl

template <template <class...> class Pack, typename T>
struct IsValidPack : stdx::conjunction<auimpl::IsPackOf<Pack, T>,
                                       AreBasesInOrder<Pack, T>,
                                       AreAllPowersNonzero<Pack, T>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AreElementsInOrder` implementation.

template <template <class...> class Pack>
struct AreElementsInOrder<Pack, Pack<>> : std::true_type {};

template <template <class...> class Pack, typename T>
struct AreElementsInOrder<Pack, Pack<T>> : std::true_type {};

template <template <class...> class Pack, typename T1, typename T2, typename... Ts>
struct AreElementsInOrder<Pack, Pack<T1, T2, Ts...>>
    : stdx::conjunction<InOrderFor<Pack, T1, T2>, AreElementsInOrder<Pack, Pack<T2, Ts...>>> {};

namespace auimpl {

constexpr bool all_true() { return true; }

template <typename... Predicates>
constexpr bool all_true(Predicates &&...values) {
    // The reason we bother to make an array is so that we can iterate over it.
    const bool value_array[] = {values...};

    for (auto i = 0u; i < sizeof...(Predicates); ++i) {
        if (!value_array[i]) {
            return false;
        }
    }

    return true;
}
}  // namespace auimpl

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AreBasesInOrder` implementation.

template <template <class...> class Pack, typename... Ts>
struct AreBasesInOrder<Pack, Pack<Ts...>> : AreElementsInOrder<Pack, Pack<Base<Ts>...>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AreAllPowersNonzero` implementation.

template <template <class...> class Pack, typename... Ts>
struct AreAllPowersNonzero<Pack, Pack<Ts...>>
    : stdx::bool_constant<auimpl::all_true((Exp<Ts>::num != 0)...)> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `SimplifyBasePowers` implementation.

namespace auimpl {
// To simplify an individual base power, by default, do nothing.
template <typename T>
struct SimplifyBasePowerImpl : stdx::type_identity<T> {};
template <typename T>
using SimplifyBasePower = typename SimplifyBasePowerImpl<T>::type;

// To simplify an integer power of a base, give the base alone if the exponent is 1; otherwise, do
// nothing.
template <typename B, std::intmax_t N>
struct SimplifyBasePowerImpl<Pow<B, N>> : std::conditional<(N == 1), B, Pow<B, N>> {};

// To simplify a rational power of a base, simplify the integer power if the exponent is an integer
// (i.e., if its denominator is 1); else, do nothing.
template <typename B, std::intmax_t N, std::intmax_t D>
struct SimplifyBasePowerImpl<RatioPow<B, N, D>>
    : std::conditional<(D == 1), SimplifyBasePower<Pow<B, N>>, RatioPow<B, N, D>> {};

// To simplify the base powers in a pack, give the pack with each base power simplified.
template <template <class...> class Pack, typename... BPs>
struct SimplifyBasePowersImpl<Pack<BPs...>> : stdx::type_identity<Pack<SimplifyBasePower<BPs>...>> {
};
}  // namespace auimpl

////////////////////////////////////////////////////////////////////////////////////////////////////
// `NumeratorPart` and `DenominatorPart` implementation.

namespace auimpl {
template <typename BP>
struct IsInNumerator : stdx::bool_constant<(Exp<BP>::num > 0)> {};

template <typename BP>
struct IsInDenominator : stdx::bool_constant<(Exp<BP>::num < 0)> {};

// A generic helper for both numerator and denominator.
template <template <class> class Pred, typename T>
struct PullOutMatchingPowers;

// Base case: empty pack.
template <template <class> class Pred, template <class...> class Pack>
struct PullOutMatchingPowers<Pred, Pack<>> : stdx::type_identity<Pack<>> {};

// Recursive case: non-empty pack.
template <template <class> class Pred, template <class...> class Pack, typename H, typename... Ts>
struct PullOutMatchingPowers<Pred, Pack<H, Ts...>>
    : std::conditional<(Pred<H>::value),
                       auimpl::Prepend<typename PullOutMatchingPowers<Pred, Pack<Ts...>>::type, H>,
                       typename PullOutMatchingPowers<Pred, Pack<Ts...>>::type> {};

template <typename T>
struct NumeratorPartImpl : PullOutMatchingPowers<IsInNumerator, T> {};

template <template <class...> class Pack, typename... Ts>
struct DenominatorPartImpl<Pack<Ts...>>
    : stdx::type_identity<
          PackInverse<Pack, typename PullOutMatchingPowers<IsInDenominator, Pack<Ts...>>::type>> {};

}  // namespace auimpl

}  // namespace au


namespace au {

template <typename... BPs>
struct Dimension {
    // Having separate `static_assert` instances for the individual conditions produces more
    // readable errors if we fail.
    static_assert(AreAllPowersNonzero<Dimension, Dimension<BPs...>>::value,
                  "All powers must be nonzero");
    static_assert(AreBasesInOrder<Dimension, Dimension<BPs...>>::value,
                  "Bases must be listed in ascending order");

    // We also want to use the "full" validity check.  This should be equivalent to the above
    // conditions, but if we add more conditions later, we want them to get picked up here
    // automatically.
    static_assert(IsValidPack<Dimension, Dimension<BPs...>>::value, "Ill-formed Dimension");
};

// Define readable operations for product, quotient, power, inverse on Dimensions.
template <typename... BPs>
using DimProduct = PackProduct<Dimension, BPs...>;
template <typename... BPs>
using DimProductT [[deprecated("Use `DimProduct` instead (without the `T` suffix).")]] =
    DimProduct<BPs...>;
template <typename T, std::intmax_t ExpNum, std::intmax_t ExpDen = 1>
using DimPower = PackPower<Dimension, T, ExpNum, ExpDen>;
template <typename T, std::intmax_t ExpNum, std::intmax_t ExpDen = 1>
using DimPowerT [[deprecated("Use `DimPower` instead (without the `T` suffix).")]] =
    DimPower<T, ExpNum, ExpDen>;

template <typename T, typename U>
using DimQuotient = PackQuotient<Dimension, T, U>;
template <typename T, typename U>
using DimQuotientT [[deprecated("Use `DimQuotient` instead (without the `T` suffix).")]] =
    DimQuotient<T, U>;

template <typename T>
using DimInverse = PackInverse<Dimension, T>;
template <typename T>
using DimInverseT [[deprecated("Use `DimInverse` instead (without the `T` suffix).")]] =
    DimInverse<T>;

template <typename... BP1s, typename... BP2s>
constexpr auto operator*(Dimension<BP1s...>, Dimension<BP2s...>) {
    return DimProduct<Dimension<BP1s...>, Dimension<BP2s...>>{};
}

template <typename... BP1s, typename... BP2s>
constexpr auto operator/(Dimension<BP1s...>, Dimension<BP2s...>) {
    return DimQuotient<Dimension<BP1s...>, Dimension<BP2s...>>{};
}

// Roots and powers for Dimension instances.
template <std::intmax_t N, typename... BPs>
constexpr DimPower<Dimension<BPs...>, N> pow(Dimension<BPs...>) {
    return {};
}
template <std::intmax_t N, typename... BPs>
constexpr DimPower<Dimension<BPs...>, 1, N> root(Dimension<BPs...>) {
    return {};
}

template <typename... Dims>
struct CommonDimensionImpl;
template <typename... Dims>
using CommonDimension = typename CommonDimensionImpl<Dims...>::type;
template <typename... Dims>
using CommonDimensionT [[deprecated("Use `CommonDimension` instead (without the `T` suffix).")]] =
    CommonDimension<Dims...>;

template <typename... BaseDims>
struct CommonDimensionImpl<Dimension<BaseDims...>> : stdx::type_identity<Dimension<BaseDims...>> {};
template <typename Head, typename... Tail>
struct CommonDimensionImpl<Head, Tail...> : CommonDimensionImpl<Tail...> {
    static_assert(std::is_same<Head, CommonDimension<Tail...>>::value,
                  "Common dimension only defined when all dimensions are identical");
};

namespace base_dim {

template <int64_t I>
struct BaseDimension {
    static constexpr int64_t base_dim_index = I;
};
template <int64_t I>
constexpr int64_t BaseDimension<I>::base_dim_index;

template <typename T, typename U>
struct OrderByBaseDimIndex : stdx::bool_constant<(T::base_dim_index < U::base_dim_index)> {};

struct Length : BaseDimension<-99> {};
struct Mass : BaseDimension<-98> {};
struct Time : BaseDimension<-97> {};
struct Current : BaseDimension<-96> {};
struct Temperature : BaseDimension<-95> {};
struct Angle : BaseDimension<-94> {};
struct Information : BaseDimension<-93> {};
struct AmountOfSubstance : BaseDimension<-92> {};
struct LuminousIntensity : BaseDimension<-91> {};

}  // namespace base_dim

template <typename A, typename B>
struct InOrderFor<Dimension, A, B>
    : LexicographicTotalOrdering<A, B, base_dim::OrderByBaseDimIndex> {};

// The types we want to expose to the rest of the library internals are the full-fledged Dimensions,
// not the Base Dimensions, because Dimensions are easier to work with (we can take products,
// quotients, powers, etc.).
using Length = Dimension<base_dim::Length>;
using Mass = Dimension<base_dim::Mass>;
using Time = Dimension<base_dim::Time>;
using Current = Dimension<base_dim::Current>;
using Temperature = Dimension<base_dim::Temperature>;
using Angle = Dimension<base_dim::Angle>;
using Information = Dimension<base_dim::Information>;
using AmountOfSubstance = Dimension<base_dim::AmountOfSubstance>;
using LuminousIntensity = Dimension<base_dim::LuminousIntensity>;

}  // namespace au



namespace au {
namespace stdx {

// Source: adapted from (https://en.cppreference.com/w/cpp/utility/functional/identity)
struct identity {
    template <class T>
    AU_DEVICE_FUNC constexpr T &&operator()(T &&t) const noexcept {
        return std::forward<T>(t);
    }
};

}  // namespace stdx
}  // namespace au

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
#include <compare>
#endif


// This file provides alternatives to certain standard library function objects for comparison and
// arithmetic: `std::less<void>`, `std::plus<void>`, etc.
//
// These are _not_ intended as _fully general_ replacements.  They are _only_ intended for certain
// specific use cases in this library.  External user code should not use these utilities: their
// contract is subject to change at any time to suit the needs of Au.
//
// The biggest change is that these function objects produce mathematically correct results when
// comparing built-in integral types with mixed signedness.  As a concrete example: in the C++
// language, `-1 < 1u` is `false`, because the common type of the input types is `unsigned int`, and
// the `int` input `-1` gets converted to a (very large) `unsigned int` value.  However, using these
// types, `Lt{}(-1, 1u)` will correctly return `true`!
//
// There were two initial motivations to roll our own versions instead of just using the ones from
// the standard library (as we had done earlier).  First, the `<functional>` header is moderately
// expensive to include---using these alternatives could save 100 ms or more on every file.  Second,
// certain compilers (such as the Green Hills compiler) struggle with the trailing return types in,
// say, `std::less<void>::operator()`, but work correctly with our alternatives.

namespace au {
namespace auimpl {

// These tag types act as a kind of "compile time enum".
struct CompareBuiltInIntegers {};
struct DefaultComparison {};

// `ComparisonCategory<T, U>` acts like a function which takes two _types_, and returns the correct
// instance of the above "compile time enum".
template <typename T, typename U>
using ComparisonCategory =
    std::conditional_t<stdx::conjunction<std::is_integral<T>, std::is_integral<U>>::value,
                       CompareBuiltInIntegers,
                       DefaultComparison>;

//
// Comparison operators.
//

struct Equal {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool operator()(const T &a, const U &b) const {
        return op_impl(ComparisonCategory<T, U>{}, a, b);
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(DefaultComparison, const T &a, const U &b) const {
        return a == b;
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(CompareBuiltInIntegers, const T &a, const U &b) const {
        return stdx::cmp_equal(a, b);
    }
};
constexpr auto equal = Equal{};

struct NotEqual {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool operator()(const T &a, const U &b) const {
        return op_impl(ComparisonCategory<T, U>{}, a, b);
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(DefaultComparison, const T &a, const U &b) const {
        return a != b;
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(CompareBuiltInIntegers, const T &a, const U &b) const {
        return stdx::cmp_not_equal(a, b);
    }
};
constexpr auto not_equal = NotEqual{};

struct Greater {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool operator()(const T &a, const U &b) const {
        return op_impl(ComparisonCategory<T, U>{}, a, b);
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(DefaultComparison, const T &a, const U &b) const {
        return a > b;
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(CompareBuiltInIntegers, const T &a, const U &b) const {
        return stdx::cmp_greater(a, b);
    }
};
constexpr auto greater = Greater{};

struct Less {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool operator()(const T &a, const U &b) const {
        return op_impl(ComparisonCategory<T, U>{}, a, b);
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(DefaultComparison, const T &a, const U &b) const {
        return a < b;
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(CompareBuiltInIntegers, const T &a, const U &b) const {
        return stdx::cmp_less(a, b);
    }
};
constexpr auto less = Less{};

struct GreaterEqual {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool operator()(const T &a, const U &b) const {
        return op_impl(ComparisonCategory<T, U>{}, a, b);
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(DefaultComparison, const T &a, const U &b) const {
        return a >= b;
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(CompareBuiltInIntegers, const T &a, const U &b) const {
        return stdx::cmp_greater_equal(a, b);
    }
};
constexpr auto greater_equal = GreaterEqual{};

struct LessEqual {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool operator()(const T &a, const U &b) const {
        return op_impl(ComparisonCategory<T, U>{}, a, b);
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(DefaultComparison, const T &a, const U &b) const {
        return a <= b;
    }

    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr bool op_impl(CompareBuiltInIntegers, const T &a, const U &b) const {
        return stdx::cmp_less_equal(a, b);
    }
};
constexpr auto less_equal = LessEqual{};

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
struct ThreeWayCompare {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr auto operator()(const T &a, const U &b) const {
        // Note that we do not need special treatment for the case where `T` and `U` are both
        // integral types, because the C++ language already prohibits narrowing conversions (such as
        // `int` to `uint`) for `operator<=>`.  We can rely on this implicit warning to induce users
        // to fix their code.
        return a <=> b;
    }
};
constexpr auto three_way_compare = ThreeWayCompare{};
#endif

//
// Arithmetic operators.
//

struct Plus {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr auto operator()(const T &a, const U &b) const {
        return a + b;
    }
};
constexpr auto plus = Plus{};

struct Minus {
    template <typename T, typename U>
    AU_DEVICE_FUNC constexpr auto operator()(const T &a, const U &b) const {
        return a - b;
    }
};
constexpr auto minus = Minus{};

}  // namespace auimpl
}  // namespace au


#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
#include <compare>
#endif


namespace au {

// A type representing a quantity of "zero" in any units.
//
// Zero is special: it's the only number that we can meaningfully compare or assign to a Quantity of
// _any_ dimension.  Giving it a special type (and a predefined constant of that type, `ZERO`,
// defined below) lets our code be both concise and readable.
//
// For example, we can zero-initialize any arbitrary Quantity, even if it doesn't have a
// user-defined literal, and even if it's in a header file so we couldn't use the literals anyway:
//
//   struct PathPoint {
//       QuantityD<RadiansPerMeter> curvature = ZERO;
//   };
struct Zero {
    // Implicit conversion to arithmetic types.
    template <typename T, typename Enable = std::enable_if_t<std::is_arithmetic<T>::value>>
    AU_DEVICE_FUNC constexpr operator T() const {
        return 0;
    }

    // Implicit conversion to chrono durations.
    template <typename Rep, typename Period>
    AU_DEVICE_FUNC constexpr operator std::chrono::duration<Rep, Period>() const {
        return std::chrono::duration<Rep, Period>{0};
    }
};

// A value of Zero.
//
// This exists purely for convenience, so people don't have to call the initializer.  i.e., it lets
// us write `ZERO` instead of `Zero{}`.
AU_DEVICE_VAR constexpr auto ZERO = Zero{};

// Negation of Zero is Zero.
inline AU_DEVICE_FUNC constexpr Zero operator-(Zero) { return ZERO; }

// Addition, subtraction, and comparison of Zero are well defined.
inline AU_DEVICE_FUNC constexpr Zero operator+(Zero, Zero) { return ZERO; }
inline AU_DEVICE_FUNC constexpr Zero operator-(Zero, Zero) { return ZERO; }
inline AU_DEVICE_FUNC constexpr bool operator==(Zero, Zero) { return true; }
inline AU_DEVICE_FUNC constexpr bool operator>=(Zero, Zero) { return true; }
inline AU_DEVICE_FUNC constexpr bool operator<=(Zero, Zero) { return true; }
inline AU_DEVICE_FUNC constexpr bool operator!=(Zero, Zero) { return false; }
inline AU_DEVICE_FUNC constexpr bool operator>(Zero, Zero) { return false; }
inline AU_DEVICE_FUNC constexpr bool operator<(Zero, Zero) { return false; }

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
inline AU_DEVICE_FUNC constexpr auto operator<=>(Zero, Zero) { return 0 <=> 0; }
#endif

// Implementation helper for "a type where value() returns 0".
template <typename T>
struct ValueOfZero {
    static AU_DEVICE_FUNC constexpr T value() { return ZERO; }
};

}  // namespace au



namespace au {
namespace auimpl {

// Check whether a number is prime.
constexpr bool is_prime(std::uintmax_t n) {
    static_assert(sizeof(std::uintmax_t) <= sizeof(std::uint64_t),
                  "Baillie-PSW only strictly guaranteed for 64-bit numbers");

    return baillie_psw(n) == PrimeResult::kProbablyPrime;
}

// Compute the next step for Pollard's rho algorithm factoring `n`, with parameter `t`.
constexpr std::uintmax_t x_squared_plus_t_mod_n(std::uintmax_t x,
                                                std::uintmax_t t,
                                                std::uintmax_t n) {
    return add_mod(mul_mod(x, x, n), t, n);
}

constexpr std::uintmax_t absolute_diff(std::uintmax_t a, std::uintmax_t b) {
    return a > b ? a - b : b - a;
}

// A single attempt at Pollard's rho, using Brent's cycle detection method, with the polynomial
// `x^2 + t`.  Returns a nontrivial factor of `n` on success, or `n` itself if this particular
// parameterization fails to find one (in which case the caller should retry with a different `t`).
//
// To keep the number of (relatively expensive) `gcd` calls small, we accumulate the product of the
// position differences modulo `n` across a batch of steps, and take only a single `gcd` per batch.
// This is the standard batched form of Brent's algorithm; it trades many `gcd` calls for many
// (much cheaper) `mul_mod` calls, which is what makes it tractable at compile time.  See
// <https://github.com/aurora-opensource/au/issues/328>.
//
// Precondition: `n` is known to be composite.
constexpr std::uintmax_t pollard_rho_attempt(std::uintmax_t n, std::uintmax_t t) {
    constexpr std::uintmax_t batch_size = 128u;

    std::uintmax_t anchor = 2u;
    std::uintmax_t cursor = 2u;
    std::uintmax_t batch_start = 2u;
    std::uintmax_t diff_product = 1u;
    std::uintmax_t factor = 1u;
    std::uintmax_t segment_length = 1u;

    do {
        anchor = cursor;
        for (std::uintmax_t i = 0u; i < segment_length; ++i) {
            cursor = x_squared_plus_t_mod_n(cursor, t, n);
        }

        std::uintmax_t offset_in_segment = 0u;
        while (offset_in_segment < segment_length && factor == 1u) {
            batch_start = cursor;
            const std::uintmax_t remaining = segment_length - offset_in_segment;
            const std::uintmax_t steps = (batch_size < remaining) ? batch_size : remaining;
            for (std::uintmax_t i = 0u; i < steps; ++i) {
                cursor = x_squared_plus_t_mod_n(cursor, t, n);
                diff_product = mul_mod(diff_product, absolute_diff(anchor, cursor), n);
            }
            factor = gcd(diff_product, n);
            offset_in_segment += batch_size;
        }

        segment_length *= 2u;
    } while (factor == 1u);

    // If the batched product happened to accumulate _all_ of `n`'s factors at once (`factor == n`),
    // the batch hid the real factor.  Recover it by walking the same steps one at a time, taking a
    // `gcd` after each, until we isolate a single nontrivial factor.
    if (factor == n) {
        factor = 1u;
        do {
            batch_start = x_squared_plus_t_mod_n(batch_start, t, n);
            factor = gcd(absolute_diff(anchor, batch_start), n);
        } while (factor == 1u);
    }

    return factor;
}

// Pollard's rho algorithm, using Brent's cycle detection method.
//
// Precondition: `n` is known to be composite.
constexpr std::uintmax_t find_pollard_rho_factor(std::uintmax_t n) {
    // The outer loop tries separate _parameterizations_ of Pollard's rho.  We try a finite number
    // of them just to guarantee that we terminate.  But in practice, the vast overwhelming majority
    // will succeed on the first iteration, and we don't expect that any will _ever_ come anywhere
    // _near_ to hitting this limit.
    for (std::uintmax_t t = 1u; t < n / 2u; ++t) {
        const std::uintmax_t factor = pollard_rho_attempt(n, t);
        if (factor != n) {
            return factor;
        }
    }
    // Failure case: we think this should be unreachable (in practice) with any composite `n`.
    return n;
}

template <typename T = void>
struct FirstPrimesImpl {
    static constexpr std::array<uint16_t, 100u> values = {
        2,   3,   5,   7,   11,  13,  17,  19,  23,  29,  31,  37,  41,  43,  47,  53,  59,
        61,  67,  71,  73,  79,  83,  89,  97,  101, 103, 107, 109, 113, 127, 131, 137, 139,
        149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233,
        239, 241, 251, 257, 263, 269, 271, 277, 281, 283, 293, 307, 311, 313, 317, 331, 337,
        347, 349, 353, 359, 367, 373, 379, 383, 389, 397, 401, 409, 419, 421, 431, 433, 439,
        443, 449, 457, 461, 463, 467, 479, 487, 491, 499, 503, 509, 521, 523, 541};
};
template <typename T>
constexpr std::array<uint16_t, 100u> FirstPrimesImpl<T>::values;
using FirstPrimes = FirstPrimesImpl<>;

// Find the smallest factor which divides n.
//
// Undefined unless (n > 1).
constexpr std::uintmax_t find_prime_factor(std::uintmax_t n) {
    // First, do trial division against the first N primes.
    //
    // Note that range-for isn't supported until C++17, so we need to use an index.
    for (auto i = 0u; i < FirstPrimes::values.size(); ++i) {
        const std::uintmax_t p = FirstPrimes::values[i];

        if (n % p == 0u) {
            return p;
        }

        if (p * p > n) {
            return n;
        }
    }

    // If we got this far, and haven't found a factor nor terminated, do a fast primality check.
    if (is_prime(n)) {
        return n;
    }

    auto factor = find_pollard_rho_factor(n);
    while (!is_prime(factor)) {
        factor = find_pollard_rho_factor(factor);
    }
    return factor;
}

// Find the largest power of `factor` which divides `n`.
//
// Undefined unless n > 0, and factor > 1.
constexpr std::uintmax_t multiplicity(std::uintmax_t factor, std::uintmax_t n) {
    std::uintmax_t m = 0u;
    while (n % factor == 0u) {
        ++m;
        n /= factor;
    }
    return m;
}

template <typename T>
constexpr T square(T n) {
    return n * n;
}

// Raise a base to an integer power.
//
// Undefined behavior if base^exp overflows T.
template <typename T>
constexpr T int_pow(T base, std::uintmax_t exp) {
    if (exp == 0u) {
        return T{1};
    }

    if (exp % 2u == 1u) {
        return base * int_pow(base, exp - 1u);
    }

    return square(int_pow(base, exp / 2u));
}

}  // namespace auimpl
}  // namespace au


#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
#include <compare>
#endif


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


namespace au {

// A "unit" is any type which has:
// - a member typedef `Dim`, which is a valid Dimension; and,
// - a member typedef `Mag`, which is a valid Magnitude.
//
// These can be accessed by traits `auimpl::DimT` and `auimpl::MagT`, respectively.  The `auimpl`
// namespace is meant to discourage _end users_ from accessing these concepts directly.  For
// example, we don't want end users to ask _which dimension_ a Unit has.  We'd rather they ask
// whether it is the _same_ as some other unit.  (It's also meaningful to ask whether it is
// dimensionless.)  And we certainly don't want end users to try to reason about "the magnitude" of
// a Unit, since this is totally meaningless; rather, we want them to ask about the _relative_
// magnitude with another unit of _the same dimension_.

// A UnitImpl is one easy way (although not the only way) to make a "Unit".
template <typename D, typename M = Magnitude<>>
struct UnitImpl {
    using Dim = D;
    using Mag = M;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Printable labels for units.

// A printable label to indicate the unit for human readers.
//
// To name a unit explicitly, specialize this class template for the unit's type.  For any unit not
// manually labeled, we provide a default label so that this template is always defined.
//
// Valid ways to define the label include a C-style const char array, or a StringConstant<N>.
template <typename Unit>
struct UnitLabel;

// A sizeof()-compatible API to get the label for a unit.
template <typename Unit>
constexpr const auto &unit_label(Unit = Unit{});

// Default label for a unit which hasn't been manually labeled yet.
//
// The dummy template parameter exists to enable `au` to be a header-only library.
template <typename T = void>
struct DefaultUnitLabel {
    static constexpr const char value[17] = "[UNLABELED UNIT]";
};
template <typename T>
constexpr const char DefaultUnitLabel<T>::value[17];

namespace auimpl {
// To preserve support for C++14, we need to _name the type_ of the member variable.  However, the
// `StringConstant` template produces a different type for every length, and that length depends on
// _both_ the prefix _and_ the unit label.
//
// To minimize friction as much as possible, we create this alias, which computes the type we need
// for a given unit and prefix-length.
//
// While clunky, this approach is at least robust against errors.  If the user supplies the wrong
// prefix length, it will fail to compile, because there is no assignment operator between
// `StringConstant` instances of different lengths.
//
// We compute the concatenated length in a separate trait, rather than directly in the alias, to
// avoid an internal compiler error on older MSVC versions (see #829).
template <typename... Us>
struct ConcatenatedLabelLength {
    static constexpr std::size_t value = concatenate(unit_label<Us>()...).size();
};
template <typename... Us>
constexpr std::size_t ConcatenatedLabelLength<Us...>::value;

template <std::size_t ExtensionStrlen, typename... Us>
using ExtendedLabel = StringConstant<ConcatenatedLabelLength<Us...>::value + ExtensionStrlen>;
}  // namespace auimpl

////////////////////////////////////////////////////////////////////////////////////////////////////
// Type traits.

// Type trait to detect whether a type fulfills our definition of a "Unit".
template <typename T>
struct IsUnit : stdx::conjunction<IsValidPack<Dimension, auimpl::DimT<T>>,
                                  IsValidPack<Magnitude, auimpl::MagT<T>>> {};

// Type trait to detect whether two Units have the same Dimension.
template <typename... Us>
struct HasSameDimension;

// Type trait to detect whether two Units are quantity-equivalent.
//
// In this library, Units are "quantity-equivalent" exactly when they have the same Dimension and
// Magnitude.  Quantity instances whose Units are quantity-equivalent can be freely interconverted
// with each other.
template <typename U1, typename U2>
struct AreUnitsQuantityEquivalent;

// Type trait to detect whether two Units are point-equivalent.
//
// In this library, Units are "point-equivalent" exactly when they are quantity-equivalent (see
// above), _and_ they have the same origin.  QuantityPoint instances whose Units are
// point-equivalent can be freely interconverted with each other.
template <typename U1, typename U2>
struct AreUnitsPointEquivalent;

// Type trait to detect whether U is a Unit which is dimensionless.
template <typename U>
struct IsDimensionless : std::is_same<auimpl::DimT<U>, Dimension<>> {};

// Type trait to detect whether a Unit is "quantity-equivalent" to "the unitless unit".
//
// The "unitless unit" is a dimensionless unit of Magnitude 1 (as opposed to, say, other
// dimensionless units such as Percent).
template <typename U>
struct IsUnitlessUnit
    : stdx::conjunction<IsDimensionless<U>, std::is_same<auimpl::MagT<U>, Magnitude<>>> {};

// A Magnitude representing the ratio of two same-dimensioned units.
//
// Useful in doing unit conversions.
template <typename U1, typename U2>
struct UnitRatioImpl : stdx::type_identity<MagQuotient<auimpl::MagT<U1>, auimpl::MagT<U2>>> {
    static_assert(HasSameDimension<U1, U2>::value,
                  "Can only compute ratio of same-dimension units");
};
template <typename U1, typename U2>
using UnitRatio = typename UnitRatioImpl<U1, U2>::type;
template <typename U1, typename U2>
using UnitRatioT [[deprecated("Use `UnitRatio` instead (without the `T` suffix).")]] =
    UnitRatio<U1, U2>;

// The sign of a unit: almost always `mag<1>()`, but `-mag<1>()` for "negative" units.
template <typename U>
using UnitSign = Sign<auimpl::MagT<U>>;

template <typename U>
struct AssociatedUnitImpl : stdx::type_identity<U> {};
template <typename U>
using AssociatedUnit = typename AssociatedUnitImpl<U>::type;
template <typename U>
using AssociatedUnitT [[deprecated("Use `AssociatedUnit` instead (without the `T` suffix).")]] =
    AssociatedUnit<U>;

template <typename U>
struct AssociatedUnitForPointsImpl : stdx::type_identity<U> {};
template <typename U>
using AssociatedUnitForPoints = typename AssociatedUnitForPointsImpl<U>::type;
template <typename U>
using AssociatedUnitForPointsT
    [[deprecated("Use `AssociatedUnitForPoints` instead (without the `T` suffix).")]] =
        AssociatedUnitForPoints<U>;

template <template <class, class> class QType, typename U>
struct AppropriateAssociatedUnitImpl;
template <template <class, class> class QType, typename U>
using AppropriateAssociatedUnit = typename AppropriateAssociatedUnitImpl<QType, U>::type;

// `CommonUnit`: the largest unit that evenly divides all input units.
//
// A specialization will only exist if all input types are units.
//
// If the inputs are units, but their Dimensions aren't all identical, then the request is
// ill-formed and we will produce a hard error.
//
// It may happen that the input units have the same Dimension, but there is no unit which evenly
// divides them (because some pair of input units has an irrational quotient).  In this case, there
// is no uniquely defined answer, but the program should still produce _some_ answer.  We guarantee
// that the result is associative, and symmetric under any reordering of the input units.  The
// specific implementation choice will be driven by convenience and simplicity.
template <typename... Us>
struct ComputeCommonUnit;
template <typename... Us>
using CommonUnit = typename ComputeCommonUnit<Us...>::type;
template <typename... Us>
using CommonUnitT [[deprecated("Use `CommonUnit` instead (without the `T` suffix).")]] =
    CommonUnit<Us...>;

// `CommonPointUnit`: the largest-magnitude, highest-origin unit which is "common" to the units of
// a collection of `QuantityPoint` instances.
//
// The key goal to keep in mind is that for a `QuantityPoint` of any unit `U` in `Us...`, converting
// its value to the common point-unit should involve only:
//
//   - multiplication by a _positive integer_
//   - addition of a _non-negative integer_
//
// This helps us support the widest range of Rep types (in particular, unsigned integers).
//
// As with `CommonUnit`, this isn't always possible: in particular, we can't do this for units with
// irrational relative magnitudes or origin displacements.  However, we still provide _some_ answer,
// which is consistent with the above policy whenever it's achievable, and produces reasonable
// results in all other cases.
//
// A specialization will only exist if the inputs are all units, and will exist but produce a hard
// error if any two input units have different Dimensions.  We also strive to keep the result
// associative, and symmetric under interchange of any inputs.
template <typename... Us>
struct ComputeCommonPointUnit;
template <typename... Us>
using CommonPointUnit = typename ComputeCommonPointUnit<Us...>::type;
template <typename... Us>
using CommonPointUnitT [[deprecated("Use `CommonPointUnit` instead (without the `T` suffix).")]] =
    CommonPointUnit<Us...>;

template <template <class, class> class QType, typename... Us>
struct AppropriateCommonUnitImpl;
template <template <class, class> class QType, typename... Us>
using AppropriateCommonUnit = typename AppropriateCommonUnitImpl<QType, Us...>::type;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Type traits (instance-based interface).

// `is_unit(T)`: check whether this value is an instance of some Unit type.
template <typename T>
constexpr bool is_unit(T) {
    return IsUnit<T>::value;
}

// `fits_in_unit_slot(T)`: check whether this value is valid for a unit slot.
template <typename T>
constexpr bool fits_in_unit_slot(T) {
    return IsUnit<AssociatedUnit<T>>::value;
}

// Check whether the units associated with these objects have the same Dimension.
template <typename... Us>
constexpr bool has_same_dimension(Us...) {
    return HasSameDimension<AssociatedUnit<Us>...>::value;
}

// Check whether two Unit types are exactly quantity-equivalent.
template <typename U1, typename U2>
constexpr bool are_units_quantity_equivalent(U1, U2) {
    return AreUnitsQuantityEquivalent<AssociatedUnit<U1>, AssociatedUnit<U2>>::value;
}

// Check whether two Unit types are exactly point-equivalent.
template <typename U1, typename U2>
constexpr bool are_units_point_equivalent(U1, U2) {
    return AreUnitsPointEquivalent<AssociatedUnit<U1>, AssociatedUnit<U2>>::value;
}

// Check whether this value is an instance of a dimensionless Unit.
template <typename U>
constexpr bool is_dimensionless(U) {
    return IsDimensionless<AssociatedUnit<U>>::value;
}

// Type trait to detect whether a Unit is "the unitless unit".
template <typename U>
constexpr bool is_unitless_unit(U) {
    return IsUnitlessUnit<AssociatedUnit<U>>::value;
}

// A Magnitude representing the ratio of two same-dimensioned units.
//
// Useful in doing unit conversions.
template <typename U1, typename U2>
constexpr UnitRatio<AssociatedUnit<U1>, AssociatedUnit<U2>> unit_ratio(U1, U2) {
    return {};
}

// Type trait for the sign of a Unit (represented as a Magnitude).
template <typename U>
constexpr UnitSign<AssociatedUnit<U>> unit_sign(U) {
    return {};
}

template <typename U>
constexpr auto associated_unit(U) {
    return AssociatedUnit<U>{};
}

template <typename U>
constexpr auto associated_unit_for_points(U) {
    return AssociatedUnitForPoints<U>{};
}

template <typename... Us>
constexpr auto common_unit(Us...) {
    return CommonUnit<AssociatedUnit<Us>...>{};
}

template <typename... Us>
constexpr auto common_point_unit(Us...) {
    return CommonPointUnit<AssociatedUnitForPoints<Us>...>{};
}

template <template <class> class Utility, typename... Us>
constexpr auto make_common(Utility<Us>...) {
    return Utility<CommonUnit<AssociatedUnit<Us>...>>{};
}

template <template <class> class Utility, typename... Us>
constexpr auto make_common_point(Utility<Us>...) {
    return Utility<CommonPointUnit<AssociatedUnitForPoints<Us>...>>{};
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Unit arithmetic traits: products, powers, and derived operations.

// A Unit, scaled by some factor.
//
// Retains all of the member variables and typedefs of the existing Unit, except that the
// `auimpl::MagT` trait is appropriately scaled, and the unit label is erased.
//
// NOTE: This strategy will lead to long chains of inherited types when we scale a unit multiple
// times (say, going from Meters -> Centi<Meters> -> Inches -> Feet -> Miles).  What's more, each
// element in this chain yields _two_ types: one for the named opaque typedef (e.g., `Feet`), and
// one for the anonymous scaled unit (e.g., `Inches * mag<12>()`).  We explicitly assume that this
// will not cause any performance problems, because these should all be empty classes anyway.  If we
// find out we're mistaken, we'll need to revisit this idea.
template <typename Unit, typename ScaleFactor>
struct ScaledUnit;

template <typename Unit, typename ScaleFactor>
struct ComputeScaledUnitImpl : stdx::type_identity<ScaledUnit<Unit, ScaleFactor>> {};
template <typename Unit, typename ScaleFactor>
using ComputeScaledUnit = typename ComputeScaledUnitImpl<Unit, ScaleFactor>::type;
template <typename Unit, typename ScaleFactor, typename OldScaleFactor>
struct ComputeScaledUnitImpl<ScaledUnit<Unit, OldScaleFactor>, ScaleFactor>
    : ComputeScaledUnitImpl<Unit, MagProduct<OldScaleFactor, ScaleFactor>> {};
template <typename Unit>
struct ComputeScaledUnitImpl<Unit, Magnitude<>> : stdx::type_identity<Unit> {};
// Disambiguating specialization:
template <typename Unit, typename OldScaleFactor>
struct ComputeScaledUnitImpl<ScaledUnit<Unit, OldScaleFactor>, Magnitude<>>
    : stdx::type_identity<ScaledUnit<Unit, OldScaleFactor>> {};

template <typename Unit, typename ScaleFactor>
struct ScaledUnit : Unit {
    static_assert(IsValidPack<Magnitude, ScaleFactor>::value,
                  "Can only scale by a Magnitude<...> type");
    using Dim = auimpl::DimT<Unit>;
    using Mag = MagProduct<auimpl::MagT<Unit>, ScaleFactor>;
};

// Type template to hold the product of powers of Units.
template <typename... UnitPows>
struct UnitProductPack {
    using Dim = DimProduct<auimpl::DimT<UnitPows>...>;
    using Mag = MagProduct<auimpl::MagT<UnitPows>...>;
};

// Type template to hold a sum of Units (of the same dimension).
template <typename... Units>
struct UnitSumPack;
template <typename U, typename... Us>
struct UnitSumPack<U, Us...> {
    static_assert(HasSameDimension<U, Us...>::value, "All units in a sum must have same dimension");
    using Dim = auimpl::DimT<U>;
    using Mag = MagSum<auimpl::MagT<U>, auimpl::MagT<Us>...>;

    static_assert(!std::is_same<Mag, Zero>::value, "Improper zero-magnitude unit formed");
};

// Helper to make a canonicalized product of units.
//
// On the input side, we treat every input unit as a UnitProductPack.  Once we get our final result,
// we simplify it using `UnpackIfSolo`.  (The motivation is that we don't want to return, say,
// `UnitProductPack<Meters>`; we'd rather just return `Meters`.)
template <typename... UnitPows>
using UnitProduct =
    UnpackIfSolo<UnitProductPack,
                 PackProduct<UnitProductPack, AsPack<UnitProductPack, UnitPows>...>>;
template <typename... UnitPows>
using UnitProductT [[deprecated("Use `UnitProduct` instead (without the `T` suffix).")]] =
    UnitProduct<UnitPows...>;

// Raise a Unit to a (possibly rational) Power.
template <typename U, std::intmax_t ExpNum, std::intmax_t ExpDen = 1>
using UnitPower =
    UnpackIfSolo<UnitProductPack,
                 PackPower<UnitProductPack, AsPack<UnitProductPack, U>, ExpNum, ExpDen>>;
template <typename U, std::intmax_t ExpNum, std::intmax_t ExpDen = 1>
using UnitPowerT [[deprecated("Use `UnitPower` instead (without the `T` suffix).")]] =
    UnitPower<U, ExpNum, ExpDen>;

// Compute the inverse of a unit.
template <typename U>
using UnitInverse = UnitPower<U, -1>;
template <typename U>
using UnitInverseT [[deprecated("Use `UnitInverse` instead (without the `T` suffix).")]] =
    UnitInverse<U>;

// Compute the quotient of two units.
template <typename U1, typename U2>
using UnitQuotient = UnitProduct<U1, UnitInverse<U2>>;
template <typename U1, typename U2>
using UnitQuotientT [[deprecated("Use `UnitQuotient` instead (without the `T` suffix).")]] =
    UnitQuotient<U1, U2>;

template <typename... Us>
constexpr bool is_forward_declared_unit_valid(ForwardDeclareUnitProduct<Us...>) {
    return std::is_same<typename ForwardDeclareUnitProduct<Us...>::unit_type,
                        UnitProduct<Us...>>::value;
}

template <typename U, std::intmax_t ExpNum, std::intmax_t ExpDen>
constexpr bool is_forward_declared_unit_valid(ForwardDeclareUnitPow<U, ExpNum, ExpDen>) {
    return std::is_same<typename ForwardDeclareUnitPow<U, ExpNum, ExpDen>::unit_type,
                        UnitPower<U, ExpNum, ExpDen>>::value;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Unit arithmetic on _instances_ of Units and/or Magnitudes.

// Scale this Unit by multiplying by a Magnitude.
template <typename U, typename = std::enable_if_t<IsUnit<U>::value>, typename... BPs>
constexpr ComputeScaledUnit<U, Magnitude<BPs...>> operator*(U, Magnitude<BPs...>) {
    return {};
}

// Scale this Unit by dividing by a Magnitude.
template <typename U, typename = std::enable_if_t<IsUnit<U>::value>, typename... BPs>
constexpr ComputeScaledUnit<U, MagInverse<Magnitude<BPs...>>> operator/(U, Magnitude<BPs...>) {
    return {};
}

// Scale this Unit by multiplying by a Magnitude on the left.
template <typename U, typename = std::enable_if_t<IsUnit<U>::value>, typename... BPs>
constexpr ComputeScaledUnit<U, Magnitude<BPs...>> operator*(Magnitude<BPs...>, U) {
    return {};
}

// Divide a Magnitude by this Unit.
template <typename U, typename = std::enable_if_t<IsUnit<U>::value>, typename... BPs>
constexpr ComputeScaledUnit<UnitInverse<U>, Magnitude<BPs...>> operator/(Magnitude<BPs...>, U) {
    return {};
}

// Compute the product of two unit instances.
template <typename U1,
          typename U2,
          typename = std::enable_if_t<stdx::conjunction<IsUnit<U1>, IsUnit<U2>>::value>>
constexpr UnitProduct<U1, U2> operator*(U1, U2) {
    return {};
}

// Compute the quotient of two unit instances.
template <typename U1,
          typename U2,
          typename = std::enable_if_t<stdx::conjunction<IsUnit<U1>, IsUnit<U2>>::value>>
constexpr UnitQuotient<U1, U2> operator/(U1, U2) {
    return {};
}

// Raise a Unit to an integral power.
template <std::intmax_t Exp, typename U, typename = std::enable_if_t<IsUnit<U>::value>>
constexpr UnitPower<U, Exp> pow(U) {
    return {};
}

// Take the Root (of some integral degree) of a Unit.
template <std::intmax_t Deg, typename U, typename = std::enable_if_t<IsUnit<U>::value>>
constexpr UnitPower<U, 1, Deg> root(U) {
    return {};
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Miscellaneous interfaces.

// An instance which lets us refer to a unit by its singular name.
//
// To use this, whenever you define a new unit (e.g., `struct Meters`), follow it up with a line
// like the following:
//
//     constexpr auto meter = SingularNameFor<Meters>{};
//
// This is just to help us write grammatically natural code.  Examples:
//
//   - `torque.in(newton * meters)`
//                ^^^^^^
//   - `speed.as(miles / hour)`
//                       ^^^^
template <typename Unit>
struct SingularNameFor {

    // Multiplying `SingularNameFor` instances enables compound units such as:
    // `radians / (meter * second)`.
    template <typename OtherUnit>
    constexpr auto operator*(SingularNameFor<OtherUnit>) const {
        return SingularNameFor<UnitProduct<Unit, OtherUnit>>{};
    }

    // Scale by a Magnitude on the right, or divide by a Magnitude.
    template <typename... BPs>
    constexpr auto operator*(Magnitude<BPs...> m) const {
        return SingularNameFor<decltype(Unit{} * m)>{};
    }
    template <typename... BPs>
    constexpr auto operator/(Magnitude<BPs...> m) const {
        return SingularNameFor<decltype(Unit{} / m)>{};
    }
};

// Scale a `SingularNameFor` by a Magnitude on the left.
template <typename... BPs, typename Unit>
constexpr auto operator*(Magnitude<BPs...> m, SingularNameFor<Unit>) {
    return SingularNameFor<decltype(m * Unit{})>{};
}

// Divide a Magnitude by a `SingularNameFor`.
template <typename... BPs, typename Unit>
constexpr auto operator/(Magnitude<BPs...> m, SingularNameFor<Unit>) {
    return SingularNameFor<decltype(m / Unit{})>{};
}

// Support `SingularNameFor` in (quantity) unit slots.
template <typename U>
struct AssociatedUnitImpl<SingularNameFor<U>> : stdx::type_identity<U> {};

// Support `Magnitude` in (quantity) unit slots: it acts as a scaled version of the unitless unit.
template <typename... BPs>
struct AssociatedUnitImpl<Magnitude<BPs...>>
    : stdx::type_identity<ComputeScaledUnit<UnitProduct<>, Magnitude<BPs...>>> {};

template <int Exp, typename Unit>
constexpr auto pow(SingularNameFor<Unit>) {
    return SingularNameFor<UnitPower<Unit, Exp>>{};
}

//
// Specialize `UnitOrderTiebreaker<YourCustomUnit>` as below, but with a different constant, in
// order to reduce the chance of hitting "distinct input types compare equal" errors.
//
// Apply this only to the underlying unit, not to a prefixed, scaled, or exponentiated version of
// it.  If we can order two units, then we can also order those other versions of them.
//
template <typename U>
struct UnitOrderTiebreaker;

// Library-internal helper to check representability of ratio between two units in a numeric type.
//
// This will return `false` (rather than producing a compiler error) if the units don't have the
// same dimension.
namespace auimpl {
template <typename T, typename U1, typename U2>
struct IsUnitRatioRepresentableIn;
}  // namespace auimpl

////////////////////////////////////////////////////////////////////////////////////////////////////
// Implementation details below
////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////
// Origin displacement implementation.

namespace auimpl {

// `MakeShapeshifterFromOriginMemberImpl<OriginT, U>` converts the origin of unit `U` into a
// "shapeshifter" type (that is, `Zero` or a `Constant`), so that origins can be compared and
// subtracted exactly, at compile time.  `OriginT` must be `OriginType<U>`.  Each Au type which is
// valid for an origin member should specialize this template, and provide a member alias `type`
// for the resulting shapeshifter type.  (We can't do that here, because `:unit_of_measure` is lower
// in the dependency hierarchy than `:constant`.)
template <typename OriginT, typename U>
struct MakeShapeshifterFromOriginMemberImpl;

template <typename U>
using OriginMemberType = decltype(U::origin());

template <typename U>
using OriginType = stdx::experimental::detected_or_t<Zero, OriginMemberType, U>;

template <typename U>
struct OriginOfImpl : MakeShapeshifterFromOriginMemberImpl<OriginType<U>, U> {};
template <typename U>
using OriginOf = typename OriginOfImpl<U>::type;

}  // namespace auimpl

////////////////////////////////////////////////////////////////////////////////////////////////////
// `HasSameDimension` implementation.

template <typename U>
struct HasSameDimension<U> : std::true_type {};

template <typename U1, typename U2, typename... Us>
struct HasSameDimension<U1, U2, Us...>
    : stdx::conjunction<std::is_same<auimpl::DimT<U1>, auimpl::DimT<U2>>,
                        HasSameDimension<U2, Us...>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AreUnitsQuantityEquivalent` implementation.

namespace auimpl {
// We don't want to advertise this utility, because "same magnitude" is meaningless unless the units
// also have the same dimension.
template <typename U1, typename U2>
struct HasSameMagnitude : std::is_same<auimpl::MagT<U1>, auimpl::MagT<U2>> {};
}  // namespace auimpl

template <typename U1, typename U2>
struct AreUnitsQuantityEquivalent
    : stdx::conjunction<HasSameDimension<U1, U2>, auimpl::HasSameMagnitude<U1, U2>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AreUnitsPointEquivalent` implementation.

namespace auimpl {
template <typename U1, typename U2>
struct HasSameOrigin : stdx::bool_constant<(OriginOf<U1>{} == OriginOf<U2>{})> {};
}  // namespace auimpl

template <typename U1, typename U2>
struct AreUnitsPointEquivalent
    : stdx::conjunction<AreUnitsQuantityEquivalent<U1, U2>, auimpl::HasSameOrigin<U1, U2>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CommonUnit` helper implementation.

// This exists to be the "named type" for the common unit of a bunch of input units.
//
// To be well-formed, the units must be listed in the same order every time.  End users cannot be
// responsible for this; thus, they should never name this type directly.  Rather, they should name
// the `CommonUnit` alias, which will handle the canonicalization.
template <typename... Us>
struct CommonUnitPack {
    static_assert(AreElementsInOrder<CommonUnitPack, CommonUnitPack<Us...>>::value,
                  "Elements must be listed in ascending order");
    static_assert(HasSameDimension<Us...>::value,
                  "Common unit only meaningful if units have same dimension");

    using Dim = CommonDimension<auimpl::DimT<Us>...>;
    using Mag = CommonMagnitude<auimpl::MagT<Us>...>;
};

template <typename A, typename B>
struct InOrderFor<CommonUnitPack, A, B> : InOrderFor<UnitProductPack, A, B> {};

template <typename... Us>
struct UnitList {};
template <typename A, typename B>
struct InOrderFor<UnitList, A, B> : InOrderFor<UnitProductPack, A, B> {};

namespace auimpl {
// This machinery searches a unit list for one that "matches" a target unit.
//
// If none do, it will produce the target unit.

// Generic template.
template <template <class, class> class Matcher,
          typename TargetUnit,
          typename UnitListT = TargetUnit>
struct FirstMatchingUnit;

// Base case for an empty list: the target unit is the best match.
template <template <class, class> class Matcher,
          typename TargetUnit,
          template <class...>
          class List>
struct FirstMatchingUnit<Matcher, TargetUnit, List<>> : stdx::type_identity<TargetUnit> {};

// Recursive case for a non-empty list: return head if it matches, or else recurse.
template <template <class, class> class Matcher,
          typename TargetUnit,
          template <class...>
          class List,
          typename H,
          typename... Ts>
struct FirstMatchingUnit<Matcher, TargetUnit, List<H, Ts...>>
    : std::conditional_t<Matcher<TargetUnit, H>::value,
                         stdx::type_identity<H>,
                         FirstMatchingUnit<Matcher, TargetUnit, List<Ts...>>> {};

// A "redundant" unit, among a list of units, is one that is an exact integer multiple of another.
//
// If two units are identical, then each is redundant with the other.
//
// If two units are distinct, but quantity-equivalent, then the unit that comes later in the
// standard unit ordering (i.e., `InOrderFor<Pack, ...>`) is the redundant one.
template <typename Pack>
struct EliminateRedundantUnitsImpl;
template <typename Pack>
using EliminateRedundantUnits = typename EliminateRedundantUnitsImpl<Pack>::type;

// Base case: no units to eliminate.
template <template <class...> class Pack>
struct EliminateRedundantUnitsImpl<Pack<>> : stdx::type_identity<Pack<>> {};

// Helper for recursive case.
template <template <class...> class Pack, typename U1, typename U2>
struct IsFirstUnitRedundant
    : std::conditional_t<std::is_same<U1, U2>::value,
                         std::true_type,
                         std::conditional_t<AreUnitsQuantityEquivalent<U1, U2>::value,
                                            InOrderFor<Pack, U2, U1>,
                                            stdx::conjunction<IsInteger<UnitRatio<U1, U2>>,
                                                              IsPositive<UnitRatio<U1, U2>>>>> {};

// Recursive case: eliminate first unit if it is redundant; else, keep it and eliminate any later
// units that are redundant with it.
template <template <class...> class Pack, typename H, typename... Ts>
struct EliminateRedundantUnitsImpl<Pack<H, Ts...>>
    : std::conditional<

          // If `H` is redundant with _any later unit_, simply omit it.
          stdx::disjunction<IsFirstUnitRedundant<Pack, H, Ts>...>::value,
          EliminateRedundantUnits<Pack<Ts...>>,

          // Otherwise, we know we'll need to keep `H`, so we prepend it to the remaining result.
          //
          // To get that result, we first replace any units _that `H` makes redundant_ with `void`.
          // Then, we drop all `void`, before finally recursively eliminating any units that are
          // redundant among those that remain.
          Prepend<
              EliminateRedundantUnits<DropAll<
                  void,

                  // `Pack<Ts...>`, but with redundant-with-`H` units replaced by `void`:
                  Pack<std::conditional_t<IsFirstUnitRedundant<Pack, Ts, H>::value, void, Ts>...>>>,

              H>> {};

template <typename U, typename... Us>
struct AllUnitsQuantityEquivalent : stdx::conjunction<AreUnitsQuantityEquivalent<U, Us>...> {};

template <typename... Us>
struct CommonUnitLabelImpl {
    static_assert(sizeof...(Us) > 1u, "Common unit label only makes sense for multiple units");
    static_assert(AllUnitsQuantityEquivalent<Us...>::value,
                  "Must pre-reduce units before constructing common-unit label");

    using LabelT = ExtendedLabel<7u + 2u * (sizeof...(Us) - 1u), Us...>;
    static constexpr LabelT value = concatenate("EQUIV{", join_by(", ", unit_label<Us>()...), "}");
};
template <typename... Us>
constexpr typename CommonUnitLabelImpl<Us...>::LabelT CommonUnitLabelImpl<Us...>::value;

template <typename U>
struct CommonUnitLabelImpl<U> : UnitLabel<U> {};

template <typename U>
struct UnscaledUnitImpl : stdx::type_identity<U> {};
template <typename U, typename M>
struct UnscaledUnitImpl<ScaledUnit<U, M>> : stdx::type_identity<U> {};
template <typename U>
using UnscaledUnit = typename UnscaledUnitImpl<U>::type;

template <typename U>
struct DistinctUnscaledUnitsImpl : stdx::type_identity<UnitList<UnscaledUnit<U>>> {};
template <typename U>
using DistinctUnscaledUnits = typename DistinctUnscaledUnitsImpl<U>::type;
template <typename... Us>
struct DistinctUnscaledUnitsImpl<CommonUnitPack<Us...>>
    : stdx::type_identity<FlatDedupedTypeList<UnitList, UnscaledUnit<Us>...>> {};

template <typename U, typename DistinctUnits>
struct SimplifyIfOnlyOneUnscaledUnitImpl;
template <typename U>
using SimplifyIfOnlyOneUnscaledUnit =
    typename SimplifyIfOnlyOneUnscaledUnitImpl<U, DistinctUnscaledUnits<U>>::type;
template <>
struct SimplifyIfOnlyOneUnscaledUnitImpl<Zero, UnitList<Zero>> : stdx::type_identity<Zero> {};
template <typename U, typename SoleUnscaledUnit>
struct SimplifyIfOnlyOneUnscaledUnitImpl<U, UnitList<SoleUnscaledUnit>>
    : stdx::type_identity<decltype(SoleUnscaledUnit{} * UnitRatio<U, SoleUnscaledUnit>{})> {};
template <typename U, typename... Us>
struct SimplifyIfOnlyOneUnscaledUnitImpl<U, UnitList<Us...>> : stdx::type_identity<U> {};

// Explicit specialization to short-circuit `FirstMatchingUnit` machinery for `Zero`.
template <>
struct FirstMatchingUnit<AreUnitsQuantityEquivalent, Zero, Zero> : stdx::type_identity<Zero> {};

template <typename U>
struct ReplaceCommonPointUnitWithCommonUnitImpl : stdx::type_identity<U> {};
template <typename U>
using ReplaceCommonPointUnitWithCommonUnit =
    typename ReplaceCommonPointUnitWithCommonUnitImpl<U>::type;
}  // namespace auimpl

template <typename A, typename B>
struct InOrderFor<auimpl::CommonUnitLabelImpl, A, B> : InOrderFor<UnitProductPack, A, B> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `UnitSum` helper implementation.

namespace auimpl {

// Compute the coefficient for a unit in a sum: the ratio of the unit to its unscaled version.
template <typename U>
using UnitCoefficient = UnitRatio<U, UnscaledUnit<U>>;

// Given a list of distinct unscaled units, and a list of input units, compute the sum of
// coefficients for each unscaled unit.
template <typename DistinctUnscaled, typename... Us>
struct ComputeCoefficientSumsImpl;
template <typename DistinctUnscaled, typename... Us>
using ComputeCoefficientSums = typename ComputeCoefficientSumsImpl<DistinctUnscaled, Us...>::type;

template <template <class...> class Pack, typename... Unscaled, typename... Us>
struct ComputeCoefficientSumsImpl<Pack<Unscaled...>, Us...> {
    // For each unscaled unit, sum coefficients from all matching input units.
    template <typename Target>
    using CoeffSum = MagSum<std::conditional_t<std::is_same<UnscaledUnit<Us>, Target>::value,
                                               UnitCoefficient<Us>,
                                               Zero>...>;

    // Produce the scaled unit (or Zero if coefficient is zero).
    template <typename Target>
    using ScaledResult = std::conditional_t<std::is_same<CoeffSum<Target>, Zero>::value,
                                            Zero,
                                            ComputeScaledUnit<Target, CoeffSum<Target>>>;

    using type = Pack<ScaledResult<Unscaled>...>;
};

// Filter out Zero entries from a Pack.
template <typename T>
struct IsNonzero : stdx::negation<std::is_same<T, Zero>> {};

template <typename UL>
struct FilterOutZeroImpl;
template <typename UL>
using FilterOutZero = typename FilterOutZeroImpl<UL>::type;
template <template <class...> class Pack, typename... Us>
struct FilterOutZeroImpl<Pack<Us...>> {
    using type = IncludeInPackIf<IsNonzero, Pack, Us...>;
};

// Convert a pack to `UnitSumPack`, mapping 0-ary results onto `Zero`, and unpacking 1-ary.
template <typename UL>
struct AsUnitSumPackImpl;
template <typename UL>
using AsSortedUnitSumPack = typename AsUnitSumPackImpl<SortAs<UnitSumPack, UL>>::type;
template <template <class...> class Pack>
struct AsUnitSumPackImpl<Pack<>> : stdx::type_identity<Zero> {};
template <template <class...> class Pack, typename U>
struct AsUnitSumPackImpl<Pack<U>> : stdx::type_identity<U> {};
template <template <class...> class Pack, typename U, typename... Us>
struct AsUnitSumPackImpl<Pack<U, Us...>> : stdx::type_identity<UnitSumPack<U, Us...>> {};

// Helper to apply UnitSumImpl to a flattened UnitSumPack.
template <typename FlatPack>
struct CollectLikeTermsImpl;
template <typename... Us>
struct CollectLikeTermsImpl<UnitSumPack<Us...>>
    : stdx::type_identity<AsSortedUnitSumPack<FilterOutZero<
          ComputeCoefficientSums<FlatDedupedTypeList<UnitList, UnscaledUnit<Us>...>, Us...>>>> {};

// Main implementation: first flatten any UnitSumPack arguments, then collect like terms.
template <typename... Us>
struct UnitSumImpl : CollectLikeTermsImpl<FlattenAs<UnitSumPack, Us...>> {};

}  // namespace auimpl

// Helper to make a canonicalized sum of units.
//
// Collects like terms (same unscaled unit), filters zeros, and sorts with positive coefficients
// first. Returns Zero if all terms cancel, the single unit if only one remains, or a UnitSumPack.
template <typename... Us>
using UnitSum = typename auimpl::UnitSumImpl<Us...>::type;

template <typename... Us>
using CommonUnitLabel = FlatDedupedTypeList<auimpl::CommonUnitLabelImpl, Us...>;

template <typename... Us>
struct ComputeCommonUnitImpl
    : stdx::type_identity<auimpl::EliminateRedundantUnits<
          FlatDedupedTypeList<CommonUnitPack,
                              auimpl::ReplaceCommonPointUnitWithCommonUnit<Us>...>>> {};
template <>
struct ComputeCommonUnitImpl<> : stdx::type_identity<Zero> {};

template <typename T>
struct IsNonzero : stdx::negation<std::is_same<T, Zero>> {};

template <typename... Us>
struct ComputeCommonUnit
    : stdx::type_identity<auimpl::SimplifyIfOnlyOneUnscaledUnit<typename auimpl::FirstMatchingUnit<
          AreUnitsQuantityEquivalent,
          typename auimpl::IncludeInPackIf<IsNonzero, ComputeCommonUnitImpl, Us...>::type>::type>> {
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CommonPointUnit` helper implementation.

namespace auimpl {

// The common origin of a collection of units is the smallest origin.
//
// We try to keep the result symmetric under reordering of the inputs.
template <typename... Us>
struct CommonOriginImpl;
template <typename... Us>
using CommonOrigin = typename CommonOriginImpl<Us...>::type;

template <typename U>
struct CommonOriginImpl<U> : stdx::type_identity<OriginOf<U>> {};

// `LowerOriginImpl<O1, O2>` is the lower of two origins.
template <typename O1, typename O2, int Cmp = (O1{} < O2{}) ? -1 : ((O1{} > O2{}) ? 1 : 0)>
struct LowerOriginImpl;

// If the first origin is strictly less, it wins.
template <typename O1, typename O2>
struct LowerOriginImpl<O1, O2, -1> : stdx::type_identity<O1> {};

// If the first origin is strictly greater, the second wins.
template <typename O1, typename O2>
struct LowerOriginImpl<O1, O2, 1> : stdx::type_identity<O2> {};

// If we're here, the origins are _quantity equivalent_.  We want to pick a standardized choice, but
// it doesn't matter much _which_ one we pick, since they are shapeshifter types, and will thus
// behave identically.  So we pick an arbitrary tiebreaker.
template <typename O1, typename O2>
struct LowerOriginImpl<O1, O2, 0>
    : std::conditional<(InOrderFor<UnitProductPack, AssociatedUnit<O1>, AssociatedUnit<O2>>::value),
                       O1,
                       O2> {};

template <typename Head, typename... Tail>
struct CommonOriginImpl<Head, Tail...> : LowerOriginImpl<OriginOf<Head>, CommonOrigin<Tail...>> {};

// `UnitOfLowestOrigin<Us...>` is any unit among `Us` whose origin equals `CommonOrigin<Us...>`.
template <typename... Us>
struct UnitOfLowestOriginImpl;
template <typename... Us>
using UnitOfLowestOrigin = typename SortAs<UnitProductPack, UnitOfLowestOriginImpl<Us...>>::type;
template <typename U>
struct UnitOfLowestOriginImpl<U> : stdx::type_identity<U> {};
template <typename U, typename U1, typename... Us>
struct UnitOfLowestOriginImpl<U, U1, Us...>
    : std::conditional<(OriginOf<U>{} == CommonOrigin<U, U1, Us...>{}),
                       U,
                       UnitOfLowestOrigin<U1, Us...>> {};

template <typename U1, typename U2>
struct OriginDisplacementUnit : decltype(associated_unit(OriginOf<U2>{} - OriginOf<U1>{})) {
    static_assert(OriginOf<U1>{} != OriginOf<U2>{},
                  "OriginDisplacementUnit must be an actual unit, so it must be nonzero.");
};

// `ComputeOriginDisplacementUnit<U1, U2>` produces an ad hoc unit equal to the displacement from
// the origin of `U1` to the origin of `U2`.  If `U1` and `U2` have equal origins, then it is
// `Zero`.  Otherwise, it will be `OriginDisplacementUnit<U1, U2>`.
template <typename U1, typename U2>
using ComputeOriginDisplacementUnit =
    std::conditional_t<(OriginOf<U1>{} == OriginOf<U2>{}), Zero, OriginDisplacementUnit<U1, U2>>;

template <typename U1, typename U2>
constexpr auto origin_displacement_unit(U1, U2) {
    return ComputeOriginDisplacementUnit<AssociatedUnitForPoints<U1>,
                                         AssociatedUnitForPoints<U2>>{};
}

}  // namespace auimpl

template <typename U1, typename U2>
struct UnitLabel<auimpl::OriginDisplacementUnit<U1, U2>> {
    using LabelT = auimpl::ExtendedLabel<15u, U1, U2>;
    static constexpr LabelT value =
        auimpl::concatenate("(@(0 ", UnitLabel<U2>::value, ") - @(0 ", UnitLabel<U1>::value, "))");
};
template <typename U1, typename U2>
constexpr typename UnitLabel<auimpl::OriginDisplacementUnit<U1, U2>>::LabelT
    UnitLabel<auimpl::OriginDisplacementUnit<U1, U2>>::value;

// This exists to be the "named type" for the common unit of a bunch of input units.
//
// To be well-formed, the units must be listed in the same order every time.  End users cannot be
// responsible for this; thus, they should never name this type directly.  Rather, they should name
// the `CommonPointUnit` alias, which will handle the canonicalization.
template <typename... Us>
using CommonAmongUnitsAndOriginDisplacements =
    CommonUnit<Us...,
               auimpl::ComputeOriginDisplacementUnit<auimpl::UnitOfLowestOrigin<Us...>, Us>...>;
template <typename... Us>
struct CommonPointUnitPack : CommonAmongUnitsAndOriginDisplacements<Us...> {
    static_assert(AreElementsInOrder<CommonPointUnitPack, CommonPointUnitPack<Us...>>::value,
                  "Elements must be listed in ascending order");
    static_assert(HasSameDimension<Us...>::value,
                  "Common unit only meaningful if units have same dimension");

    static constexpr auto origin() { return auimpl::CommonOrigin<Us...>{}; }
};

namespace auimpl {
template <typename... Us>
struct ReplaceCommonPointUnitWithCommonUnitImpl<CommonPointUnitPack<Us...>>
    : stdx::type_identity<CommonAmongUnitsAndOriginDisplacements<Us...>> {};
}  // namespace auimpl

template <typename A, typename B>
struct InOrderFor<CommonPointUnitPack, A, B> : InOrderFor<UnitProductPack, A, B> {};

template <typename... Us>
using ComputeCommonPointUnitImpl = FlatDedupedTypeList<CommonPointUnitPack, Us...>;

template <typename... Us>
struct ComputeCommonPointUnit
    : auimpl::FirstMatchingUnit<AreUnitsPointEquivalent, ComputeCommonPointUnitImpl<Us...>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `UnitLabel` implementation.

namespace auimpl {

template <typename Unit>
using HasLabel = decltype(Unit::label);

// Implementation for units that do have a label.
template <typename T>
struct LabelRef {
    static constexpr auto &value = T::label;
};

// Utility for labeling a unit raised to some power.
template <typename ExpLabel, typename Unit>
struct PowerLabeler {
    using LabelT = ExtendedLabel<ExpLabel::value().size() + 1, Unit>;
    static constexpr LabelT value = join_by("^", unit_label<Unit>(), ExpLabel::value());
};
template <typename ExpLabeler, typename Unit>
constexpr typename PowerLabeler<ExpLabeler, Unit>::LabelT PowerLabeler<ExpLabeler, Unit>::value;

// Utility to generate the exponent label for a Pow.
template <std::intmax_t N>
struct ExpLabelForPow {
    static constexpr auto value() { return parens_if<(N < 0)>(IToA<N>::value); }
};

// Utility to generate the exponent label for a RatioPow.
template <std::intmax_t N, std::intmax_t D>
struct ExpLabelForRatioPow {
    static constexpr auto value() {
        return concatenate("(", IToA<N>::value, "/", IToA<D>::value, ")");
    }
};

enum class ParensPolicy {
    kOmit,
    kAddIfMultiple,
};

template <typename T, ParensPolicy Policy = ParensPolicy::kAddIfMultiple>
struct CompoundLabel;
template <typename... Us, ParensPolicy Policy>
struct CompoundLabel<UnitProductPack<Us...>, Policy> {
    static constexpr auto value() {
        constexpr bool add_parens = (Policy == ParensPolicy::kAddIfMultiple) && (sizeof...(Us) > 1);
        return parens_if<add_parens>(join_by(" * ", unit_label<Us>()...));
    }
};

// Labeler for a quotient of products-of-Units: general case.
//
// The dummy template parameter exists to enable `au` to be a header-only library.
template <typename N, typename D, typename T = void>
struct QuotientLabeler {
    using LabelT =
        StringConstant<CompoundLabel<N>::value().size() + CompoundLabel<D>::value().size() + 3>;
    static constexpr LabelT value =
        join_by(" / ", CompoundLabel<N>::value(), CompoundLabel<D>::value());
};
template <typename N, typename D, typename T>
constexpr typename QuotientLabeler<N, D, T>::LabelT QuotientLabeler<N, D, T>::value;

// Special case for denominator of 1.
template <typename N, typename T>
struct QuotientLabeler<N, UnitProductPack<>, T> {
    using LabelT = StringConstant<CompoundLabel<N, ParensPolicy::kOmit>::value().size()>;
    static constexpr LabelT value = CompoundLabel<N, ParensPolicy::kOmit>::value();
};
template <typename N, typename T>
constexpr typename QuotientLabeler<N, UnitProductPack<>, T>::LabelT
    QuotientLabeler<N, UnitProductPack<>, T>::value;

// Special case for numerator of 1.
template <typename D, typename T>
struct QuotientLabeler<UnitProductPack<>, D, T> {
    using LabelT = StringConstant<CompoundLabel<D>::value().size() + 4>;
    static constexpr LabelT value = concatenate("1 / ", CompoundLabel<D>::value());
};
template <typename D, typename T>
constexpr typename QuotientLabeler<UnitProductPack<>, D, T>::LabelT
    QuotientLabeler<UnitProductPack<>, D, T>::value;

// Special case for numerator _and_ denominator of 1 (null product).
template <typename T>
struct QuotientLabeler<UnitProductPack<>, UnitProductPack<>, T> {
    static constexpr const char value[1] = "";
};
template <typename T>
constexpr const char QuotientLabeler<UnitProductPack<>, UnitProductPack<>, T>::value[1];

enum class SumTermPosition {
    kFirst,
    kSubsequent,
};

// Sign label (if necessary) for a unit in a sum, adding spaces for later terms.
template <SumTermPosition Pos, typename M>
struct SignLabel;
template <>
struct SignLabel<SumTermPosition::kFirst, Magnitude<>> {
    static constexpr auto value() { return as_string_constant(""); }
};
template <>
struct SignLabel<SumTermPosition::kSubsequent, Magnitude<>> {
    static constexpr auto value() { return as_string_constant(" + "); }
};
template <SumTermPosition Pos>
struct SignLabel<Pos, Magnitude<Negative>> {
    static constexpr auto value() {
        return wrap_if<Pos == SumTermPosition::kSubsequent, ' ', ' '>("-");
    }
};

// Coefficient label (if necessary) for a term in the sum.
template <typename Coeff>
struct CoefficientLabel {
    using MagLab = MagnitudeLabel<Coeff>;
    static constexpr auto value() {
        return concatenate(parens_if<MagLab::has_exposed_slash>(MagLab::value), " ");
    }
};
template <>
struct CoefficientLabel<Magnitude<>> {
    static constexpr auto value() { return as_string_constant(""); }
};

// Labeler for a single term in a sum: sign + coefficient + "core" label.
template <SumTermPosition Pos, typename U>
struct SumTermLabeler {
    using Coeff = MagProduct<UnitSign<U>, UnitRatio<U, UnscaledUnit<U>>>;
    static constexpr auto value() {
        return concatenate(SignLabel<Pos, UnitSign<U>>::value(),
                           CoefficientLabel<Coeff>::value(),
                           as_string_constant(unit_label<UnscaledUnit<U>>()));
    }
};

// The implementation for UnitSumPack labels.
template <typename U, typename... Us>
struct SumPackLabeler {
    static constexpr auto value() {
        return concatenate("(",
                           SumTermLabeler<SumTermPosition::kFirst, U>::value(),
                           SumTermLabeler<SumTermPosition::kSubsequent, Us>::value()...,
                           ")");
    }
};
}  // namespace auimpl

// Unified implementation.
template <typename Unit>
struct UnitLabel
    : std::conditional_t<stdx::experimental::is_detected<auimpl::HasLabel, Unit>::value,
                         auimpl::LabelRef<Unit>,
                         DefaultUnitLabel<void>> {};

// Implementation for Pow.
template <typename Unit, std::intmax_t N>
struct UnitLabel<Pow<Unit, N>> : auimpl::PowerLabeler<auimpl::ExpLabelForPow<N>, Unit> {};

// Implementation for RatioPow.
template <typename Unit, std::intmax_t N, std::intmax_t D>
struct UnitLabel<RatioPow<Unit, N, D>>
    : auimpl::PowerLabeler<auimpl::ExpLabelForRatioPow<N, D>, Unit> {};

// Implementation for UnitProductPack: split into positive and negative powers.
template <typename... Us>
struct UnitLabel<UnitProductPack<Us...>>
    : auimpl::QuotientLabeler<auimpl::NumeratorPart<UnitProductPack<Us...>>,
                              auimpl::DenominatorPart<UnitProductPack<Us...>>,
                              void> {};

// Implementation for UnitSumPack: join with + or - based on sign.
template <typename U, typename... Us>
struct UnitLabel<UnitSumPack<U, Us...>> {
    using LabelT = auimpl::StringConstant<auimpl::SumPackLabeler<U, Us...>::value().size()>;
    static constexpr LabelT value = auimpl::SumPackLabeler<U, Us...>::value();
};
template <typename U, typename... Us>
constexpr typename UnitLabel<UnitSumPack<U, Us...>>::LabelT UnitLabel<UnitSumPack<U, Us...>>::value;

// Implementation for ScaledUnit: scaling unit U by M gets label `"[M U]"`.
template <typename U, typename M>
struct UnitLabel<ScaledUnit<U, M>> {
    using MagLab = MagnitudeLabel<M>;
    using LabelT = auimpl::
        ExtendedLabel<auimpl::parens_if<MagLab::has_exposed_slash>(MagLab::value).size() + 3u, U>;
    static constexpr LabelT value =
        auimpl::concatenate("[",
                            auimpl::parens_if<MagLab::has_exposed_slash>(MagLab::value),
                            " ",
                            UnitLabel<U>::value,
                            "]");
};
template <typename U, typename M>
constexpr typename UnitLabel<ScaledUnit<U, M>>::LabelT UnitLabel<ScaledUnit<U, M>>::value;

// Special case for unit scaled by (-1).
template <typename U>
struct UnitLabel<ScaledUnit<U, Magnitude<Negative>>> {
    using LabelT = auimpl::ExtendedLabel<3u, U>;
    static constexpr LabelT value = auimpl::concatenate("[-", UnitLabel<U>::value, "]");
};
template <typename U>
constexpr typename UnitLabel<ScaledUnit<U, Magnitude<Negative>>>::LabelT
    UnitLabel<ScaledUnit<U, Magnitude<Negative>>>::value;

namespace auimpl {
// Labeler for a scaled version of the unitless unit: the label is just the magnitude in brackets.
//
// (If we used the generic `ScaledUnit` labeler, the empty label of the unitless unit would leave a
// dangling space, as in `"[3 ]"`.)
template <typename M>
struct UnitlessScaledLabel {
    using MagLab = MagnitudeLabel<M>;
    using LabelT = StringConstant<parens_if<MagLab::has_exposed_slash>(MagLab::value).size() + 2u>;
    static constexpr LabelT value =
        concatenate("[", parens_if<MagLab::has_exposed_slash>(MagLab::value), "]");
};
template <typename M>
constexpr typename UnitlessScaledLabel<M>::LabelT UnitlessScaledLabel<M>::value;
}  // namespace auimpl

// Special case for a scaled version of the unitless unit, as in `"[3]"`.
template <typename M>
struct UnitLabel<ScaledUnit<UnitProductPack<>, M>> : auimpl::UnitlessScaledLabel<M> {};

// Disambiguator between the "scaled unitless unit" and "unit scaled by (-1)" special cases.
template <>
struct UnitLabel<ScaledUnit<UnitProductPack<>, Magnitude<Negative>>>
    : auimpl::UnitlessScaledLabel<Magnitude<Negative>> {};

// Implementation for CommonUnitPack: give size in terms of each constituent unit.
template <typename... Us>
struct UnitLabel<CommonUnitPack<Us...>>
    : CommonUnitLabel<decltype(Us{} *
                               (auimpl::MagT<CommonUnitPack<Us...>>{} / auimpl::MagT<Us>{}))...> {};

// Implementation for CommonPointUnitPack: give size in terms of each constituent unit, taking any
// origin displacements into account.
template <typename... Us>
struct UnitLabel<CommonPointUnitPack<Us...>>
    : UnitLabel<CommonAmongUnitsAndOriginDisplacements<Us...>> {};

template <typename Unit>
constexpr const auto &unit_label(Unit) {
    return auimpl::as_char_array(UnitLabel<AssociatedUnit<Unit>>::value);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `UnitProductPack` implementation.
//
// It's just a standard pack product, so all we need to do is carefully define the total ordering.

namespace auimpl {
template <typename A, typename B>
struct OrderByDim : InStandardPackOrder<DimT<A>, DimT<B>> {};

template <typename A, typename B>
struct OrderByMag : InStandardPackOrder<MagT<A>, MagT<B>> {};

// Order by "scaledness" of scaled units.  This is always false unless BOTH are specializations of
// the `ScaledUnit<U, M>` template.  If they are, we *assume* we would never call this unless both
// `OrderByDim` and `OrderByMag` are tied.  Therefore, we go by the _scale factor itself_.
template <typename A, typename B>
struct OrderByScaledness : std::false_type {};
template <typename A, typename B>
struct OrderByScaleFactor : std::false_type {};
template <typename U1, typename M1, typename U2, typename M2>
struct OrderByScaleFactor<ScaledUnit<U1, M1>, ScaledUnit<U2, M2>> : InStandardPackOrder<M1, M2> {};

template <typename U1, typename M1, typename U2, typename M2>
struct OrderByScaledness<ScaledUnit<U1, M1>, ScaledUnit<U2, M2>>
    : LexicographicTotalOrdering<ScaledUnit<U1, M1>, ScaledUnit<U2, M2>, OrderByScaleFactor> {};

// OrderAsUnitProductPack<A, B> can only be true if both A and B are unit products, _and_ they are
// in the standard pack order for unit products.  This default case handles the usual case where
// either A or B (or both) is not a UnitProductPack<...> in the first place.
template <typename A, typename B>
struct OrderAsUnitProductPack : std::false_type {};

// This specialization handles the non-trivial case, where we do have two UnitProductPack instances.
template <typename... U1s, typename... U2s>
struct OrderAsUnitProductPack<UnitProductPack<U1s...>, UnitProductPack<U2s...>>
    : InStandardPackOrder<UnitProductPack<U1s...>, UnitProductPack<U2s...>> {};

// OrderAsOriginDisplacementUnit<A, B> can only be true if both A and B are `OriginDisplacementUnit`
// specializations, _and_ their first units are in order, or their first units are identical and
// their second units are in order.  This default case handles the usual case where either A or B
// (or both) is not a `OriginDisplacementUnit` specialization in the first place.
template <typename A, typename B>
struct OrderAsOriginDisplacementUnit : std::false_type {};

template <typename A, typename B>
struct OrderByFirstInOriginDisplacementUnit;
template <typename A1, typename A2, typename B1, typename B2>
struct OrderByFirstInOriginDisplacementUnit<OriginDisplacementUnit<A1, A2>,
                                            OriginDisplacementUnit<B1, B2>>
    : InOrderFor<UnitProductPack, A1, B1> {};

template <typename A, typename B>
struct OrderBySecondInOriginDisplacementUnit;
template <typename A1, typename A2, typename B1, typename B2>
struct OrderBySecondInOriginDisplacementUnit<OriginDisplacementUnit<A1, A2>,
                                             OriginDisplacementUnit<B1, B2>>
    : InOrderFor<UnitProductPack, A2, B2> {};

template <typename A1, typename A2, typename B1, typename B2>
struct OrderAsOriginDisplacementUnit<OriginDisplacementUnit<A1, A2>, OriginDisplacementUnit<B1, B2>>
    : LexicographicTotalOrdering<OriginDisplacementUnit<A1, A2>,
                                 OriginDisplacementUnit<B1, B2>,
                                 OrderByFirstInOriginDisplacementUnit,
                                 OrderBySecondInOriginDisplacementUnit> {};

template <typename A, typename B>
struct OrderByOrigin : stdx::bool_constant<(auimpl::OriginOf<A>{} < auimpl::OriginOf<B>{})> {};

// "Unit avoidance" is a tiebreaker for quantity-equivalent units.  Anonymous units, such as
// `UnitImpl<...>`, `ScaledUnit<...>`, and `UnitProductPack<...>`, are more "avoidable" than units
// which are none of these, because the latter are likely explicitly named and thus more
// user-facing.  The relative ordering among these built-in template types is probably less
// important than the fact that there _is_ a relative ordering among them (because we need to have a
// strict total ordering).
template <typename T>
struct CoarseUnitOrdering : std::integral_constant<int, 0> {};

template <typename A, typename B>
struct OrderByCoarseUnitOrdering
    : stdx::bool_constant<(CoarseUnitOrdering<A>::value < CoarseUnitOrdering<B>::value)> {};

template <typename... Ts>
struct CoarseUnitOrdering<UnitProductPack<Ts...>> : std::integral_constant<int, 1> {};

template <typename... Ts>
struct CoarseUnitOrdering<UnitImpl<Ts...>> : std::integral_constant<int, 2> {};

template <typename... Ts>
struct CoarseUnitOrdering<ScaledUnit<Ts...>> : std::integral_constant<int, 3> {};

template <typename B, std::intmax_t N>
struct CoarseUnitOrdering<Pow<B, N>> : std::integral_constant<int, 4> {};

template <typename B, std::intmax_t N, std::intmax_t D>
struct CoarseUnitOrdering<RatioPow<B, N, D>> : std::integral_constant<int, 5> {};

template <typename... Us>
struct CoarseUnitOrdering<CommonUnitPack<Us...>> : std::integral_constant<int, 6> {};

template <typename... Us>
struct CoarseUnitOrdering<CommonPointUnitPack<Us...>> : std::integral_constant<int, 7> {};

template <typename U1, typename U2>
struct CoarseUnitOrdering<OriginDisplacementUnit<U1, U2>> : std::integral_constant<int, 8> {};

template <typename A, typename B>
struct OrderByUnitOrderTiebreaker
    : stdx::bool_constant<(UnitOrderTiebreaker<A>::value < UnitOrderTiebreaker<B>::value)> {};

// `InnerUnit<U>` is the unit that we scaled, prefixed, or raised to a power to make `U`.  If we
// didn't make `U` in any of these ways, it is simply `U`.
template <typename U>
struct InnerUnitImpl : stdx::type_identity<U> {};
template <typename U>
using InnerUnit = typename InnerUnitImpl<U>::type;

template <typename U, typename M>
struct InnerUnitImpl<ScaledUnit<U, M>> : stdx::type_identity<U> {};
template <typename U, std::intmax_t N>
struct InnerUnitImpl<Pow<U, N>> : stdx::type_identity<U> {};
template <typename U, std::intmax_t N, std::intmax_t D>
struct InnerUnitImpl<RatioPow<U, N, D>> : stdx::type_identity<U> {};

// We recognize a prefix by its form: a template whose only parameter is a unit.
template <template <typename> class Prefix, typename U>
struct InnerUnitImpl<Prefix<U>> : std::conditional<IsUnit<U>::value, U, Prefix<U>> {};

template <typename U>
struct HasInnerUnit : stdx::negation<std::is_same<U, InnerUnit<U>>> {};

// Put units without an inner unit first: say, `Meters` before `Milli<Kilo<Meters>>`.
template <typename A, typename B>
struct OrderByHasInnerUnit : stdx::conjunction<stdx::negation<HasInnerUnit<A>>, HasInnerUnit<B>> {};

// This makes sure that if we can order two units, then we can still order them after we apply the
// same operation to each.
template <typename A, typename B>
struct OrderByInnerUnit
    : std::conditional_t<stdx::conjunction<HasInnerUnit<A>, HasInnerUnit<B>>::value,
                         InOrderFor<UnitProductPack, InnerUnit<A>, InnerUnit<B>>,
                         std::false_type> {};

}  // namespace auimpl

template <typename U>
struct UnitOrderTiebreaker : std::integral_constant<int, 0> {};

template <typename A, typename B>
struct InOrderFor<UnitProductPack, A, B>
    : LexicographicTotalOrdering<A,
                                 B,
                                 auimpl::OrderByCoarseUnitOrdering,
                                 auimpl::OrderByDim,
                                 auimpl::OrderByMag,
                                 auimpl::OrderByScaleFactor,
                                 auimpl::OrderByOrigin,
                                 auimpl::OrderAsUnitProductPack,
                                 auimpl::OrderAsOriginDisplacementUnit,
                                 auimpl::OrderByHasInnerUnit,
                                 auimpl::OrderByInnerUnit,
                                 auimpl::OrderByUnitOrderTiebreaker> {};

namespace auimpl {
// Order by sign: positive coefficients come before negative.
template <typename A, typename B>
struct OrderByPositiveCoefficient
    : stdx::bool_constant<(IsPositive<MagT<A>>::value && !IsPositive<MagT<B>>::value)> {};

// Order by unscaled unit, using UnitProductPack ordering.
template <typename A, typename B>
struct OrderByUnscaledUnit : InOrderFor<UnitProductPack, UnscaledUnit<A>, UnscaledUnit<B>> {};
}  // namespace auimpl

template <typename A, typename B>
struct InOrderFor<UnitSumPack, A, B>
    : LexicographicTotalOrdering<A,
                                 B,
                                 auimpl::OrderByPositiveCoefficient,
                                 auimpl::OrderByUnscaledUnit,
                                 auimpl::OrderByMag> {};

//////////////////////////////////////////////////////////////////////////////////////////////////
// `IsUnitRatioRepresentableIn` implementation.

namespace auimpl {
// Helper simply delegates to `representable_in` in the usual case.
template <typename T, typename U1, typename U2, bool SameDim = HasSameDimension<U1, U2>::value>
struct IsUnitRatioRepresentableInImpl
    : stdx::bool_constant<representable_in<T>(UnitRatio<U1, U2>{})> {};

// If dimensions differ, just return false.
template <typename T, typename U1, typename U2>
struct IsUnitRatioRepresentableInImpl<T, U1, U2, false> : std::false_type {};

// Delegate to the appropriate helper.
template <typename T, typename U1, typename U2>
struct IsUnitRatioRepresentableIn : IsUnitRatioRepresentableInImpl<T, U1, U2> {};
}  // namespace auimpl

}  // namespace au



namespace au {
namespace auimpl {

//
// `OpInput<Op>` and `OpOutput<Op>` are the input and output types of an operation.
//
template <typename Op>
struct OpInputImpl;
template <typename Op>
using OpInput = typename OpInputImpl<Op>::type;

template <typename Op>
struct OpOutputImpl;
template <typename Op>
using OpOutput = typename OpOutputImpl<Op>::type;

//
// `WithInputType<T, Op>` is the same operation as `Op`, but taking an input of type `T`.
//
// NOTE: there is no `WithOutputType<T, Op>` because the output type is determined by the input type
// and the operation, in general.  It's not a free parameter.
//
template <typename T, typename Op>
struct WithInputTypeImpl;
template <typename T, typename Op>
using WithInputType = typename WithInputTypeImpl<T, Op>::type;

//
// `StaticCast<T, U>` represents an operation that converts from `T` to `U` via `static_cast`.
//
template <typename T, typename U>
struct StaticCast;

//
// `ImplicitConversion<T, U>` represents an operation that implicitly converts from `T` to `U`.
//
template <typename T, typename U>
struct ImplicitConversion;

//
// `MultiplyTypeBy<T, M>` represents an operation that multiplies a value of type `T` by the
// magnitude `M`.
//
template <typename T, typename M>
struct MultiplyTypeBy;

//
// `DivideTypeByInteger<T, M>` represents an operation that divides a value of type `T` by the
// magnitude `M`.
//
template <typename T, typename M>
struct DivideTypeByInteger;

//
// `AddToType<T, M>` represents an operation that adds the magnitude `M` to a value of type `T`.
//
// `M` may be negative.
//
template <typename T, typename M>
struct AddToType;

//
// `RequirePromotedInput<Op>` checks, via `static_assert`, that the input type `T` of an arithmetic
// op (`MultiplyTypeBy`, `DivideTypeByInteger`, `AddToType`) is already promoted: that is, that `T`
// is the same as `PromotedType<T>`.
//
// Arithmetic ops never promote.  Their risk assessments (overflow bounds and truncation risk)
// assume that the arithmetic happens in the input type, which isn't true for, say, `int8_t` (where
// it happens in `int`).  To apply an arithmetic op to such a type, start with an explicit
// `StaticCast<T, PromotedType<T>>`.
//
// Multiplying by the identity magnitude is exempt, because it does no arithmetic.
//
template <typename Op>
struct RequirePromotedInput;

//
// `OpSequence<Ops...>` represents an ordered sequence of operations.
//
// We require that the output type of each operation is the same as the input type of the next one
// (see below for `OpInput` and `OpOutput`).
//
template <typename... Ops>
struct OpSequenceImpl;
template <typename... Ops>
using OpSequence = FlattenAs<OpSequenceImpl, Ops...>;

////////////////////////////////////////////////////////////////////////////////////////////////////
// IMPLEMENTATION DETAILS (`abstract_operations.hh`):
////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////
// Tags for choosing an overload, e.g. `negate(x, IfSigned{})`.

struct IfSigned {};
struct IfUnsigned {};
struct IfIntegral {};
struct IfNotIntegral {};

// The tag for whether `T` is signed: `IfSigned` or `IfUnsigned`.
template <typename T>
using SignednessTag = std::conditional_t<std::numeric_limits<T>::is_signed, IfSigned, IfUnsigned>;

// The tag for whether `T` is integral: `IfIntegral` or `IfNotIntegral`.
template <typename T>
using IntegralityTag = std::conditional_t<std::is_integral<T>::value, IfIntegral, IfNotIntegral>;

////////////////////////////////////////////////////////////////////////////////////////////////////
// `StaticCast<T, U>` implementation.

// `OpInput` and `OpOutput`:
template <typename T, typename U>
struct OpInputImpl<StaticCast<T, U>> : stdx::type_identity<T> {};
template <typename T, typename U>
struct OpOutputImpl<StaticCast<T, U>> : stdx::type_identity<U> {};

// `WithInputType`:
template <typename T, typename U, typename NewT>
struct WithInputTypeImpl<NewT, StaticCast<T, U>> : stdx::type_identity<StaticCast<NewT, U>> {};

// `StaticCast<T, U>` operation:
//
// This is an eager (materializing) operation: it produces a fresh `U`.  We take the input by
// forwarding reference and forward it into the cast, so that when the chain hands us an rvalue
// (e.g. the materialized result of a previous step), we *move* rather than copy a heap-backed rep.
template <typename T, typename U>
struct StaticCast {
    template <typename V>
    static AU_DEVICE_FUNC constexpr U apply_to(V &&value) {
        static_assert(std::is_same<std::decay_t<V>, std::decay_t<T>>::value,
                      "Internal library error: input type does not match operation input");
        return static_cast<U>(std::forward<V>(value));
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `ImplicitConversion<T, U>` implementation.

// `OpInput` and `OpOutput`:
template <typename T, typename U>
struct OpInputImpl<ImplicitConversion<T, U>> : stdx::type_identity<T> {};
template <typename T, typename U>
struct OpOutputImpl<ImplicitConversion<T, U>> : stdx::type_identity<U> {};

// `WithInputType`:
template <typename T, typename U, typename NewT>
struct WithInputTypeImpl<NewT, ImplicitConversion<T, U>>
    : stdx::type_identity<ImplicitConversion<NewT, U>> {};

// `ImplicitConversion<T, U>` operation:
//
// Like `StaticCast`, this is eager: forward the input so an rvalue is moved into the produced `U`.
template <typename T, typename U>
struct ImplicitConversion {
    template <typename V>
    static AU_DEVICE_FUNC constexpr U apply_to(V &&value) {
        static_assert(std::is_same<std::decay_t<V>, std::decay_t<T>>::value,
                      "Internal library error: input type does not match operation input");
        return std::forward<V>(value);
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MultiplyTypeBy<T, M>` implementation.

// `OpInput` and `OpOutput`:
template <typename T, typename M>
struct OpInputImpl<MultiplyTypeBy<T, M>> : stdx::type_identity<T> {};
template <typename T, typename M>
struct OpOutputImpl<MultiplyTypeBy<T, M>>
    : stdx::type_identity<decltype(std::declval<T>() * std::declval<RealPart<T>>())>,
      RequirePromotedInput<MultiplyTypeBy<T, M>> {};

// Identity magnitude preserves type.
template <typename T>
struct OpOutputImpl<MultiplyTypeBy<T, Magnitude<>>> : stdx::type_identity<T> {};

// `WithInputType`:
template <typename T, typename M, typename NewT>
struct WithInputTypeImpl<NewT, MultiplyTypeBy<T, M>>
    : stdx::type_identity<MultiplyTypeBy<NewT, M>> {};

// `MultiplyTypeBy<T, M>` operation:
template <typename T, typename Mag>
struct MultiplyTypeBy {
    static AU_DEVICE_FUNC constexpr OpOutput<MultiplyTypeBy<T, Mag>> apply_to(const T &value) {
        return value * get_value<RealPart<T>>(Mag{});
    }
};

// Specialization for identity magnitude: just return the value unchanged.
//
// This is eager (it produces a `T` by value), so forward the input: an rvalue coming from a prior
// step in the chain is moved through rather than deep-copied.  (The non-identity `MultiplyTypeBy`
// above stays a `const T &` overload on purpose: it returns a *lazy* expression that refers to its
// input, so it must not take ownership of --- or dangle past --- that input.)
template <typename T>
struct MultiplyTypeBy<T, Magnitude<>> {
    template <typename V>
    static AU_DEVICE_FUNC constexpr T apply_to(V &&value) {
        static_assert(std::is_same<std::decay_t<V>, std::decay_t<T>>::value,
                      "Internal library error: input type does not match operation input");
        return std::forward<V>(value);
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `DivideTypeByInteger<T, M>` implementation.

// `OpInput` and `OpOutput`:
template <typename T, typename M>
struct OpInputImpl<DivideTypeByInteger<T, M>> : stdx::type_identity<T> {};
template <typename T, typename M>
struct OpOutputImpl<DivideTypeByInteger<T, M>>
    : stdx::type_identity<decltype(std::declval<T>() / std::declval<RealPart<T>>())>,
      RequirePromotedInput<DivideTypeByInteger<T, M>> {};

// `WithInputType`:
template <typename T, typename M, typename NewT>
struct WithInputTypeImpl<NewT, DivideTypeByInteger<T, M>>
    : stdx::type_identity<DivideTypeByInteger<NewT, M>> {};

template <typename T, typename M, MagRepresentationOutcome MagOutcome>
struct DivideTypeByIntegerImpl {
    static AU_DEVICE_FUNC constexpr OpOutput<DivideTypeByInteger<T, M>> apply_to(const T &value) {
        static_assert(MagOutcome == MagRepresentationOutcome::kOk, "Internal library error");
        return value / get_value<RealPart<T>>(M{});
    }
};

template <typename T, typename M>
struct DivideTypeByIntegerImpl<T, M, MagRepresentationOutcome::kErrCannotFit> {
    // If a number is too big to fit in the type, then dividing by it should produce 0.
    static AU_DEVICE_FUNC constexpr OpOutput<DivideTypeByInteger<T, M>> apply_to(const T &) {
        return OpOutput<DivideTypeByInteger<T, M>>{0};
    }
};

template <typename T, typename M>
struct DivideTypeByInteger
    : DivideTypeByIntegerImpl<T, M, get_value_result<RealPart<T>>(M{}).outcome> {
    static_assert(IsInteger<M>::value,
                  "Internal library error: inappropriate operation"
                  " (use `MultiplyTypeBy` with inverse instead)");
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `AddToType<T, M>` implementation.

// `OpInput` and `OpOutput`:
template <typename T, typename M>
struct OpInputImpl<AddToType<T, M>> : stdx::type_identity<T> {};
template <typename T, typename M>
struct OpOutputImpl<AddToType<T, M>>
    : stdx::type_identity<decltype(std::declval<T>() + std::declval<RealPart<T>>())>,
      RequirePromotedInput<AddToType<T, M>> {};

// `WithInputType`:
template <typename T, typename M, typename NewT>
struct WithInputTypeImpl<NewT, AddToType<T, M>> : stdx::type_identity<AddToType<NewT, M>> {};

// Add a positive magnitude, or subtract the absolute value of a negative one.  The last argument is
// `Sign<M>`.  We never form the negative value itself, so that this also works when the output type
// is unsigned.
template <typename Out, typename T, typename AbsM>
AU_DEVICE_FUNC constexpr Out add_mag_with_sign(const T &value, AbsM, Magnitude<>) {
    return value + get_value<RealPart<Out>>(AbsM{});
}
template <typename Out, typename T, typename AbsM>
AU_DEVICE_FUNC constexpr Out add_mag_with_sign(const T &value, AbsM, Magnitude<Negative>) {
    return value - get_value<RealPart<Out>>(AbsM{});
}

template <typename T, typename M>
struct AddToType {
    static AU_DEVICE_FUNC constexpr OpOutput<AddToType<T, M>> apply_to(const T &value) {
        return add_mag_with_sign<OpOutput<AddToType<T, M>>>(value, Abs<M>{}, Sign<M>{});
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `RequirePromotedInput<Op>` implementation.

template <typename T>
struct RequirePromotedType {
    static_assert(std::is_same<T, PromotedType<T>>::value,
                  "Internal library error: arithmetic ops need an already-promoted input type "
                  "(start with a `StaticCast<T, PromotedType<T>>`)");
};

template <typename Op>
struct RequirePromotedInput : RequirePromotedType<OpInput<Op>> {};

template <typename T>
struct RequirePromotedInput<MultiplyTypeBy<T, Magnitude<>>> {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// `OpSequence<Ops...>` implementation.

// `OpInput`:
template <typename Op, typename... Ops>
struct OpInputImpl<OpSequenceImpl<Op, Ops...>> : stdx::type_identity<OpInput<Op>> {};

// `OpOutput`:
template <typename Op, typename... Ops>
struct OpOutputImpl<OpSequenceImpl<Op, Ops...>>
    : stdx::type_identity<OpOutput<OpSequence<Ops...>>> {};
template <typename OnlyOp>
struct OpOutputImpl<OpSequenceImpl<OnlyOp>> : stdx::type_identity<OpOutput<OnlyOp>> {};

// `WithInputType`: the first op takes the new input type, and each later op takes the output type
// of the (new) op before it.
template <typename NewT, typename OnlyOp>
struct WithInputTypeImpl<NewT, OpSequenceImpl<OnlyOp>>
    : stdx::type_identity<OpSequence<WithInputType<NewT, OnlyOp>>> {};
template <typename NewT, typename Op, typename... Ops>
struct WithInputTypeImpl<NewT, OpSequenceImpl<Op, Ops...>>
    : stdx::type_identity<
          OpSequence<WithInputType<NewT, Op>,
                     WithInputType<OpOutput<WithInputType<NewT, Op>>, OpSequenceImpl<Ops...>>>> {};

// We thread the value through the chain by forwarding reference.  Each step's result is a prvalue
// (for eager steps) or a lazy expression referring to a still-live operand; forwarding lets the
// next step *move* an eager result rather than copy it.  The very first step still receives the
// caller's lvalue (e.g. a `Quantity`'s stored member), so it copies/converts exactly once --- that
// inherent conversion pass is unavoidable --- while every subsequent step moves.
template <typename Op>
struct OpSequenceImpl<Op> {
    template <typename V>
    static AU_DEVICE_FUNC constexpr auto apply_to(V &&value) {
        return Op::apply_to(std::forward<V>(value));
    }
};

template <typename Op, typename... Ops>
struct OpSequenceImpl<Op, Ops...> {
    template <typename V>
    static AU_DEVICE_FUNC constexpr auto apply_to(V &&value) {
        return OpSequenceImpl<Ops...>::apply_to(Op::apply_to(std::forward<V>(value)));
    }
};

}  // namespace auimpl
}  // namespace au



namespace au {

//
// A type trait that determines if a type is a valid representation type for `Quantity` or
// `QuantityPoint`.
//
template <typename T>
struct IsValidRep;

//
// A tag type to pass to `.as<SameRep>(...)` or `.in<SameRep>(...)`, indicating that the result
// should keep the same Rep as the input, rather than changing it.
//
// As a reminder: the "implicit rep" versions (i.e., no template parameter) _usually_ produce the
// same rep, but not always.  The most notable counter-examples are integer promotion, and Eigen
// expression templates.
//
struct SameRep;

namespace auimpl {
// Resolve `NewRep` to `Rep` when `NewRep` is the `SameRep` tag; otherwise, leave it untouched.
template <typename Rep, typename NewRep>
struct ResolveSameRepImpl : stdx::type_identity<NewRep> {};
template <typename Rep>
struct ResolveSameRepImpl<Rep, SameRep> : stdx::type_identity<Rep> {};
template <typename Rep, typename NewRep>
using ResolveSameRep = typename ResolveSameRepImpl<Rep, NewRep>::type;
}  // namespace auimpl

//
// A type trait to indicate whether the product of two types is a valid rep.
//
// Will validly return `false` if the product does not exist.
//
template <typename T, typename U>
struct IsProductValidRep;

//
// A type trait to indicate whether the quotient of two types is a valid rep.
//
// Will validly return `false` if the quotient does not exist.
//
template <typename T, typename U>
struct IsQuotientValidRep;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Implementation details below.
////////////////////////////////////////////////////////////////////////////////////////////////////

namespace auimpl {
template <typename T>
struct IsAuType : std::false_type {};

template <typename U, typename R>
struct IsAuType<::au::Quantity<U, R>> : std::true_type {};

template <typename U, typename R>
struct IsAuType<::au::QuantityPoint<U, R>> : std::true_type {};

//
// `NormalizeRep<T>`: strip vendor attributes (e.g. Green Hills' `__packed`) from an integral rep by
// naming a clean standard type, rather than relying on `std::decay` to drop the attribute (which
// GHS does not do).
//
// This is the _identity_ on every genuine standard type (integral or not), so it is a provable
// no-op for any rep a user would normally write.  It only rewrites a type that behaves like an
// integer, yet names *none* of the standard integer types.  This is the telltale sign of attributed
// types, such as `__packed uint16_t`.  In these cases, we map it to the fixed-width standard
// integer with the same `sizeof` and signedness.
//
// Critically, gating this on `std::is_integral<T>` won't work.  The whole reason `std::decay` fails
// to help on GHS is that GHS keeps vendor attributes on the type --- and it *also* mis-answers
// `std::is_integral` for such a type (it reports `false`).  So a normalization gated on
// `is_integral` not only won't be reliable, but also fails on the motivating example.  Instead we
// detect integer-ness through mechanisms the attribute does not defeat:
//
//   * Integer-ness: `is_integral<decltype(+declval<T>())>`.  Unary `+` triggers integral promotion,
//     which yields a fresh prvalue of a *standard* type --- this reliably strips the vendor
//     attribute.  (Note that Au already depends on exactly this behavior in `io.hh`).  We then ask
//     `is_integral` about that clean, promoted type, which GHS answers correctly.
//   * Width: `sizeof(T)` --- a core operator, unaffected by the attribute.
//   * Signedness: the value test `T(-1) < T(0)` --- core arithmetic, not `std::is_signed`.
//
// We additionally leave every standard type untouched, and never normalize class, union, or enum
// types, to keep this fix as targeted as possible.
//

// Is `T` *exactly* one of the standard integer types?  An attributed integral type compares unequal
// to all of these, so it is not "standard" by this definition.
template <typename T>
struct IsStandardInteger : stdx::disjunction<std::is_same<T, bool>,
                                             std::is_same<T, char>,
                                             std::is_same<T, signed char>,
                                             std::is_same<T, unsigned char>,
#if defined(__cpp_char8_t)
                                             std::is_same<T, char8_t>,
#endif
                                             std::is_same<T, char16_t>,
                                             std::is_same<T, char32_t>,
                                             std::is_same<T, wchar_t>,
                                             std::is_same<T, short>,
                                             std::is_same<T, unsigned short>,
                                             std::is_same<T, int>,
                                             std::is_same<T, unsigned int>,
                                             std::is_same<T, long>,
                                             std::is_same<T, unsigned long>,
                                             std::is_same<T, long long>,
                                             std::is_same<T, unsigned long long>> {
};

// The type `T` promotes to under unary `+`.  Integral promotion produces a fresh standard prvalue,
// which launders any vendor attribute off of `T`.  (Ill-formed --- hence a SFINAE removal below ---
// for types with no unary `+`, which is exactly what we want: they are not integers to normalize.)
template <typename T>
using PromotedRep = decltype(+std::declval<T>());

// Attribute-immune signedness: for an unsigned type `T(-1)` wraps to the maximum value (not `< 0`);
// for a signed type it is `-1`.  Uses arithmetic, not `std::is_signed` (which the attribute may
// defeat on GHS).
template <typename T>
constexpr bool rep_is_signed() {
    return static_cast<T>(-1) < static_cast<T>(0);
}

// Should we normalize `T`?  True exactly for an integer-behaving type that is not already a
// standard integer and is not a class/union/enum.  See the mechanism notes above for why none of
// these predicates route through `is_integral<T>` / `is_signed<T>` on the attributed type itself.
template <typename T, typename Enable = void>
struct ShouldNormalizeRep : std::false_type {};  // no unary `+` (e.g. most class reps): leave alone
template <typename T>
struct ShouldNormalizeRep<T, stdx::void_t<PromotedRep<T>>>
    : stdx::conjunction<std::is_integral<PromotedRep<T>>,
                        stdx::negation<IsStandardInteger<T>>,
                        stdx::negation<std::is_class<T>>,
                        stdx::negation<std::is_union<T>>,
                        stdx::negation<std::is_enum<T>>> {};

// Pick the fixed-width standard integer type (`int8_t` ... `int64_t` and unsigned counterparts)
// with the given `sizeof` and signedness; if none matches, fall back to `Fallback` (so an exotic
// integral such as `__int128`, whose width no fixed-width type covers, is left untouched rather
// than becoming a hard error).  We use the fixed-width candidates deliberately: there is exactly
// one per (size, signedness), so the selection is unambiguous --- no reliance on integer-rank
// tie-breaking.
template <typename Fallback, std::size_t Size, bool Signed, typename... Candidates>
struct FirstMatchingIntegerOr : stdx::type_identity<Fallback> {};

template <typename Fallback, std::size_t Size, bool Signed, typename C, typename... Rest>
struct FirstMatchingIntegerOr<Fallback, Size, Signed, C, Rest...>
    : std::conditional_t<sizeof(C) == Size && (std::is_signed<C>::value == Signed),
                         stdx::type_identity<C>,
                         FirstMatchingIntegerOr<Fallback, Size, Signed, Rest...>> {};

template <typename T, typename Enable = void>
struct NormalizeRepImpl : stdx::type_identity<T> {};  // non-integer or already-standard: identity

template <typename T>
struct NormalizeRepImpl<T, std::enable_if_t<ShouldNormalizeRep<T>::value>>
    : FirstMatchingIntegerOr<T,
                             sizeof(T),
                             rep_is_signed<T>(),
                             std::int8_t,
                             std::uint8_t,
                             std::int16_t,
                             std::uint16_t,
                             std::int32_t,
                             std::uint32_t,
                             std::int64_t,
                             std::uint64_t> {};

template <typename T>
using NormalizeRep = typename NormalizeRepImpl<T>::type;

template <typename T>
using CorrespondingUnit = typename CorrespondingQuantity<T>::Unit;

template <typename T>
using CorrespondingRep = typename CorrespondingQuantity<T>::Rep;

template <typename T>
struct HasCorrespondingQuantity
    : stdx::conjunction<stdx::experimental::is_detected<CorrespondingUnit, T>,
                        stdx::experimental::is_detected<CorrespondingRep, T>> {};

template <typename T>
using LooksLikeAuOrOtherQuantity = stdx::disjunction<IsAuType<T>, HasCorrespondingQuantity<T>>;

// We need a way to form an "operation on non-quantity types only".  That is: it's some operation,
// but _if either input is a quantity_, then we _don't even form the type_.
//
// The reason this very specific machinery lives in `rep.hh` is because when we're dealing with
// operations on "types that might be a rep", we know we can exclude quantity types right away.
// (Note that we're using the term "quantity" in an expansive sense, which includes not just
// `au::Quantity`, but also `au::QuantityPoint`, and "quantity-like" types from other libraries
// (which we consider as "anything that has a `CorrespondingQuantity`".
template <template <class...> class Op, typename... Ts>
struct ResultIfNoneAreQuantityImpl;
template <template <class...> class Op, typename... Ts>
using ResultIfNoneAreQuantity = typename ResultIfNoneAreQuantityImpl<Op, Ts...>::type;

// Default implementation where we know that none are quantities.
template <bool AreAnyQuantity, template <class...> class Op, typename... Ts>
struct ResultIfNoneAreQuantityHelper : stdx::type_identity<Op<Ts...>> {};

// Implementation if any of the types are quantities.
template <template <class...> class Op, typename... Ts>
struct ResultIfNoneAreQuantityHelper<true, Op, Ts...> : stdx::type_identity<void> {};

// The main implementation.
template <template <class...> class Op, typename... Ts>
struct ResultIfNoneAreQuantityImpl
    : ResultIfNoneAreQuantityHelper<stdx::disjunction<LooksLikeAuOrOtherQuantity<Ts>...>::value,
                                    Op,
                                    Ts...> {};

// A type whose _scalar_ is itself quantity-like --- say, a vector whose elements are `Quantity`
// --- can never be a valid rep, because using it as one would produce nested units.
template <typename T>
using ScalarOfOrVoid = stdx::experimental::detected_or_t<void, ::au::ScalarOf, T>;

template <typename T>
struct HasQuantityLikeScalar : LooksLikeAuOrOtherQuantity<ScalarOfOrVoid<T>> {};

// The `std::is_empty` is a good way to catch all of the various unit and other monovalue types in
// our library, which have little else in common.  It's also just intrinsically true that it
// wouldn't make much sense to use an empty type as a rep.
template <typename T>
struct IsKnownInvalidRep : stdx::disjunction<std::is_empty<T>,
                                             LooksLikeAuOrOtherQuantity<T>,
                                             std::is_same<void, T>,
                                             HasQuantityLikeScalar<T>> {};

// The type of the product of two types.
template <typename T, typename U>
using ProductType = decltype(std::declval<T>() * std::declval<U>());

template <typename T, typename U>
using ProductTypeOrVoid = stdx::experimental::detected_or_t<void, ProductType, T, U>;

// The type of the quotient of two types.
template <typename T, typename U>
using QuotientType = decltype(std::declval<T>() / std::declval<U>());

template <typename T, typename U>
using QuotientTypeOrVoid = stdx::experimental::detected_or_t<void, QuotientType, T, U>;
}  // namespace auimpl

// Implementation for `IsValidRep`.
//
// For now, we'll accept anything that isn't explicitly known to be invalid.  We may tighten this up
// later, but this seems like a reasonable starting point.
template <typename T>
struct IsValidRep : stdx::negation<auimpl::IsKnownInvalidRep<T>> {};

template <typename T, typename U>
struct IsProductValidRep
    : IsValidRep<auimpl::ResultIfNoneAreQuantity<auimpl::ProductTypeOrVoid, T, U>> {};

template <typename T, typename U>
struct IsQuotientValidRep
    : IsValidRep<auimpl::ResultIfNoneAreQuantity<auimpl::QuotientTypeOrVoid, T, U>> {};

}  // namespace au


namespace au {
namespace auimpl {

//
// `ConversionForRepsAndFactor<CastType, OldRep, NewRep, Factor>` is the operation that takes a
// value of `OldRep`, and produces the product of that value with magnitude `Factor`.
//
// If `NewRep` is `void`, the operation omits the final cast and returns the "natural" result type
// of applying the conversion factor (after any required promotion).
//
// Otherwise, the result is cast to `NewRep`, using casting operations according to `CastType`
// (`static_cast` or implicit conversions).
//
template <typename CastType, typename OldRep, typename NewRep, typename Factor>
struct ConversionForRepsAndFactorImpl;
template <typename CastType, typename OldRep, typename NewRep, typename Factor>
using ConversionForRepsAndFactor =
    typename ConversionForRepsAndFactorImpl<CastType, OldRep, NewRep, Factor>::type;

// Provide `UseStaticCast` as the first parameter to `ConversionForRepsAndFactor` to use
// `static_cast` to convert between representations.
struct UseStaticCast {};

// Provide `UseImplicitConversion` as the first parameter to `ConversionForRepsAndFactor` to use
// implicit conversions to convert between representations.
struct UseImplicitConversion {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Implementation details (`conversion_strategy.hh`):
////////////////////////////////////////////////////////////////////////////////////////////////////

//
// `ApplicationStrategyFor<T, Mag>` tells us how we should apply a magnitude `Mag` to a type `T`.
//

enum class MagKind {
    kDefault,
    kIntegerDivide,
    kNontrivialRational,
};

template <MagKind>
struct MagKindHolder {};

template <typename M>
struct MagKindForImpl
    : std::conditional<
          stdx::conjunction<IsRational<M>,
                            stdx::negation<std::is_same<Denominator<M>, Magnitude<>>>>::value,
          std::conditional_t<std::is_same<Abs<Numerator<M>>, Magnitude<>>::value,
                             MagKindHolder<MagKind::kIntegerDivide>,
                             MagKindHolder<MagKind::kNontrivialRational>>,
          MagKindHolder<MagKind::kDefault>> {};
template <typename M>
using MagKindFor = typename MagKindForImpl<M>::type;

template <typename T, typename Mag, typename MagKindValue>
struct ApplicationStrategyForImpl : stdx::type_identity<MultiplyTypeBy<T, Mag>> {};
template <typename T, typename Mag>
using ApplicationStrategyFor = typename ApplicationStrategyForImpl<T, Mag, MagKindFor<Mag>>::type;

template <typename T, typename Mag>
struct ApplicationStrategyForImpl<T, Mag, MagKindHolder<MagKind::kIntegerDivide>>
    : stdx::type_identity<DivideTypeByInteger<T, MagProduct<Sign<Mag>, Denominator<Mag>>>> {};

template <typename T, typename Mag>
struct ApplicationStrategyForImpl<T, Mag, MagKindHolder<MagKind::kNontrivialRational>>
    : std::conditional<std::is_integral<RealPart<T>>::value,
                       OpSequence<MultiplyTypeBy<T, Numerator<Mag>>,
                                  DivideTypeByInteger<OpOutput<MultiplyTypeBy<T, Numerator<Mag>>>,
                                                      Denominator<Mag>>>,
                       MultiplyTypeBy<T, Mag>> {};

//
// `ConversionRep<OldRep, NewRep>` is the rep we should use when applying the conversion factor.
//
template <typename OldRep, typename NewRep>
struct ConversionRepImpl;
template <typename OldRep, typename NewRep>
using ConversionRep = typename ConversionRepImpl<OldRep, NewRep>::type;

template <typename OldRep, typename NewRep>
struct IsRealToComplex
    : stdx::conjunction<std::is_same<OldRep, RealPart<OldRep>>,
                        stdx::experimental::is_detected<TypeOfRealMember, NewRep>> {};

template <typename OldRep, typename NewRep>
struct ConversionRepImpl
    : std::conditional<IsRealToComplex<OldRep, NewRep>::value,
                       PromotedType<std::common_type_t<RealPart<OldRep>, RealPart<NewRep>>>,
                       PromotedType<std::common_type_t<OldRep, NewRep>>> {};

//
// `HasConversionRep<OldRep, NewRep>` tells us (SFINAE-friendly) whether `ConversionRep<OldRep,
// NewRep>` is well-formed.
//
// The conversion arithmetic is hosted in `std::common_type` of the two reps, but some reps have no
// common type at all --- most notably, two *distinct* Eigen expression templates.  Asking
// `std::common_type` for such a pair is a hard error rather than a soft one, which would otherwise
// blow up any conversion *policy* check (e.g. the implicit-constructor's SFINAE guard) that merely
// needs to answer "is this conversion permitted?" with `false`.  This trait lets those callers
// short-circuit to `false` instead.
//
template <typename A, typename B>
using CommonTypeMemberT = typename std::common_type<A, B>::type;
template <typename A, typename B>
struct HasCommonType : stdx::experimental::is_detected<CommonTypeMemberT, A, B> {};

template <typename OldRep, typename NewRep>
struct HasConversionRep : std::conditional_t<IsRealToComplex<OldRep, NewRep>::value,
                                             HasCommonType<RealPart<OldRep>, RealPart<NewRep>>,
                                             HasCommonType<OldRep, NewRep>> {};

//
// `CastStep<CastType, T, U>` is a single step of casting from type `T` to type `U`, using the
// appropriate operation based on `CastType`.
//
template <typename CastType, typename T, typename U>
struct CastStepImpl;
template <typename CastType, typename T, typename U>
using CastStep = typename CastStepImpl<CastType, T, U>::type;

template <typename T, typename U>
struct CastStepImpl<UseStaticCast, T, U> : stdx::type_identity<StaticCast<T, U>> {};

template <typename T, typename U>
struct CastStepImpl<UseImplicitConversion, T, U> : stdx::type_identity<ImplicitConversion<T, U>> {};

//
// `CastSequence<CastType, T, U>` is the sequence of operations that gets us from `T` to `U`, using
// `CastStep<CastType, T, U>` for each step.
//
// Normally, of course, this is just a single step of `CastStep<CastType, T, U>`.  But we have weird
// edge cases like going from `double` to `std::complex<int>`, which require an intermediate step of
// casting to `int`.
//

template <typename CastType, typename T, typename U>
struct CastSequenceImpl
    : std::conditional<
          stdx::conjunction<IsRealToComplex<T, U>,
                            stdx::negation<std::is_same<T, RealPart<U>>>>::value,
          OpSequence<CastStep<CastType, T, RealPart<U>>, CastStep<CastType, RealPart<U>, U>>,
          CastStep<CastType, T, U>> {};
template <typename CastType, typename T, typename U>
using CastSequence = typename CastSequenceImpl<CastType, T, U>::type;

//
// `FullConversionImpl<CastType, OldRep, ConversionRepT, NewRep, Factor>` should resolve to the most
// efficient sequence of operations for a conversion from `OldRep` to `NewRep`, with a magnitude
// `Factor`, where `ConversionRepT` is the promoted type of the common type of `OldRep` and
// `NewRep`.  `CastType` discriminates between `static_cast` and implicit conversions.
//

// Helper to get the output type after applying the conversion factor.
template <typename Rep, typename Factor>
using ApplicationOutputFor = OpOutput<ApplicationStrategyFor<Rep, Factor>>;

template <typename CastType,
          typename OldRep,
          typename ConversionRepT,
          typename NewRep,
          typename Factor>
struct FullConversionImpl
    : stdx::type_identity<OpSequence<
          CastSequence<CastType, OldRep, ConversionRepT>,
          ApplicationStrategyFor<ConversionRepT, Factor>,
          CastSequence<CastType, ApplicationOutputFor<ConversionRepT, Factor>, NewRep>>> {};

template <typename CastType, typename OldRepIsConversionRep, typename NewRep, typename Factor>
struct FullConversionImpl<CastType, OldRepIsConversionRep, OldRepIsConversionRep, NewRep, Factor>
    : stdx::type_identity<OpSequence<
          ApplicationStrategyFor<OldRepIsConversionRep, Factor>,
          CastSequence<CastType, ApplicationOutputFor<OldRepIsConversionRep, Factor>, NewRep>>> {};

template <typename CastType, typename OldRep, typename NewRepIsConversionRep, typename Factor>
struct FullConversionImpl<CastType, OldRep, NewRepIsConversionRep, NewRepIsConversionRep, Factor>
    : stdx::type_identity<OpSequence<CastSequence<CastType, OldRep, NewRepIsConversionRep>,
                                     ApplicationStrategyFor<NewRepIsConversionRep, Factor>>> {};

// When OldRep == ConversionRep == NewRep and the application output matches Rep, no cast needed.
template <typename CastType, typename Rep, typename Factor>
struct FullConversionImpl<CastType, Rep, Rep, Rep, Factor>
    : std::conditional<std::is_same<ApplicationOutputFor<Rep, Factor>, Rep>::value,
                       ApplicationStrategyFor<Rep, Factor>,
                       OpSequence<ApplicationStrategyFor<Rep, Factor>,
                                  CastSequence<CastType, ApplicationOutputFor<Rep, Factor>, Rep>>> {
};

// To implement `ConversionForRepsAndFactor`, delegate to `FullConversionImpl`.
template <typename CastType, typename OldRep, typename NewRep, typename Factor>
struct ConversionForRepsAndFactorImpl
    : FullConversionImpl<CastType, OldRep, ConversionRep<OldRep, NewRep>, NewRep, Factor> {};

// Identity factor: just cast, no arithmetic.
template <typename CastType, typename OldRep, typename NewRep>
struct ConversionForRepsAndFactorImpl<CastType, OldRep, NewRep, Magnitude<>>
    : FullConversionImpl<CastType, OldRep, ConversionRep<OldRep, NewRep>, NewRep, Magnitude<>> {};

// Specialization for `void`: apply the conversion factor with proper promotion,
// but don't add a final cast to force a specific output type.
template <typename CastType, typename OldRep, typename Factor>
struct ConversionForRepsAndFactorImpl<CastType, OldRep, void, Factor>
    : FullConversionImpl<CastType,
                         OldRep,
                         PromotedType<OldRep>,
                         ApplicationOutputFor<PromotedType<OldRep>, Factor>,
                         Factor> {};

// Identity factor, implicit rep: no conversion at all.
template <typename CastType, typename OldRep>
struct ConversionForRepsAndFactorImpl<CastType, OldRep, void, Magnitude<>>
    : FullConversionImpl<CastType, OldRep, OldRep, OldRep, Magnitude<>> {};

}  // namespace auimpl
}  // namespace au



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

// Bounds for casting `T` to `U`, when both are arithmetic.  The limits are values of `U` (by
// default, its whole range), and the safe inputs are the values of `T` between them.
template <typename T, typename U, typename ULimit>
struct BoundsForStaticCastBetweenArithmeticTypes {
    static constexpr Bound<T> lower() {
        return FitIntoType<T, U>::lowest_at_least(LowerLimit<U, ULimit>::value());
    }
    static constexpr Bound<T> upper() {
        return FitIntoType<T, U>::highest_at_most(UpperLimit<U, ULimit>::value());
    }
};

template <typename T, typename U>
using IsStaticCastBetweenArithmeticTypes =
    stdx::conjunction<std::is_arithmetic<T>, std::is_arithmetic<U>>;

// `T` and `U` here are the "scalar types" (see top of file).
template <typename T, typename U, typename ULimit>
struct MinGoodImplForStaticCastOfRealParts
    : std::conditional_t<
          IsStaticCastBetweenArithmeticTypes<T, U>::value,
          stdx::type_identity<
              MinGoodFromBounds<T, BoundsForStaticCastBetweenArithmeticTypes<T, U, ULimit>>>,
          OverflowBoundaryNotYetImplemented<StaticCast<T, U>>> {};

template <typename T, typename U, typename ULimit>
struct MaxGoodImplForStaticCastOfRealParts
    : std::conditional_t<
          IsStaticCastBetweenArithmeticTypes<T, U>::value,
          stdx::type_identity<
              MaxGoodFromBounds<T, BoundsForStaticCastBetweenArithmeticTypes<T, U, ULimit>>>,
          OverflowBoundaryNotYetImplemented<StaticCast<T, U>>> {};

template <typename T, typename U, typename ULimit>
struct MinGoodImpl<StaticCast<T, U>, ULimit>
    : MinGoodImplForStaticCastOfRealParts<RealPart<T>, RealPart<U>, ULimit> {};

template <typename T, typename U, typename ULimit>
struct MaxGoodImpl<StaticCast<T, U>, ULimit>
    : MaxGoodImplForStaticCastOfRealParts<RealPart<T>, RealPart<U>, ULimit> {};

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
// `AddToType<T, M>` implementation.

// `x - a` (`value_minus`) or `x + a` (`value_plus`), as an ideal bound, for a non-negative `a`.
template <typename T>
constexpr Bound<T> value_minus(T x, T a) {
    return Less{}(x, static_cast<T>(std::numeric_limits<T>::lowest() + a))
               ? bound_below_range<T>()
               : bound_in_range(static_cast<T>(x - a));
}
template <typename T>
constexpr Bound<T> value_plus(T x, T a) {
    return Greater{}(x, static_cast<T>(std::numeric_limits<T>::max() - a))
               ? bound_above_range<T>()
               : bound_in_range(static_cast<T>(x + a));
}

// `limit - M`, as an ideal bound, where `abs_m` is the value of `Abs<M>`.  The last argument is
// `Sign<M>`.  We never form the negative value of `M` itself, which an unsigned `T` can't hold.
template <typename T>
constexpr Bound<T> limit_minus_added_mag(T limit, T abs_m, Magnitude<>) {
    return value_minus(limit, abs_m);
}
template <typename T>
constexpr Bound<T> limit_minus_added_mag(T limit, T abs_m, Magnitude<Negative>) {
    return value_plus(limit, abs_m);
}

// The bounds for an op for which no input is safe.
template <typename T>
struct BoundsAllowingNoInput {
    static constexpr Bound<T> lower() { return bound_above_range<T>(); }
    static constexpr Bound<T> upper() { return bound_below_range<T>(); }
};

// Bounds for `x + M`: `x + M` is within the limits exactly when `x` is within the limits minus `M`.
//
// `AbsMOutcome` says how representing `Abs<M>` in `T` went.  Only two outcomes are supported:
// `Abs<M>` fits in `T` (`kOk`), or it is too big (`kErrCannotFit`).  Any other outcome (e.g., a
// non-integer magnitude, when `T` is integral) is a compile time error: the bounds would have no
// meaningful answer to express.
template <typename T, typename M, typename Limits, MagRepresentationOutcome AbsMOutcome>
struct BoundsForAddToTypeGivenAbsOutcome {
    static_assert(is_ok_or_err_cannot_fit(AbsMOutcome),
                  "Internal library error: added magnitude must be representable in T, unless too "
                  "big");
};

// If `Abs<M>` is too big to fit in `T`, then `AddToType` can't compute a correct result for any
// input: every input overflows.
template <typename T, typename M, typename Limits>
struct BoundsForAddToTypeGivenAbsOutcome<T, M, Limits, MagRepresentationOutcome::kErrCannotFit>
    : BoundsAllowingNoInput<T> {};

template <typename T, typename M, typename Limits>
struct BoundsForAddToTypeGivenAbsOutcome<T, M, Limits, MagRepresentationOutcome::kOk> {
    static constexpr T abs_m() { return get_value<T>(Abs<M>{}); }

    static constexpr Bound<T> lower() {
        return limit_minus_added_mag(LowerLimit<T, Limits>::value(), abs_m(), Sign<M>{});
    }
    static constexpr Bound<T> upper() {
        return limit_minus_added_mag(UpperLimit<T, Limits>::value(), abs_m(), Sign<M>{});
    }
};

template <typename T, typename M, typename Limits>
struct BoundsForAddToType
    : BoundsForAddToTypeGivenAbsOutcome<T, M, Limits, get_value_result<T>(Abs<M>{}).outcome> {};

template <typename T, typename M, typename Limits>
struct MinGoodImpl<AddToType<T, M>, Limits>
    : stdx::type_identity<
          MinGoodFromBounds<RealPart<T>, BoundsForAddToType<RealPart<T>, M, Limits>>> {};

template <typename T, typename M, typename Limits>
struct MaxGoodImpl<AddToType<T, M>, Limits>
    : stdx::type_identity<
          MaxGoodFromBounds<RealPart<T>, BoundsForAddToType<RealPart<T>, M, Limits>>> {};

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



namespace au {

template <typename R>
class View;

template <typename R>
constexpr View<R> make_view(R &ref);

// A non-owning mutable view of a value.
//
// View<R> wraps a pointer to R, providing reference-like semantics:
// - Reading: implicit conversion to R
// - Writing: assignment writes through
// - Arithmetic: operations dereference and return values (not views)
// - Element access: returns View of the element type (preserves mutability)
//
// This enables `Quantity<U, View<R>>` to act as a mutable view of a Quantity's rep.
template <typename R>
class View {
 public:
    constexpr explicit View(R &ref) : ptr_{&ref} {}

    constexpr View(const View &) = default;

    // Reading: implicit conversion to underlying type.
    constexpr operator R() const { return *ptr_; }

    // Writing: assign through to the underlying value.
    constexpr View &operator=(const R &value) {
        *ptr_ = value;
        return *this;
    }

    // Copy assignment writes through rather than rebinding.
    constexpr View &operator=(const View &other) {
        *ptr_ = *other.ptr_;
        return *this;
    }

    // Element access: always return View to preserve mutability through the pointer.
    template <typename I>
    constexpr auto operator[](I i) const {
        return make_view((*ptr_)[i]);
    }

    template <typename... Is>
    constexpr auto operator()(Is... is) const {
        return make_view((*ptr_)(is...));
    }

    // Arithmetic: dereference and return values.
    friend constexpr R operator+(View a, View b) { return *a.ptr_ + *b.ptr_; }
    friend constexpr R operator+(View a, const R &b) { return *a.ptr_ + b; }
    friend constexpr R operator+(const R &a, View b) { return a + *b.ptr_; }

    friend constexpr R operator-(View a, View b) { return *a.ptr_ - *b.ptr_; }
    friend constexpr R operator-(View a, const R &b) { return *a.ptr_ - b; }
    friend constexpr R operator-(const R &a, View b) { return a - *b.ptr_; }

    // Scalar multiplication/division.
    template <typename T>
    friend constexpr auto operator*(View a, T s) -> decltype(std::declval<R>() * s) {
        return *a.ptr_ * s;
    }
    template <typename T>
    friend constexpr auto operator*(T s, View a) -> decltype(s * std::declval<R>()) {
        return s * *a.ptr_;
    }
    template <typename T>
    friend constexpr auto operator/(View a, T s) -> decltype(std::declval<R>() / s) {
        return *a.ptr_ / s;
    }
    template <typename T>
    friend constexpr auto operator/(T s, View a) -> decltype(s / std::declval<R>()) {
        return s / *a.ptr_;
    }

    // Compound assignment.
    constexpr View &operator+=(const R &other) {
        *ptr_ += other;
        return *this;
    }
    constexpr View &operator-=(const R &other) {
        *ptr_ -= other;
        return *this;
    }
    template <typename T>
    constexpr View &operator*=(T s) {
        *ptr_ *= s;
        return *this;
    }
    template <typename T>
    constexpr View &operator/=(T s) {
        *ptr_ /= s;
        return *this;
    }

 private:
    R *ptr_;
};

// Type trait to detect View types.
template <typename T>
struct IsView : std::false_type {};
template <typename R>
struct IsView<View<R>> : std::true_type {};

namespace auimpl {

// Get underlying type, stripping View wrapper if present.
template <typename T>
struct UnderlyingTypeImpl : stdx::type_identity<T> {};
template <typename R>
struct UnderlyingTypeImpl<View<R>> : stdx::type_identity<R> {};
template <typename T>
using UnderlyingType = typename UnderlyingTypeImpl<T>::type;

// RealPart for View delegates to the underlying type (legacy fallback path).
template <typename R>
struct RealPartImpl<View<R>> : RealPartImpl<R> {};

}  // namespace auimpl

// ScalarOfTrait for View delegates to the underlying type.
template <typename R>
struct ScalarOfTrait<View<R>, std::enable_if_t<stdx::experimental::is_detected<ScalarOf, R>::value>>
    : ScalarOfTrait<R> {};

// Helper to create a view of a value.
template <typename R>
constexpr View<R> make_view(R &ref) {
    return View<R>{ref};
}

}  // namespace au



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


#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
#include <compare>
#endif


namespace au {

//
// Make a Quantity of the given Unit, which has this value as measured in the Unit.
//
// lvalue: copy.  (Never move something the caller still owns; also the only thing that works for a
// packed field, which can't bind to a non-const reference.)
template <typename UnitT, typename T>
AU_DEVICE_FUNC constexpr auto make_quantity(const T &value) {
    return QuantityMaker<UnitT>{}(value);
}

// rvalue: move.
template <typename UnitT,
          typename T,
          typename = std::enable_if_t<!std::is_lvalue_reference<T>::value>>
AU_DEVICE_FUNC constexpr auto make_quantity(T &&value) {
    return QuantityMaker<UnitT>{}(std::move(value));
}

// Trait to check whether two Quantity types are exactly equivalent.
//
// For purposes of our library, "equivalent" means that they have the same Dimension and Magnitude.
template <typename Q1, typename Q2>
struct AreQuantityTypesEquivalent;

// Trait for a type T which corresponds exactly to some Quantity type.
//
// "Correspondence" with a `Quantity<U, R>` means that T stores a value in a numeric datatype R, and
// this value represents a quantity whose unit of measure is quantity-equivalent to U.
//
// The canonical examples are the `duration` types from the `std::chrono::library`.  For example,
// `std::chrono::duration<double, std::nano>` exactly corresponds to `QuantityD<Nano<Seconds>>`, and
// it is always OK to convert back and forth between these types implicitly.
//
// To add support for a type T which is equivalent to Quantity<U, R>, define a specialization of
// `CorrespondingQuantity<T>` with a member alias `Unit` for `U`, and `Rep` for `R`.  You should
// then add static member functions as follows to add support for each direction of conversion.
//   - For T -> Quantity, define `R extract_value(T)`.
//   - For Quantity -> T, define `T construct_from_value(R)`.
template <typename T>
struct CorrespondingQuantity {};

namespace auimpl {
template <typename T>
using CorrespondingQuantityType =
    Quantity<typename CorrespondingQuantity<T>::Unit, typename CorrespondingQuantity<T>::Rep>;
}  // namespace auimpl

// Redirect various cvref-qualified specializations to the "main" specialization.
//
// We use this slightly counterintuitive approach, rather than a more conventional
// `remove_cvref_t`-based approach, because the latter causes an _internal compiler error_ on the
// ACI QNX build.
template <typename T>
struct CorrespondingQuantity<const T> : CorrespondingQuantity<T> {};
template <typename T>
struct CorrespondingQuantity<T &> : CorrespondingQuantity<T> {};
template <typename T>
struct CorrespondingQuantity<const T &> : CorrespondingQuantity<T> {};

// Request conversion of any type to its corresponding Quantity, if there is one.
//
// This is a way to explicitly and readably "enter the au Quantity domain" when we have some
// non-au-Quantity type which is nevertheless exactly and unambiguously equivalent to some Quantity.
//
// `as_quantity()` is SFINAE-friendly: we can use it to constrain templates to types `T` which are
// exactly equivalent to some Quantity type.
template <typename T>
AU_DEVICE_FUNC constexpr auto as_quantity(T &&x) -> auimpl::CorrespondingQuantityType<T> {
    using Q = CorrespondingQuantity<T>;
    static_assert(IsUnit<typename Q::Unit>{}, "No Quantity corresponding to type");

    auto value = Q::extract_value(std::forward<T>(x));
    static_assert(std::is_same<decltype(value), typename Q::Rep>{},
                  "Inconsistent CorrespondingQuantity implementation");

    return make_quantity<typename Q::Unit>(value);
}

// Callsite-readable way to convert a `Quantity` to a raw number.
//
// Only works for dimensionless `Quantities`; will return a compile-time error otherwise.
//
// Identity for non-`Quantity` types.
template <typename U, typename R, typename RiskPolicyT = decltype(check_for(ALL_RISKS))>
AU_DEVICE_FUNC constexpr R as_raw_number(Quantity<U, R> q, RiskPolicyT policy = RiskPolicyT{}) {
    return q.in(UnitProduct<>{}, policy);
}
template <typename T>
AU_DEVICE_FUNC constexpr T as_raw_number(T x) {
    return x;
}

namespace auimpl {
// We implement `Quantity` comparisons by converting to a common unit, and comparing the values
// stored in the underlying Rep types.  This means we need to know the _sign_ of that common unit,
// so we can know which order to pass those underlying values (it gets reversed for negative units).
template <typename SignMag, typename Op>
struct SignAwareComparison;

// Forbid integer division of quantities, unless their units are quantity-equivalent.
template <typename U, typename R, typename OtherUnit, typename OtherRep>
AU_DEVICE_FUNC constexpr void warn_if_integer_division() {
    constexpr bool uses_integer_division =
        (std::is_integral<R>::value && std::is_integral<OtherRep>::value);
    constexpr bool are_units_quantity_equivalent = AreUnitsQuantityEquivalent<U, OtherUnit>::value;
    static_assert(are_units_quantity_equivalent || !uses_integer_division,
                  "Integer division forbidden.  See "
                  "<https://aurora-opensource.github.io/au/main/troubleshooting/"
                  "#integer-division-forbidden> for more details about the risks, "
                  "and your options to resolve this error.");
}
}  // namespace auimpl

template <typename UnitT, typename RepT>
class Quantity {
    template <bool ImplicitOk, typename OtherUnit, typename OtherRep>
    using EnableIfImplicitOkIs = std::enable_if_t<
        ImplicitOk ==
        ConstructionPolicy<UnitT, RepT>::template PermitImplicitFrom<OtherUnit, OtherRep>::value>;

    // We could consider making this public someday, if we had a use case.
    using Sign = UnitSign<UnitT>;

    // Not strictly necessary, but we want to keep each comparator implementation to one line.
    using Eq = auimpl::SignAwareComparison<Sign, auimpl::Equal>;
    using Ne = auimpl::SignAwareComparison<Sign, auimpl::NotEqual>;
    using Lt = auimpl::SignAwareComparison<Sign, auimpl::Less>;
    using Le = auimpl::SignAwareComparison<Sign, auimpl::LessEqual>;
    using Gt = auimpl::SignAwareComparison<Sign, auimpl::Greater>;
    using Ge = auimpl::SignAwareComparison<Sign, auimpl::GreaterEqual>;

 public:
    using Rep = RepT;
    using Unit = UnitT;
    static constexpr auto unit = Unit{};

    static_assert(IsValidRep<Rep>::value, "Rep must meet our requirements for a rep");

    // IMPLICIT constructor for another Quantity of the same Dimension.
    template <typename OtherUnit,
              typename OtherRep,
              typename Enable = EnableIfImplicitOkIs<true, OtherUnit, OtherRep>>
    AU_DEVICE_FUNC constexpr Quantity(
        const Quantity<OtherUnit, OtherRep> &other)  // NOLINT(runtime/explicit)
        // `ignore(ALL_RISKS)` because we already determined that this implicit conversion is OK.
        : value_{other.template in_impl<auimpl::UseImplicitConversion, Rep>(UnitT{},
                                                                            ignore(ALL_RISKS))} {}

    // EXPLICIT constructor for another Quantity of the same Dimension.
    template <typename OtherUnit,
              typename OtherRep,
              typename Enable = EnableIfImplicitOkIs<false, OtherUnit, OtherRep>,
              typename ThisUnusedTemplateParameterDistinguishesUsFromTheAboveConstructor = void>
    // Deleted: use `.as<NewRep>(new_unit)` to force a cast.
    explicit constexpr Quantity(const Quantity<OtherUnit, OtherRep> &other) = delete;

    // Constructor for another Quantity with an explicit conversion risk policy.
    template <typename OtherUnit,
              typename OtherRep,
              typename RiskPolicyT,
              std::enable_if_t<IsConversionRiskPolicy<RiskPolicyT>::value, int> = 0>
    AU_DEVICE_FUNC constexpr Quantity(const Quantity<OtherUnit, OtherRep> &other,
                                      RiskPolicyT policy)
        : value_{other.template in<Rep>(UnitT{}, policy)} {}

    // Construct this Quantity with a value of exactly Zero.
    AU_DEVICE_FUNC constexpr Quantity(Zero) : value_{0} {}

    AU_DEVICE_FUNC constexpr Quantity() noexcept = default;
    AU_DEVICE_FUNC constexpr Quantity(const Quantity &) = default;
    AU_DEVICE_FUNC constexpr Quantity(Quantity &&) = default;

    // Implicit construction from any exactly-equivalent type.
    template <
        typename T,
        std::enable_if_t<std::is_convertible<auimpl::CorrespondingQuantityType<T>, Quantity>::value,
                         int> = 0>
    AU_DEVICE_FUNC constexpr Quantity(T &&x) : Quantity{as_quantity(std::forward<T>(x))} {}

    // `q.as<Rep>()`, or `q.as<Rep>(risk_policy)`
    template <typename NewRep,
              typename RiskPolicyT = decltype(check_for(ALL_RISKS)),
              std::enable_if_t<IsConversionRiskPolicy<RiskPolicyT>::value, int> = 0>
    AU_DEVICE_FUNC constexpr auto as(RiskPolicyT policy = RiskPolicyT{}) const {
        using ActualRep = auimpl::ResolveSameRep<Rep, NewRep>;
        return make_quantity<Unit>(in_impl<auimpl::UseStaticCast, ActualRep>(Unit{}, policy));
    }

    // `q.as<Rep>(new_unit)`, or `q.as<Rep>(new_unit, risk_policy)`
    template <typename NewRep,
              typename NewUnitSlot,
              typename RiskPolicyT = decltype(check_for(ALL_RISKS)),
              std::enable_if_t<!IsConversionRiskPolicy<NewUnitSlot>::value, int> = 0>
    AU_DEVICE_FUNC constexpr auto as(NewUnitSlot u, RiskPolicyT policy = RiskPolicyT{}) const {
        using ActualRep = auimpl::ResolveSameRep<Rep, NewRep>;
        return make_quantity<AssociatedUnit<NewUnitSlot>>(
            in_impl<auimpl::UseStaticCast, ActualRep>(u, policy));
    }

    // `q.as(new_unit)`, or `q.as(new_unit, risk_policy)`
    template <typename NewUnitSlot, typename RiskPolicyT = decltype(check_for(ALL_RISKS))>
    AU_DEVICE_FUNC constexpr auto as(NewUnitSlot u, RiskPolicyT policy = RiskPolicyT{}) const {
        return make_quantity<AssociatedUnit<NewUnitSlot>>(
            in_impl<auimpl::UseStaticCast, void>(u, policy));
    }

    // `q.in<Rep>(new_unit)`, or `q.in<Rep>(new_unit, risk_policy)`
    template <typename NewRep,
              typename NewUnitSlot,
              typename RiskPolicyT = decltype(check_for(ALL_RISKS))>
    AU_DEVICE_FUNC constexpr auto in(NewUnitSlot u, RiskPolicyT policy = RiskPolicyT{}) const {
        using ActualRep = auimpl::ResolveSameRep<Rep, NewRep>;
        return in_impl<auimpl::UseStaticCast, ActualRep>(u, policy);
    }

    // `q.in(new_unit)`, or `q.in(new_unit, risk_policy)`
    template <typename NewUnitSlot, typename RiskPolicyT = decltype(check_for(ALL_RISKS))>
    AU_DEVICE_FUNC constexpr auto in(NewUnitSlot u, RiskPolicyT policy = RiskPolicyT{}) const {
        return in_impl<auimpl::UseStaticCast, void>(u, policy);
    }

    // Direct access to the underlying value member, with any Quantity-equivalent Unit.
    //
    // Mutable access:
    template <typename UnitSlot>
    AU_DEVICE_FUNC constexpr Rep &data_in(UnitSlot) {
        static_assert(AreUnitsQuantityEquivalent<AssociatedUnit<UnitSlot>, Unit>::value,
                      "Can only access value via Quantity-equivalent unit");
        return value_;
    }
    // Const access:
    template <typename UnitSlot>
    AU_DEVICE_FUNC constexpr const Rep &data_in(UnitSlot) const {
        static_assert(AreUnitsQuantityEquivalent<AssociatedUnit<UnitSlot>, Unit>::value,
                      "Can only access value via Quantity-equivalent unit");
        return value_;
    }

    // Passthrough element access for vector/matrix rep types.
    template <typename R = Rep, typename I>
    AU_DEVICE_FUNC constexpr auto operator[](I i) const
        -> decltype(make_quantity<UnitT>(std::declval<const R &>()[i])) {
        return make_quantity<UnitT>(value_[i]);
    }

    template <typename R = Rep, typename... Is>
    AU_DEVICE_FUNC constexpr auto operator()(Is... is) const
        -> decltype(make_quantity<UnitT>(std::declval<const R &>()(is...))) {
        return make_quantity<UnitT>(value_(is...));
    }

    // Return a mutable view of this Quantity.
    AU_DEVICE_FUNC constexpr Quantity<UnitT, View<RepT>> mutable_view() & {
        return make_quantity<UnitT>(make_view(value_));
    }

    // Permit this factory functor to access our private constructor.
    //
    // We allow this because it explicitly names the unit at the callsite, even if people refer to
    // this present Quantity type by an alias that omits the unit.  This preserves Unit Safety and
    // promotes callsite readability.
    friend struct QuantityMaker<UnitT>;

    // Comparison operators.
    friend AU_DEVICE_FUNC constexpr bool operator==(Quantity a, Quantity b) {
        return Eq{}(a.value_, b.value_);
    }
    friend AU_DEVICE_FUNC constexpr bool operator!=(Quantity a, Quantity b) {
        return Ne{}(a.value_, b.value_);
    }
    friend AU_DEVICE_FUNC constexpr bool operator<(Quantity a, Quantity b) {
        return Lt{}(a.value_, b.value_);
    }
    friend AU_DEVICE_FUNC constexpr bool operator<=(Quantity a, Quantity b) {
        return Le{}(a.value_, b.value_);
    }
    friend AU_DEVICE_FUNC constexpr bool operator>(Quantity a, Quantity b) {
        return Gt{}(a.value_, b.value_);
    }
    friend AU_DEVICE_FUNC constexpr bool operator>=(Quantity a, Quantity b) {
        return Ge{}(a.value_, b.value_);
    }

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
    using Twc = auimpl::SignAwareComparison<Sign, auimpl::ThreeWayCompare>;
    friend AU_DEVICE_FUNC constexpr auto operator<=>(Quantity a, Quantity b) {
        return Twc{}(a.value_, b.value_);
    }
#endif

    // Addition and subtraction for like quantities.
    friend AU_DEVICE_FUNC constexpr Quantity<UnitT,
                                             decltype(std::declval<RepT>() + std::declval<RepT>())>
    operator+(const Quantity &a, const Quantity &b) {
        return make_quantity<UnitT>(a.value_ + b.value_);
    }
    friend AU_DEVICE_FUNC constexpr Quantity<UnitT,
                                             decltype(std::declval<RepT>() - std::declval<RepT>())>
    operator-(const Quantity &a, const Quantity &b) {
        return make_quantity<UnitT>(a.value_ - b.value_);
    }

    // Multiplication for dimensioned quantities.
    //
    // We take `q` by reference and read its value via `data_in` (a reference), rather than by value
    // via `in` (a copy).  For lazy-expression reps (e.g. Eigen), the product node binds its operand
    // by reference; a by-value operand would be a temporary that dies when this function returns,
    // leaving the result's rep dangling.  `data_in` instead references the caller's live object.
    template <typename OtherUnit, typename OtherRep>
    AU_DEVICE_FUNC constexpr auto operator*(const Quantity<OtherUnit, OtherRep> &q) const {
        return make_quantity<UnitProduct<Unit, OtherUnit>>(value_ * q.data_in(OtherUnit{}));
    }

    // Division for dimensioned quantities.
    //
    // See `operator*` above for why `q` is taken by reference and read via `data_in`.
    template <typename OtherUnit, typename OtherRep>
    AU_DEVICE_FUNC constexpr auto operator/(const Quantity<OtherUnit, OtherRep> &q) const {
        auimpl::warn_if_integer_division<UnitT, RepT, OtherUnit, OtherRep>();
        return make_quantity<UnitQuotient<Unit, OtherUnit>>(value_ / q.data_in(OtherUnit{}));
    }

    // Copy and move assignment: lvalue-only.
    //
    // Ref-qualifying as `&` prevents silent no-ops like `q[0] = meters(10)`, where operator[]
    // returns by value and the assignment would modify a temporary.  The `&&`-qualified overloads
    // below re-enable rvalue assignment specifically for View reps, where it writes through.
    AU_DEVICE_FUNC constexpr Quantity &operator=(const Quantity &) & = default;
    AU_DEVICE_FUNC constexpr Quantity &operator=(Quantity &&) & = default;

    // Cross-unit assignment: lvalue-only.
    template <typename OtherUnit,
              typename OtherRep,
              typename Enable = EnableIfImplicitOkIs<true, OtherUnit, OtherRep>>
    AU_DEVICE_FUNC constexpr Quantity &operator=(Quantity<OtherUnit, OtherRep> other) & {
        value_ = other.template in_impl<auimpl::UseImplicitConversion, auimpl::UnderlyingType<Rep>>(
            Unit{}, check_for(ALL_RISKS));
        return *this;
    }

    // Rvalue assignment overloads for View reps (write-through semantics).
    template <typename R = Rep, std::enable_if_t<IsView<R>::value, int> = 0>
    AU_DEVICE_FUNC constexpr Quantity &operator=(const Quantity &other) && {
        value_ = other.value_;
        return *this;
    }
    template <typename OtherUnit,
              typename OtherRep,
              typename R = Rep,
              typename Enable = EnableIfImplicitOkIs<true, OtherUnit, OtherRep>,
              std::enable_if_t<IsView<R>::value, int> = 0>
    AU_DEVICE_FUNC constexpr Quantity &operator=(Quantity<OtherUnit, OtherRep> other) && {
        value_ = other.template in_impl<auimpl::UseImplicitConversion, auimpl::UnderlyingType<Rep>>(
            Unit{}, check_for(ALL_RISKS));
        return *this;
    }

    // Short-hand addition and subtraction assignment: lvalue-only by default.
    AU_DEVICE_FUNC constexpr Quantity &operator+=(Quantity other) & {
        value_ += other.value_;
        return *this;
    }
    AU_DEVICE_FUNC constexpr Quantity &operator-=(Quantity other) & {
        value_ -= other.value_;
        return *this;
    }

    // Support short-hand addition and subtraction on rvalues for view rep types only.
    template <typename R = Rep, std::enable_if_t<IsView<R>::value, int> = 0>
    AU_DEVICE_FUNC constexpr Quantity &operator+=(Quantity other) && {
        value_ += other.value_;
        return *this;
    }
    template <typename R = Rep, std::enable_if_t<IsView<R>::value, int> = 0>
    AU_DEVICE_FUNC constexpr Quantity &operator-=(Quantity other) && {
        value_ -= other.value_;
        return *this;
    }

    template <typename T>
    AU_DEVICE_FUNC constexpr void perform_shorthand_checks() {
        static_assert(
            IsValidRep<T>::value,
            "This overload is only for scalar mult/div-assignment with raw numeric types");

        static_assert((!std::is_integral<auimpl::RealPart<Rep>>::value) ||
                          std::is_integral<auimpl::RealPart<T>>::value,
                      "We don't support compound mult/div of integral types by floating point");
    }

    // Short-hand multiplication assignment: most types lvalue-only; view types support rvalues.
    template <typename T>
    AU_DEVICE_FUNC constexpr Quantity &operator*=(T s) & {
        perform_shorthand_checks<T>();

        value_ *= s;
        return *this;
    }
    template <typename T, typename R = Rep, std::enable_if_t<IsView<R>::value, int> = 0>
    AU_DEVICE_FUNC constexpr Quantity &operator*=(T s) && {
        perform_shorthand_checks<T>();

        value_ *= s;
        return *this;
    }

    // Short-hand division assignment: most types lvalue-only; view types support rvalues.
    template <typename T>
    AU_DEVICE_FUNC constexpr Quantity &operator/=(T s) & {
        perform_shorthand_checks<T>();

        value_ /= s;
        return *this;
    }
    template <typename T, typename R = Rep, std::enable_if_t<IsView<R>::value, int> = 0>
    AU_DEVICE_FUNC constexpr Quantity &operator/=(T s) && {
        perform_shorthand_checks<T>();

        value_ /= s;
        return *this;
    }

    // Modulo operator (defined only for integral rep).
    friend AU_DEVICE_FUNC constexpr Quantity operator%(Quantity a, Quantity b) {
        return {a.value_ % b.value_};
    }

    // Unary plus and minus.
    AU_DEVICE_FUNC constexpr Quantity operator+() const { return {+value_}; }
    AU_DEVICE_FUNC constexpr Quantity operator-() const { return {-value_}; }

    // Automatic conversion to Rep for Unitless type.
    template <typename U = UnitT, typename = std::enable_if_t<IsUnitlessUnit<U>::value>>
    AU_DEVICE_FUNC constexpr operator Rep() const {
        return value_;
    }

    // Automatic conversion to any equivalent type that supports it.
    template <
        typename T,
        std::enable_if_t<std::is_convertible<Quantity, auimpl::CorrespondingQuantityType<T>>::value,
                         int> = 0>
    AU_DEVICE_FUNC constexpr operator T() const {
        return CorrespondingQuantity<T>::construct_from_value(
            auimpl::CorrespondingQuantityType<T>{*this}.in(
                typename CorrespondingQuantity<T>::Unit{}));
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Pre-C++20 Non-Type Template Parameter (NTTP) functionality.
    //
    // If `Rep` is a built in integral type, then `Quantity::NTTP` can be used as a template
    // parameter.

    enum class NTTP : std::conditional_t<std::is_integral<Rep>::value, Rep, bool> {
        ENUM_VALUES_ARE_UNUSED
    };

    AU_DEVICE_FUNC constexpr Quantity(NTTP val) : value_{static_cast<Rep>(val)} {
        static_assert(std::is_integral<Rep>::value,
                      "NTTP functionality only works when rep is built-in integral type");
    }

    AU_DEVICE_FUNC constexpr operator NTTP() const {
        static_assert(std::is_integral<Rep>::value,
                      "NTTP functionality only works when rep is built-in integral type");
        return static_cast<NTTP>(value_);
    }

    template <typename C, C x = C::ENUM_VALUES_ARE_UNUSED>
    AU_DEVICE_FUNC constexpr operator C() const = delete;
    // If you got here ^^^, then you need to do your unit conversion **manually**.  Check the type
    // of the template parameter, and convert it to that same unit and rep.

    friend AU_DEVICE_FUNC constexpr Quantity from_nttp(NTTP val) { return val; }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Hidden friends for select math functions.
    //
    // Moving the implementation here lets us effortlessly support callsites where any number of
    // arguments are "shapeshifter" types that are compatible with this Quantity (such as `ZERO`, or
    // various physical constant).

    // Note that the min/max implementations return by _value_, for consistency with other Quantity
    // implementations (because in the general case, the return type can differ from the inputs).
    // Note, too, that we use the Walter Brown implementation for min/max, where min prefers `a`,
    // max prefers `b`, and they never return the same input (although this matters less when we're
    // returning by value).
    friend AU_DEVICE_FUNC constexpr Quantity min(Quantity a, Quantity b) { return b < a ? b : a; }
    friend AU_DEVICE_FUNC constexpr Quantity max(Quantity a, Quantity b) { return b < a ? a : b; }
    friend AU_DEVICE_FUNC constexpr Quantity clamp(Quantity v, Quantity lo, Quantity hi) {
        return (v < lo) ? lo : ((hi < v) ? hi : v);
    }

    // The `fmod`, `remainder`, and `copysign` implementations use a defaulted parameter `T`, which
    // is always `Rep`, so that reps that have no `std::fmod` will still be able to compile.
    //
    // We omit `fmod` and `remainder` for unitless quantities.  These implicitly convert to `Rep`,
    // so mixing them with a raw number would make these hidden friends ambiguous with the C library
    // overloads (such as `::fmod(double, double)`).  The templates in "au/math.hh" still handle the
    // case where both arguments are `Quantity`.
    template <typename T = Rep,
              typename U = UnitT,
              std::enable_if_t<!IsUnitlessUnit<U>::value, int> = 0>
    friend AU_DEVICE_FUNC auto fmod(Quantity a, Quantity b)
        -> Quantity<UnitT, decltype(std::fmod(T{}, T{}))> {
        using R = decltype(std::fmod(T{}, T{}));
        return make_quantity<UnitT>(
            std::fmod(a.template in<R>(UnitT{}), b.template in<R>(UnitT{})));
    }

    template <typename T = Rep,
              typename U = UnitT,
              std::enable_if_t<!IsUnitlessUnit<U>::value, int> = 0>
    friend AU_DEVICE_FUNC auto remainder(Quantity a, Quantity b)
        -> Quantity<UnitT, decltype(std::remainder(T{}, T{}))> {
        using R = decltype(std::remainder(T{}, T{}));
        return make_quantity<UnitT>(
            std::remainder(a.template in<R>(UnitT{}), b.template in<R>(UnitT{})));
    }

    template <typename T = Rep>
    friend AU_DEVICE_FUNC constexpr auto copysign(Quantity mag, Quantity sgn)
        -> Quantity<UnitT, decltype(std::copysign(T{}, T{}))> {
        return make_quantity<UnitT>(std::copysign(mag.in(UnitT{}), sgn.in(UnitT{})));
    }

#if defined(__cpp_lib_interpolate) && __cpp_lib_interpolate >= 201902L
    // `std::lerp` requires C++20 support.
    template <typename T>
    friend AU_DEVICE_FUNC constexpr auto lerp(Quantity a, Quantity b, T t) {
        return make_quantity<UnitT>(std::lerp(a.in(unit), b.in(unit), as_raw_number(t)));
    }
#endif

    template <typename OtherUnit, typename OtherRep>
    friend class Quantity;

 private:
    template <typename CastStrategy,
              typename OtherRep,
              typename OtherUnitSlot,
              typename RiskPolicyT>
    AU_DEVICE_FUNC constexpr auto in_impl(OtherUnitSlot, RiskPolicyT) const {
        using OtherUnit = AssociatedUnit<OtherUnitSlot>;
        static_assert(IsUnit<OtherUnit>::value, "Invalid type passed to unit slot");

        using Op = auimpl::
            ConversionForRepsAndFactor<CastStrategy, Rep, OtherRep, UnitRatio<Unit, OtherUnit>>;

        constexpr bool should_check_overflow =
            RiskPolicyT{}.should_check(auimpl::ConversionRisk::kOverflow);
        constexpr bool is_overflow_risk_ok = stdx::disjunction<
            auimpl::OverflowRiskAcceptablyLow<Op>,
            auimpl::PermitAsCarveOutForIntegerPromotion<OtherRep,
                                                        UnitRatio<Unit, OtherUnit>,
                                                        Rep>>::value;

        constexpr bool should_check_truncation =
            RiskPolicyT{}.should_check(auimpl::ConversionRisk::kTruncation);
        constexpr bool is_truncation_risk_ok = auimpl::TruncationRiskAcceptablyLow<Op>::value;

        constexpr bool is_overflow_only_unacceptable_risk =
            (should_check_overflow && !is_overflow_risk_ok && is_truncation_risk_ok);
        static_assert(!is_overflow_only_unacceptable_risk,
                      "Overflow risk too high.  See "
                      "<https://aurora-opensource.github.io/au/main/troubleshooting/#risk-too-high>"
                      ".  Your \"risk set\" is `OVERFLOW_RISK`.");

        constexpr bool is_truncation_only_unacceptable_risk =
            (should_check_truncation && !is_truncation_risk_ok && is_overflow_risk_ok);
        static_assert(!is_truncation_only_unacceptable_risk,
                      "Truncation risk too high.  See "
                      "<https://aurora-opensource.github.io/au/main/troubleshooting/#risk-too-high>"
                      ".  Your \"risk set\" is `TRUNCATION_RISK`.");

        constexpr bool are_both_overflow_and_truncation_unacceptably_risky =
            (should_check_overflow || should_check_truncation) && !is_overflow_risk_ok &&
            !is_truncation_risk_ok;
        static_assert(!are_both_overflow_and_truncation_unacceptably_risky,
                      "Both truncation and overflow risk too high.  See "
                      "<https://aurora-opensource.github.io/au/main/troubleshooting/#risk-too-high>"
                      ".  Your \"risk set\" is `OVERFLOW_RISK | TRUNCATION_RISK`.");

        return Op::apply_to(value_);
    }

    AU_DEVICE_FUNC constexpr Quantity(Rep value) : value_{std::move(value)} {}

    Rep value_{};
};

// Scalar multiplication.
//
// These are function templates, rather than hidden friends of `Quantity`, because each hidden
// friend makes every new `Quantity` specialization more expensive to instantiate (see
// "au/wrapper_operations.hh").
template <typename U,
          typename R,
          typename T,
          typename = std::enable_if_t<IsProductValidRep<R, T>::value>>
AU_DEVICE_FUNC constexpr auto operator*(const Quantity<U, R> &a, T s) {
    return make_quantity<U>(a.data_in(U{}) * s);
}
template <typename T,
          typename U,
          typename R,
          typename = std::enable_if_t<IsProductValidRep<T, R>::value>>
AU_DEVICE_FUNC constexpr auto operator*(T s, const Quantity<U, R> &a) {
    return make_quantity<U>(s * a.data_in(U{}));
}

// Scalar division.
template <typename U,
          typename R,
          typename T,
          typename = std::enable_if_t<IsQuotientValidRep<R, T>::value>>
AU_DEVICE_FUNC constexpr auto operator/(const Quantity<U, R> &a, T s) {
    return make_quantity<U>(a.data_in(U{}) / s);
}
template <typename T,
          typename U,
          typename R,
          typename = std::enable_if_t<IsQuotientValidRep<T, R>::value>>
AU_DEVICE_FUNC constexpr auto operator/(T s, const Quantity<U, R> &a) {
    auimpl::warn_if_integer_division<U, R, UnitProduct<>, T>();
    return make_quantity<decltype(pow<-1>(U{}))>(s / a.data_in(U{}));
}

// Scaling by a Magnitude scales the unit.
//
// For (m / q) we also take the reciprocal of q's stored value.
//
// These are also function templates rather than hidden friends for the same reason as above.
template <typename U, typename R, typename... BPs>
AU_DEVICE_FUNC constexpr auto operator*(const Quantity<U, R> &a, Magnitude<BPs...> m) {
    return make_quantity<decltype(U{} * m)>(a.data_in(U{}));
}
template <typename... BPs, typename U, typename R>
AU_DEVICE_FUNC constexpr auto operator*(Magnitude<BPs...> m, const Quantity<U, R> &a) {
    return make_quantity<decltype(m * U{})>(a.data_in(U{}));
}
template <typename U, typename R, typename... BPs>
AU_DEVICE_FUNC constexpr auto operator/(const Quantity<U, R> &a, Magnitude<BPs...> m) {
    return make_quantity<decltype(U{} / m)>(a.data_in(U{}));
}
template <typename... BPs, typename U, typename R>
AU_DEVICE_FUNC constexpr auto operator/(Magnitude<BPs...> m, const Quantity<U, R> &a) {
    static_assert(!std::is_integral<R>::value,
                  "Dividing by an integer value disallowed: would almost always produce 0");
    return make_quantity<decltype(m / U{})>(R{1} / a.data_in(U{}));
}

// Give more readable error messages when passing `Quantity` to a unit slot.
template <typename U, typename R>
struct AssociatedUnitImpl<Quantity<U, R>> {
    static_assert(
        auimpl::AlwaysFalse<U, R>::value,
        "Can't pass `Quantity` to a unit slot (see: "
        "https://aurora-opensource.github.io/au/main/troubleshooting/#quantity-to-unit-slot)");
};
template <typename U, typename R>
struct AssociatedUnitForPointsImpl<Quantity<U, R>> {
    static_assert(
        auimpl::AlwaysFalse<U, R>::value,
        "Can't pass `Quantity` to a unit slot for points (see: "
        "https://aurora-opensource.github.io/au/main/troubleshooting/#quantity-to-unit-slot)");
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Machinery to explicitly unblock integer division.
//
// Dividing by `unblock_int_div(x)` will allow integer division for any `x`.  If the division would
// have been allowed anyway, then `unblock_int_div` is a no-op: this enables us to write templated
// code to handle template parameters that may or may not be integral.

template <typename U, typename R>
class AlwaysDivisibleQuantity;

// Unblock integer divisoin for a `Quantity`.
template <typename U, typename R>
AU_DEVICE_FUNC constexpr AlwaysDivisibleQuantity<U, R> unblock_int_div(Quantity<U, R> q) {
    return AlwaysDivisibleQuantity<U, R>{q};
}

// Unblock integer division for any non-`Quantity` type.
template <typename R>
AU_DEVICE_FUNC constexpr AlwaysDivisibleQuantity<UnitProduct<>, R> unblock_int_div(R x) {
    return AlwaysDivisibleQuantity<UnitProduct<>, R>{make_quantity<UnitProduct<>>(x)};
}

template <typename U, typename R>
class AlwaysDivisibleQuantity {
 public:
    // Divide a `Quantity` by this always-divisible quantity type.
    template <typename U2, typename R2>
    friend AU_DEVICE_FUNC constexpr auto operator/(Quantity<U2, R2> q2, AlwaysDivisibleQuantity q) {
        return make_quantity<UnitQuotient<U2, U>>(q2.in(U2{}) / q.q_.in(U{}));
    }

    // Divide any non-`Quantity` by this always-divisible quantity type.
    template <typename T>
    friend AU_DEVICE_FUNC constexpr auto operator/(T x, AlwaysDivisibleQuantity q) {
        return make_quantity<UnitInverse<U>>(x / q.q_.in(U{}));
    }

    template <typename UU, typename RR>
    friend AU_DEVICE_FUNC constexpr AlwaysDivisibleQuantity<UU, RR> unblock_int_div(
        Quantity<UU, RR> q);

    template <typename RR>
    friend AU_DEVICE_FUNC constexpr AlwaysDivisibleQuantity<UnitProduct<>, RR> unblock_int_div(
        RR x);

 private:
    AU_DEVICE_FUNC constexpr AlwaysDivisibleQuantity(Quantity<U, R> q) : q_{q} {}

    Quantity<U, R> q_;
};

// Perform division in the common unit of two inputs.
//
// When two quantities have the same dimension, this is what most people probably expect when
// dividing them.  When they have different dimension, the operation is undefined, and we'll get a
// compiler error.
template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC constexpr auto divide_using_common_unit(Quantity<U1, R1> q1, Quantity<U2, R2> q2) {
    using U = CommonUnit<U1, U2>;
    return q1.as(U{}) / q2.as(U{});
}

// The modulo operator (i.e., the remainder of an integer division).
//
// Only defined whenever (R1{} % R2{}) is defined (i.e., for integral Reps), _and_
// `CommonUnit<U1, U2>` is also defined.  We convert to that common unit to perform the operation.
template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC constexpr auto operator%(Quantity<U1, R1> q1, Quantity<U2, R2> q2) {
    using U = CommonUnit<U1, U2>;
    return make_quantity<U>(q1.in(U{}) % q2.in(U{}));
}

// Type trait to detect whether two Quantity types are equivalent.
//
// In this library, Quantity types are "equivalent" exactly when they use the same Rep, and are
// based on equivalent units.
template <typename U1, typename U2, typename R1, typename R2>
struct AreQuantityTypesEquivalent<Quantity<U1, R1>, Quantity<U2, R2>>
    : stdx::conjunction<std::is_same<R1, R2>, AreUnitsQuantityEquivalent<U1, U2>> {};

// Cast Quantity to a different underlying type.
template <typename NewRep, typename Unit, typename Rep>
AU_DEVICE_FUNC constexpr auto rep_cast(Quantity<Unit, Rep> q) {
    return q.template as<NewRep>(Unit{}, ignore(ALL_RISKS));
}

// Help Zero act more faithfully like a Quantity.
//
// Casting Zero to any "Rep" is trivial, because it has no Rep, and is already consistent with all.
template <typename NewRep>
AU_DEVICE_FUNC constexpr auto rep_cast(Zero z) {
    return z;
}

namespace auimpl {

// The identity on `T`, but only for a `T` we will accept as a `Rep`. `IsValidRep` excludes our own
// units, quantities, and other monovalue types, which is what keeps these overloads from competing
// with the ones meant for those.
template <typename T>
using TypeIdentityIfValidRep = TypeIdentityIf<::au::IsValidRep, T>;

// The unit whose `Constant` corresponds to a bare `Magnitude`: a scaled version of the unitless
// unit.
template <typename M>
using UnitForMagnitude = ComputeScaledUnit<UnitProduct<>, M>;

}  // namespace auimpl

//
// Multiplication and division of raw numbers with Magnitudes.
//
// The Magnitude acts like its corresponding `Constant` (that is, the constant for a scaled version
// of the unitless unit): the result is a dimensionless `Quantity` which stores the input value
// untouched, and records the Magnitude in its unit.
//

// (N * M), for number N and magnitude M.
template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr auto operator*(T x, Magnitude<BPs...>)
    -> Quantity<auimpl::UnitForMagnitude<Magnitude<BPs...>>, auimpl::TypeIdentityIfValidRep<T>> {
    return make_quantity<auimpl::UnitForMagnitude<Magnitude<BPs...>>>(x);
}

// (M * N), for number N and magnitude M.
template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr auto operator*(Magnitude<BPs...>, T x)
    -> Quantity<auimpl::UnitForMagnitude<Magnitude<BPs...>>, auimpl::TypeIdentityIfValidRep<T>> {
    return make_quantity<auimpl::UnitForMagnitude<Magnitude<BPs...>>>(x);
}

// (N / M), for number N and magnitude M.
template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr auto operator/(T x, Magnitude<BPs...>)
    -> Quantity<auimpl::UnitForMagnitude<MagInverse<Magnitude<BPs...>>>,
                auimpl::TypeIdentityIfValidRep<T>> {
    return make_quantity<auimpl::UnitForMagnitude<MagInverse<Magnitude<BPs...>>>>(x);
}

// (M / N), for number N and magnitude M.
template <typename T, typename... BPs>
AU_DEVICE_FUNC constexpr auto operator/(Magnitude<BPs...>, T x)
    -> Quantity<auimpl::UnitForMagnitude<Magnitude<BPs...>>, auimpl::TypeIdentityIfValidRep<T>> {
    static_assert(!std::is_integral<T>::value,
                  "Dividing by an integer value disallowed: would almost always produce 0");
    return make_quantity<auimpl::UnitForMagnitude<Magnitude<BPs...>>>(T{1} / x);
}

template <typename UnitT>
struct QuantityMaker {
    using Unit = UnitT;
    static constexpr auto unit = Unit{};

    // lvalue: copy. (See `make_quantity` above.)
    template <typename T, typename Rep = auimpl::NormalizeRep<std::decay_t<T>>>
    AU_DEVICE_FUNC constexpr Quantity<UnitT, Rep> operator()(const T &value) const {
        return Quantity<Unit, Rep>{value};
    }

    // rvalue: move.
    template <typename T,
              typename Rep = auimpl::NormalizeRep<std::decay_t<T>>,
              typename = std::enable_if_t<!std::is_lvalue_reference<T>::value>>
    AU_DEVICE_FUNC constexpr Quantity<UnitT, Rep> operator()(T &&value) const {
        return Quantity<Unit, Rep>{std::move(value)};
    }

    template <typename U, typename R>
    AU_DEVICE_FUNC constexpr void operator()(Quantity<U, R>) const {
        constexpr bool is_not_already_a_quantity = auimpl::AlwaysFalse<U, R>::value;
        static_assert(is_not_already_a_quantity, "Input to QuantityMaker is already a Quantity");
    }

    template <typename U, typename R>
    AU_DEVICE_FUNC constexpr void operator()(QuantityPoint<U, R>) const {
        constexpr bool is_not_a_quantity_point = auimpl::AlwaysFalse<U, R>::value;
        static_assert(is_not_a_quantity_point, "Input to QuantityMaker is a QuantityPoint");
    }

    template <typename... BPs>
    AU_DEVICE_FUNC constexpr auto operator*(Magnitude<BPs...> m) const {
        return QuantityMaker<decltype(unit * m)>{};
    }

    template <typename... BPs>
    AU_DEVICE_FUNC constexpr auto operator/(Magnitude<BPs...> m) const {
        return QuantityMaker<decltype(unit / m)>{};
    }

    template <typename DivisorUnit>
    AU_DEVICE_FUNC constexpr auto operator/(SingularNameFor<DivisorUnit>) const {
        return QuantityMaker<UnitQuotient<Unit, DivisorUnit>>{};
    }

    template <typename OtherUnit>
    AU_DEVICE_FUNC constexpr auto operator*(QuantityMaker<OtherUnit>) const {
        return QuantityMaker<UnitProduct<Unit, OtherUnit>>{};
    }

    template <typename OtherUnit>
    AU_DEVICE_FUNC constexpr auto operator/(QuantityMaker<OtherUnit>) const {
        return QuantityMaker<UnitQuotient<Unit, OtherUnit>>{};
    }
};

template <typename... BPs, typename U>
AU_DEVICE_FUNC constexpr auto operator*(Magnitude<BPs...> m, QuantityMaker<U>) {
    return QuantityMaker<decltype(m * U{})>{};
}

template <typename... BPs, typename U>
AU_DEVICE_FUNC constexpr auto operator/(Magnitude<BPs...> m, QuantityMaker<U>) {
    return QuantityMaker<decltype(m / U{})>{};
}

template <typename MultiplierUnit, typename U>
AU_DEVICE_FUNC constexpr auto operator*(SingularNameFor<MultiplierUnit>, QuantityMaker<U>) {
    return QuantityMaker<UnitProduct<MultiplierUnit, U>>{};
}

template <typename U>
struct AssociatedUnitImpl<QuantityMaker<U>> : stdx::type_identity<U> {};
template <typename U>
struct AppropriateAssociatedUnitImpl<Quantity, U> : AssociatedUnitImpl<U> {};
template <typename... Us>
struct AppropriateCommonUnitImpl<Quantity, Us...> : ComputeCommonUnit<Us...> {};

template <int Exp, typename Unit>
AU_DEVICE_FUNC constexpr auto pow(QuantityMaker<Unit>) {
    return QuantityMaker<UnitPower<Unit, Exp>>{};
}

template <int N, typename Unit>
AU_DEVICE_FUNC constexpr auto root(QuantityMaker<Unit>) {
    return QuantityMaker<UnitPower<Unit, 1, N>>{};
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Runtime conversion checkers

// Check conversion for overflow (implicit rep).
template <typename U, typename R, typename TargetUnitSlot>
AU_DEVICE_FUNC constexpr bool will_conversion_overflow(Quantity<U, R> q, TargetUnitSlot) {
    using Op = auimpl::ConversionForRepsAndFactor<auimpl::UseStaticCast,
                                                  R,
                                                  void,
                                                  UnitRatio<U, AssociatedUnit<TargetUnitSlot>>>;
    return auimpl::would_value_overflow<Op>(q.in(U{}));
}

// Check conversion for overflow (explicit rep).
template <typename TargetRep, typename U, typename R, typename TargetUnitSlot>
AU_DEVICE_FUNC constexpr bool will_conversion_overflow(Quantity<U, R> q, TargetUnitSlot) {
    using Op = auimpl::ConversionForRepsAndFactor<auimpl::UseStaticCast,
                                                  R,
                                                  TargetRep,
                                                  UnitRatio<U, AssociatedUnit<TargetUnitSlot>>>;
    return auimpl::would_value_overflow<Op>(q.in(U{}));
}

// Check conversion for truncation (implicit rep).
template <typename U, typename R, typename TargetUnitSlot>
AU_DEVICE_FUNC constexpr bool will_conversion_truncate(Quantity<U, R> q, TargetUnitSlot) {
    using Op = auimpl::ConversionForRepsAndFactor<auimpl::UseStaticCast,
                                                  R,
                                                  void,
                                                  UnitRatio<U, AssociatedUnit<TargetUnitSlot>>>;
    return auimpl::TruncationRiskFor<Op>::would_value_truncate(q.in(U{}));
}

// Check conversion for truncation (explicit rep).
template <typename TargetRep, typename U, typename R, typename TargetUnitSlot>
AU_DEVICE_FUNC constexpr bool will_conversion_truncate(Quantity<U, R> q, TargetUnitSlot) {
    using Op = auimpl::ConversionForRepsAndFactor<auimpl::UseStaticCast,
                                                  R,
                                                  TargetRep,
                                                  UnitRatio<U, AssociatedUnit<TargetUnitSlot>>>;
    return auimpl::TruncationRiskFor<Op>::would_value_truncate(q.in(U{}));
}

// Check for any lossiness in conversion (implicit rep).
template <typename U, typename R, typename TargetUnitSlot>
AU_DEVICE_FUNC constexpr bool is_conversion_lossy(Quantity<U, R> q, TargetUnitSlot target_unit) {
    return will_conversion_truncate(q, target_unit) || will_conversion_overflow(q, target_unit);
}

// Check for any lossiness in conversion (new rep).
template <typename TargetRep, typename U, typename R, typename TargetUnitSlot>
AU_DEVICE_FUNC constexpr bool is_conversion_lossy(Quantity<U, R> q, TargetUnitSlot target_unit) {
    return will_conversion_truncate<TargetRep>(q, target_unit) ||
           will_conversion_overflow<TargetRep>(q, target_unit);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Comparing and/or combining Quantities of different types.

namespace auimpl {
// Forward declaration; defined below, alongside the addition/subtraction helpers.
template <typename OtherR, typename TargetUnit, typename U, typename R>
AU_DEVICE_FUNC constexpr decltype(auto) ref_or_scaled_copy(TargetUnit, const Quantity<U, R> &q);

// For *arithmetic* reps, we host comparisons in a rep shared by both operands
// (`CommonTypeButPreserveIntSignedness`), which widens each operand to the common width while
// preserving its own signedness so that mixed signed/unsigned comparisons stay correct.
//
// For *non-arithmetic* reps we take the same stance as `operator+`'s `ExplicitRepFor`: we have no
// meaningful common rep, so we never relocate.  Instead we bring each operand to the common unit
// via `ref_or_scaled_copy` (which keeps references / expression-template laziness) and let the
// rep's own comparison operator do the work.
template <typename Op,
          typename U1,
          typename U2,
          typename R1,
          typename R2,
          bool BothArithmetic =
              stdx::conjunction<std::is_arithmetic<R1>, std::is_arithmetic<R2>>::value>
struct ConvertAndCompare {
    AU_DEVICE_FUNC static constexpr auto compare(const Quantity<U1, R1> &q1,
                                                 const Quantity<U2, R2> &q2) {
        using U = CommonUnit<U1, U2>;
        using ComRep1 = CommonTypeButPreserveIntSignedness<R1, R2>;
        using ComRep2 = CommonTypeButPreserveIntSignedness<R2, R1>;
        return SignAwareComparison<UnitSign<U>, Op>{}(
            q1.template in<ComRep1>(U{}, check_for(ALL_RISKS)),
            q2.template in<ComRep2>(U{}, check_for(ALL_RISKS)));
    }
};
template <typename Op, typename U1, typename U2, typename R1, typename R2>
struct ConvertAndCompare<Op, U1, U2, R1, R2, false> {
    AU_DEVICE_FUNC static constexpr auto compare(const Quantity<U1, R1> &q1,
                                                 const Quantity<U2, R2> &q2) {
        using U = CommonUnit<U1, U2>;
        return SignAwareComparison<UnitSign<U>, Op>{}(ref_or_scaled_copy<R2>(U{}, q1),
                                                      ref_or_scaled_copy<R1>(U{}, q2));
    }
};

template <typename Op, typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto convert_and_compare(const Quantity<U1, R1> &q1,
                                                  const Quantity<U2, R2> &q2) {
    return ConvertAndCompare<Op, U1, U2, R1, R2>::compare(q1, q2);
}
}  // namespace auimpl

// Comparison functions for compatible Quantity types.
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr bool operator==(const Quantity<U1, R1> &q1, const Quantity<U2, R2> &q2) {
    return auimpl::convert_and_compare<auimpl::Equal>(q1, q2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr bool operator!=(const Quantity<U1, R1> &q1, const Quantity<U2, R2> &q2) {
    return auimpl::convert_and_compare<auimpl::NotEqual>(q1, q2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr bool operator<(const Quantity<U1, R1> &q1, const Quantity<U2, R2> &q2) {
    return auimpl::convert_and_compare<auimpl::Less>(q1, q2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr bool operator<=(const Quantity<U1, R1> &q1, const Quantity<U2, R2> &q2) {
    return auimpl::convert_and_compare<auimpl::LessEqual>(q1, q2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr bool operator>(const Quantity<U1, R1> &q1, const Quantity<U2, R2> &q2) {
    return auimpl::convert_and_compare<auimpl::Greater>(q1, q2);
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr bool operator>=(const Quantity<U1, R1> &q1, const Quantity<U2, R2> &q2) {
    return auimpl::convert_and_compare<auimpl::GreaterEqual>(q1, q2);
}

namespace auimpl {

//
// The explicit rep in which to *host* an operand's unit conversion, or `void` for implicit rep.
//
// When two Quantities with different units are combined, one or both operands must be scaled by
// some conversion magnitude `M`.  That scaling has to be carried out in some rep.  By default we
// use the operand's own rep `R` (signaled by `void` here), which preserves expression-template
// laziness for reps such as Eigen.  We relocate to a different "host" rep only when that host is a
// *safer* place to apply `M` -- e.g. wide enough to avoid integer overflow, or able to represent a
// non-integer `M` that `R` cannot.
//
// The decision is fundamentally per-operand and asymmetric: it depends on the operand's own rep
// `R`, the conversion magnitude `M` it undergoes, and the other operand's rep `OtherR`.  Today, we
// simply use `std::common_type`.  `M` is not consulted yet; it is part of the signature because a
// future, rep-agnostic overflow/truncation risk model will need it to compare "risk of applying `M`
// in `R`" against "risk of applying `M` in the host".
//
// Today we can only reliably reason about this for arithmetic reps: we relocate to
// `std::common_type_t<R, OtherR>` when it differs from `R` (the usual arithmetic conversions yield
// a type with more headroom, and make a non-integer `M` representable).  For non-arithmetic reps we
// lack both a risk model and a meaningful common rep, so we never relocate yet.
//
template <typename R,
          typename M,
          typename OtherR,
          bool BothArithmetic =
              stdx::conjunction<std::is_arithmetic<R>, std::is_arithmetic<OtherR>>::value>
struct ExplicitRepForImpl : stdx::type_identity<void> {};
template <typename R, typename M, typename OtherR>
struct ExplicitRepForImpl<R, M, OtherR, true>
    : std::conditional<std::is_same<std::common_type_t<R, OtherR>, R>::value,
                       void,
                       std::common_type_t<R, OtherR>> {};
template <typename R, typename M, typename OtherR>
using ExplicitRepFor = typename ExplicitRepForImpl<R, M, OtherR>::type;

//
// `ref_or_scaled_copy<OtherR>(target, q)` converts `q` to `target`, choosing how to host the
// conversion:
//   - `q.data_in(target)` (a reference) when units are quantity-equivalent (no conversion);
//   - `q.in<Host>(target)` some explicit "host" rep, `Host`, for cases where we determine that
//     implicit-rep is not good enough (e.g., it needlessly increases overflow or truncation risk).
//   - `q.in(target)` (implicit) otherwise.  Note that this pathway preserves expression templates
//     (laziness) in the case of libraries, such as Eigen, which use this approach.
//
// `OtherR` is the rep of the *other* operand in the enclosing operation; see `ExplicitRepFor`.
//

// Scaled conversion, given the already-decided host rep (`void` => convert implicitly).
template <typename Host, typename TargetUnit, typename U, typename R>
struct ScaledCopy {  // Host is a concrete rep: materialize into it.
    AU_DEVICE_FUNC constexpr auto operator()(const Quantity<U, R> &q) const {
        return q.template in<Host>(TargetUnit{}, check_for(ALL_RISKS));
    }
};
template <typename TargetUnit, typename U, typename R>
struct ScaledCopy<void, TargetUnit, U, R> {  // No host rep: convert implicitly (lazy).
    AU_DEVICE_FUNC constexpr auto operator()(const Quantity<U, R> &q) const {
        return q.in(TargetUnit{});
    }
};

// Top level: return a reference when no conversion is needed; otherwise, delegate to ScaledCopy.
template <typename OtherR,
          typename TargetUnit,
          typename U,
          typename R,
          bool IsUnitEquivalent = are_units_quantity_equivalent(TargetUnit{}, U{})>
struct RefOrScaledCopy {
    static_assert(IsUnitEquivalent,
                  "Primary template should only be instantiated when units are equivalent");
    AU_DEVICE_FUNC constexpr decltype(auto) operator()(const Quantity<U, R> &q) const {
        return q.data_in(TargetUnit{});
    }
};
template <typename OtherR, typename TargetUnit, typename U, typename R>
struct RefOrScaledCopy<OtherR, TargetUnit, U, R, false>
    : ScaledCopy<ExplicitRepFor<R, UnitRatio<U, TargetUnit>, OtherR>, TargetUnit, U, R> {};

template <typename OtherR, typename TargetUnit, typename U, typename R>
AU_DEVICE_FUNC constexpr decltype(auto) ref_or_scaled_copy(TargetUnit, const Quantity<U, R> &q) {
    return RefOrScaledCopy<OtherR, TargetUnit, U, R>{}(q);
}

}  // namespace auimpl

// Addition and subtraction functions for compatible Quantity types.
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator+(const Quantity<U1, R1> &q1, const Quantity<U2, R2> &q2) {
    using U = CommonUnit<U1, U2>;
    return make_quantity<U>(auimpl::ref_or_scaled_copy<R2>(U{}, q1) +
                            auimpl::ref_or_scaled_copy<R1>(U{}, q2));
}
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto operator-(const Quantity<U1, R1> &q1, const Quantity<U2, R2> &q2) {
    using U = CommonUnit<U1, U2>;
    return make_quantity<U>(auimpl::ref_or_scaled_copy<R2>(U{}, q1) -
                            auimpl::ref_or_scaled_copy<R1>(U{}, q2));
}

// Comparison of `Zero` with Quantity-equivalent types.
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator==(Zero z, QLike q) -> decltype(z == as_quantity(q)) {
    return z == as_quantity(q);
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator==(QLike q, Zero z) -> decltype(as_quantity(q) == z) {
    return as_quantity(q) == z;
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator!=(Zero z, QLike q) -> decltype(z != as_quantity(q)) {
    return z != as_quantity(q);
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator!=(QLike q, Zero z) -> decltype(as_quantity(q) != z) {
    return as_quantity(q) != z;
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator<(Zero z, QLike q) -> decltype(z < as_quantity(q)) {
    return z < as_quantity(q);
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator<(QLike q, Zero z) -> decltype(as_quantity(q) < z) {
    return as_quantity(q) < z;
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator<=(Zero z, QLike q) -> decltype(z <= as_quantity(q)) {
    return z <= as_quantity(q);
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator<=(QLike q, Zero z) -> decltype(as_quantity(q) <= z) {
    return as_quantity(q) <= z;
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator>(Zero z, QLike q) -> decltype(z > as_quantity(q)) {
    return z > as_quantity(q);
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator>(QLike q, Zero z) -> decltype(as_quantity(q) > z) {
    return as_quantity(q) > z;
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator>=(Zero z, QLike q) -> decltype(z >= as_quantity(q)) {
    return z >= as_quantity(q);
}
template <typename QLike>
AU_DEVICE_FUNC constexpr auto operator>=(QLike q, Zero z) -> decltype(as_quantity(q) >= z) {
    return as_quantity(q) >= z;
}

// Mixed-type operations with a left-Quantity, and right-Quantity-equivalent.
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator+(Quantity<U, R> q1, QLike q2)
    -> decltype(q1 + as_quantity(q2)) {
    return q1 + as_quantity(q2);
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator-(Quantity<U, R> q1, QLike q2)
    -> decltype(q1 - as_quantity(q2)) {
    return q1 - as_quantity(q2);
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator==(Quantity<U, R> q1, QLike q2)
    -> decltype(q1 == as_quantity(q2)) {
    return q1 == as_quantity(q2);
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator!=(Quantity<U, R> q1, QLike q2)
    -> decltype(q1 != as_quantity(q2)) {
    return q1 != as_quantity(q2);
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator<(Quantity<U, R> q1, QLike q2)
    -> decltype(q1 < as_quantity(q2)) {
    return q1 < as_quantity(q2);
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator<=(Quantity<U, R> q1, QLike q2)
    -> decltype(q1 <= as_quantity(q2)) {
    return q1 <= as_quantity(q2);
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator>(Quantity<U, R> q1, QLike q2)
    -> decltype(q1 > as_quantity(q2)) {
    return q1 > as_quantity(q2);
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator>=(Quantity<U, R> q1, QLike q2)
    -> decltype(q1 >= as_quantity(q2)) {
    return q1 >= as_quantity(q2);
}

// Mixed-type operations with a left-Quantity-equivalent, and right-Quantity.
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator+(QLike q1, Quantity<U, R> q2)
    -> decltype(as_quantity(q1) + q2) {
    return as_quantity(q1) + q2;
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator-(QLike q1, Quantity<U, R> q2)
    -> decltype(as_quantity(q1) - q2) {
    return as_quantity(q1) - q2;
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator==(QLike q1, Quantity<U, R> q2)
    -> decltype(as_quantity(q1) == q2) {
    return as_quantity(q1) == q2;
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator!=(QLike q1, Quantity<U, R> q2)
    -> decltype(as_quantity(q1) != q2) {
    return as_quantity(q1) != q2;
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator<(QLike q1, Quantity<U, R> q2)
    -> decltype(as_quantity(q1) < q2) {
    return as_quantity(q1) < q2;
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator<=(QLike q1, Quantity<U, R> q2)
    -> decltype(as_quantity(q1) <= q2) {
    return as_quantity(q1) <= q2;
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator>(QLike q1, Quantity<U, R> q2)
    -> decltype(as_quantity(q1) > q2) {
    return as_quantity(q1) > q2;
}
template <typename U, typename R, typename QLike>
AU_DEVICE_FUNC constexpr auto operator>=(QLike q1, Quantity<U, R> q2)
    -> decltype(as_quantity(q1) >= q2) {
    return as_quantity(q1) >= q2;
}

namespace auimpl {
template <typename Op>
struct SignAwareComparison<Magnitude<>, Op> {
    template <typename T1, typename T2>
    AU_DEVICE_FUNC constexpr auto operator()(const T1 &lhs, const T2 &rhs) const {
        return Op{}(lhs, rhs);
    }
};

template <typename Op>
struct SignAwareComparison<Magnitude<Negative>, Op> {
    template <typename T1, typename T2>
    AU_DEVICE_FUNC constexpr auto operator()(const T1 &lhs, const T2 &rhs) const {
        return Op{}(rhs, lhs);
    }
};
}  // namespace auimpl

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC constexpr auto operator<=>(const Quantity<U1, R1> &lhs,
                                          const Quantity<U2, R2> &rhs) {
    return auimpl::convert_and_compare<auimpl::ThreeWayCompare>(lhs, rhs);
}
#endif

// Helper to compute the `std::common_type_t` of two `Quantity` types.
//
// `std::common_type` requires its specializations to be SFINAE-friendly, meaning that the `type`
// member should not exist for specializations with no common type.  Unfortunately, we can't
// directly use SFINAE on `std::common_type`.  What we can do is inherit our specialization's
// implementation from a different structure which we fully control, and which either has or doesn't
// have a `type` member as appropriate.
template <typename Q1, typename Q2, typename Enable = void>
struct CommonQuantity {};
template <typename U1, typename U2, typename R1, typename R2>
struct CommonQuantity<Quantity<U1, R1>,
                      Quantity<U2, R2>,
                      std::enable_if_t<HasSameDimension<U1, U2>::value>>
    : stdx::type_identity<Quantity<CommonUnit<U1, U2>, std::common_type_t<R1, R2>>> {};

//
// Formatter implementation for fmtlib or `std::format`.
//
// To use with fmtlib, add this template specialization to a file that includes both
// `"au/quantity.hh"`, and `"fmt/format.h"`:
//
//    namespace fmt {
//    template <typename U, typename R>
//    struct formatter<::au::Quantity<U, R>> : ::au::QuantityFormatter<U, R, ::fmt::formatter> {};
//    }  // namespace fmt
//
// Then, include that file any time you want to format a `Quantity`.
//
template <typename U, typename R, template <class...> class Formatter>
struct QuantityFormatter {
    template <typename FormatParseContext>
    constexpr auto parse_unit_label_part(FormatParseContext &ctx) {
        auto it = ctx.begin();

        if (it == ctx.end()) {
            return it;
        }

        if (*it != 'U') {
            return it;
        }
        // Consume the 'U'.
        ++it;

        // Parse the total width.
        while (it != ctx.end() && *it >= '0' && *it <= '9') {
            min_label_width_ = (min_label_width_ * 10) + static_cast<std::size_t>(*it++ - '0');
        }

        if (it == ctx.end() || *it == '}') {
            return it;
        }

        if (*it++ != ';') {
            // Cause an error condition in further parsing.
            it = ctx.end();
        }
        return it;
    }

    template <typename FormatParseContext>
    constexpr auto parse(FormatParseContext &ctx) {
        ctx.advance_to(parse_unit_label_part(ctx));
        return value_format.parse(ctx);
    }

    template <typename FormatContext>
    constexpr auto format(const au::Quantity<U, R> &q, FormatContext &ctx) const {
        value_format.format(q.data_in(U{}), ctx);
        Formatter<const char *>{}.format(" ", ctx);
        return write_and_pad(unit_label(U{}), sizeof(unit_label(U{})), ctx);
    }

    template <typename FormatContext>
    constexpr auto write_and_pad(const char *data,
                                 std::size_t data_size,
                                 FormatContext &ctx,
                                 char suffix = '\0') const {
        Formatter<const char *> unit_label_formatter{};
        unit_label_formatter.format(data, ctx);
        auto out = ctx.out();
        while (data_size <= min_label_width_) {
            *out++ = ' ';
            ++data_size;
        }
        if (suffix != '\0') {
            *out++ = suffix;
        }
        return out;
    }

    Formatter<R> value_format{};
    std::size_t min_label_width_{0};
};

}  // namespace au

namespace std {
// Note: we would prefer not to reopen `namespace std` [1].  However, some older compilers (which we
// still want to support) incorrectly treat the preferred syntax recommended in [1] as an error.
// This usage does not encounter any of the pitfalls described in that link, so we use it.
//
// [1] https://quuxplusone.github.io/blog/2021/10/27/dont-reopen-namespace-std/
template <typename U1, typename U2, typename R1, typename R2>
struct common_type<au::Quantity<U1, R1>, au::Quantity<U2, R2>>
    : au::CommonQuantity<au::Quantity<U1, R1>, au::Quantity<U2, R2>> {};

/// `numeric_limits` specialization.  The default implementation default constructs the scalar,
/// which would return the obviously-wrong value of 0 for max().
///
/// Per the standard, we are allowed to specialize this for our own types, and are also not required
/// to define every possible field. This is nice because it means that we will get compile errors
/// for unsupported operations (instead of having them silently fail, which is the default)
///
/// Source: https://stackoverflow.com/a/16519653
template <typename U, typename R>
struct numeric_limits<au::Quantity<U, R>> {
    // To validily extent std::numeric_limits<T>, we must define all members declared static
    // constexpr in the primary template, in such a way that they are usable as integral constant
    // expressions.
    //
    // Source for rule: https://en.cppreference.com/w/cpp/language/extending_std
    // List of members: https://en.cppreference.com/w/cpp/types/numeric_limits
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

    static constexpr au::Quantity<U, R> max() {
        return au::make_quantity<U>(std::numeric_limits<R>::max());
    }

    static constexpr au::Quantity<U, R> lowest() {
        return au::make_quantity<U>(std::numeric_limits<R>::lowest());
    }

    static constexpr au::Quantity<U, R> min() {
        return au::make_quantity<U>(std::numeric_limits<R>::min());
    }

    static constexpr au::Quantity<U, R> epsilon() {
        return au::make_quantity<U>(std::numeric_limits<R>::epsilon());
    }

    static constexpr au::Quantity<U, R> round_error() {
        return au::make_quantity<U>(std::numeric_limits<R>::round_error());
    }

    static constexpr au::Quantity<U, R> infinity() {
        return au::make_quantity<U>(std::numeric_limits<R>::infinity());
    }

    static constexpr au::Quantity<U, R> quiet_NaN() {
        return au::make_quantity<U>(std::numeric_limits<R>::quiet_NaN());
    }

    static constexpr au::Quantity<U, R> signaling_NaN() {
        return au::make_quantity<U>(std::numeric_limits<R>::signaling_NaN());
    }

    static constexpr au::Quantity<U, R> denorm_min() {
        return au::make_quantity<U>(std::numeric_limits<R>::denorm_min());
    }
};

// Specialize for cv-qualified Quantity types by inheriting from bare Quantity implementation.
template <typename U, typename R>
struct numeric_limits<const au::Quantity<U, R>> : numeric_limits<au::Quantity<U, R>> {};
template <typename U, typename R>
struct numeric_limits<volatile au::Quantity<U, R>> : numeric_limits<au::Quantity<U, R>> {};
template <typename U, typename R>
struct numeric_limits<const volatile au::Quantity<U, R>> : numeric_limits<au::Quantity<U, R>> {};

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::is_specialized;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::is_integer;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::is_signed;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::is_exact;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::has_infinity;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::has_quiet_NaN;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::has_signaling_NaN;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::has_denorm;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::has_denorm_loss;

template <typename U, typename R>
constexpr float_round_style numeric_limits<au::Quantity<U, R>>::round_style;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::is_iec559;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::is_bounded;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::is_modulo;

template <typename U, typename R>
constexpr int numeric_limits<au::Quantity<U, R>>::digits;

template <typename U, typename R>
constexpr int numeric_limits<au::Quantity<U, R>>::digits10;

template <typename U, typename R>
constexpr int numeric_limits<au::Quantity<U, R>>::max_digits10;

template <typename U, typename R>
constexpr int numeric_limits<au::Quantity<U, R>>::radix;

template <typename U, typename R>
constexpr int numeric_limits<au::Quantity<U, R>>::min_exponent;

template <typename U, typename R>
constexpr int numeric_limits<au::Quantity<U, R>>::min_exponent10;

template <typename U, typename R>
constexpr int numeric_limits<au::Quantity<U, R>>::max_exponent;

template <typename U, typename R>
constexpr int numeric_limits<au::Quantity<U, R>>::max_exponent10;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::traps;

template <typename U, typename R>
constexpr bool numeric_limits<au::Quantity<U, R>>::tinyness_before;

}  // namespace std


// "Mixin" classes to add operations for a "unit wrapper" --- that is, a template with a _single
// template parameter_ that is a unit.
//
// The operations are multiplication and division.  The mixins will specify what types the wrapper
// can combine with in this way, and what the resulting type will be.  They also take care of
// getting the resulting unit correct.  Finally, they handle integer division carefully.
//
// Every mixin has at least two template parameters.
//
//   1. The unit wrapper (a template template parameter).
//   2. The specific unit that it's wrapping (for convenience in the implementation).
//
// For mixins that compose with something that is _not_ a unit wrapper --- e.g., a raw number, or a
// magnitude --- this is all they need.  Other mixins compose with _other unit wrappers_, and these
// take two more template parameters: the wrapper we're composing with, and the resulting wrapper.
//
// The mixins themselves are empty "tag" base classes.  The operations they enable are function
// templates at namespace scope, each constrained to apply only to wrappers that inherit the
// corresponding tag.  Argument dependent lookup still finds these operations, because the namespace
// of a base class is an associated namespace of its derived class.
//
// We deliberately avoid the more traditional "hidden friend" approach.  Every time the compiler
// instantiates a class template with friend functions, it checks each friend declaration against
// _all_ same-named functions already declared in the enclosing namespace.  This makes the cost of
// each new wrapper specialization grow with the number of specializations already instantiated: a
// quadratic compile time cost, which can become severe for translation units that use many distinct
// units (for example, many distinct unit literals).
//
// The operations live in their own namespace, so that they only participate in overload resolution
// for types that inherit one of these mixins.  We re-export the mixin names into `au::auimpl`.

namespace au {
namespace auimpl {
namespace wrapper_ops {

// (Note: `TypeIdentityIfValidRep`, which these operations use, lives in "au/quantity.hh".)

//
// A mixin that enables turning a raw number into a Quantity by multiplying or dividing.
//
template <template <typename U> class UnitWrapper, typename Unit>
struct MakesQuantityFromNumber {};

//
// A mixin that enables scaling the units of a Quantity by multiplying or dividing.
//
template <template <typename U> class UnitWrapper, typename Unit>
struct ScalesQuantity {};

// A mixin to compose `op(U, O)` into a new unit wrapper, for "main" wrapper `U` and "other" wrapper
// `O`.  (Implementation detail helper for `ComposesWith`.)
template <template <typename U> class UnitWrapper,
          typename Unit,
          template <typename U>
          class OtherWrapper,
          template <typename U>
          class ResultWrapper>
struct PrecomposesWith {};

// A mixin to compose `op(O, U)` into a new unit wrapper, for "main" wrapper `U` and "other" wrapper
// `O`.  (Implementation detail helper for `ComposesWith`.)
template <template <typename U> class UnitWrapper,
          typename Unit,
          template <typename U>
          class OtherWrapper,
          template <typename U>
          class ResultWrapper>
struct PostcomposesWith {};

//
// A mixin to compose two unit wrappers into a new unit wrapper.
//
template <template <typename U> class UnitWrapper,
          typename Unit,
          template <typename U>
          class OtherWrapper,
          template <typename U>
          class ResultWrapper>
struct ComposesWith : PrecomposesWith<UnitWrapper, Unit, OtherWrapper, ResultWrapper>,
                      PostcomposesWith<UnitWrapper, Unit, OtherWrapper, ResultWrapper> {};

//
// A mixin to enable scaling a unit wrapper by a magnitude.
//
template <template <typename U> class UnitWrapper, typename Unit>
struct CanScaleByMagnitude {};

//
// A mixin to enable raising a unit wrapper to a rational power.
//
template <template <typename U> class UnitWrapper, typename Unit>
struct SupportsRationalPowers {};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Constraint helpers.

template <template <typename U> class W, typename Unit>
using EnableIfMakesQuantityFromNumber =
    std::enable_if_t<std::is_base_of<MakesQuantityFromNumber<W, Unit>, W<Unit>>::value>;

template <template <typename U> class W, typename Unit>
using EnableIfScalesQuantity =
    std::enable_if_t<std::is_base_of<ScalesQuantity<W, Unit>, W<Unit>>::value>;

template <template <typename U> class W, typename Unit>
using EnableIfCanScaleByMagnitude =
    std::enable_if_t<std::is_base_of<CanScaleByMagnitude<W, Unit>, W<Unit>>::value>;

template <template <typename U> class W, typename Unit>
using EnableIfSupportsRationalPowers =
    std::enable_if_t<std::is_base_of<SupportsRationalPowers<W, Unit>, W<Unit>>::value>;

// A type to hold a single-parameter template, so we can compute it as the result of a metafunction.
template <template <typename U> class W>
struct WrapperTemplate {
    template <typename U>
    using Apply = W<U>;
};

// Find the `ResultWrapper` for composing `W<Unit>` with `O<U>`, by deducing it from the (unique)
// matching base class.  If there is no such base, this is a substitution failure.
template <template <typename U> class W,
          typename Unit,
          template <typename U>
          class O,
          template <typename U>
          class R>
WrapperTemplate<R> precompose_result(const volatile PrecomposesWith<W, Unit, O, R> *);
template <template <typename U> class W,
          typename Unit,
          template <typename U>
          class O,
          template <typename U>
          class R>
WrapperTemplate<R> postcompose_result(const volatile PostcomposesWith<W, Unit, O, R> *);

template <template <typename U> class W, typename Unit, template <typename U> class O>
using PrecomposeResult = decltype(precompose_result<W, Unit, O>(std::declval<W<Unit> *>()));

// When `W` and `O` are the same template, the "pre" composition already handles it, so we disable
// the "post" composition to avoid ambiguity.
template <template <typename U> class W, typename Unit, template <typename U> class O>
using PostcomposeResult =
    std::enable_if_t<!std::is_same<WrapperTemplate<W>, WrapperTemplate<O>>::value,
                     decltype(postcompose_result<W, Unit, O>(std::declval<W<Unit> *>()))>;

// The result wrapper for `op(L<UL>, R<UR>)`, where either `L` precomposes with `R`, or `R`
// postcomposes with `L`.  The former takes precedence, if both are present.
struct ComposeFallback {};
struct ComposePreferred : ComposeFallback {};

template <template <typename U> class L, typename UL, template <typename U> class R, typename UR>
auto compose_result(ComposePreferred) -> PrecomposeResult<L, UL, R>;
template <template <typename U> class L, typename UL, template <typename U> class R, typename UR>
auto compose_result(ComposeFallback) -> PostcomposeResult<R, UR, L>;

template <template <typename U> class L, typename UL, template <typename U> class R, typename UR>
using ComposeResult = decltype(compose_result<L, UL, R, UR>(ComposePreferred{}));

////////////////////////////////////////////////////////////////////////////////////////////////////
// `MakesQuantityFromNumber` operations.

// (N * W), for number N and wrapper W.
template <typename T,
          template <typename U>
          class W,
          typename Unit,
          typename = EnableIfMakesQuantityFromNumber<W, Unit>>
constexpr auto operator*(T x, W<Unit>) -> Quantity<Unit, TypeIdentityIfValidRep<T>> {
    return make_quantity<Unit>(x);
}

// (W * N), for number N and wrapper W.
template <typename T,
          template <typename U>
          class W,
          typename Unit,
          typename = EnableIfMakesQuantityFromNumber<W, Unit>>
constexpr auto operator*(W<Unit>, T x) -> Quantity<Unit, TypeIdentityIfValidRep<T>> {
    return make_quantity<Unit>(x);
}

// (N / W), for number N and wrapper W.
template <typename T,
          template <typename U>
          class W,
          typename Unit,
          typename = EnableIfMakesQuantityFromNumber<W, Unit>>
constexpr auto operator/(T x, W<Unit>) -> Quantity<UnitInverse<Unit>, TypeIdentityIfValidRep<T>> {
    return make_quantity<UnitInverse<Unit>>(x);
}

// (W / N), for number N and wrapper W.
template <typename T,
          template <typename U>
          class W,
          typename Unit,
          typename = EnableIfMakesQuantityFromNumber<W, Unit>>
constexpr auto operator/(W<Unit>, T x) -> Quantity<Unit, TypeIdentityIfValidRep<T>> {
    static_assert(!std::is_integral<T>::value,
                  "Dividing by an integer value disallowed: would almost always produce 0");
    return make_quantity<Unit>(T{1} / x);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `ScalesQuantity` operations.

// (W * Q), for wrapper W and quantity Q.
template <template <typename U> class W,
          typename Unit,
          typename U,
          typename R,
          typename = EnableIfScalesQuantity<W, Unit>>
constexpr auto operator*(W<Unit>, Quantity<U, R> q) {
    return make_quantity<UnitProduct<Unit, U>>(q.in(U{}));
}

// (Q * W), for wrapper W and quantity Q.
template <template <typename U> class W,
          typename Unit,
          typename U,
          typename R,
          typename = EnableIfScalesQuantity<W, Unit>>
constexpr auto operator*(Quantity<U, R> q, W<Unit>) {
    return make_quantity<UnitProduct<U, Unit>>(q.in(U{}));
}

// (Q / W), for wrapper W and quantity Q.
template <template <typename U> class W,
          typename Unit,
          typename U,
          typename R,
          typename = EnableIfScalesQuantity<W, Unit>>
constexpr auto operator/(Quantity<U, R> q, W<Unit>) {
    return make_quantity<UnitQuotient<U, Unit>>(q.in(U{}));
}

// (W / Q), for wrapper W and quantity Q.
template <template <typename U> class W,
          typename Unit,
          typename U,
          typename R,
          typename = EnableIfScalesQuantity<W, Unit>>
constexpr auto operator/(W<Unit>, Quantity<U, R> q) {
    static_assert(!std::is_integral<R>::value,
                  "Dividing by an integer value disallowed: would almost always produce 0");
    return make_quantity<UnitQuotient<Unit, U>>(R{1} / q.in(U{}));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `ComposesWith` operations.
//
// A single operator handles both "pre" composition (the left operand's wrapper declares that it
// composes with the right operand's wrapper) and "post" composition (vice versa).  Separate
// operators for each would be ambiguous with each other.

// (L * R), for wrappers L and R, where one composes with the other.
template <template <typename U> class L,
          typename UL,
          template <typename U>
          class R,
          typename UR,
          typename Result = ComposeResult<L, UL, R, UR>>
constexpr typename Result::template Apply<UnitProduct<UL, UR>> operator*(L<UL>, R<UR>) {
    return {};
}

// (L / R), for wrappers L and R, where one composes with the other.
template <template <typename U> class L,
          typename UL,
          template <typename U>
          class R,
          typename UR,
          typename Result = ComposeResult<L, UL, R, UR>>
constexpr typename Result::template Apply<UnitQuotient<UL, UR>> operator/(L<UL>, R<UR>) {
    return {};
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `CanScaleByMagnitude` operations.

// (M * W), for magnitude M and wrapper W.
template <template <typename U> class W,
          typename Unit,
          typename... BPs,
          typename = EnableIfCanScaleByMagnitude<W, Unit>>
constexpr auto operator*(Magnitude<BPs...> m, W<Unit>) {
    return W<decltype(Unit{} * m)>{};
}

// (W * M), for magnitude M and wrapper W.
template <template <typename U> class W,
          typename Unit,
          typename... BPs,
          typename = EnableIfCanScaleByMagnitude<W, Unit>>
constexpr auto operator*(W<Unit>, Magnitude<BPs...> m) {
    return W<decltype(Unit{} * m)>{};
}

// (M / W), for magnitude M and wrapper W.
template <template <typename U> class W,
          typename Unit,
          typename... BPs,
          typename = EnableIfCanScaleByMagnitude<W, Unit>>
constexpr auto operator/(Magnitude<BPs...> m, W<Unit>) {
    return W<decltype(UnitInverse<Unit>{} * m)>{};
}

// (W / M), for magnitude M and wrapper W.
template <template <typename U> class W,
          typename Unit,
          typename... BPs,
          typename = EnableIfCanScaleByMagnitude<W, Unit>>
constexpr auto operator/(W<Unit>, Magnitude<BPs...> m) {
    return W<decltype(Unit{} / m)>{};
}

// (0 * W) and (W * 0), for wrapper W.
template <template <typename U> class W,
          typename Unit,
          typename = EnableIfCanScaleByMagnitude<W, Unit>>
constexpr Zero operator*(Zero, W<Unit>) {
    return {};
}
template <template <typename U> class W,
          typename Unit,
          typename = EnableIfCanScaleByMagnitude<W, Unit>>
constexpr Zero operator*(W<Unit>, Zero) {
    return {};
}

// Unary Plus and Negation.
template <template <typename U> class W,
          typename Unit,
          typename = EnableIfCanScaleByMagnitude<W, Unit>>
constexpr auto operator+(W<Unit> u) {
    return u;
}
template <template <typename U> class W,
          typename Unit,
          typename = EnableIfCanScaleByMagnitude<W, Unit>>
constexpr auto operator-(W<Unit>) {
    return W<decltype(Unit{} * (-mag<1>()))>{};
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// `SupportsRationalPowers` operations.

// (W^N), for wrapper W and integer N.
template <std::intmax_t N,
          template <typename U>
          class W,
          typename Unit,
          typename = EnableIfSupportsRationalPowers<W, Unit>>
constexpr auto pow(W<Unit>) {
    return W<UnitPower<Unit, N>>{};
}

// (W^(1/N)), for wrapper W and integer N.
template <std::intmax_t N,
          template <typename U>
          class W,
          typename Unit,
          typename = EnableIfSupportsRationalPowers<W, Unit>>
constexpr auto root(W<Unit>) {
    return W<UnitPower<Unit, 1, N>>{};
}

}  // namespace wrapper_ops

using wrapper_ops::CanScaleByMagnitude;
using wrapper_ops::ComposesWith;
using wrapper_ops::MakesQuantityFromNumber;
using wrapper_ops::PostcomposesWith;
using wrapper_ops::PrecomposesWith;
using wrapper_ops::ScalesQuantity;
using wrapper_ops::SupportsRationalPowers;

}  // namespace auimpl
}  // namespace au


namespace au {

//
// A representation of the symbol for a unit.
//
// To use, create an instance variable templated on a unit, and make the instance variable's name
// the symbol to represent.  For example:
//
//     constexpr auto m = SymbolFor<Meters>{};
//
template <typename Unit>
struct SymbolFor : auimpl::MakesQuantityFromNumber<SymbolFor, Unit>,
                   auimpl::ScalesQuantity<SymbolFor, Unit>,
                   auimpl::ComposesWith<SymbolFor, Unit, SymbolFor, SymbolFor>,
                   auimpl::SupportsRationalPowers<SymbolFor, Unit>,
                   auimpl::CanScaleByMagnitude<SymbolFor, Unit> {};

//
// Create a unit symbol using the more fluent APIs that unit slots make possible.  For example:
//
//     constexpr auto mps = symbol_for(meters / second);
//
// This is generally easier to work with and makes code that is easier to read, at the cost of being
// (very slightly) slower to compile.
//
template <typename UnitSlot>
constexpr auto symbol_for(UnitSlot) {
    return SymbolFor<AssociatedUnit<UnitSlot>>{};
}

// Support using symbols in unit slot APIs (e.g., `v.in(m / s)`).
template <typename U>
struct AssociatedUnitImpl<SymbolFor<U>> : stdx::type_identity<U> {};

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct SecondsLabel {
    static constexpr const char label[] = "s";
};
template <typename T>
constexpr const char SecondsLabel<T>::label[];
struct Seconds : UnitImpl<Time>, SecondsLabel<void> {
    using SecondsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto second = SingularNameFor<Seconds>{};
AU_DEVICE_VAR constexpr auto seconds = QuantityMaker<Seconds>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto s = SymbolFor<Seconds>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct JoulesLabel {
    static constexpr const char label[] = "J";
};
template <typename T>
constexpr const char JoulesLabel<T>::label[];
struct Joules
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 2>, base_dim::Mass, Pow<base_dim::Time, -2>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      JoulesLabel<void> {
    using JoulesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto joule = SingularNameFor<Joules>{};
AU_DEVICE_VAR constexpr auto joules = QuantityMaker<Joules>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto J = SymbolFor<Joules>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct StandardGravityLabel {
    static constexpr const char label[] = "g_0";
};
template <typename T>
constexpr const char StandardGravityLabel<T>::label[];
struct StandardGravity
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<base_dim::Length, Pow<base_dim::Time, -2>>,
               Magnitude<Pow<Prime<2>, -5>, Pow<Prime<5>, -4>, Prime<7>, Prime<28019>>>,
      StandardGravityLabel<void> {
    using StandardGravityLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto standard_gravity = QuantityMaker<StandardGravity>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto g_0 = SymbolFor<StandardGravity>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct HertzLabel {
    static constexpr const char label[] = "Hz";
};
template <typename T>
constexpr const char HertzLabel<T>::label[];
struct Hertz
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Time, -1>>>,
      HertzLabel<void> {
    using HertzLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto hertz = QuantityMaker<Hertz>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto Hz = SymbolFor<Hertz>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct MolesLabel {
    static constexpr const char label[] = "mol";
};
template <typename T>
constexpr const char MolesLabel<T>::label[];
struct Moles : UnitImpl<AmountOfSubstance>, MolesLabel<void> {
    using MolesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto mole = SingularNameFor<Moles>{};
AU_DEVICE_VAR constexpr auto moles = QuantityMaker<Moles>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto mol = SymbolFor<Moles>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct CoulombsLabel {
    static constexpr const char label[] = "C";
};
template <typename T>
constexpr const char CoulombsLabel<T>::label[];
struct Coulombs
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<base_dim::Time, base_dim::Current>>,
      CoulombsLabel<void> {
    using CoulombsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto coulomb = SingularNameFor<Coulombs>{};
AU_DEVICE_VAR constexpr auto coulombs = QuantityMaker<Coulombs>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto C = SymbolFor<Coulombs>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct WattsLabel {
    static constexpr const char label[] = "W";
};
template <typename T>
constexpr const char WattsLabel<T>::label[];
struct Watts
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 2>, base_dim::Mass, Pow<base_dim::Time, -3>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      WattsLabel<void> {
    using WattsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto watt = SingularNameFor<Watts>{};
AU_DEVICE_VAR constexpr auto watts = QuantityMaker<Watts>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto W = SymbolFor<Watts>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct LumensLabel {
    static constexpr const char label[] = "lm";
};
template <typename T>
constexpr const char LumensLabel<T>::label[];
struct Lumens
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Angle, 2>, base_dim::LuminousIntensity>>,
      LumensLabel<void> {
    using LumensLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto lumen = SingularNameFor<Lumens>{};
AU_DEVICE_VAR constexpr auto lumens = QuantityMaker<Lumens>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto lm = SymbolFor<Lumens>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct LuxLabel {
    static constexpr const char label[] = "lx";
};
template <typename T>
constexpr const char LuxLabel<T>::label[];
struct Lux
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, -2>,
                         Pow<base_dim::Angle, 2>,
                         base_dim::LuminousIntensity>>,
      LuxLabel<void> {
    using LuxLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto lux = QuantityMaker<Lux>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto lx = SymbolFor<Lux>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct NauticalMilesLabel {
    static constexpr const char label[] = "nmi";
};
template <typename T>
constexpr const char NauticalMilesLabel<T>::label[];
struct NauticalMiles
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Length, Magnitude<Pow<Prime<2>, 2>, Prime<463>>>,
      NauticalMilesLabel<void> {
    using NauticalMilesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto nautical_mile = SingularNameFor<NauticalMiles>{};
AU_DEVICE_VAR constexpr auto nautical_miles = QuantityMaker<NauticalMiles>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto nmi = SymbolFor<NauticalMiles>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct CandelasLabel {
    static constexpr const char label[] = "cd";
};
template <typename T>
constexpr const char CandelasLabel<T>::label[];
struct Candelas : UnitImpl<LuminousIntensity>, CandelasLabel<void> {
    using CandelasLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto candela = SingularNameFor<Candelas>{};
AU_DEVICE_VAR constexpr auto candelas = QuantityMaker<Candelas>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto cd = SymbolFor<Candelas>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct InchesLabel {
    static constexpr const char label[] = "in";
};
template <typename T>
constexpr const char InchesLabel<T>::label[];
struct Inches
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Length, Magnitude<Pow<Prime<2>, -3>, Pow<Prime<5>, -4>, Prime<127>>>,
      InchesLabel<void> {
    using InchesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto inch = SingularNameFor<Inches>{};
AU_DEVICE_VAR constexpr auto inches = QuantityMaker<Inches>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto in = SymbolFor<Inches>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct BarsLabel {
    static constexpr const char label[] = "bar";
};
template <typename T>
constexpr const char BarsLabel<T>::label[];
struct Bars
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, -1>, base_dim::Mass, Pow<base_dim::Time, -2>>,
               Magnitude<Pow<Prime<2>, 8>, Pow<Prime<5>, 8>>>,
      BarsLabel<void> {
    using BarsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto bar = SingularNameFor<Bars>{};
AU_DEVICE_VAR constexpr auto bars = QuantityMaker<Bars>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto bar = SymbolFor<Bars>{};
}  // namespace symbols
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct MinutesLabel {
    static constexpr const char label[] = "min";
};
template <typename T>
constexpr const char MinutesLabel<T>::label[];
struct Minutes
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Time, Magnitude<Pow<Prime<2>, 2>, Prime<3>, Prime<5>>>,
      MinutesLabel<void> {
    using MinutesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto minute = SingularNameFor<Minutes>{};
AU_DEVICE_VAR constexpr auto minutes = QuantityMaker<Minutes>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto min = SymbolFor<Minutes>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct AmperesLabel {
    static constexpr const char label[] = "A";
};
template <typename T>
constexpr const char AmperesLabel<T>::label[];
struct Amperes : UnitImpl<Current>, AmperesLabel<void> {
    using AmperesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto ampere = SingularNameFor<Amperes>{};
AU_DEVICE_VAR constexpr auto amperes = QuantityMaker<Amperes>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto A = SymbolFor<Amperes>{};
}

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct UnosLabel {
    static constexpr const char label[] = "U";
};
template <typename T>
constexpr const char UnosLabel<T>::label[];
struct Unos : UnitProduct<>, UnosLabel<void> {
    using UnosLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto unos = QuantityMaker<Unos>{};

namespace symbols {

AU_DEVICE_VAR constexpr auto U = SymbolFor<Unos>{};

}

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct NewtonsLabel {
    static constexpr const char label[] = "N";
};
template <typename T>
constexpr const char NewtonsLabel<T>::label[];
struct Newtons
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<base_dim::Length, base_dim::Mass, Pow<base_dim::Time, -2>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      NewtonsLabel<void> {
    using NewtonsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto newton = SingularNameFor<Newtons>{};
AU_DEVICE_VAR constexpr auto newtons = QuantityMaker<Newtons>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto N = SymbolFor<Newtons>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct ArcminutesLabel {
    static constexpr const char label[] = "'";
};
template <typename T>
constexpr const char ArcminutesLabel<T>::label[];
struct Arcminutes
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Angle, Magnitude<Pow<Prime<2>, -4>, Pow<Prime<3>, -3>, Pi, Pow<Prime<5>, -2>>>,
      ArcminutesLabel<void> {
    using ArcminutesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto arcminute = SingularNameFor<Arcminutes>{};
AU_DEVICE_VAR constexpr auto arcminutes = QuantityMaker<Arcminutes>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto am = SymbolFor<Arcminutes>{};
}

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct GraysLabel {
    static constexpr const char label[] = "Gy";
};
template <typename T>
constexpr const char GraysLabel<T>::label[];
struct Grays
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 2>, Pow<base_dim::Time, -2>>>,
      GraysLabel<void> {
    using GraysLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto gray = SingularNameFor<Grays>{};
AU_DEVICE_VAR constexpr auto grays = QuantityMaker<Grays>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto Gy = SymbolFor<Grays>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct ArcsecondsLabel {
    static constexpr const char label[] = "\"";
};
template <typename T>
constexpr const char ArcsecondsLabel<T>::label[];
struct Arcseconds
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Angle, Magnitude<Pow<Prime<2>, -6>, Pow<Prime<3>, -4>, Pi, Pow<Prime<5>, -3>>>,
      ArcsecondsLabel<void> {
    using ArcsecondsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto arcsecond = SingularNameFor<Arcseconds>{};
AU_DEVICE_VAR constexpr auto arcseconds = QuantityMaker<Arcseconds>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto as = SymbolFor<Arcseconds>{};
}

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct VoltsLabel {
    static constexpr const char label[] = "V";
};
template <typename T>
constexpr const char VoltsLabel<T>::label[];
struct Volts
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 2>,
                         base_dim::Mass,
                         Pow<base_dim::Time, -3>,
                         Pow<base_dim::Current, -1>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      VoltsLabel<void> {
    using VoltsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto volt = SingularNameFor<Volts>{};
AU_DEVICE_VAR constexpr auto volts = QuantityMaker<Volts>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto V = SymbolFor<Volts>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct SlugsLabel {
    static constexpr const char label[] = "slug";
};
template <typename T>
constexpr const char SlugsLabel<T>::label[];
struct Slugs
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Mass,
               Magnitude<Pow<Prime<2>, -9>,
                         Pow<Prime<3>, -1>,
                         Pow<Prime<5>, -5>,
                         Pow<Prime<7>, 2>,
                         Prime<11>,
                         Prime<97>,
                         Pow<Prime<127>, -1>,
                         Prime<6073>,
                         Prime<28019>>>,
      SlugsLabel<void> {
    using SlugsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto slug = SingularNameFor<Slugs>{};
AU_DEVICE_VAR constexpr auto slugs = QuantityMaker<Slugs>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto slug = SymbolFor<Slugs>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct SiemensLabel {
    static constexpr const char label[] = "S";
};
template <typename T>
constexpr const char SiemensLabel<T>::label[];
struct Siemens
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, -2>,
                         Pow<base_dim::Mass, -1>,
                         Pow<base_dim::Time, 3>,
                         Pow<base_dim::Current, 2>>,
               Magnitude<Pow<Prime<2>, -3>, Pow<Prime<5>, -3>>>,
      SiemensLabel<void> {
    using SiemensLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto siemen = SingularNameFor<Siemens>{};
AU_DEVICE_VAR constexpr auto siemens = QuantityMaker<Siemens>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto S = SymbolFor<Siemens>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct RevolutionsLabel {
    static constexpr const char label[] = "rev";
};
template <typename T>
constexpr const char RevolutionsLabel<T>::label[];
struct Revolutions
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Angle, Magnitude<Prime<2>, Pi>>,
      RevolutionsLabel<void> {
    using RevolutionsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto revolution = SingularNameFor<Revolutions>{};
AU_DEVICE_VAR constexpr auto revolutions = QuantityMaker<Revolutions>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto rev = SymbolFor<Revolutions>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct BecquerelLabel {
    static constexpr const char label[] = "Bq";
};
template <typename T>
constexpr const char BecquerelLabel<T>::label[];
struct Becquerel
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Time, -1>>>,
      BecquerelLabel<void> {
    using BecquerelLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto becquerel = QuantityMaker<Becquerel>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto Bq = SymbolFor<Becquerel>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct YardsLabel {
    static constexpr const char label[] = "yd";
};
template <typename T>
constexpr const char YardsLabel<T>::label[];
struct Yards
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Length,
               Magnitude<Pow<Prime<2>, -1>, Pow<Prime<3>, 2>, Pow<Prime<5>, -4>, Prime<127>>>,
      YardsLabel<void> {
    using YardsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto yard = SingularNameFor<Yards>{};
AU_DEVICE_VAR constexpr auto yards = QuantityMaker<Yards>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto yd = SymbolFor<Yards>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct RadiansLabel {
    static constexpr const char label[] = "rad";
};
template <typename T>
constexpr const char RadiansLabel<T>::label[];
struct Radians : UnitImpl<Angle>, RadiansLabel<void> {
    using RadiansLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto radian = SingularNameFor<Radians>{};
AU_DEVICE_VAR constexpr auto radians = QuantityMaker<Radians>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto rad = SymbolFor<Radians>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct USPintsLabel {
    static constexpr const char label[] = "US_pt";
};
template <typename T>
constexpr const char USPintsLabel<T>::label[];
struct USPints
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 3>>,
               Magnitude<Pow<Prime<2>, -12>,
                         Prime<3>,
                         Pow<Prime<5>, -12>,
                         Prime<7>,
                         Prime<11>,
                         Pow<Prime<127>, 3>>>,
      USPintsLabel<void> {
    using USPintsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto us_pint = SingularNameFor<USPints>{};
AU_DEVICE_VAR constexpr auto us_pints = QuantityMaker<USPints>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto US_pt = SymbolFor<USPints>{};
}

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct BytesLabel {
    static constexpr const char label[] = "B";
};
template <typename T>
constexpr const char BytesLabel<T>::label[];
struct Bytes
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Information, Magnitude<Pow<Prime<2>, 3>>>,
      BytesLabel<void> {
    using BytesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto byte = SingularNameFor<Bytes>{};
AU_DEVICE_VAR constexpr auto bytes = QuantityMaker<Bytes>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto B = SymbolFor<Bytes>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct KatalsLabel {
    static constexpr const char label[] = "kat";
};
template <typename T>
constexpr const char KatalsLabel<T>::label[];
struct Katals
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Time, -1>, base_dim::AmountOfSubstance>>,
      KatalsLabel<void> {
    using KatalsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto katal = SingularNameFor<Katals>{};
AU_DEVICE_VAR constexpr auto katals = QuantityMaker<Katals>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto kat = SymbolFor<Katals>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct LitersLabel {
    static constexpr const char label[] = "L";
};
template <typename T>
constexpr const char LitersLabel<T>::label[];
struct Liters
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 3>>,
               Magnitude<Pow<Prime<2>, -3>, Pow<Prime<5>, -3>>>,
      LitersLabel<void> {
    using LitersLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto liter = SingularNameFor<Liters>{};
AU_DEVICE_VAR constexpr auto liters = QuantityMaker<Liters>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto L = SymbolFor<Liters>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct BitsLabel {
    static constexpr const char label[] = "b";
};
template <typename T>
constexpr const char BitsLabel<T>::label[];
struct Bits : UnitImpl<Information>, BitsLabel<void> {
    using BitsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto bit = SingularNameFor<Bits>{};
AU_DEVICE_VAR constexpr auto bits = QuantityMaker<Bits>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto b = SymbolFor<Bits>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct PoundsMassLabel {
    static constexpr const char label[] = "lb";
};
template <typename T>
constexpr const char PoundsMassLabel<T>::label[];
struct PoundsMass
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Mass,
               Magnitude<Pow<Prime<2>, -5>,
                         Pow<Prime<5>, -5>,
                         Prime<7>,
                         Prime<11>,
                         Prime<97>,
                         Prime<6073>>>,
      PoundsMassLabel<void> {
    using PoundsMassLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto pound_mass = SingularNameFor<PoundsMass>{};
AU_DEVICE_VAR constexpr auto pounds_mass = QuantityMaker<PoundsMass>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto lb = SymbolFor<PoundsMass>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct OhmsLabel {
    static constexpr const char label[] = "ohm";
};
template <typename T>
constexpr const char OhmsLabel<T>::label[];
struct Ohms
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 2>,
                         base_dim::Mass,
                         Pow<base_dim::Time, -3>,
                         Pow<base_dim::Current, -2>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      OhmsLabel<void> {
    using OhmsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto ohm = SingularNameFor<Ohms>{};
AU_DEVICE_VAR constexpr auto ohms = QuantityMaker<Ohms>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto ohm = SymbolFor<Ohms>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct PercentLabel {
    static constexpr const char label[] = "%";
};
template <typename T>
constexpr const char PercentLabel<T>::label[];
struct Percent
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<>, Magnitude<Pow<Prime<2>, -2>, Pow<Prime<5>, -2>>>,
      PercentLabel<void> {
    using PercentLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto percent = QuantityMaker<Percent>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto pct = SymbolFor<Percent>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct DaysLabel {
    static constexpr const char label[] = "d";
};
template <typename T>
constexpr const char DaysLabel<T>::label[];
struct Days
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Time, Magnitude<Pow<Prime<2>, 7>, Pow<Prime<3>, 3>, Pow<Prime<5>, 2>>>,
      DaysLabel<void> {
    using DaysLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto day = SingularNameFor<Days>{};
AU_DEVICE_VAR constexpr auto days = QuantityMaker<Days>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto d = SymbolFor<Days>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct TeslaLabel {
    static constexpr const char label[] = "T";
};
template <typename T>
constexpr const char TeslaLabel<T>::label[];
struct Tesla
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<base_dim::Mass, Pow<base_dim::Time, -2>, Pow<base_dim::Current, -1>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      TeslaLabel<void> {
    using TeslaLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto tesla = QuantityMaker<Tesla>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto T = SymbolFor<Tesla>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct USQuartsLabel {
    static constexpr const char label[] = "US_qt";
};
template <typename T>
constexpr const char USQuartsLabel<T>::label[];
struct USQuarts
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 3>>,
               Magnitude<Pow<Prime<2>, -11>,
                         Prime<3>,
                         Pow<Prime<5>, -12>,
                         Prime<7>,
                         Prime<11>,
                         Pow<Prime<127>, 3>>>,
      USQuartsLabel<void> {
    using USQuartsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto us_quart = SingularNameFor<USQuarts>{};
AU_DEVICE_VAR constexpr auto us_quarts = QuantityMaker<USQuarts>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto US_qt = SymbolFor<USQuarts>{};
}

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct SteradiansLabel {
    static constexpr const char label[] = "sr";
};
template <typename T>
constexpr const char SteradiansLabel<T>::label[];
struct Steradians
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Angle, 2>>>,
      SteradiansLabel<void> {
    using SteradiansLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto steradian = SingularNameFor<Steradians>{};
AU_DEVICE_VAR constexpr auto steradians = QuantityMaker<Steradians>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto sr = SymbolFor<Steradians>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct PoundsForceLabel {
    static constexpr const char label[] = "lbf";
};
template <typename T>
constexpr const char PoundsForceLabel<T>::label[];
struct PoundsForce
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<base_dim::Length, base_dim::Mass, Pow<base_dim::Time, -2>>,
               Magnitude<Pow<Prime<2>, -10>,
                         Pow<Prime<5>, -9>,
                         Pow<Prime<7>, 2>,
                         Prime<11>,
                         Prime<97>,
                         Prime<6073>,
                         Prime<28019>>>,
      PoundsForceLabel<void> {
    using PoundsForceLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto pound_force = SingularNameFor<PoundsForce>{};
AU_DEVICE_VAR constexpr auto pounds_force = QuantityMaker<PoundsForce>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto lbf = SymbolFor<PoundsForce>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct GramsLabel {
    static constexpr const char label[] = "g";
};
template <typename T>
constexpr const char GramsLabel<T>::label[];
struct Grams : UnitImpl<Mass>, GramsLabel<void> {
    using GramsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto gram = SingularNameFor<Grams>{};
AU_DEVICE_VAR constexpr auto grams = QuantityMaker<Grams>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto g = SymbolFor<Grams>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct FootballFieldsLabel {
    static constexpr const char label[] = "ftbl_fld";
};
template <typename T>
constexpr const char FootballFieldsLabel<T>::label[];
struct FootballFields
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Length, Magnitude<Prime<2>, Pow<Prime<3>, 2>, Pow<Prime<5>, -2>, Prime<127>>>,
      FootballFieldsLabel<void> {
    using FootballFieldsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto football_field = SingularNameFor<FootballFields>{};
AU_DEVICE_VAR constexpr auto football_fields = QuantityMaker<FootballFields>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto ftbl_fld = SymbolFor<FootballFields>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct DegreesLabel {
    static constexpr const char label[] = "deg";
};
template <typename T>
constexpr const char DegreesLabel<T>::label[];
struct Degrees
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Angle, Magnitude<Pow<Prime<2>, -2>, Pow<Prime<3>, -2>, Pi, Pow<Prime<5>, -1>>>,
      DegreesLabel<void> {
    using DegreesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto degree = SingularNameFor<Degrees>{};
AU_DEVICE_VAR constexpr auto degrees = QuantityMaker<Degrees>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto deg = SymbolFor<Degrees>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct KnotsLabel {
    static constexpr const char label[] = "kn";
};
template <typename T>
constexpr const char KnotsLabel<T>::label[];
struct Knots
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<base_dim::Length, Pow<base_dim::Time, -1>>,
               Magnitude<Pow<Prime<2>, -2>, Pow<Prime<3>, -2>, Pow<Prime<5>, -2>, Prime<463>>>,
      KnotsLabel<void> {
    using KnotsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto knot = SingularNameFor<Knots>{};
AU_DEVICE_VAR constexpr auto knots = QuantityMaker<Knots>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto kn = SymbolFor<Knots>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct WebersLabel {
    static constexpr const char label[] = "Wb";
};
template <typename T>
constexpr const char WebersLabel<T>::label[];
struct Webers
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 2>,
                         base_dim::Mass,
                         Pow<base_dim::Time, -2>,
                         Pow<base_dim::Current, -1>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      WebersLabel<void> {
    using WebersLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto weber = SingularNameFor<Webers>{};
AU_DEVICE_VAR constexpr auto webers = QuantityMaker<Webers>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto Wb = SymbolFor<Webers>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct AstronomicalUnitsLabel {
    static constexpr const char label[] = "AU";
};
template <typename T>
constexpr const char AstronomicalUnitsLabel<T>::label[];
struct AstronomicalUnits
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Length,
               Magnitude<Pow<Prime<2>, 2>,
                         Prime<3>,
                         Pow<Prime<5>, 2>,
                         Prime<73>,
                         Prime<877>,
                         Prime<7789>>>,
      AstronomicalUnitsLabel<void> {
    using AstronomicalUnitsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto astronomical_unit = SingularNameFor<AstronomicalUnits>{};
AU_DEVICE_VAR constexpr auto astronomical_units = QuantityMaker<AstronomicalUnits>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto AU = SymbolFor<AstronomicalUnits>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct FurlongsLabel {
    static constexpr const char label[] = "fur";
};
template <typename T>
constexpr const char FurlongsLabel<T>::label[];
struct Furlongs
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Length,
               Magnitude<Prime<2>, Pow<Prime<3>, 2>, Pow<Prime<5>, -3>, Prime<11>, Prime<127>>>,
      FurlongsLabel<void> {
    using FurlongsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto furlong = SingularNameFor<Furlongs>{};
AU_DEVICE_VAR constexpr auto furlongs = QuantityMaker<Furlongs>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto fur = SymbolFor<Furlongs>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct FeetLabel {
    static constexpr const char label[] = "ft";
};
template <typename T>
constexpr const char FeetLabel<T>::label[];
struct Feet
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Length, Magnitude<Pow<Prime<2>, -1>, Prime<3>, Pow<Prime<5>, -4>, Prime<127>>>,
      FeetLabel<void> {
    using FeetLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto foot = SingularNameFor<Feet>{};
AU_DEVICE_VAR constexpr auto feet = QuantityMaker<Feet>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto ft = SymbolFor<Feet>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct FaradsLabel {
    static constexpr const char label[] = "F";
};
template <typename T>
constexpr const char FaradsLabel<T>::label[];
struct Farads
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, -2>,
                         Pow<base_dim::Mass, -1>,
                         Pow<base_dim::Time, 4>,
                         Pow<base_dim::Current, 2>>,
               Magnitude<Pow<Prime<2>, -3>, Pow<Prime<5>, -3>>>,
      FaradsLabel<void> {
    using FaradsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto farad = SingularNameFor<Farads>{};
AU_DEVICE_VAR constexpr auto farads = QuantityMaker<Farads>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto F = SymbolFor<Farads>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct HenriesLabel {
    static constexpr const char label[] = "H";
};
template <typename T>
constexpr const char HenriesLabel<T>::label[];
struct Henries
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 2>,
                         base_dim::Mass,
                         Pow<base_dim::Time, -2>,
                         Pow<base_dim::Current, -2>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      HenriesLabel<void> {
    using HenriesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto henry = SingularNameFor<Henries>{};
AU_DEVICE_VAR constexpr auto henries = QuantityMaker<Henries>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto H = SymbolFor<Henries>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct USGallonsLabel {
    static constexpr const char label[] = "US_gal";
};
template <typename T>
constexpr const char USGallonsLabel<T>::label[];
struct USGallons
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, 3>>,
               Magnitude<Pow<Prime<2>, -9>,
                         Prime<3>,
                         Pow<Prime<5>, -12>,
                         Prime<7>,
                         Prime<11>,
                         Pow<Prime<127>, 3>>>,
      USGallonsLabel<void> {
    using USGallonsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto us_gallon = SingularNameFor<USGallons>{};
AU_DEVICE_VAR constexpr auto us_gallons = QuantityMaker<USGallons>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto US_gal = SymbolFor<USGallons>{};
}

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct MilesLabel {
    static constexpr const char label[] = "mi";
};
template <typename T>
constexpr const char MilesLabel<T>::label[];
struct Miles
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<
          Length,
          Magnitude<Pow<Prime<2>, 4>, Pow<Prime<3>, 2>, Pow<Prime<5>, -3>, Prime<11>, Prime<127>>>,
      MilesLabel<void> {
    using MilesLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto mile = SingularNameFor<Miles>{};
AU_DEVICE_VAR constexpr auto miles = QuantityMaker<Miles>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto mi = SymbolFor<Miles>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct HoursLabel {
    static constexpr const char label[] = "h";
};
template <typename T>
constexpr const char HoursLabel<T>::label[];
struct Hours
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Time, Magnitude<Pow<Prime<2>, 4>, Pow<Prime<3>, 2>, Pow<Prime<5>, 2>>>,
      HoursLabel<void> {
    using HoursLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto hour = SingularNameFor<Hours>{};
AU_DEVICE_VAR constexpr auto hours = QuantityMaker<Hours>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto h = SymbolFor<Hours>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct FathomsLabel {
    static constexpr const char label[] = "ftm";
};
template <typename T>
constexpr const char FathomsLabel<T>::label[];
struct Fathoms
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Length, Magnitude<Pow<Prime<3>, 2>, Pow<Prime<5>, -4>, Prime<127>>>,
      FathomsLabel<void> {
    using FathomsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto fathom = SingularNameFor<Fathoms>{};
AU_DEVICE_VAR constexpr auto fathoms = QuantityMaker<Fathoms>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto ftm = SymbolFor<Fathoms>{};
}
}  // namespace au

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
#include <compare>
#endif


namespace au {

namespace auimpl {
template <MagRepresentationOutcome Outcome>
using MagRepresentationOutcomeTag = std::integral_constant<MagRepresentationOutcome, Outcome>;

// The outcome of representing the magnitude `M` exactly in `RealPart<T>`, as a tag type for
// dispatch.
//
// We only compute this when `RealPart<T>` is arithmetic.  Other types get a tag that is not any
// outcome.
struct ExactValueOutcomeNotComputed {};
template <typename T, typename M, bool IsArithmetic = std::is_arithmetic<RealPart<T>>::value>
struct ExactValueOutcomeImpl : stdx::type_identity<ExactValueOutcomeNotComputed> {};
template <typename T, typename M>
struct ExactValueOutcomeImpl<T, M, true>
    : stdx::type_identity<MagRepresentationOutcomeTag<get_value_result<RealPart<T>>(M{}).outcome>> {
};
template <typename T, typename M>
using ExactValueOutcome = typename ExactValueOutcomeImpl<T, M>::type;
}  // namespace auimpl

//
// A monovalue type to represent a constant value, including its units, if any.
//
// Users can multiply or divide `Constant` instances by raw numbers or `Quantity` instances, and it
// will perform symbolic arithmetic at compile time without affecting the stored numeric value.
// `Constant` also composes with other constants, and with `QuantityMaker` and other related types.
//
// Although `Constant` does not have any specific numeric type associated with it (as opposed to
// `Quantity`), it can easily convert to any appropriate `Quantity` type, with any rep.  Unlike
// `Quantity`, these conversions support _exact_ safety checks, so that every conversion producing a
// correctly representable value will succeed, and every unrepresentable conversion will fail.
//
template <typename Unit>
struct Constant : auimpl::MakesQuantityFromNumber<Constant, Unit>,
                  auimpl::ScalesQuantity<Constant, Unit>,
                  auimpl::ComposesWith<Constant, Unit, Constant, Constant>,
                  auimpl::ComposesWith<Constant, Unit, QuantityMaker, QuantityMaker>,
                  auimpl::ComposesWith<Constant, Unit, SingularNameFor, SingularNameFor>,
                  auimpl::ComposesWith<Constant, Unit, SymbolFor, Constant>,
                  auimpl::SupportsRationalPowers<Constant, Unit>,
                  auimpl::CanScaleByMagnitude<Constant, Unit> {
    // Convert this constant to a Quantity of the given rep.
    template <typename T>
    AU_DEVICE_FUNC constexpr auto as() const {
        return make_quantity<Unit>(static_cast<T>(1));
    }

    // Convert this constant to a Quantity of the given unit and rep.
    template <typename T, typename OtherUnit>
    AU_DEVICE_FUNC constexpr auto as(OtherUnit u) const {
        return as<T>(u, check_for(ALL_RISKS));
    }

    // Convert this constant to a Quantity of the given unit and rep, following this risk policy.
    template <typename T, typename OtherUnit, typename RiskPolicyT>
    AU_DEVICE_FUNC constexpr auto as(OtherUnit u, RiskPolicyT policy) const {
        return make_quantity<AssociatedUnit<OtherUnit>>(in<T>(u, policy));
    }

    // Get the value of this constant in the given unit and rep.
    template <typename T, typename OtherUnit>
    AU_DEVICE_FUNC constexpr auto in(OtherUnit u) const {
        return in<T>(u, check_for(ALL_RISKS));
    }

    // Get the value of this constant in the given unit and rep, following this risk policy.
    template <typename T, typename OtherUnit, typename RiskPolicyT>
    AU_DEVICE_FUNC constexpr auto in(OtherUnit, RiskPolicyT policy) const {
        using TargetUnit = AssociatedUnit<OtherUnit>;
        static_assert(IsUnit<TargetUnit>::value, "Invalid type passed to unit slot");

        using Ratio = UnitRatio<Unit, TargetUnit>;
        return in_impl<T, Ratio>(policy, auimpl::ExactValueOutcome<T, Ratio>{});
    }

    // Implicitly convert to any quantity type which passes safety checks.
    template <typename U, typename R>
    AU_DEVICE_FUNC constexpr operator Quantity<U, R>() const {
        return as<R>(U{});
    }

    // Static function to check whether this constant can be exactly-represented in the given rep
    // `T` and unit `OtherUnit`.
    template <typename T, typename OtherUnit>
    static constexpr bool can_store_value_in(OtherUnit) {
        return auimpl::IsUnitRatioRepresentableIn<T, Unit, AssociatedUnit<OtherUnit>>::value;
    }

    // Implicitly convert to type with an exactly corresponding quantity that passes safety checks.
    template <
        typename T,
        typename = std::enable_if_t<can_store_value_in<typename CorrespondingQuantity<T>::Rep>(
            typename CorrespondingQuantity<T>::Unit{})>>
    AU_DEVICE_FUNC constexpr operator T() const {
        return as<typename CorrespondingQuantity<T>::Rep>(
            typename CorrespondingQuantity<T>::Unit{});
    }

 private:
    // General case: apply the conversion operation to the value `1`, following the risk policy.
    //
    // This is always correct, for any rep and any policy, but it can be expensive to compile.
    template <typename T, typename Ratio, typename RiskPolicyT, typename OutcomeTag>
    AU_DEVICE_FUNC static constexpr auto in_impl(RiskPolicyT, OutcomeTag) {
        using Op = auimpl::ConversionForRepsAndFactor<auimpl::UseStaticCast, T, T, Ratio>;
        constexpr auto one = static_cast<T>(1);

        constexpr bool has_unacceptable_overflow =
            RiskPolicyT{}.should_check(auimpl::ConversionRisk::kOverflow) &&
            auimpl::would_value_overflow<Op>(one);
        static_assert(!has_unacceptable_overflow, "Constant conversion known to overflow");

        constexpr bool has_unacceptable_truncation =
            RiskPolicyT{}.should_check(auimpl::ConversionRisk::kTruncation) &&
            auimpl::TruncationRiskFor<Op>::would_value_truncate(one);
        static_assert(!has_unacceptable_truncation, "Constant conversion known to truncate");

        return Op::apply_to(one);
    }

    // Fast path: the exact value is representable in `RealPart<T>` (and therefore in `T`), so no
    // policy can object to it.
    //
    // This is much cheaper to compile than the general case, which matters when a translation unit
    // uses many distinct constants (e.g., unit literals).
    template <typename T, typename Ratio, typename RiskPolicyT>
    AU_DEVICE_FUNC static constexpr T in_impl(
        RiskPolicyT, auimpl::MagRepresentationOutcomeTag<auimpl::MagRepresentationOutcome::kOk>) {
        return static_cast<T>(auimpl::get_value_result<auimpl::RealPart<T>>(Ratio{}).value);
    }
};

// Make a constant from the given unit.
//
// Note that the argument is a _unit slot_, and thus can also accept things like `QuantityMaker` and
// `SymbolFor` in addition to regular units.
template <typename UnitSlot>
AU_DEVICE_FUNC constexpr Constant<AssociatedUnit<UnitSlot>> make_constant(UnitSlot) {
    return {};
}

AU_DEVICE_FUNC constexpr Zero make_constant(Zero) { return {}; }

// Support using `Constant` in a unit slot.
template <typename Unit>
struct AssociatedUnitImpl<Constant<Unit>> : stdx::type_identity<Unit> {};

// Relational operators.
//
// Note that these inherit the limitations of the Magnitude comparisons: they will not work for
// every combination of Constant.  We decided that supporting many common use cases was worth this
// tradeoff.
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr bool operator==(Constant<U1>, Constant<U2>) {
    return UnitRatio<U1, U2>{} == mag<1>();
}
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr bool operator<(Constant<U1>, Constant<U2>) {
    using SignU2 = Sign<auimpl::MagT<U2>>;
    using AbsU2 = decltype(U2{} * SignU2{});
    return UnitRatio<U1, AbsU2>{} < SignU2{};
}
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr bool operator!=(Constant<U1> lhs, Constant<U2> rhs) {
    return !(lhs == rhs);
}
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr bool operator<=(Constant<U1> lhs, Constant<U2> rhs) {
    return (lhs < rhs) || (lhs == rhs);
}
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr bool operator>(Constant<U1> lhs, Constant<U2> rhs) {
    return !(lhs <= rhs);
}
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr bool operator>=(Constant<U1> lhs, Constant<U2> rhs) {
    return !(lhs < rhs);
}

// Comparison with types that have a `CorrespondingQuantity` (e.g., `std::chrono::duration`).
template <typename U, typename QLike>
AU_DEVICE_FUNC constexpr auto operator==(Constant<U> c, QLike q) -> decltype(c == as_quantity(q)) {
    return c == as_quantity(q);
}
template <typename U, typename QLike>
AU_DEVICE_FUNC constexpr auto operator!=(Constant<U> c, QLike q) -> decltype(c != as_quantity(q)) {
    return c != as_quantity(q);
}
template <typename U, typename QLike>
AU_DEVICE_FUNC constexpr auto operator<(Constant<U> c, QLike q) -> decltype(c < as_quantity(q)) {
    return c < as_quantity(q);
}
template <typename U, typename QLike>
AU_DEVICE_FUNC constexpr auto operator<=(Constant<U> c, QLike q) -> decltype(c <= as_quantity(q)) {
    return c <= as_quantity(q);
}
template <typename U, typename QLike>
AU_DEVICE_FUNC constexpr auto operator>(Constant<U> c, QLike q) -> decltype(c > as_quantity(q)) {
    return c > as_quantity(q);
}
template <typename U, typename QLike>
AU_DEVICE_FUNC constexpr auto operator>=(Constant<U> c, QLike q) -> decltype(c >= as_quantity(q)) {
    return c >= as_quantity(q);
}
template <typename QLike, typename U>
AU_DEVICE_FUNC constexpr auto operator==(QLike q, Constant<U> c) -> decltype(as_quantity(q) == c) {
    return as_quantity(q) == c;
}
template <typename QLike, typename U>
AU_DEVICE_FUNC constexpr auto operator!=(QLike q, Constant<U> c) -> decltype(as_quantity(q) != c) {
    return as_quantity(q) != c;
}
template <typename QLike, typename U>
AU_DEVICE_FUNC constexpr auto operator<(QLike q, Constant<U> c) -> decltype(as_quantity(q) < c) {
    return as_quantity(q) < c;
}
template <typename QLike, typename U>
AU_DEVICE_FUNC constexpr auto operator<=(QLike q, Constant<U> c) -> decltype(as_quantity(q) <= c) {
    return as_quantity(q) <= c;
}
template <typename QLike, typename U>
AU_DEVICE_FUNC constexpr auto operator>(QLike q, Constant<U> c) -> decltype(as_quantity(q) > c) {
    return as_quantity(q) > c;
}
template <typename QLike, typename U>
AU_DEVICE_FUNC constexpr auto operator>=(QLike q, Constant<U> c) -> decltype(as_quantity(q) >= c) {
    return as_quantity(q) >= c;
}

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr std::strong_ordering operator<=>(Constant<U1>, Constant<U2>) {
    using SignU2 = Sign<auimpl::MagT<U2>>;
    using AbsU2 = decltype(U2{} * SignU2{});
    return UnitRatio<U1, AbsU2>{} <=> SignU2{};
}
#endif

// Arithmetic operators.
//
// Note that these inherit the limitations of the Magnitude comparisons: they will not work for
// every combination of Constant.  Again, we decided that supporting many common use cases was worth
// this tradeoff.

// Mod (%) for `Constant`.
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr auto operator%(Constant<U1>, Constant<U2>) {
    // This slightly complicated dance tends to produce more intuitive, human-friendly labels.
    //
    // The basic idea for `%` with `Constant` is to perform the operation in the constants' common
    // unit.  But those constants' units may be scaled, and the scale factor is _part of the unit_
    // as far as the _library_ is concerned.  Human readers, on the other hand, tend to look at the
    // _unscaled_ unit.
    //
    // To bridge this gap, we make the actual constant (which determines the label) from the common
    // unit among all _unscaled_ input units.  Everything else is applied as a multiplicative
    // magnitude against this.
    using U = CommonUnit<U1, U2>;
    using CommonUnscaled = CommonUnit<auimpl::UnscaledUnit<U1>, auimpl::UnscaledUnit<U2>>;
    return make_constant(CommonUnscaled{}) * (UnitRatio<U1, U>{} % UnitRatio<U2, U>{}) *
           UnitRatio<U, CommonUnscaled>{};
}

namespace auimpl {
template <typename U>
AU_DEVICE_FUNC constexpr bool is_unit_positive() {
    return IsPositive<MagT<U>>::value;
}
}  // namespace auimpl

// Comparison of `Constant` with `Zero`.
//
// A Constant represents a value of 1 in its unit, which is never zero.
//
// (These are free function templates, rather than hidden friends, for compile time reasons: every
// hidden friend adds work to instantiating each new `Constant` type.)
template <typename U>
AU_DEVICE_FUNC constexpr bool operator==(Constant<U>, Zero) {
    return false;
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator!=(Constant<U>, Zero) {
    return true;
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator<(Constant<U>, Zero) {
    return !auimpl::is_unit_positive<U>();
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator<=(Constant<U>, Zero) {
    return !auimpl::is_unit_positive<U>();
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator>(Constant<U>, Zero) {
    return auimpl::is_unit_positive<U>();
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator>=(Constant<U>, Zero) {
    return auimpl::is_unit_positive<U>();
}

template <typename U>
AU_DEVICE_FUNC constexpr bool operator==(Zero, Constant<U>) {
    return false;
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator!=(Zero, Constant<U>) {
    return true;
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator<(Zero, Constant<U>) {
    return auimpl::is_unit_positive<U>();
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator<=(Zero, Constant<U>) {
    return auimpl::is_unit_positive<U>();
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator>(Zero, Constant<U>) {
    return !auimpl::is_unit_positive<U>();
}
template <typename U>
AU_DEVICE_FUNC constexpr bool operator>=(Zero, Constant<U>) {
    return !auimpl::is_unit_positive<U>();
}

// Arithmetic operators mixing `Constant` with `Zero`.
template <typename U>
AU_DEVICE_FUNC constexpr Zero operator%(Zero, Constant<U>) {
    return {};
}

// Addition (+) for `Constant`.
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr auto operator+(Constant<U1>, Constant<U2>) {
    return make_constant(UnitSum<U1, U2>{});
}

// Subtraction (-) for `Constant`.
template <typename U1, typename U2>
AU_DEVICE_FUNC constexpr auto operator-(Constant<U1>, Constant<U2>) {
    using NegU2 = decltype(U2{} * Magnitude<Negative>{});
    return make_constant(UnitSum<U1, NegU2>{});
}

// Arithmetic operators mixing `Constant` with `Zero`.
template <typename U>
AU_DEVICE_FUNC constexpr Constant<U> operator+(Constant<U>, Zero) {
    return {};
}
template <typename U>
AU_DEVICE_FUNC constexpr Constant<U> operator+(Zero, Constant<U>) {
    return {};
}
template <typename U>
AU_DEVICE_FUNC constexpr Constant<U> operator-(Constant<U>, Zero) {
    return {};
}
template <typename U>
AU_DEVICE_FUNC constexpr auto operator-(Zero, Constant<U>) {
    return -Constant<U>{};
}

namespace auimpl {

// If the origin is already `Zero`, just return it.
template <typename U>
struct MakeShapeshifterFromOriginMemberImpl<Zero, U> : stdx::type_identity<Zero> {
    static_assert(std::is_same<OriginType<U>, Zero>::value, "Internal library error");
};

// If the origin is already a `Constant`, just return it.
template <typename OriginUnit, typename U>
struct MakeShapeshifterFromOriginMemberImpl<Constant<OriginUnit>, U>
    : stdx::type_identity<Constant<OriginUnit>> {
    static_assert(std::is_same<OriginType<U>, Constant<OriginUnit>>::value,
                  "Internal library error");
};

// If the origin is a `Quantity`, we need to turn it into a `Constant` in a constexpr way.
template <typename OriginUnit, typename U, typename T>
struct MakeShapeshifterFromOriginMemberImpl<Quantity<OriginUnit, T>, U> {
    static_assert(std::is_integral<T>::value, "Origin member must be an integral quantity");
    static_assert(std::is_same<OriginType<U>, Quantity<OriginUnit, T>>::value,
                  "Internal library error");

    static constexpr auto value() {
        constexpr auto N = U::origin().template in<T>(OriginUnit{});
        constexpr auto sign = std::conditional_t<(N < 0), Magnitude<Negative>, Magnitude<>>{};
        constexpr auto abs_mag = mag<static_cast<std::size_t>(N < 0 ? (-N) : N)>();

        return make_constant(OriginUnit{}) * sign * abs_mag;
    }

    using type = decltype(value());
};

}  // namespace auimpl

}  // namespace au


namespace au {

namespace auimpl {
// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct ReducedPlanckConstantLabel {
    static constexpr const char label[] = "h_bar";
};
template <typename T>
constexpr const char ReducedPlanckConstantLabel<T>::label[];
struct ReducedPlanckConstantUnit : decltype(Joules{} * Seconds{} * mag<662'607'015>() *
                                            pow<-42>(mag<10>()) / mag<2>() / Magnitude<Pi>{}),
                                   ReducedPlanckConstantLabel<void> {
    using ReducedPlanckConstantLabel<void>::label;
};
}  // namespace auimpl

AU_DEVICE_VAR constexpr auto REDUCED_PLANCK_CONSTANT =
    make_constant(auimpl::ReducedPlanckConstantUnit{});

}  // namespace au


namespace au {

AU_DEVICE_VAR constexpr auto STANDARD_GRAVITY = make_constant(StandardGravity{});

}  // namespace au


namespace au {

namespace auimpl {
// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct CesiumHyperfineTransitionFrequencyLabel {
    static constexpr const char label[] = "Delta_nu_Cs";
};
template <typename T>
constexpr const char CesiumHyperfineTransitionFrequencyLabel<T>::label[];
struct CesiumHyperfineTransitionFrequencyUnit : decltype(Hertz{} * mag<9'192'631'770>()),
                                                CesiumHyperfineTransitionFrequencyLabel<void> {
    using CesiumHyperfineTransitionFrequencyLabel<void>::label;
};
}  // namespace auimpl

AU_DEVICE_VAR constexpr auto CESIUM_HYPERFINE_TRANSITION_FREQUENCY =
    make_constant(auimpl::CesiumHyperfineTransitionFrequencyUnit{});

}  // namespace au


namespace au {

namespace auimpl {
// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct AvogadroConstantLabel {
    static constexpr const char label[] = "N_A";
};
template <typename T>
constexpr const char AvogadroConstantLabel<T>::label[];
struct AvogadroConstantUnit : decltype(inverse(Moles{}) * mag<602'214'076>() * pow<15>(mag<10>())),
                              AvogadroConstantLabel<void> {
    using AvogadroConstantLabel<void>::label;
};
}  // namespace auimpl

AU_DEVICE_VAR constexpr auto AVOGADRO_CONSTANT = make_constant(auimpl::AvogadroConstantUnit{});

}  // namespace au


namespace au {

namespace auimpl {
// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct ElementaryChargeLabel {
    static constexpr const char label[] = "e";
};
template <typename T>
constexpr const char ElementaryChargeLabel<T>::label[];
struct ElementaryChargeUnit : decltype(Coulombs{} * mag<1'602'176'634>() * pow<-28>(mag<10>())),
                              ElementaryChargeLabel<void> {
    using ElementaryChargeLabel<void>::label;
};
}  // namespace auimpl

AU_DEVICE_VAR constexpr auto ELEMENTARY_CHARGE = make_constant(auimpl::ElementaryChargeUnit{});

}  // namespace au


namespace au {

namespace auimpl {
// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct PlanckConstantLabel {
    static constexpr const char label[] = "h";
};
template <typename T>
constexpr const char PlanckConstantLabel<T>::label[];
struct PlanckConstantUnit
    : decltype(Joules{} * Seconds{} * mag<662'607'015>() * pow<-42>(mag<10>())),
      PlanckConstantLabel<void> {
    using PlanckConstantLabel<void>::label;
};
}  // namespace auimpl

AU_DEVICE_VAR constexpr auto PLANCK_CONSTANT = make_constant(auimpl::PlanckConstantUnit{});

}  // namespace au


namespace au {

namespace auimpl {
// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct LuminousEfficacy540TerahertzLabel {
    static constexpr const char label[] = "K_cd";
};
template <typename T>
constexpr const char LuminousEfficacy540TerahertzLabel<T>::label[];
struct LuminousEfficacy540TerahertzUnit : decltype((Lumens{} / Watts{}) * mag<683>()),
                                          LuminousEfficacy540TerahertzLabel<void> {
    using LuminousEfficacy540TerahertzLabel<void>::label;
};
}  // namespace auimpl

AU_DEVICE_VAR constexpr auto LUMINOUS_EFFICACY_540_TERAHERTZ =
    make_constant(auimpl::LuminousEfficacy540TerahertzUnit{});

}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_lx` is a `Constant` equivalent to `make_constant(lux) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_lx() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(lux) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_nmi` is a `Constant` equivalent to `make_constant(nautical_miles) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_nmi() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(nautical_miles) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_cd` is a `Constant` equivalent to `make_constant(candelas) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_cd() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(candelas) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_in` is a `Constant` equivalent to `make_constant(inches) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_in() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(inches) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_g_0` is a `Constant` equivalent to `make_constant(standard_gravity) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_g_0() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(standard_gravity) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_bar` is a `Constant` equivalent to `make_constant(bars) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_bar() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(bars) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_min` is a `Constant` equivalent to `make_constant(minutes) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_min() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(minutes) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_A` is a `Constant` equivalent to `make_constant(amperes) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_A() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(amperes) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_U` is a `Constant` equivalent to `make_constant(unos) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_U() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(unos) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_Hz` is a `Constant` equivalent to `make_constant(hertz) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_Hz() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(hertz) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_N` is a `Constant` equivalent to `make_constant(newtons) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_N() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(newtons) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_am` is a `Constant` equivalent to `make_constant(arcminutes) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_am() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(arcminutes) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_Gy` is a `Constant` equivalent to `make_constant(grays) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_Gy() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(grays) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_as` is a `Constant` equivalent to `make_constant(arcseconds) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_as() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(arcseconds) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_lm` is a `Constant` equivalent to `make_constant(lumens) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_lm() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(lumens) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_V` is a `Constant` equivalent to `make_constant(volts) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_V() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(volts) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_slug` is a `Constant` equivalent to `make_constant(slugs) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_slug() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(slugs) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_S` is a `Constant` equivalent to `make_constant(siemens) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_S() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(siemens) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_rev` is a `Constant` equivalent to `make_constant(revolutions) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_rev() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(revolutions) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_Bq` is a `Constant` equivalent to `make_constant(becquerel) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_Bq() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(becquerel) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_yd` is a `Constant` equivalent to `make_constant(yards) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_yd() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(yards) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_rad` is a `Constant` equivalent to `make_constant(radians) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_rad() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(radians) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_J` is a `Constant` equivalent to `make_constant(joules) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_J() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(joules) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_US_pt` is a `Constant` equivalent to `make_constant(us_pints) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_US_pt() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(us_pints) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_B` is a `Constant` equivalent to `make_constant(bytes) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_B() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(bytes) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_kat` is a `Constant` equivalent to `make_constant(katals) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_kat() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(katals) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_L` is a `Constant` equivalent to `make_constant(liters) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_L() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(liters) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_b` is a `Constant` equivalent to `make_constant(bits) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_b() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(bits) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_lb` is a `Constant` equivalent to `make_constant(pounds_mass) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_lb() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(pounds_mass) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_ohm` is a `Constant` equivalent to `make_constant(ohms) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_ohm() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(ohms) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_pct` is a `Constant` equivalent to `make_constant(percent) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_pct() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(percent) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_d` is a `Constant` equivalent to `make_constant(days) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_d() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(days) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_T` is a `Constant` equivalent to `make_constant(tesla) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_T() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(tesla) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_US_qt` is a `Constant` equivalent to `make_constant(us_quarts) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_US_qt() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(us_quarts) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_sr` is a `Constant` equivalent to `make_constant(steradians) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_sr() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(steradians) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_lbf` is a `Constant` equivalent to `make_constant(pounds_force) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_lbf() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(pounds_force) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_g` is a `Constant` equivalent to `make_constant(grams) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_g() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(grams) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_ftbl_fld` is a `Constant` equivalent to `make_constant(football_fields) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_ftbl_fld() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(football_fields) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_deg` is a `Constant` equivalent to `make_constant(degrees) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_deg() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(degrees) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_kn` is a `Constant` equivalent to `make_constant(knots) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_kn() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(knots) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_Wb` is a `Constant` equivalent to `make_constant(webers) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_Wb() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(webers) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_AU` is a `Constant` equivalent to `make_constant(astronomical_units) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_AU() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(astronomical_units) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_W` is a `Constant` equivalent to `make_constant(watts) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_W() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(watts) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_fur` is a `Constant` equivalent to `make_constant(furlongs) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_fur() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(furlongs) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_ft` is a `Constant` equivalent to `make_constant(feet) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_ft() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(feet) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_F` is a `Constant` equivalent to `make_constant(farads) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_F() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(farads) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_H` is a `Constant` equivalent to `make_constant(henries) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_H() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(henries) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_US_gal` is a `Constant` equivalent to `make_constant(us_gallons) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_US_gal() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(us_gallons) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_mi` is a `Constant` equivalent to `make_constant(miles) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_mi() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(miles) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_C` is a `Constant` equivalent to `make_constant(coulombs) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_C() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(coulombs) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_mol` is a `Constant` equivalent to `make_constant(moles) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_mol() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(moles) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_h` is a `Constant` equivalent to `make_constant(hours) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_h() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(hours) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_s` is a `Constant` equivalent to `make_constant(seconds) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_s() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(seconds) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_ftm` is a `Constant` equivalent to `make_constant(fathoms) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_ftm() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(fathoms) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
#include <compare>
#endif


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



namespace au {

namespace auimpl {
// Unary `+` promotes a char-like rep (e.g. `int8_t`), so that `<<` prints a number rather than a
// character.  Not every rep has one --- an Eigen vector does not --- so promote only where we can.
template <typename T>
constexpr auto promote_for_streaming(const T &x, int) -> decltype(+x) {
    return +x;
}
template <typename T>
constexpr const T &promote_for_streaming(const T &x, ...) {
    return x;
}
}  // namespace auimpl

// Streaming output support for Quantity types.
template <typename U, typename R>
std::ostream &operator<<(std::ostream &out, const Quantity<U, R> &q) {
    out << auimpl::promote_for_streaming(q.in(U{}), 0) << " " << unit_label(U{});
    return out;
}

// Streaming output support for QuantityPoint types.
template <typename U, typename R>
std::ostream &operator<<(std::ostream &out, const QuantityPoint<U, R> &p) {
    out << "@(" << (p - rep_cast<R>(make_quantity_point<U>(0))) << ")";
    return out;
}

// Streaming output support for Zero.  (Useful for printing in unit test failures.)
inline std::ostream &operator<<(std::ostream &out, Zero) {
    out << "0";
    return out;
}

// Streaming support for Magnitude: print the magnitude label.
template <typename... BPs>
std::ostream &operator<<(std::ostream &out, Magnitude<BPs...> m) {
    return (out << mag_label(m));
}

// Streaming support for Constant: print the unit label.
template <typename U>
std::ostream &operator<<(std::ostream &out, Constant<U>) {
    return (out << unit_label(U{}));
}

// Streaming support for unit symbols: print the unit label.
template <typename U>
std::ostream &operator<<(std::ostream &out, SymbolFor<U>) {
    return (out << unit_label(U{}));
}

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct KelvinsLabel {
    static constexpr const char label[] = "K";
};
template <typename T>
constexpr const char KelvinsLabel<T>::label[];
struct Kelvins : UnitImpl<Temperature>, KelvinsLabel<void> {
    using KelvinsLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto kelvin = SingularNameFor<Kelvins>{};
AU_DEVICE_VAR constexpr auto kelvins = QuantityMaker<Kelvins>{};
AU_DEVICE_VAR constexpr auto kelvins_pt = QuantityPointMaker<Kelvins>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto K = SymbolFor<Kelvins>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct MetersLabel {
    static constexpr const char label[] = "m";
};
template <typename T>
constexpr const char MetersLabel<T>::label[];
struct Meters : UnitImpl<Length>, MetersLabel<void> {
    using MetersLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto meter = SingularNameFor<Meters>{};
AU_DEVICE_VAR constexpr auto meters = QuantityMaker<Meters>{};
AU_DEVICE_VAR constexpr auto meters_pt = QuantityPointMaker<Meters>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto m = SymbolFor<Meters>{};
}
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct RankineLabel {
    static constexpr const char label[] = "degR";
};
template <typename T>
constexpr const char RankineLabel<T>::label[];
struct Rankine
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Temperature, Magnitude<Pow<Prime<3>, -2>, Prime<5>>>,
      RankineLabel<void> {
    using RankineLabel<void>::label;
};
AU_DEVICE_VAR constexpr auto rankine = QuantityMaker<Rankine>{};
AU_DEVICE_VAR constexpr auto rankine_pt = QuantityPointMaker<Rankine>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto degR = SymbolFor<Rankine>{};
}
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_m` is a `Constant` equivalent to `make_constant(meters) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_m() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(meters) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct PascalsLabel {
    static constexpr const char label[] = "Pa";
};
template <typename T>
constexpr const char PascalsLabel<T>::label[];
struct Pascals
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Dimension<Pow<base_dim::Length, -1>, base_dim::Mass, Pow<base_dim::Time, -2>>,
               Magnitude<Pow<Prime<2>, 3>, Pow<Prime<5>, 3>>>,
      PascalsLabel<void> {
    using PascalsLabel<void>::label;
};

AU_DEVICE_VAR constexpr auto pascals = QuantityMaker<Pascals>{};
AU_DEVICE_VAR constexpr auto pascals_pt = QuantityPointMaker<Pascals>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto Pa = SymbolFor<Pascals>{};
}
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_K` is a `Constant` equivalent to `make_constant(kelvins) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_K() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(kelvins) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {

namespace auimpl {

// Trait to detect if a type is a Pow or RatioPow (i.e., has a non-trivial exponent).
template <typename U>
struct HasExplicitPower : std::false_type {};

template <typename B, std::intmax_t N>
struct HasExplicitPower<Pow<B, N>> : std::true_type {};

template <typename B, std::intmax_t N, std::intmax_t D>
struct HasExplicitPower<RatioPow<B, N, D>> : std::true_type {};

// Helper to check if the first element of a UnitProductPack has an explicit power.
// Returns false for empty packs (which represent "1" in the numerator).
template <typename Pack>
struct FirstInPackHasExplicitPower : std::false_type {};

template <typename H, typename... Ts>
struct FirstInPackHasExplicitPower<UnitProductPack<H, Ts...>> : HasExplicitPower<H> {};

// Trait to detect if the first element in the numerator has an explicit power.
// When applying a prefix to such a unit, we need brackets to disambiguate.
template <typename U>
struct FirstInNumeratorHasPower : HasExplicitPower<U> {};

template <typename H, typename... Ts>
struct FirstInNumeratorHasPower<UnitProductPack<H, Ts...>>
    : FirstInPackHasExplicitPower<NumeratorPart<UnitProductPack<H, Ts...>>> {};

template <>
struct FirstInNumeratorHasPower<UnitProductPack<>> : std::false_type {};

// Helper to generate labels for prefixed units.
// Wraps unit label in brackets if the first element in the numerator has an explicit power.
// This disambiguates labels like "m[X^(-1)]" (milli of per-X) from "mX^(-1)" (per milli-X).
template <std::size_t PrefixLen, typename U>
struct PrefixedUnitLabel {
    static constexpr std::size_t UNIT_LABEL_SIZE = concatenate(unit_label<U>()).size();
    static constexpr std::size_t BRACKETS_SIZE = FirstInNumeratorHasPower<U>::value ? 2 : 0;
    using LabelT = StringConstant<PrefixLen + UNIT_LABEL_SIZE + BRACKETS_SIZE>;
};

template <std::size_t N, typename U>
constexpr auto make_prefixed_unit_label(const StringConstant<N> &prefix, U) {
    return concatenate(prefix, brackets_if<FirstInNumeratorHasPower<U>::value>(unit_label<U>()));
}

}  // namespace auimpl

template <template <class U> class Prefix>
struct PrefixApplier {
    // Applying a Prefix to a Unit instance, creates an instance of the Prefixed Unit.  (We
    // constrain this, so that unhandled types fail here rather than at their first use.)
    template <typename U, typename = std::enable_if_t<IsUnit<U>::value>>
    AU_DEVICE_FUNC constexpr auto operator()(U) const {
        return Prefix<U>{};
    }

    // Applying a Prefix to a Constant instance, prefixes the unit under its scale factor.
    template <typename U>
    AU_DEVICE_FUNC constexpr auto operator()(Constant<U>) const {
        return Constant<
            ComputeScaledUnit<Prefix<auimpl::UnscaledUnit<U>>, auimpl::UnitCoefficient<U>>>{};
    }

    // Applying a Prefix to `Zero` (as we would get from, say, `0_g`) leaves it unchanged: any
    // prefixed version of zero is still zero.
    AU_DEVICE_FUNC constexpr Zero operator()(Zero) const { return {}; }

    // Applying a Prefix to a QuantityMaker instance, creates a maker for the Prefixed Unit.
    template <typename U>
    AU_DEVICE_FUNC constexpr auto operator()(QuantityMaker<U>) const {
        return QuantityMaker<Prefix<U>>{};
    }

    // Applying a Prefix to a QuantityPointMaker instance, changes it to make the Prefixed Unit.
    template <typename U>
    AU_DEVICE_FUNC constexpr auto operator()(QuantityPointMaker<U>) const {
        return QuantityPointMaker<Prefix<U>>{};
    }

    // Applying a Prefix to a SingularNameFor instance, creates a singularly-named instance of the
    // Prefixed Unit.
    template <typename U>
    AU_DEVICE_FUNC constexpr auto operator()(SingularNameFor<U>) const {
        return SingularNameFor<Prefix<U>>{};
    }

    // Applying a Prefix to a SymbolFor instance, creates a symbolically-named instance of the
    // Prefixed unit.
    template <typename U>
    AU_DEVICE_FUNC constexpr auto operator()(SymbolFor<U>) const {
        return SymbolFor<Prefix<U>>{};
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// SI Prefixes.

template <typename U>
struct Quetta : decltype(U{} * pow<30>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Q"), U{});
};
template <typename U>
constexpr typename Quetta<U>::LabelT Quetta<U>::label;
AU_DEVICE_VAR constexpr auto quetta = PrefixApplier<Quetta>{};

template <typename U>
struct Ronna : decltype(U{} * pow<27>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("R"), U{});
};
template <typename U>
constexpr typename Ronna<U>::LabelT Ronna<U>::label;
AU_DEVICE_VAR constexpr auto ronna = PrefixApplier<Ronna>{};

template <typename U>
struct Yotta : decltype(U{} * pow<24>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Y"), U{});
};
template <typename U>
constexpr typename Yotta<U>::LabelT Yotta<U>::label;
AU_DEVICE_VAR constexpr auto yotta = PrefixApplier<Yotta>{};

template <typename U>
struct Zetta : decltype(U{} * pow<21>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Z"), U{});
};
template <typename U>
constexpr typename Zetta<U>::LabelT Zetta<U>::label;
AU_DEVICE_VAR constexpr auto zetta = PrefixApplier<Zetta>{};

template <typename U>
struct Exa : decltype(U{} * pow<18>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("E"), U{});
};
template <typename U>
constexpr typename Exa<U>::LabelT Exa<U>::label;
AU_DEVICE_VAR constexpr auto exa = PrefixApplier<Exa>{};

template <typename U>
struct Peta : decltype(U{} * pow<15>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("P"), U{});
};
template <typename U>
constexpr typename Peta<U>::LabelT Peta<U>::label;
AU_DEVICE_VAR constexpr auto peta = PrefixApplier<Peta>{};

template <typename U>
struct Tera : decltype(U{} * pow<12>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("T"), U{});
};
template <typename U>
constexpr typename Tera<U>::LabelT Tera<U>::label;
AU_DEVICE_VAR constexpr auto tera = PrefixApplier<Tera>{};

template <typename U>
struct Giga : decltype(U{} * pow<9>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("G"), U{});
};
template <typename U>
constexpr typename Giga<U>::LabelT Giga<U>::label;
AU_DEVICE_VAR constexpr auto giga = PrefixApplier<Giga>{};

template <typename U>
struct Mega : decltype(U{} * pow<6>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("M"), U{});
};
template <typename U>
constexpr typename Mega<U>::LabelT Mega<U>::label;
AU_DEVICE_VAR constexpr auto mega = PrefixApplier<Mega>{};

template <typename U>
struct Kilo : decltype(U{} * pow<3>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("k"), U{});
};
template <typename U>
constexpr typename Kilo<U>::LabelT Kilo<U>::label;
AU_DEVICE_VAR constexpr auto kilo = PrefixApplier<Kilo>{};

template <typename U>
struct Hecto : decltype(U{} * pow<2>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("h"), U{});
};
template <typename U>
constexpr typename Hecto<U>::LabelT Hecto<U>::label;
AU_DEVICE_VAR constexpr auto hecto = PrefixApplier<Hecto>{};

template <typename U>
struct Deka : decltype(U{} * pow<1>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("da"), U{});
};
template <typename U>
constexpr typename Deka<U>::LabelT Deka<U>::label;
AU_DEVICE_VAR constexpr auto deka = PrefixApplier<Deka>{};

template <typename U>
struct Deci : decltype(U{} * pow<-1>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("d"), U{});
};
template <typename U>
constexpr typename Deci<U>::LabelT Deci<U>::label;
AU_DEVICE_VAR constexpr auto deci = PrefixApplier<Deci>{};

template <typename U>
struct Centi : decltype(U{} * pow<-2>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("c"), U{});
};
template <typename U>
constexpr typename Centi<U>::LabelT Centi<U>::label;
AU_DEVICE_VAR constexpr auto centi = PrefixApplier<Centi>{};

template <typename U>
struct Milli : decltype(U{} * pow<-3>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("m"), U{});
};
template <typename U>
constexpr typename Milli<U>::LabelT Milli<U>::label;
AU_DEVICE_VAR constexpr auto milli = PrefixApplier<Milli>{};

template <typename U>
struct Micro : decltype(U{} * pow<-6>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("u"), U{});
};
template <typename U>
constexpr typename Micro<U>::LabelT Micro<U>::label;
AU_DEVICE_VAR constexpr auto micro = PrefixApplier<Micro>{};

template <typename U>
struct Nano : decltype(U{} * pow<-9>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("n"), U{});
};
template <typename U>
constexpr typename Nano<U>::LabelT Nano<U>::label;
AU_DEVICE_VAR constexpr auto nano = PrefixApplier<Nano>{};

template <typename U>
struct Pico : decltype(U{} * pow<-12>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("p"), U{});
};
template <typename U>
constexpr typename Pico<U>::LabelT Pico<U>::label;
AU_DEVICE_VAR constexpr auto pico = PrefixApplier<Pico>{};

template <typename U>
struct Femto : decltype(U{} * pow<-15>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("f"), U{});
};
template <typename U>
constexpr typename Femto<U>::LabelT Femto<U>::label;
AU_DEVICE_VAR constexpr auto femto = PrefixApplier<Femto>{};

template <typename U>
struct Atto : decltype(U{} * pow<-18>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("a"), U{});
};
template <typename U>
constexpr typename Atto<U>::LabelT Atto<U>::label;
AU_DEVICE_VAR constexpr auto atto = PrefixApplier<Atto>{};

template <typename U>
struct Zepto : decltype(U{} * pow<-21>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("z"), U{});
};
template <typename U>
constexpr typename Zepto<U>::LabelT Zepto<U>::label;
AU_DEVICE_VAR constexpr auto zepto = PrefixApplier<Zepto>{};

template <typename U>
struct Yocto : decltype(U{} * pow<-24>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("y"), U{});
};
template <typename U>
constexpr typename Yocto<U>::LabelT Yocto<U>::label;
AU_DEVICE_VAR constexpr auto yocto = PrefixApplier<Yocto>{};

template <typename U>
struct Ronto : decltype(U{} * pow<-27>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("r"), U{});
};
template <typename U>
constexpr typename Ronto<U>::LabelT Ronto<U>::label;
AU_DEVICE_VAR constexpr auto ronto = PrefixApplier<Ronto>{};

template <typename U>
struct Quecto : decltype(U{} * pow<-30>(mag<10>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<1, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("q"), U{});
};
template <typename U>
constexpr typename Quecto<U>::LabelT Quecto<U>::label;
AU_DEVICE_VAR constexpr auto quecto = PrefixApplier<Quecto>{};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Binary Prefixes.

template <typename U>
struct Yobi : decltype(U{} * pow<80>(mag<2>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Yi"), U{});
};
template <typename U>
constexpr typename Yobi<U>::LabelT Yobi<U>::label;
AU_DEVICE_VAR constexpr auto yobi = PrefixApplier<Yobi>{};

template <typename U>
struct Zebi : decltype(U{} * pow<70>(mag<2>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Zi"), U{});
};
template <typename U>
constexpr typename Zebi<U>::LabelT Zebi<U>::label;
AU_DEVICE_VAR constexpr auto zebi = PrefixApplier<Zebi>{};

template <typename U>
struct Exbi : decltype(U{} * pow<60>(mag<2>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Ei"), U{});
};
template <typename U>
constexpr typename Exbi<U>::LabelT Exbi<U>::label;
AU_DEVICE_VAR constexpr auto exbi = PrefixApplier<Exbi>{};

template <typename U>
struct Pebi : decltype(U{} * pow<50>(mag<2>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Pi"), U{});
};
template <typename U>
constexpr typename Pebi<U>::LabelT Pebi<U>::label;
AU_DEVICE_VAR constexpr auto pebi = PrefixApplier<Pebi>{};

template <typename U>
struct Tebi : decltype(U{} * pow<40>(mag<2>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Ti"), U{});
};
template <typename U>
constexpr typename Tebi<U>::LabelT Tebi<U>::label;
AU_DEVICE_VAR constexpr auto tebi = PrefixApplier<Tebi>{};

template <typename U>
struct Gibi : decltype(U{} * pow<30>(mag<2>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Gi"), U{});
};
template <typename U>
constexpr typename Gibi<U>::LabelT Gibi<U>::label;
AU_DEVICE_VAR constexpr auto gibi = PrefixApplier<Gibi>{};

template <typename U>
struct Mebi : decltype(U{} * pow<20>(mag<2>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Mi"), U{});
};
template <typename U>
constexpr typename Mebi<U>::LabelT Mebi<U>::label;
AU_DEVICE_VAR constexpr auto mebi = PrefixApplier<Mebi>{};

template <typename U>
struct Kibi : decltype(U{} * pow<10>(mag<2>())) {
    using LabelT = typename auimpl::PrefixedUnitLabel<2, U>::LabelT;
    static constexpr LabelT label =
        auimpl::make_prefixed_unit_label(auimpl::as_string_constant("Ki"), U{});
};
template <typename U>
constexpr typename Kibi<U>::LabelT Kibi<U>::label;
AU_DEVICE_VAR constexpr auto kibi = PrefixApplier<Kibi>{};

}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct CelsiusLabel {
    static constexpr const char label[] = "degC";
};
template <typename T>
constexpr const char CelsiusLabel<T>::label[];
struct Celsius : UnitImpl<Temperature>, CelsiusLabel<void> {
    using CelsiusLabel<void>::label;
    static constexpr auto origin() {
        // 273.15 K = 27315 centi-kelvins
        return make_quantity<Centi<UnitImpl<Temperature>>>(27315);
    }
};
AU_DEVICE_VAR constexpr auto celsius_qty = QuantityMaker<Celsius>{};
AU_DEVICE_VAR constexpr auto celsius_pt = QuantityPointMaker<Celsius>{};

[[deprecated(
    "`celsius()` is ambiguous.  Use `celsius_pt()` for _points_, or `celsius_qty()` for "
    "_quantities_")]] AU_DEVICE_VAR constexpr auto celsius = QuantityMaker<Celsius>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto degC_qty = SymbolFor<Celsius>{};
}
}  // namespace au



namespace au {

// If we don't provide these, then unqualified uses of `sin()`, etc. from <cmath> will break.  Name
// Lookup will stop once it hits `::au::sin()`, hiding the `::sin()` overload in the global
// namespace.  To learn more about Name Lookup, see this article (https://abseil.io/tips/49).
using std::abs;
using std::cbrt;
using std::copysign;
using std::cos;
using std::fmod;
using std::hypot;
using std::isinf;
using std::isnan;
using std::remainder;
using std::sin;
using std::sqrt;
using std::tan;

namespace auimpl {

// This utility handles converting Quantity to Radians in a uniform way, while also giving a more
// direct error message via the static_assert if users make a coding error and pass the wrong type.
template <typename U, typename R>
AU_DEVICE_FUNC auto in_radians(Quantity<U, R> q) {
    static_assert(HasSameDimension<U, Radians>{},
                  "Can only use trig functions with Angle-dimensioned Quantity instances");

    // The standard library trig functions handle types as follows:
    // - For floating point inputs, return the same type as the input.
    // - For integral inputs, cast to a `double` and return a `double`.
    // See, for instance: https://en.cppreference.com/w/cpp/numeric/math/sin
    using PromotedT = std::conditional_t<std::is_floating_point<R>::value, R, double>;

    return q.template in<PromotedT>(radians);
}

// `Constant` has no rep of its own, so we use `double`, just as the STL does for integral inputs.
template <typename U>
AU_DEVICE_FUNC auto in_radians(Constant<U> c) {
    static_assert(HasSameDimension<U, Radians>{},
                  "Can only use trig functions with Angle-dimensioned Constant instances");
    return c.template in<double>(radians);
}

template <typename T>
AU_DEVICE_FUNC constexpr T int_pow_impl(T x, int exp) {
    if (exp < 0) {
        return T{1} / int_pow_impl(x, -exp);
    }

    if (exp == 0) {
        return T{1};
    }

    if (exp % 2 == 1) {
        return x * int_pow_impl(x, exp - 1);
    }

    const auto root = int_pow_impl(x, exp / 2);
    return root * root;
}

// Rounding a Quantity by a function `f()` (where `f` could be `std::round`, `std::ceil`, or
// `std::floor`) can require _two_ steps: unit conversion, and type conversion.  The unit conversion
// risks truncating the value if R is an integral type!  To prevent this, when we do the unit
// conversion, we use "whatever Rep `f()` would produce," because that is always a floating point
// type.
//
// This risks breaking the correspondence between the Rep of our Quantity, and the output type of
// `f()`.  For that correspondence to be _preserved_, we would need to make sure that
// `f(RoundingRep{})` returns the same type as `f(R{})`.  We believe this is always the case based
// on the documentation:
//
// https://en.cppreference.com/w/cpp/numeric/math/round
// https://en.cppreference.com/w/cpp/numeric/math/floor
// https://en.cppreference.com/w/cpp/numeric/math/ceil
//
// Both of these assumptions---that our RoundingRep is floating point, and that it doesn't change
// the output Rep type---we verify via `static_assert`.
template <typename Q, typename RoundingUnits>
struct RoundingRepImpl;
template <typename Q, typename RoundingUnits>
using RoundingRep = typename RoundingRepImpl<Q, RoundingUnits>::type;
template <typename U, typename R, typename RoundingUnits>
struct RoundingRepImpl<Quantity<U, R>, RoundingUnits> {
    using type = decltype(std::round(R{}));

    // Test our floating point assumption.
    static_assert(std::is_floating_point<type>::value, "");

    // Test our type identity assumption, for every function which is a client of this utility.
    static_assert(std::is_same<decltype(std::round(type{})), decltype(std::round(R{}))>::value, "");
    static_assert(std::is_same<decltype(std::floor(type{})), decltype(std::floor(R{}))>::value, "");
    static_assert(std::is_same<decltype(std::ceil(type{})), decltype(std::ceil(R{}))>::value, "");
};
template <typename U, typename R, typename RoundingUnits>
struct RoundingRepImpl<QuantityPoint<U, R>, RoundingUnits>
    : RoundingRepImpl<Quantity<U, R>, RoundingUnits> {};
}  // namespace auimpl

// The absolute value of a Quantity.
template <typename U, typename R>
AU_DEVICE_FUNC auto abs(Quantity<U, R> q) {
    return make_quantity<U>(std::abs(q.in(U{})));
}

// Wrapper for std::acos() which returns strongly typed angle quantity.
template <typename T>
AU_DEVICE_FUNC auto arccos(T x) {
    return radians(std::acos(x));
}

// Wrapper for std::asin() which returns strongly typed angle quantity.
template <typename T>
AU_DEVICE_FUNC auto arcsin(T x) {
    return radians(std::asin(x));
}

// Wrapper for std::atan() which returns strongly typed angle quantity.
template <typename T>
AU_DEVICE_FUNC auto arctan(T x) {
    return radians(std::atan(x));
}

// Wrapper for std::atan2() which returns strongly typed angle quantity.
template <typename T, typename U>
AU_DEVICE_FUNC auto arctan2(T y, U x) {
    return radians(std::atan2(y, x));
}

// arctan2() overload which supports same-dimensioned Quantity types.
template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC auto arctan2(Quantity<U1, R1> y, Quantity<U2, R2> x) {
    constexpr auto common_unit = CommonUnit<U1, U2>{};
    return arctan2(y.in(common_unit), x.in(common_unit));
}

// Wrapper for std::cbrt() which handles Quantity types.
template <typename U, typename R>
AU_DEVICE_FUNC auto cbrt(Quantity<U, R> q) {
    return make_quantity<UnitPower<U, 1, 3>>(std::cbrt(q.in(U{})));
}

// Clamp the first quantity to within the range of the second two.
template <typename UV, typename ULo, typename UHi, typename RV, typename RLo, typename RHi>
AU_DEVICE_FUNC constexpr auto clamp(Quantity<UV, RV> v,
                                    Quantity<ULo, RLo> lo,
                                    Quantity<UHi, RHi> hi) {
    using U = CommonUnit<UV, ULo, UHi>;
    using R = std::common_type_t<RV, RLo, RHi>;
    using ResultT = Quantity<U, R>;
    return (v < lo) ? ResultT{lo} : (hi < v) ? ResultT{hi} : ResultT{v};
}

// Clamp the first point to within the range of the second two.
template <typename UV, typename ULo, typename UHi, typename RV, typename RLo, typename RHi>
AU_DEVICE_FUNC constexpr auto clamp(QuantityPoint<UV, RV> v,
                                    QuantityPoint<ULo, RLo> lo,
                                    QuantityPoint<UHi, RHi> hi) {
    using U = CommonPointUnit<UV, ULo, UHi>;
    using R = std::common_type_t<RV, RLo, RHi>;
    using ResultT = QuantityPoint<U, R>;
    return (v < lo) ? ResultT{lo} : (hi < v) ? ResultT{hi} : ResultT{v};
}

template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC auto hypot(Quantity<U1, R1> x, Quantity<U2, R2> y) {
    using U = CommonUnit<U1, U2>;
    return make_quantity<U>(std::hypot(x.in(U{}), y.in(U{})));
}

// Copysign where the magnitude has units, and the sign is a raw number.
//
// We constrain `T` to be a valid rep, so that these overloads don't hijack calls where the other
// argument is something implicitly convertible to `Quantity<U, R>` (such as a `Constant`).  Those
// are handled by the hidden friend in "au/quantity.hh".
template <typename U, typename R, typename T, typename = std::enable_if_t<IsValidRep<T>::value>>
AU_DEVICE_FUNC constexpr auto copysign(Quantity<U, R> mag, T sgn) {
    return make_quantity<U>(std::copysign(mag.in(U{}), sgn));
}

// Copysign where the sign has units, and the magnitude is a raw number.
template <typename T, typename U, typename R, typename = std::enable_if_t<IsValidRep<T>::value>>
AU_DEVICE_FUNC constexpr auto copysign(T mag, Quantity<U, R> sgn) {
    return std::copysign(mag, sgn.in(U{}));
}

// Copysign where both the magnitude and sign have units (disambiguates between the above).
template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC constexpr auto copysign(Quantity<U1, R1> mag, Quantity<U2, R2> sgn) {
    return make_quantity<U1>(std::copysign(mag.in(U1{}), sgn.in(U2{})));
}

// Wrapper for std::cos() which accepts a strongly typed angle quantity.
template <typename U, typename R>
AU_DEVICE_FUNC auto cos(Quantity<U, R> q) {
    return std::cos(auimpl::in_radians(q));
}

// Wrapper for std::cos() which accepts an angle `Constant`.
template <typename U>
AU_DEVICE_FUNC auto cos(Constant<U> c) {
    return std::cos(auimpl::in_radians(c));
}

// The floating point remainder of two values of the same dimension.
template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC auto fmod(Quantity<U1, R1> q1, Quantity<U2, R2> q2) {
    using U = CommonUnit<U1, U2>;
    using R = decltype(std::fmod(R1{}, R2{}));
    return make_quantity<U>(std::fmod(q1.template in<R>(U{}), q2.template in<R>(U{})));
}

// Raise a Quantity to an integer power.
template <int Exp, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_pow(Quantity<U, R> q) {
    static_assert((!std::is_integral<R>::value) || (Exp >= 0),
                  "Negative exponent on integral represented units are not supported.");

    return make_quantity<UnitPower<U, Exp>>(auimpl::int_pow_impl(q.in(U{}), Exp));
}

//
// The value of the "smart" inverse of a Quantity, in a given destination Unit and Rep.
//
// This is the "explicit Rep" format, which is semantically equivalent to a `static_cast`.
//
template <typename TargetRep, typename TargetUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto inverse_in(TargetUnits target_units, Quantity<U, R> q) {
    using Rep = std::common_type_t<TargetRep, R>;
    constexpr auto UNITY = make_constant(UnitProduct<>{});
    return static_cast<TargetRep>(UNITY.in<Rep>(associated_unit(target_units) * U{}) / q.in(U{}));
}

//
// The value of the "smart" inverse of a Quantity, in a given destination unit.
//
// By "smart", we mean that, e.g., you can convert an integral Quantity of Kilo<Hertz> to an
// integral Quantity of Nano<Seconds>, without ever leaving the integral domain.  (Under the hood,
// in this case, the library will know to divide into 1'000'000 instead of dividing into 1.)
//
template <typename TargetUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto inverse_in(TargetUnits target_units, Quantity<U, R> q) {
    // The policy here is similar to our overflow policy, in that we try to avoid "bad outcomes"
    // when users store values less than 1000.  (The thinking, here as there, is that values _more_
    // than 1000 would tend to be stored in the next SI-prefixed unit up, e.g., 1 km instead of 1000
    // m.)
    //
    // The "bad outcome" here is a lossy conversion.  Since we're mainly worried about the integral
    // domain (because floating point numbers are already pretty well behaved), this means that:
    //
    //    inverse_in(a, inverse_as(b, a(n)))
    //
    // should be the identity for all n <= 1000.  For this to be true, we need a threshold of
    // (1'000 ^ 2) = 1'000'000.
    //
    // (An extreme instance of this kind of lossiness would be the inverse of a nonzero value
    // getting represented as 0, which would happen for values over the threshold.)

    // This will fail at compile time for types that can't hold 1'000'000.
    constexpr R threshold = 1'000'000;

    constexpr auto UNITY = make_constant(UnitProduct<>{});

    static_assert(
        UNITY.in<R>(associated_unit(TargetUnits{}) * U{}) >= threshold ||
            std::is_floating_point<R>::value,
        "Dangerous inversion risking truncation to 0; must supply explicit Rep if truly desired");

    // Having passed safety checks (at compile time!), we can delegate to the explicit-Rep version.
    return inverse_in<R>(target_units, q);
}

//
// The "smart" inverse of a Quantity, in a given destination unit.
//
// (See `inverse_in()` comment above for how this inverse is "smart".)
//
template <typename TargetUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto inverse_as(TargetUnits target_units, Quantity<U, R> q) {
    return make_quantity<AssociatedUnit<TargetUnits>>(inverse_in(target_units, q));
}

//
// The "smart" inverse of a Quantity, in a given destination Unit and Rep.
//
// This is the "explicit Rep" format, which is semantically equivalent to a `static_cast`.
//
template <typename TargetRep, typename TargetUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto inverse_as(TargetUnits target_units, Quantity<U, R> q) {
    return make_quantity<AssociatedUnit<TargetUnits>>(inverse_in<TargetRep>(target_units, q));
}

//
// Check whether the value stored is (positive or negative) infinity.
//
template <typename U, typename R>
AU_DEVICE_FUNC constexpr bool isinf(Quantity<U, R> q) {
    return std::isinf(q.in(U{}));
}

// Overload of `isinf` for `QuantityPoint`.
template <typename U, typename R>
AU_DEVICE_FUNC constexpr bool isinf(QuantityPoint<U, R> p) {
    return std::isinf(p.in(U{}));
}

//
// Check whether the value stored is "not a number" (NaN).
//
template <typename U, typename R>
AU_DEVICE_FUNC constexpr bool isnan(Quantity<U, R> q) {
    return std::isnan(q.in(U{}));
}

// Overload of `isnan` for `QuantityPoint`.
template <typename U, typename R>
AU_DEVICE_FUNC constexpr bool isnan(QuantityPoint<U, R> p) {
    return std::isnan(p.in(U{}));
}

//
// Linear interpolation between two values of the same dimension, as per `std::lerp`.
//
// Note that `std::lerp` is not defined until C++20, so neither is `au::lerp`.
//
// Note, too, that the implementation for same-type `Quantity` instances lives inside of the
// `Quantity` class implementation as a hidden friend, so that we can support shapeshifter types
// such as `Zero` or `Constant<U>`.
//
#if defined(__cpp_lib_interpolate) && __cpp_lib_interpolate >= 201902L
template <typename U1, typename R1, typename U2, typename R2, typename T>
AU_DEVICE_FUNC constexpr auto lerp(Quantity<U1, R1> q1, Quantity<U2, R2> q2, T t) {
    using U = CommonUnit<U1, U2>;
    return make_quantity<U>(std::lerp(q1.in(U{}), q2.in(U{}), as_raw_number(t)));
}

template <typename U1, typename R1, typename U2, typename R2, typename T>
AU_DEVICE_FUNC constexpr auto lerp(QuantityPoint<U1, R1> p1, QuantityPoint<U2, R2> p2, T t) {
    using U = CommonPointUnit<U1, U2>;
    return make_quantity_point<U>(std::lerp(p1.in(U{}), p2.in(U{}), as_raw_number(t)));
}
#endif

namespace auimpl {
// We can't use lambdas in `constexpr` contexts until C++17, so we make a manual function object.
struct MaxByValue {
    template <template <class, class> class Q, typename U1, typename R1, typename U2, typename R2>
    AU_DEVICE_FUNC constexpr auto operator()(Q<U1, R1> q1, Q<U2, R2> q2) const {
        using U = AppropriateCommonUnit<Q, U1, U2>;
        using R = std::common_type_t<R1, R2>;
        const auto qc1 = q1.template as<R>(U{});
        const auto qc2 = q2.template as<R>(U{});
        return (qc2 < qc1) ? qc1 : qc2;
    }
};
}  // namespace auimpl

// The maximum of two values of the same dimension.
//
// Unlike std::max, returns by value rather than by reference, because the types might differ.
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto max(Quantity<U1, R1> q1, Quantity<U2, R2> q2) {
    return auimpl::MaxByValue{}(q1, q2);
}

// The maximum of two point values of the same dimension.
//
// Unlike std::max, returns by value rather than by reference, because the types might differ.
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto max(QuantityPoint<U1, R1> p1, QuantityPoint<U2, R2> p2) {
    return auimpl::MaxByValue{}(p1, p2);
}

// Overload to resolve ambiguity for identical `QuantityPoint` types.
//
// This only happens in very rare cases: where both `au::max` and `std::max` are visible, and we
// make an unqualified `max` call.
template <typename U, typename R>
AU_DEVICE_FUNC constexpr auto max(QuantityPoint<U, R> a, QuantityPoint<U, R> b) {
    return auimpl::MaxByValue{}(a, b);
}

namespace auimpl {
// We can't use lambdas in `constexpr` contexts until C++17, so we make a manual function object.
struct MinByValue {
    template <template <class, class> class Q, typename U1, typename R1, typename U2, typename R2>
    AU_DEVICE_FUNC constexpr auto operator()(Q<U1, R1> q1, Q<U2, R2> q2) const {
        using U = AppropriateCommonUnit<Q, U1, U2>;
        using R = std::common_type_t<R1, R2>;
        const auto qc1 = q1.template as<R>(U{});
        const auto qc2 = q2.template as<R>(U{});
        return (qc2 < qc1) ? qc2 : qc1;
    }
};
}  // namespace auimpl

// The minimum of two values of the same dimension.
//
// Unlike std::min, returns by value rather than by reference, because the types might differ.
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto min(Quantity<U1, R1> q1, Quantity<U2, R2> q2) {
    return auimpl::MinByValue{}(q1, q2);
}

// The minimum of two point values of the same dimension.
//
// Unlike std::min, returns by value rather than by reference, because the types might differ.
template <typename U1, typename U2, typename R1, typename R2>
AU_DEVICE_FUNC constexpr auto min(QuantityPoint<U1, R1> p1, QuantityPoint<U2, R2> p2) {
    return auimpl::MinByValue{}(p1, p2);
}

// Overload to resolve ambiguity for identical `QuantityPoint` types.
//
// This only happens in very rare cases: where both `au::min` and `std::min` are visible, and we
// make an unqualified `min` call.
template <typename U, typename R>
AU_DEVICE_FUNC constexpr auto min(QuantityPoint<U, R> a, QuantityPoint<U, R> b) {
    return auimpl::MinByValue{}(a, b);
}

template <typename U0, typename R0, typename... Us, typename... Rs>
AU_DEVICE_FUNC constexpr auto mean(Quantity<U0, R0> q0, Quantity<Us, Rs>... qs) {
    static_assert(sizeof...(qs) > 0, "mean() requires at least two inputs");
    using R = std::common_type_t<R0, Rs...>;
    using Common = Quantity<CommonUnit<U0, Us...>, R>;
    const auto base = Common{q0};
    Common diffs[] = {(Common{qs} - base)...};
    Common sum_diffs = diffs[0];
    for (auto i = 1u; i < sizeof...(qs); ++i) {
        sum_diffs += diffs[i];
    }
    return base + (sum_diffs / static_cast<R>(1u + sizeof...(qs)));
}

template <typename U0, typename R0, typename... Us, typename... Rs>
AU_DEVICE_FUNC constexpr auto mean(QuantityPoint<U0, R0> p0, QuantityPoint<Us, Rs>... ps) {
    static_assert(sizeof...(ps) > 0, "mean() requires at least two inputs");
    using U = CommonPointUnit<U0, Us...>;
    using R = std::common_type_t<R0, Rs...>;
    const auto base = QuantityPoint<U, R>{p0};
    Quantity<U, R> diffs[] = {(QuantityPoint<U, R>{ps} - base)...};
    Quantity<U, R> sum_diffs = diffs[0];
    for (auto i = 1u; i < sizeof...(ps); ++i) {
        sum_diffs += diffs[i];
    }
    return base + (sum_diffs / static_cast<R>(1u + sizeof...(ps)));
}

// The (zero-centered) floating point remainder of two values of the same dimension.
template <typename U1, typename R1, typename U2, typename R2>
AU_DEVICE_FUNC auto remainder(Quantity<U1, R1> q1, Quantity<U2, R2> q2) {
    using U = CommonUnit<U1, U2>;
    using R = decltype(std::remainder(R1{}, R2{}));
    return make_quantity<U>(std::remainder(q1.template in<R>(U{}), q2.template in<R>(U{})));
}

//
// Round the value of this Quantity or QuantityPoint to the nearest integer in the given units.
//
// This is the "Unit-only" format (i.e., `round_in(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto round_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    using OurRoundingRep = auimpl::RoundingRep<Quantity<U, R>, RoundingUnits>;
    return std::round(q.template in<OurRoundingRep>(rounding_units));
}
// b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto round_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    using OurRoundingRep = auimpl::RoundingRep<QuantityPoint<U, R>, RoundingUnits>;
    return std::round(p.template in<OurRoundingRep>(rounding_units));
}

//
// Round the value of this Quantity or QuantityPoint to the nearest integer in the given units,
// returning OutputRep.
//
// This is the "Explicit-Rep" format (e.g., `round_in<int>(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto round_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return static_cast<OutputRep>(round_in(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto round_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return static_cast<OutputRep>(round_in(rounding_units, p));
}
// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto round_in(RoundingUnits rounding_units, Constant<U> c) {
    return get_value<OutputRep>(mag_round(unit_ratio(c, rounding_units)));
}

//
// The integral-valued Quantity or QuantityPoint, in this unit, nearest to the input.
//
// This is the "Unit-only" format (i.e., `round_as(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto round_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(round_in(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto round_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return make_quantity_point<AssociatedUnitForPoints<RoundingUnits>>(round_in(rounding_units, p));
}
// c) Version for Constant.
template <typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto round_as(RoundingUnits rounding_units, Constant<U> c) {
    return mag_round(unit_ratio(c, rounding_units)) * make_constant(rounding_units);
}

//
// The integral-valued Quantity or QuantityPoint, in this unit, nearest to the input, using the
// specified OutputRep.
//
// This is the "Explicit-Rep" format (e.g., `round_as<float>(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto round_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(round_in<OutputRep>(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto round_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return make_quantity_point<AssociatedUnitForPoints<RoundingUnits>>(
        round_in<OutputRep>(rounding_units, p));
}
// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto round_as(RoundingUnits rounding_units, Constant<U> c) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(round_in<OutputRep>(rounding_units, c));
}

//
// Return the largest integral value in `rounding_units` which is not greater than `q`.
//
// This is the "Unit-only" format (i.e., `floor_in(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto floor_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    using OurRoundingRep = auimpl::RoundingRep<Quantity<U, R>, RoundingUnits>;
    return std::floor(q.template in<OurRoundingRep>(rounding_units));
}
// b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto floor_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    using OurRoundingRep = auimpl::RoundingRep<QuantityPoint<U, R>, RoundingUnits>;
    return std::floor(p.template in<OurRoundingRep>(rounding_units));
}

//
// Return `OutputRep` with largest integral value in `rounding_units` which is not greater than `q`.
//
// This is the "Explicit-Rep" format (e.g., `floor_in<int>(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto floor_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return static_cast<OutputRep>(floor_in(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto floor_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return static_cast<OutputRep>(floor_in(rounding_units, p));
}
// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto floor_in(RoundingUnits rounding_units, Constant<U> c) {
    return get_value<OutputRep>(mag_floor(unit_ratio(c, rounding_units)));
}

//
// The largest integral-valued Quantity or QuantityPoint, in this unit, not greater than the input.
//
// This is the "Unit-only" format (i.e., `floor_as(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto floor_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(floor_in(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto floor_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return make_quantity_point<AssociatedUnitForPoints<RoundingUnits>>(floor_in(rounding_units, p));
}
// c) Version for Constant.
template <typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto floor_as(RoundingUnits rounding_units, Constant<U> c) {
    return mag_floor(unit_ratio(c, rounding_units)) * make_constant(rounding_units);
}

//
// The largest integral-valued Quantity or QuantityPoint, in this unit, not greater than the input,
// using the specified `OutputRep`.
//
// This is the "Explicit-Rep" format (e.g., `floor_as<float>(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto floor_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(floor_in<OutputRep>(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto floor_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return make_quantity_point<AssociatedUnitForPoints<RoundingUnits>>(
        floor_in<OutputRep>(rounding_units, p));
}
// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto floor_as(RoundingUnits rounding_units, Constant<U> c) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(floor_in<OutputRep>(rounding_units, c));
}

//
// Return the smallest integral value in `rounding_units` which is not less than `q`.
//
// This is the "Unit-only" format (i.e., `ceil_in(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto ceil_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    using OurRoundingRep = auimpl::RoundingRep<Quantity<U, R>, RoundingUnits>;
    return std::ceil(q.template in<OurRoundingRep>(rounding_units));
}
// b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto ceil_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    using OurRoundingRep = auimpl::RoundingRep<QuantityPoint<U, R>, RoundingUnits>;
    return std::ceil(p.template in<OurRoundingRep>(rounding_units));
}

//
// Return the smallest integral value in `rounding_units` which is not less than `q`.
//
// This is the "Explicit-Rep" format (e.g., `ceil_in<int>(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto ceil_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return static_cast<OutputRep>(ceil_in(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto ceil_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return static_cast<OutputRep>(ceil_in(rounding_units, p));
}
// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto ceil_in(RoundingUnits rounding_units, Constant<U> c) {
    return get_value<OutputRep>(mag_ceil(unit_ratio(c, rounding_units)));
}

//
// The smallest integral-valued Quantity or QuantityPoint, in this unit, not less than the input.
//
// This is the "Unit-only" format (i.e., `ceil_as(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto ceil_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(ceil_in(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto ceil_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return make_quantity_point<AssociatedUnitForPoints<RoundingUnits>>(ceil_in(rounding_units, p));
}
// c) Version for Constant.
template <typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto ceil_as(RoundingUnits rounding_units, Constant<U> c) {
    return mag_ceil(unit_ratio(c, rounding_units)) * make_constant(rounding_units);
}

//
// The smallest integral-valued Quantity or QuantityPoint, in this unit, not less than the input,
// using the specified `OutputRep`.
//
// This is the "Explicit-Rep" format (e.g., `ceil_as<float>(rounding_units, q)`).
//
// a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto ceil_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(ceil_in<OutputRep>(rounding_units, q));
}
// b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC auto ceil_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return make_quantity_point<AssociatedUnitForPoints<RoundingUnits>>(
        ceil_in<OutputRep>(rounding_units, p));
}
// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto ceil_as(RoundingUnits rounding_units, Constant<U> c) {
    return make_quantity<AssociatedUnit<RoundingUnits>>(ceil_in<OutputRep>(rounding_units, c));
}

//
// Rounding function that does not leave the integral domain.  Does not use `std::round`.
//
// This is the "Unit-only" format (i.e., `int_round_in(rounding_units, q)`).
//
// Common implementation helper:
template <typename RoundingUnits, template <class, class> class QType, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_as_impl(RoundingUnits, QType<U, R> val) {
    static_assert(std::is_integral<R>::value, "int_round_as requires integral Rep type");

    constexpr auto target = AppropriateAssociatedUnit<QType, RoundingUnits>{};
    auto trunced = val.as(target, ignore(TRUNCATION_RISK));
    trunced.data_in(target) += (val - trunced).in(target / mag<2>(), ignore(TRUNCATION_RISK));
    return trunced;
}
// (a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_round_as_impl(rounding_units, q);
}
// (b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_round_as_impl(rounding_units, p);
}
// (c) Version for Constant.
template <typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_round_as(RoundingUnits rounding_units, Constant<U> c) {
    return round_as(rounding_units, c);  // For `Constant`, identical to `round_as`.
}

//
// Rounding function that does not leave the integral domain.  Does not use `std::round`.
//
// This is the "Explicit-Rep" format (e.g., `int_round_as<int>(rounding_units, q)`).
//
// Common implementation helper:
template <typename OutputRep,
          typename RoundingUnits,
          template <class, class>
          class QType,
          typename U,
          typename R>
AU_DEVICE_FUNC constexpr auto int_round_as_explicit_rep_impl(RoundingUnits, QType<U, R> val) {
    static_assert(std::is_integral<OutputRep>::value, "int_round_as output must be integral");

    constexpr auto target = AppropriateAssociatedUnit<QType, RoundingUnits>{};
    auto trunced = val.template as<OutputRep>(target, ignore(TRUNCATION_RISK));

    // Compute the fractional remainder `val - trunced` in an intermediate rep that is both precise
    // enough to preserve `val`'s fractional part (so it must be at least as precise as `R`) and
    // wide enough to hold the (already truncated) integer value (so it must cover `OutputRep`).
    using CalcRep = typename auimpl::IntermediateRep<R, OutputRep>::type;

    trunced.data_in(target) +=
        (rep_cast<CalcRep>(val) - rep_cast<CalcRep>(trunced))
            .template in<OutputRep>(target / mag<2>(), ignore(TRUNCATION_RISK));
    return trunced;
}
// (a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_round_as_explicit_rep_impl<OutputRep>(rounding_units, q);
}
// (b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_round_as_explicit_rep_impl<OutputRep>(rounding_units, p);
}

// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_round_as(RoundingUnits rounding_units, Constant<U> c) {
    // For `Constant`, identical to `round_as`.
    return round_as<OutputRep>(rounding_units, c);
}

//
// Version of `int_round_as` with raw number outputs.
//
// This is the "Units-only" format (i.e., `int_round_in(rounding_units, q)`).
//
// (a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_round_as(rounding_units, q).in(rounding_units);
}
// (b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_round_as(rounding_units, p).in(associated_unit_for_points(rounding_units));
}

//
// Version of `int_round_as` with raw number outputs.
//
// This is the "Explicit-Rep" format (e.g., `int_round_in<int>(rounding_units, q)`).
//
// (a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_round_as<OutputRep>(rounding_units, q).in(rounding_units);
}
// (b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_round_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_round_as<OutputRep>(rounding_units, p).in(rounding_units);
}
// (c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_round_in(RoundingUnits rounding_units, Constant<U> c) {
    return round_in<OutputRep>(rounding_units, c);  // For `Constant`, identical to `round_in`.
}

//
// Floor function that does not leave the integral domain.  Does not use `std::floor`.
//
// This is the "Unit-only" format (i.e., `int_floor_in(rounding_units, q)`).
//
// Common implementation helper:
template <typename RoundingUnits, template <class, class> class QType, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_as_impl(RoundingUnits, QType<U, R> val) {
    static_assert(std::is_integral<R>::value, "int_floor_as requires integral Rep type");

    constexpr auto target = AppropriateAssociatedUnit<QType, RoundingUnits>{};
    auto trunced = val.as(target, ignore(TRUNCATION_RISK));
    trunced.data_in(target) -= R{trunced > val};
    return trunced;
}
// (a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_floor_as_impl(rounding_units, q);
}
// (b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_floor_as_impl(rounding_units, p);
}
// (c) Version for Constant.
template <typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_floor_as(RoundingUnits rounding_units, Constant<U> c) {
    return floor_as(rounding_units, c);  // For `Constant`, identical to `floor_as`.
}

//
// Floor function that does not leave the integral domain.  Does not use `std::floor`.
//
// This is the "Explicit-Rep" format (e.g., `int_floor_as<int>(rounding_units, q)`).
//
// Common implementation helper:
template <typename OutputRep,
          typename RoundingUnits,
          template <class, class>
          class QType,
          typename U,
          typename R>
AU_DEVICE_FUNC constexpr auto int_floor_as_explicit_rep_impl(RoundingUnits, QType<U, R> val) {
    static_assert(std::is_integral<OutputRep>::value, "int_floor_as output must be integral");

    constexpr auto target = AppropriateAssociatedUnit<QType, RoundingUnits>{};
    auto trunced = val.template as<OutputRep>(target, ignore(TRUNCATION_RISK));
    trunced.data_in(target) -= OutputRep{trunced > val};
    return trunced;
}
// (a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_floor_as_explicit_rep_impl<OutputRep>(rounding_units, q);
}
// (b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_floor_as_explicit_rep_impl<OutputRep>(rounding_units, p);
}

// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_floor_as(RoundingUnits rounding_units, Constant<U> c) {
    // For `Constant`, identical to `floor_as`.
    return floor_as<OutputRep>(rounding_units, c);
}

//
// Version of `int_floor_as` with raw number outputs.
//
// This is the "Units-only" format (i.e., `int_floor_in(rounding_units, q)`).
//
// (a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_floor_as(rounding_units, q).in(rounding_units);
}
// (b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_floor_as(rounding_units, p).in(associated_unit_for_points(rounding_units));
}

//
// Version of `int_floor_as` with raw number outputs.
//
// This is the "Explicit-Rep" format (e.g., `int_floor_in<int>(rounding_units, q)`).
//
// (a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_floor_as<OutputRep>(rounding_units, q).in(rounding_units);
}
// (b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_floor_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_floor_as<OutputRep>(rounding_units, p).in(rounding_units);
}
// (c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_floor_in(RoundingUnits rounding_units, Constant<U> c) {
    return floor_in<OutputRep>(rounding_units, c);  // For `Constant`, identical to `floor_in`.
}

//
// Ceil function that does not leave the integral domain.  Does not use `std::ceil`.
//
// This is the "Unit-only" format (i.e., `int_ceil_in(rounding_units, q)`).
//
// Common implementation helper:
template <typename RoundingUnits, template <class, class> class QType, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_as_impl(RoundingUnits, QType<U, R> val) {
    static_assert(std::is_integral<R>::value, "int_ceil_as requires integral Rep type");

    constexpr auto target = AppropriateAssociatedUnit<QType, RoundingUnits>{};
    auto trunced = val.as(target, ignore(TRUNCATION_RISK));
    trunced.data_in(target) += R{trunced < val};
    return trunced;
}
// (a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_ceil_as_impl(rounding_units, q);
}
// (b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_ceil_as_impl(rounding_units, p);
}
// (c) Version for Constant.
template <typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_ceil_as(RoundingUnits rounding_units, Constant<U> c) {
    return ceil_as(rounding_units, c);  // For `Constant`, identical to `ceil_as`.
}

//
// Ceil function that does not leave the integral domain.  Does not use `std::ceil`.
//
// This is the "Explicit-Rep" format (e.g., `int_ceil_as<int>(rounding_units, q)`).
//
// Common implementation helper:
template <typename OutputRep,
          typename RoundingUnits,
          template <class, class>
          class QType,
          typename U,
          typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_as_explicit_rep_impl(RoundingUnits, QType<U, R> val) {
    static_assert(std::is_integral<OutputRep>::value, "int_ceil_as output must be integral");

    constexpr auto target = AppropriateAssociatedUnit<QType, RoundingUnits>{};
    auto trunced = val.template as<OutputRep>(target, ignore(TRUNCATION_RISK));
    trunced.data_in(target) += OutputRep{trunced < val};
    return trunced;
}
// (a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_as(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_ceil_as_explicit_rep_impl<OutputRep>(rounding_units, q);
}
// (b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_as(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_ceil_as_explicit_rep_impl<OutputRep>(rounding_units, p);
}

// c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_ceil_as(RoundingUnits rounding_units, Constant<U> c) {
    // For `Constant`, identical to `ceil_as`.
    return ceil_as<OutputRep>(rounding_units, c);
}

//
// Version of `int_ceil_as` with raw number outputs.
//
// This is the "Units-only" format (i.e., `int_ceil_in(rounding_units, q)`).
//
// (a) Version for Quantity.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_ceil_as(rounding_units, q).in(rounding_units);
}
// (b) Version for QuantityPoint.
template <typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_ceil_as(rounding_units, p).in(associated_unit_for_points(rounding_units));
}

//
// Version of `int_ceil_as` with raw number outputs.
//
// This is the "Explicit-Rep" format (e.g., `int_ceil_in<int>(rounding_units, q)`).
//
// (a) Version for Quantity.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_in(RoundingUnits rounding_units, Quantity<U, R> q) {
    return int_ceil_as<OutputRep>(rounding_units, q).in(rounding_units);
}
// (b) Version for QuantityPoint.
template <typename OutputRep, typename RoundingUnits, typename U, typename R>
AU_DEVICE_FUNC constexpr auto int_ceil_in(RoundingUnits rounding_units, QuantityPoint<U, R> p) {
    return int_ceil_as<OutputRep>(rounding_units, p).in(rounding_units);
}
// (c) Version for Constant.
template <typename OutputRep, typename RoundingUnits, typename U>
AU_DEVICE_FUNC constexpr auto int_ceil_in(RoundingUnits rounding_units, Constant<U> c) {
    return ceil_in<OutputRep>(rounding_units, c);  // For `Constant`, identical to `ceil_in`.
}

// Wrapper for std::sin() which accepts a strongly typed angle quantity.
template <typename U, typename R>
AU_DEVICE_FUNC auto sin(Quantity<U, R> q) {
    return std::sin(auimpl::in_radians(q));
}

// Wrapper for std::sin() which accepts an angle `Constant`.
template <typename U>
AU_DEVICE_FUNC auto sin(Constant<U> c) {
    return std::sin(auimpl::in_radians(c));
}

// Wrapper for std::sqrt() which handles Quantity types.
template <typename U, typename R>
AU_DEVICE_FUNC auto sqrt(Quantity<U, R> q) {
    return make_quantity<UnitPower<U, 1, 2>>(std::sqrt(q.in(U{})));
}

// Wrapper for std::tan() which accepts a strongly typed angle quantity.
template <typename U, typename R>
AU_DEVICE_FUNC auto tan(Quantity<U, R> q) {
    return std::tan(auimpl::in_radians(q));
}

// Wrapper for std::tan() which accepts an angle `Constant`.
template <typename U>
AU_DEVICE_FUNC auto tan(Constant<U> c) {
    return std::tan(auimpl::in_radians(c));
}

}  // namespace au



namespace au {

// Define 1:1 mapping between duration types of chrono library and our library.
template <typename RepT, typename Period>
struct CorrespondingQuantity<std::chrono::duration<RepT, Period>> {
    using Unit = decltype(Seconds{} * (mag<Period::num>() / mag<Period::den>()));
    using Rep = RepT;

    using ChronoDuration = std::chrono::duration<Rep, Period>;

    static constexpr Rep extract_value(ChronoDuration d) { return d.count(); }
    static constexpr ChronoDuration construct_from_value(Rep x) { return ChronoDuration{x}; }
};

// Define special mappings for widely used chrono types.
template <typename ChronoType, typename AuUnit>
struct SpecialCorrespondingQuantity {
    using Unit = AuUnit;
    using Rep = decltype(ChronoType{}.count());

    static constexpr Rep extract_value(ChronoType d) { return d.count(); }
    static constexpr ChronoType construct_from_value(Rep x) { return ChronoType{x}; }
};

template <>
struct CorrespondingQuantity<std::chrono::nanoseconds>
    : SpecialCorrespondingQuantity<std::chrono::nanoseconds, Nano<Seconds>> {};

template <>
struct CorrespondingQuantity<std::chrono::microseconds>
    : SpecialCorrespondingQuantity<std::chrono::microseconds, Micro<Seconds>> {};

template <>
struct CorrespondingQuantity<std::chrono::milliseconds>
    : SpecialCorrespondingQuantity<std::chrono::milliseconds, Milli<Seconds>> {};

template <>
struct CorrespondingQuantity<std::chrono::seconds>
    : SpecialCorrespondingQuantity<std::chrono::seconds, Seconds> {};

template <>
struct CorrespondingQuantity<std::chrono::minutes>
    : SpecialCorrespondingQuantity<std::chrono::minutes, Minutes> {};

template <>
struct CorrespondingQuantity<std::chrono::hours>
    : SpecialCorrespondingQuantity<std::chrono::hours, Hours> {};

// Convert any Au duration quantity to an equivalent `std::chrono::duration`.
template <typename U, typename R>
constexpr auto as_chrono_duration(Quantity<U, R> dt) {
    constexpr auto ratio = unit_ratio(U{}, seconds);
    static_assert(is_rational(ratio), "Cannot convert to chrono::duration with non-rational ratio");
    static_assert(is_positive(ratio), "Chrono library does not support negative duration units");
    return std::chrono::duration<R,
                                 std::ratio<get_value<std::intmax_t>(numerator(ratio)),
                                            get_value<std::intmax_t>(denominator(ratio))>>{dt};
}

}  // namespace au



namespace std {
template <typename U, typename R>
struct formatter<au::Quantity<U, R>> : ::au::QuantityFormatter<U, R, ::std::formatter> {};

template <typename U, typename R>
struct formatter<au::QuantityPoint<U, R>> : ::au::QuantityPointFormatter<U, R, ::std::formatter> {};
}  // namespace std


namespace au {

namespace auimpl {
// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct BoltzmannConstantLabel {
    static constexpr const char label[] = "k_B";
};
template <typename T>
constexpr const char BoltzmannConstantLabel<T>::label[];
struct BoltzmannConstantUnit
    : decltype((Joules{} / Kelvins{}) * mag<1'380'649>() * pow<-29>(mag<10>())),
      BoltzmannConstantLabel<void> {
    using BoltzmannConstantLabel<void>::label;
};
}  // namespace auimpl

AU_DEVICE_VAR constexpr auto BOLTZMANN_CONSTANT = make_constant(auimpl::BoltzmannConstantUnit{});

}  // namespace au


namespace au {

namespace auimpl {
// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct SpeedOfLightLabel {
    static constexpr const char label[] = "c";
};
template <typename T>
constexpr const char SpeedOfLightLabel<T>::label[];
struct SpeedOfLightUnit : decltype(Meters{} / Seconds{} * mag<299'792'458>()),
                          SpeedOfLightLabel<void> {
    using SpeedOfLightLabel<void>::label;
};
}  // namespace auimpl

AU_DEVICE_VAR constexpr auto SPEED_OF_LIGHT = make_constant(auimpl::SpeedOfLightUnit{});

}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_degR` is a `Constant` equivalent to `make_constant(rankine) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_degR() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(rankine) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_Pa` is a `Constant` equivalent to `make_constant(pascals) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_Pa() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(pascals) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au

// Keep corresponding `_fwd.hh` file on top.

namespace au {

// DO NOT follow this pattern to define your own units.  This is for library-defined units.
// Instead, follow instructions at (https://aurora-opensource.github.io/au/main/howto/new-units/).
template <typename T>
struct FahrenheitLabel {
    static constexpr const char label[] = "degF";
};
template <typename T>
constexpr const char FahrenheitLabel<T>::label[];
struct Fahrenheit
    // In particular, do NOT manually specify `Dimension<...>` and `Magnitude<...>` types.  The
    // ordering of the arguments is very particular, and could change out from under you in future
    // versions, making the program ill-formed.  Only units defined within the Au library itself can
    // safely use this pattern.
    : UnitImpl<Temperature, Magnitude<Pow<Prime<3>, -2>, Prime<5>>>,
      FahrenheitLabel<void> {
    using FahrenheitLabel<void>::label;
    static constexpr auto origin() {
        // 459.67 Rankines = 45967 centi-rankines
        return make_quantity<Centi<UnitImpl<Temperature, Magnitude<Pow<Prime<3>, -2>, Prime<5>>>>>(
            45967);
    }
};
AU_DEVICE_VAR constexpr auto fahrenheit_qty = QuantityMaker<Fahrenheit>{};
AU_DEVICE_VAR constexpr auto fahrenheit_pt = QuantityPointMaker<Fahrenheit>{};

[[deprecated(
    "`fahrenheit()` is ambiguous.  Use `fahrenheit_pt()` for _points_, or `fahrenheit_qty()` for "
    "_quantities_")]] AU_DEVICE_VAR constexpr auto fahrenheit = QuantityMaker<Fahrenheit>{};

namespace symbols {
AU_DEVICE_VAR constexpr auto degF_qty = SymbolFor<Fahrenheit>{};
}
}  // namespace au


namespace au {
namespace au_literals {

// `1.28e-4_degC_qty` is a `Constant` equivalent to `make_constant(celsius_qty) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_degC_qty() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(celsius_qty) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au



namespace au {
namespace au_literals {

// `1.28e-4_degF_qty` is a `Constant` equivalent to `make_constant(fahrenheit_qty) * 1.28e-4_mag`.
template <char... Cs>
constexpr auto operator""_degF_qty() {
    // clang-format mangles operator"" template-ids: llvm/llvm-project#210135
    // clang-format off
    return make_constant(fahrenheit_qty) * operator""_mag<Cs...>();
    // clang-format on
}

}  // namespace au_literals
}  // namespace au

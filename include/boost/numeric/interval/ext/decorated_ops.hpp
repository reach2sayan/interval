/* Boost interval/ext/decorated_ops.hpp header file
 * Decorated operations after IEEE Std 1788.1-2017, 5.6, 5.7 and 6.7.2.
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_EXT_DECORATED_OPS_HPP
#define BOOST_NUMERIC_INTERVAL_EXT_DECORATED_OPS_HPP

#include <boost/numeric/interval/ext/decorated.hpp>
#include <algorithm>
#include <initializer_list>
#include <type_traits>

namespace boost {
namespace numeric {
namespace interval_lib {
namespace decorations {

/*
 * Domain policies: where an operation is defined and, where defined, continuous.
 * always_* say what holds for every nonempty input. y is the result for x.
 */

struct continuous_everywhere
{
  using always_defined = std::true_type;
  using always_continuous = std::true_type;
  template<class Y, class... X>
  static constexpr bool defined(Y const&, X const&...) { return true; }
  // of f restricted to x
  template<class Y, class... X>
  static constexpr bool continuous(Y const&, X const&...) { return true; }
  // whether f, continuous on x alone, has a jump at a point of x
  template<class Y, class... X>
  static constexpr bool jumps(Y const&, X const&...) { return false; }
};

struct nonnegative: continuous_everywhere
{
  using always_defined = std::false_type;
  template<class I> static bool defined(I const&, I const& x) { return !(x.lower() < 0); }
};

struct positive: nonnegative
{
  template<class I> static bool defined(I const&, I const& x) { return x.lower() > 0; }
};

struct at_least_one: nonnegative
{
  template<class I> static bool defined(I const&, I const& x) { return x.lower() >= 1; }
};

struct within_one: nonnegative
{
  template<class I> static bool defined(I const&, I const& x)
  { return x.lower() >= -1 && x.upper() <= 1; }
};

// The result is unbounded if x may contain a pole.
struct no_poles: nonnegative
{
  template<class I> static bool defined(I const& y, I const&) { return detail::is_bounded(y); }
};

struct nonzero_divisor: continuous_everywhere
{
  using always_defined = std::false_type;
  template<class I> static bool defined(I const&, I const& x) { return !zero_in(x); }
  template<class I> static bool defined(I const&, I const&, I const& d) { return !zero_in(d); }
};

// pow(x, y)
struct power_domain: nonnegative
{
  template<class I> static bool defined(I const&, I const& x, I const& y)
  { return x.lower() > 0 || (x.lower() == 0 && y.lower() > 0); }
};

// atan2(y, x): not at the origin, and it jumps by 2 pi below the negative x axis.
struct angle_domain: nonnegative
{
  template<class I> static bool defined(I const&, I const& y, I const& x)
  { return !(zero_in(y) && zero_in(x)); }
  template<class I> static bool continuous(I const&, I const& y, I const& x)
  { return !(x.lower() < 0 && y.lower() < 0 && y.upper() >= 0); }
  template<class I> static bool jumps(I const&, I const& y, I const& x)
  { return x.lower() < 0 && y.lower() == 0; }
};

// Not an extension of a point function (5.7.1).
struct no_point_function: continuous_everywhere
{
  using always_defined = std::false_type;
  template<class Y, class... X>
  static constexpr bool defined(Y const&, X const&...) { return false; }
};

// Step functions: f is continuous on x alone if y is one number.
struct steps_at_zero: continuous_everywhere
{
  using always_continuous = std::false_type;
  template<class I> static bool continuous(I const& y, I const&) { return singleton(y); }
  template<class I> static bool jumps(I const& y, I const&) { return y.lower() == 0; }
};

struct steps_at_integers: steps_at_zero
{
  template<class I> static bool jumps(I const& y, I const& x) { return in(y.lower(), x); }
};

struct steps_at_nonzero_integers: steps_at_integers
{
  template<class I> static bool jumps(I const& y, I const& x)
  { return y.lower() != 0 && steps_at_integers::jumps(y, x); }
};

struct steps_at_half_integers: steps_at_zero
{
  template<class I> static bool jumps(I const& y, I const& x)
  { return y.lower() - x.lower() == 0.5 || x.upper() - y.lower() == 0.5; }
};

/*
 * Range policies: whether bounded inputs always give a bounded result.
 */

struct stays_bounded { using always_bounded = std::true_type ; };
struct may_overflow  { using always_bounded = std::false_type; };

/*
 * The decoration of 5.2 for y = f(x), and the strongest one the policies promise for any x
 */

namespace detail {

inline bool none_empty() { return true; }
template<class T, class Policies, class... X>
bool none_empty(interval<T, Policies> const& x, X const&... y)
{
  return !numeric::empty(x) && none_empty(y...);
}

inline bool all_bounded() { return true; }
template<class T, class Policies, class... X>
bool all_bounded(interval<T, Policies> const& x, X const&... y)
{
  return is_bounded(x) && all_bounded(y...);
}

template<class Domain, class Y, class... X>
decoration local_decoration(Y const& y, X const&... x)
{
  if (!none_empty(x...) || !Domain::defined(y, x...)) return decoration::trv;
  if (!Domain::continuous(y, x...)) return decoration::def;
  if (!all_bounded(y, x...) || Domain::jumps(y, x...)) return decoration::dac;
  return decoration::com;
}

template<class Domain, class Range> using static_bound =
  mp11::mp_if<typename Domain::always_defined,
              mp11::mp_if<typename Domain::always_continuous,
                          mp11::mp_if<typename Range::always_bounded, com_dec_t, dac_dec_t>,
                          def_dec_t>,
              trv_dec_t>;

} // namespace detail

/*
 * decorate: runs an existing function, decorates the result, then applies the min-rule (5.6)
 */

template<class T, class Policies, class Domain, class Range, class... B>
using result = dec_interval<T, Policies,
                            weakest<detail::static_bound<Domain, Range>, B...> >;

template<class Domain, class Range = may_overflow, class T, class Policies, class... B>
result<T, Policies, Domain, Range, B...>
decorate(detail::bare_function<interval<T, Policies>, B...> f,
         dec_interval<T, Policies, B> const&... x)
{
  using bound = typename result<T, Policies, Domain, Range, B...>::bound;
  interval<T, Policies> const y = f(detail::access::bare(x)...);
  decoration const d = (std::min)({detail::local_decoration<Domain>(y, detail::access::bare(x)...),
                                   detail::access::dec(x)...});
  unsigned reason = 0; // only NaI has one
  for (unsigned r : {0u, detail::access::reason(x)...})
  {
    reason |= r;
  }
  return detail::access::make<bound>(
    d == decoration::ill ? interval<T, Policies>::empty() : y, d, reason);
}

/*
 * The existing operations, decorated
 */

// name(x) calls the existing function f on the bare interval.
#define BOOST_NUMERIC_INTERVAL_new_func(name, f, Domain, Range)                \
  template<class T, class Policies, class B>                                   \
  result<T, Policies, Domain, Range, B>                                        \
  name(dec_interval<T, Policies, B> const& x)                                  \
  {                                                                            \
    return decorate<Domain, Range>(f, x);                                      \
  }
BOOST_NUMERIC_INTERVAL_new_func(operator-, numeric::operator-, continuous_everywhere, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(abs, numeric::abs, continuous_everywhere, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(square, numeric::square, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(sqrt, numeric::sqrt, nonnegative, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(multiplicative_inverse, interval_lib::multiplicative_inverse,
                                nonzero_divisor, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(sign, numeric::sign, steps_at_zero, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(floor, numeric::floor, steps_at_integers, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(ceil, numeric::ceil, steps_at_integers, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(trunc, numeric::trunc, steps_at_nonzero_integers, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(round_ties_to_even, numeric::round_ties_to_even,
                                steps_at_half_integers, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(round_ties_to_away, numeric::round_ties_to_away,
                                steps_at_half_integers, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(exp, numeric::exp, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(exp2, numeric::exp2, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(exp10, numeric::exp10, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(log, numeric::log, positive, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(log2, numeric::log2, positive, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(log10, numeric::log10, positive, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(sin, numeric::sin, continuous_everywhere, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(cos, numeric::cos, continuous_everywhere, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(tan, numeric::tan, no_poles, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(asin, numeric::asin, within_one, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(acos, numeric::acos, within_one, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(atan, numeric::atan, continuous_everywhere, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(sinh, numeric::sinh, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(cosh, numeric::cosh, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(tanh, numeric::tanh, continuous_everywhere, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(asinh, numeric::asinh, continuous_everywhere, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(acosh, numeric::acosh, at_least_one, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(atanh, numeric::atanh, no_poles, may_overflow)
#undef BOOST_NUMERIC_INTERVAL_new_func

#define BOOST_NUMERIC_INTERVAL_new_func(name, f, Domain, Range)                \
  template<class T, class Policies, class B, class C>                          \
  result<T, Policies, Domain, Range, B, C>                                     \
  name(dec_interval<T, Policies, B> const& x, dec_interval<T, Policies, C> const& y) \
  {                                                                            \
    return decorate<Domain, Range>(f, x, y);                                   \
  }
BOOST_NUMERIC_INTERVAL_new_func(operator+, numeric::operator+, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(operator-, numeric::operator-, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(operator*, numeric::operator*, continuous_everywhere, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(operator/, numeric::operator/, nonzero_divisor, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(pow, numeric::pow, power_domain, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(atan2, numeric::atan2, angle_domain, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func(intersect, numeric::intersect, no_point_function, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(hull, numeric::hull, no_point_function, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(cancel_minus, numeric::cancel_minus, no_point_function, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func(cancel_plus, numeric::cancel_plus, no_point_function, may_overflow)
BOOST_NUMERIC_INTERVAL_new_func((min), numeric::min, continuous_everywhere, stays_bounded)
BOOST_NUMERIC_INTERVAL_new_func((max), numeric::max, continuous_everywhere, stays_bounded)
#undef BOOST_NUMERIC_INTERVAL_new_func

template<class T, class Policies, class B, class C, class D>
result<T, Policies, continuous_everywhere, may_overflow, B, C, D>
fma(dec_interval<T, Policies, B> const& x, dec_interval<T, Policies, C> const& y,
    dec_interval<T, Policies, D> const& z)
{
  return decorate<continuous_everywhere, may_overflow>(numeric::fma, x, y, z);
}

namespace detail {

// y is a whole number; x^0 is 1, also for x = [0, 0] (Table 4.1).
template<class T, class Policies, class B, class U>
result<T, Policies, nonzero_divisor, may_overflow, B>
whole_power(dec_interval<T, Policies, B> const& x, U const& y)
{
  using I = interval<T, Policies>;
  using bound = typename result<T, Policies, nonzero_divisor, may_overflow, B>::bound;
  I const& b = access::bare(x);
  I const z = y == 0 && !numeric::empty(b) ? I(static_cast<T>(1)) : numeric::pow(b, y);
  decoration const d = y < 0 ? local_decoration<nonzero_divisor>(z, b)
                             : local_decoration<continuous_everywhere>(z, b);
  return access::make<bound>(z, (std::min)(d, access::dec(x)), access::reason(x));
}

} // namespace detail

template<class T, class Policies, class B>
result<T, Policies, nonzero_divisor, may_overflow, B> pow(dec_interval<T, Policies, B> const& x, int p)
{
  return detail::whole_power(x, p);
}

// Any other y is the interval [y, y]: NaI if y is infinite or NaN.
template<class T, class Policies, class B, class U, interval_lib::detail::enable_if_real<T, U> = 0>
dec_interval<T, Policies> pow(dec_interval<T, Policies, B> const& x, U const& y)
{
  if (interval_lib::detail::is_whole_number(y)) return detail::whole_power(x, y);
  return pow(x, nums_to_interval<interval<T, Policies> >(y, y));
}

// numeric::hull(T, T), std::min and std::max take any type; these overloads outrank them.
template<class T, class Policies, class B>
auto hull(dec_interval<T, Policies, B> const& x,
          dec_interval<T, Policies, B> const& y)
  -> decltype(decorations::hull<T, Policies, B, B>(x, y))
{
  return decorations::hull<T, Policies, B, B>(x, y);
}

template<class T, class Policies, class B>
auto (min)(dec_interval<T, Policies, B> const& x,
           dec_interval<T, Policies, B> const& y)
  -> decltype(decorations::min<T, Policies, B, B>(x, y))
{
  return decorations::min<T, Policies, B, B>(x, y);
}

template<class T, class Policies, class B>
auto (max)(dec_interval<T, Policies, B> const& x,
           dec_interval<T, Policies, B> const& y)
  -> decltype(decorations::max<T, Policies, B, B>(x, y))
{
  return decorations::max<T, Policies, B, B>(x, y);
}

} // namespace decorations
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_EXT_DECORATED_OPS_HPP

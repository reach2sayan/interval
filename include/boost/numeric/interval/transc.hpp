/* Boost interval/transc.hpp template implementation file
 *
 * Copyright 2000 Jens Maurer
 * Copyright 2002 Hervé Brönnimann, Guillaume Melquiond, Sylvain Pion
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_TRANSC_HPP
#define BOOST_NUMERIC_INTERVAL_TRANSC_HPP

#include <boost/config.hpp>
#include <boost/numeric/interval/detail/interval_prototype.hpp>
#include <boost/numeric/interval/detail/bugs.hpp>
#include <boost/numeric/interval/detail/test_input.hpp>
#include <boost/numeric/interval/rounding.hpp>
#include <boost/numeric/interval/rounded_transc.hpp>
#include <boost/numeric/interval/constants.hpp>
#include <boost/numeric/interval/arith.hpp>
#include <boost/numeric/interval/arith2.hpp>
#include <algorithm>

namespace boost {
namespace numeric {

// BOOST_NUMERIC_INTERVAL_begin for a function that uses rnd only for elementary functions.
#define BOOST_NUMERIC_INTERVAL_begin_libm(invalid)                             \
  using I = interval<T, Policies>;                                             \
  if (invalid) return I::empty();                                              \
  interval_lib::detail::libm_scope_t<typename Policies::rounding> rnd;

// The nondecreasing functions that are defined everywhere.
# define BOOST_NUMERIC_INTERVAL_new_func(f)                                    \
    template<class T, class Policies> inline                                   \
    interval<T, Policies> f(const interval<T, Policies>& x)                    \
    {                                                                          \
      BOOST_NUMERIC_INTERVAL_begin_libm(interval_lib::detail::test_input(x))   \
      return I(rnd.f##_down(x.lower()), rnd.f##_up(x.upper()), true);          \
    }
  BOOST_NUMERIC_INTERVAL_new_func(exp)
  BOOST_NUMERIC_INTERVAL_new_func(exp2)
  BOOST_NUMERIC_INTERVAL_new_func(exp10)
  BOOST_NUMERIC_INTERVAL_new_func(atan)
  BOOST_NUMERIC_INTERVAL_new_func(sinh)
  BOOST_NUMERIC_INTERVAL_new_func(tanh)
  BOOST_NUMERIC_INTERVAL_new_func(asinh)
# undef BOOST_NUMERIC_INTERVAL_new_func

# define BOOST_NUMERIC_INTERVAL_new_func(f)                                    \
    template<class T, class Policies> inline                                   \
    interval<T, Policies> f(const interval<T, Policies>& x)                    \
    {                                                                          \
      BOOST_NUMERIC_INTERVAL_begin_libm(interval_lib::detail::test_input(x)    \
        || !interval_lib::user::is_pos(x.upper()))                             \
      using checking = typename Policies::checking;                            \
      T l = !interval_lib::user::is_pos(x.lower())                             \
                 ? checking::neg_inf() : rnd.f##_down(x.lower());              \
      return I(l, rnd.f##_up(x.upper()), true);                                \
    }
  BOOST_NUMERIC_INTERVAL_new_func(log)
  BOOST_NUMERIC_INTERVAL_new_func(log2)
  BOOST_NUMERIC_INTERVAL_new_func(log10)
# undef BOOST_NUMERIC_INTERVAL_new_func

template<class T, class Policies> inline
interval<T, Policies> cos(const interval<T, Policies>& x)
{
  if (interval_lib::detail::test_input(x))
    return interval<T, Policies>::empty();
  typename Policies::rounding rnd;
  typedef interval<T, Policies> I;
  typedef typename interval_lib::unprotect<I>::type R;

  // get lower bound within [0, pi]
  const R pi2 = interval_lib::pi_twice<R>();
  R tmp = fmod((const R&)x, pi2);
  if (width(tmp) >= pi2.lower())
    return I(static_cast<T>(-1), static_cast<T>(1), true); // we are covering a full period
  bool negate = false; // cos(x) = -cos(x - pi)
  while (tmp.lower() >= interval_lib::constants::pi_upper<T>()) {
    tmp -= interval_lib::pi<R>();
    negate = !negate;
  }
  T l = tmp.lower();
  T u = tmp.upper();

  BOOST_USING_STD_MIN();
  if (u > pi2.lower())
    return I(static_cast<T>(-1), static_cast<T>(1), true);
  // separate into monotone subintervals
  const bool decreasing = u <= interval_lib::constants::pi_lower<T>();
  const T nearest_peak = decreasing ? l
    : min BOOST_PREVENT_MACRO_SUBSTITUTION(rnd.sub_down(pi2.lower(), u), l);
  interval_lib::detail::libm_scope_t<typename R::traits_type::rounding> libm;
  const I r(decreasing ? libm.cos_down(u) : static_cast<T>(-1), libm.cos_up(nearest_peak), true);
  return negate ? -r : r;
}

template<class T, class Policies> inline
interval<T, Policies> sin(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin(interval_lib::detail::test_input(x))
  typedef typename interval_lib::unprotect<I>::type R;
  return cos((const R&)x - interval_lib::pi_half<R>());
}

template<class T, class Policies> inline
interval<T, Policies> tan(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin(interval_lib::detail::test_input(x))
  typedef typename interval_lib::unprotect<I>::type R;

  // get lower bound within [-pi/2, pi/2]
  const R pi = interval_lib::pi<R>();
  R tmp = fmod((const R&)x, pi);
  const T pi_half_d = interval_lib::constants::pi_half_lower<T>();
  if (tmp.lower() >= pi_half_d)
    tmp -= pi;
  if (tmp.lower() <= -pi_half_d || tmp.upper() >= pi_half_d)
    return I::whole();
  interval_lib::detail::libm_scope_t<typename R::traits_type::rounding> libm;
  return I(libm.tan_down(tmp.lower()), libm.tan_up(tmp.upper()), true);
}

template<class T, class Policies> inline
interval<T, Policies> asin(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin_libm(interval_lib::detail::test_input(x)
    || x.upper() < static_cast<T>(-1) || x.lower() > static_cast<T>(1))
  T l = (x.lower() <= static_cast<T>(-1))
             ? -interval_lib::constants::pi_half_upper<T>()
             : rnd.asin_down(x.lower());
  T u = (x.upper() >= static_cast<T>(1) )
             ?  interval_lib::constants::pi_half_upper<T>()
             : rnd.asin_up  (x.upper());
  return I(l, u, true);
}

template<class T, class Policies> inline
interval<T, Policies> acos(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin_libm(interval_lib::detail::test_input(x)
    || x.upper() < static_cast<T>(-1) || x.lower() > static_cast<T>(1))
  T l = (x.upper() >= static_cast<T>(1) )
          ? static_cast<T>(0)
          : rnd.acos_down(x.upper());
  T u = (x.lower() <= static_cast<T>(-1))
          ? interval_lib::constants::pi_upper<T>()
          : rnd.acos_up  (x.lower());
  return I(l, u, true);
}

template<class T, class Policies> inline
interval<T, Policies> cosh(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin_libm(interval_lib::detail::test_input(x))
  if (interval_lib::user::is_neg(x.upper()))
    return I(rnd.cosh_down(x.upper()), rnd.cosh_up(x.lower()), true);
  else if (!interval_lib::user::is_neg(x.lower()))
    return I(rnd.cosh_down(x.lower()), rnd.cosh_up(x.upper()), true);
  else
    return I(static_cast<T>(1), rnd.cosh_up(-x.lower() > x.upper() ? x.lower() : x.upper()), true);
}

template<class T, class Policies> inline
interval<T, Policies> acosh(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin_libm(interval_lib::detail::test_input(x) || x.upper() < static_cast<T>(1))
  T l = x.lower() <= static_cast<T>(1) ? static_cast<T>(0) : rnd.acosh_down(x.lower());
  return I(l, rnd.acosh_up(x.upper()), true);
}

template<class T, class Policies> inline
interval<T, Policies> atanh(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin_libm(interval_lib::detail::test_input(x)
    || x.upper() < static_cast<T>(-1) || x.lower() > static_cast<T>(1))
  typedef typename Policies::checking checking;
  T l = (x.lower() <= static_cast<T>(-1))
             ? checking::neg_inf() : rnd.atanh_down(x.lower());
  T u = (x.upper() >= static_cast<T>(1) )
             ? checking::pos_inf() : rnd.atanh_up  (x.upper());
  return I(l, u, true);
}

// x^y is defined for x > 0, and for x = 0 if y > 0.
template<class T, class Policies> inline
interval<T, Policies> pow(const interval<T, Policies>& x, const interval<T, Policies>& y)
{
  using interval_lib::user::is_neg;
  using interval_lib::user::is_pos;
  BOOST_USING_STD_MIN();
  BOOST_USING_STD_MAX();
  BOOST_NUMERIC_INTERVAL_begin_libm(interval_lib::detail::test_input(x, y) || is_neg(x.upper()))
  const T zero(0), one(1);
  const T& yl = y.lower();
  const T& yu = y.upper();
  const T& xu = x.upper();
  if (!is_pos(xu)) return is_pos(yu) ? I(zero, zero, true) : I::empty();
  const T xl = is_pos(x.lower()) ? x.lower() : zero;

  // monotonic in x on each side of y = 0, and in y on each side of x = 1
  if (is_neg(yl) && is_pos(yu))
    return I(min BOOST_PREVENT_MACRO_SUBSTITUTION(rnd.pow_down(xl, yu), rnd.pow_down(xu, yl)),
             max BOOST_PREVENT_MACRO_SUBSTITUTION(rnd.pow_up(xl, yl), rnd.pow_up(xu, yu)), true);
  return is_neg(yl) ? I(rnd.pow_down(xu, xu < one ? yu : yl), rnd.pow_up(xl, xl < one ? yl : yu), true)
                    : I(rnd.pow_down(xl, xl < one ? yu : yl), rnd.pow_up(xu, xu < one ? yl : yu), true);
}

// The angle of the points (x, y) in [-pi, pi]; (0, 0) has none.
template<class T, class Policies> inline
interval<T, Policies> atan2(const interval<T, Policies>& y, const interval<T, Policies>& x)
{
  using I = interval<T, Policies>;
  using interval_lib::user::is_neg;
  using interval_lib::user::is_pos;
  if (interval_lib::detail::test_input(y, x)) return I::empty();
  const T& xl = x.lower();
  const T& xu = x.upper();
  const T& yu = y.upper();
  const bool xn = is_neg(xl), xp = is_pos(xu), yn = is_neg(y.lower()), yp = is_pos(yu);
  if (!(xn || xp || yn || yp)) return I::empty();
  if (yn && (is_neg(yu) || (!yp && !xn))) return -atan2(-y, x);

  BOOST_USING_STD_MIN();
  BOOST_USING_STD_MAX();
  const T zero(0);
  const T yl = yn || is_pos(y.lower()) ? y.lower() : zero; // not -0
  interval_lib::detail::libm_scope_t<typename Policies::rounding> rnd;
  // the largest angle; it is pi if y contains 0 and x a negative number
  const T u = min BOOST_PREVENT_MACRO_SUBSTITUTION(rnd.atan2_up(!xn ? yu : yn ? zero : yl, xl),
                                                   interval_lib::constants::pi_upper<T>());
  if (yn) return I(xn ? static_cast<T>(-u) : rnd.atan2_down(yl, xl), u, true);
  if (yp) return I(rnd.atan2_down(xp ? yl : yu, xu), u, true);
  const T l = xp ? zero : max BOOST_PREVENT_MACRO_SUBSTITUTION(rnd.atan2_down(zero, xl),
                                                               interval_lib::constants::pi_lower<T>());
  return I(l, xn ? u : zero, true);
}

#undef BOOST_NUMERIC_INTERVAL_begin_libm

} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_TRANSC_HPP

/* Boost interval/rounded_transc.hpp template implementation file
 *
 * Copyright 2002-2003 Hervé Brönnimann, Guillaume Melquiond, Sylvain Pion
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_ROUNDED_TRANSC_HPP
#define BOOST_NUMERIC_INTERVAL_ROUNDED_TRANSC_HPP

#include <boost/numeric/interval/rounding.hpp>
#include <boost/numeric/interval/detail/bugs.hpp>
#include <boost/numeric/interval/rounded_arith.hpp>
#include <type_traits>
#include <limits>
#include <boost/config/no_tr1/cmath.hpp>

namespace boost {
namespace numeric {
namespace interval_lib {
namespace detail {

// std has no exp10, and no exp2 in C++03.
template<class T> inline T exp2(const T& x)
{ BOOST_NUMERIC_INTERVAL_using_math(pow); return pow(static_cast<T>(2), x); }
template<class T> inline T exp10(const T& x)
{ BOOST_NUMERIC_INTERVAL_using_math(pow); return pow(static_cast<T>(10), x); }

#ifdef __MINGW32__
// Its powl(10, x) is wrong by up to 9000 ulp, so 10^x = 2^n * 10^r with a small r.
inline long double exp10(const long double& x)
{
  if (!(x > -5000 && x < 5000)) return std::pow(10.L, x);
  const long double n = std::floor(x * 3.32192809488736234787L + 0.5L);
  // log10(2) in two parts; n times the first is exact
  const long double r = (x - n * (2647887844335.L / 8796093022208.L))
    - n * 2.836339455104496443748478e-14L;
  return std::ldexp(std::exp(r * 2.30258509299404568402L), static_cast<int>(n));
}
#endif

} // namespace detail

# define BOOST_NUMERIC_INTERVAL_using_pow(f) using detail::f

template<class T, class Rounding>
struct rounded_transc_exact: Rounding
{
# define BOOST_NUMERIC_INTERVAL_new_func(f) \
    T f##_down(const T& x) { BOOST_NUMERIC_INTERVAL_using_math(f); return f(x); } \
    T f##_up  (const T& x) { BOOST_NUMERIC_INTERVAL_using_math(f); return f(x); }
  BOOST_NUMERIC_INTERVAL_new_func(exp)
  BOOST_NUMERIC_INTERVAL_new_func(log)
  BOOST_NUMERIC_INTERVAL_new_func(sin)
  BOOST_NUMERIC_INTERVAL_new_func(cos)
  BOOST_NUMERIC_INTERVAL_new_func(tan)
  BOOST_NUMERIC_INTERVAL_new_func(asin)
  BOOST_NUMERIC_INTERVAL_new_func(acos)
  BOOST_NUMERIC_INTERVAL_new_func(atan)
  BOOST_NUMERIC_INTERVAL_new_func(sinh)
  BOOST_NUMERIC_INTERVAL_new_func(cosh)
  BOOST_NUMERIC_INTERVAL_new_func(tanh)
  BOOST_NUMERIC_INTERVAL_new_func(log10)
# undef BOOST_NUMERIC_INTERVAL_new_func
# define BOOST_NUMERIC_INTERVAL_new_func(f)                                    \
    T f##_down(const T& x) { BOOST_NUMERIC_INTERVAL_using_pow(f); return f(x); } \
    T f##_up  (const T& x) { BOOST_NUMERIC_INTERVAL_using_pow(f); return f(x); }
  BOOST_NUMERIC_INTERVAL_new_func(exp2)
  BOOST_NUMERIC_INTERVAL_new_func(exp10)
# undef BOOST_NUMERIC_INTERVAL_new_func
# define BOOST_NUMERIC_INTERVAL_new_func(f) \
    T f##_down(const T& x) { BOOST_NUMERIC_INTERVAL_using_ahyp(f); return f(x); } \
    T f##_up  (const T& x) { BOOST_NUMERIC_INTERVAL_using_ahyp(f); return f(x); }
  BOOST_NUMERIC_INTERVAL_new_func(log2)
  BOOST_NUMERIC_INTERVAL_new_func(asinh)
  BOOST_NUMERIC_INTERVAL_new_func(acosh)
  BOOST_NUMERIC_INTERVAL_new_func(atanh)
# undef BOOST_NUMERIC_INTERVAL_new_func
# define BOOST_NUMERIC_INTERVAL_new_func(f)                                    \
    T f##_down(const T& x, const T& y) { BOOST_NUMERIC_INTERVAL_using_math(f); return f(x, y); } \
    T f##_up  (const T& x, const T& y) { BOOST_NUMERIC_INTERVAL_using_math(f); return f(x, y); }
  BOOST_NUMERIC_INTERVAL_new_func(pow)
  BOOST_NUMERIC_INTERVAL_new_func(atan2)
# undef BOOST_NUMERIC_INTERVAL_new_func
};
  
namespace detail {

// The error allowed to libm in round-to-nearest: 4 ulp. No libm promises to follow
// the rounding mode, so for the built-in types the result is widened instead.
template<class T> inline T libm_margin(const T& y)
{
  using limits = std::numeric_limits<T>;
  // double-double has 106 digits, but its epsilon() is the smallest number
  const T eps = limits::digits == 106 ?
    static_cast<T>(std::numeric_limits<double>::epsilon()) *
    static_cast<T>(std::numeric_limits<double>::epsilon()) : limits::epsilon();
  return (y < 0 ? -y : y) * (5 * eps) + 5 * limits::denorm_min();
}

// y = f(x) is exact at the given x and f never goes below lo or above hi.
template<class T> inline
T libm_down(const T& x, T y, double exact, double lo, std::true_type)
{
  if (x == static_cast<T>(exact)) return y;
  const T largest = (std::numeric_limits<T>::max)();
  if (y > largest) y = largest;
  y -= libm_margin(y);
  return y < static_cast<T>(lo) ? static_cast<T>(lo) : y;
}

template<class T> inline
T libm_up(const T& x, T y, double exact, double hi, std::true_type)
{
  if (x == static_cast<T>(exact)) return y;
  const T largest = (std::numeric_limits<T>::max)();
  if (y < -largest) y = -largest;
  y += libm_margin(y);
  return y > static_cast<T>(hi) ? static_cast<T>(hi) : y;
}

// The error of some powl grows with the exponent e of the result. Measured: 0.6 |e| ulp
// with MinGW, |e| / 1200 ulp with the 128-bit format of glibc.
template<class T> inline T pow_slack(const T&) { return 0; }
inline long double pow_slack(const long double& r)
{
  using limits = std::numeric_limits<long double>;
#ifdef __MINGW32__
  const long double ulps = 5;
#else
  const long double ulps = limits::digits == 113 ? 5 / 512.L : 0;
#endif
  return r > 0 && ulps > 0 ? r * (std::fabs(std::logb(r)) * ulps * limits::epsilon()) : 0;
}

// r = x^y with x >= 0; x^y is on the same side of 1 everywhere near (x, y).
template<class T> inline
T pow_down(const T& x, const T& y, T r, std::true_type)
{
  const T largest = (std::numeric_limits<T>::max)();
  const bool exact = x == 1 || y == 0;
  if (y == 1) return x;
  if (r > largest) r = largest;
  if (!exact) r -= pow_slack(r);
  return libm_down(static_cast<T>(exact), r, 1, (x > 1) == (y > 0) ? 1 : 0, std::true_type());
}

template<class T> inline
T pow_up(const T& x, const T& y, T r, std::true_type)
{
  const bool exact = x == 1 || y == 0;
  if (y == 1) return x;
  if (!exact && r <= (std::numeric_limits<T>::max)()) r += pow_slack(r);
  return libm_up(static_cast<T>(exact), r, 1, (x > 1) == (y > 0) ? HUGE_VAL : 1, std::true_type());
}

// r = atan2(y, x), which is 0 on the positive x axis and has the sign of y elsewhere.
template<class T> inline
T atan2_down(const T& y, const T& x, const T& r, std::true_type)
{ return libm_down(static_cast<T>(y == 0 && x > 0), r, 1, y < 0 ? -HUGE_VAL : 0, std::true_type()); }
template<class T> inline
T atan2_up(const T& y, const T& x, const T& r, std::true_type)
{ return libm_up(static_cast<T>(y == 0 && x > 0), r, 1, y < 0 ? 0 : HUGE_VAL, std::true_type()); }

// The functions of other types follow the rounding mode.
template<class T> inline T pow_down(const T&, const T&, const T& r, std::false_type) { return r; }
template<class T> inline T pow_up(const T&, const T&, const T& r, std::false_type) { return r; }
template<class T> inline T atan2_down(const T&, const T&, const T& r, std::false_type) { return r; }
template<class T> inline T atan2_up(const T&, const T&, const T& r, std::false_type) { return r; }
template<class T> inline
T libm_down(const T&, const T& y, double, double, std::false_type) { return y; }
template<class T> inline
T libm_up(const T&, const T& y, double, double, std::false_type) { return y; }

} // namespace detail

template<class T, class Rounding>
struct rounded_transc_std: Rounding
{
  using uses_libm = detail::is_builtin_float<T>;

# define BOOST_NUMERIC_INTERVAL_new_func(f, using_f, exact, lo, hi) \
    T f##_down(const T& x) \
    { using_f(f); \
      if (uses_libm::value) this->to_nearest(); else this->downward(); \
      T y = this->force_rounding(f(detail::reload_operand(x))); \
      return this->force_rounding(detail::libm_down(x, y, exact, lo, uses_libm())); } \
    T f##_up  (const T& x) \
    { using_f(f); \
      if (uses_libm::value) this->to_nearest(); else this->upward(); \
      T y = this->force_rounding(f(detail::reload_operand(x))); \
      return this->force_rounding(detail::libm_up(x, y, exact, hi, uses_libm())); }
  BOOST_NUMERIC_INTERVAL_new_func(exp, BOOST_NUMERIC_INTERVAL_using_math, 0, 0, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(log, BOOST_NUMERIC_INTERVAL_using_math, 1, -HUGE_VAL, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(exp2, BOOST_NUMERIC_INTERVAL_using_pow, 0, 0, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(exp10, BOOST_NUMERIC_INTERVAL_using_pow, 0, 0, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(log2, BOOST_NUMERIC_INTERVAL_using_ahyp, 1, -HUGE_VAL, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(log10, BOOST_NUMERIC_INTERVAL_using_math, 1, -HUGE_VAL, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(sin, BOOST_NUMERIC_INTERVAL_using_math, 0, -1, 1)
  BOOST_NUMERIC_INTERVAL_new_func(cos, BOOST_NUMERIC_INTERVAL_using_math, 0, -1, 1)
  BOOST_NUMERIC_INTERVAL_new_func(tan, BOOST_NUMERIC_INTERVAL_using_math, 0, -HUGE_VAL, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(asin, BOOST_NUMERIC_INTERVAL_using_math, 0, -HUGE_VAL, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(acos, BOOST_NUMERIC_INTERVAL_using_math, 1, 0, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(atan, BOOST_NUMERIC_INTERVAL_using_math, 0, -HUGE_VAL, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(sinh, BOOST_NUMERIC_INTERVAL_using_math, 0, -HUGE_VAL, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(cosh, BOOST_NUMERIC_INTERVAL_using_math, 0, 1, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(tanh, BOOST_NUMERIC_INTERVAL_using_math, 0, -1, 1)
  BOOST_NUMERIC_INTERVAL_new_func(asinh, BOOST_NUMERIC_INTERVAL_using_ahyp, 0, -HUGE_VAL, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(acosh, BOOST_NUMERIC_INTERVAL_using_ahyp, 1, 0, HUGE_VAL)
  BOOST_NUMERIC_INTERVAL_new_func(atanh, BOOST_NUMERIC_INTERVAL_using_ahyp, 0, -HUGE_VAL, HUGE_VAL)
# undef BOOST_NUMERIC_INTERVAL_new_func

# define BOOST_NUMERIC_INTERVAL_new_func(f) \
    T f##_down(const T& x, const T& y) \
    { BOOST_NUMERIC_INTERVAL_using_math(f); \
      if (uses_libm::value) this->to_nearest(); else this->downward(); \
      T r = this->force_rounding(f(detail::reload_operand(x), detail::reload_operand(y))); \
      return this->force_rounding(detail::f##_down(x, y, r, uses_libm())); } \
    T f##_up  (const T& x, const T& y) \
    { BOOST_NUMERIC_INTERVAL_using_math(f); \
      if (uses_libm::value) this->to_nearest(); else this->upward(); \
      T r = this->force_rounding(f(detail::reload_operand(x), detail::reload_operand(y))); \
      return this->force_rounding(detail::f##_up(x, y, r, uses_libm())); }
  BOOST_NUMERIC_INTERVAL_new_func(pow)
  BOOST_NUMERIC_INTERVAL_new_func(atan2)
# undef BOOST_NUMERIC_INTERVAL_new_func
};

// The same bounds, but rounded_arith_opp needs the mode to be upward again afterwards.
template<class T, class Rounding>
struct rounded_transc_opp: rounded_transc_std<T, Rounding>
{
  using base = rounded_transc_std<T, Rounding>;

# define BOOST_NUMERIC_INTERVAL_new_func(f) \
    T f##_down(const T& x) { T y = base::f##_down(x); this->upward(); return y; } \
    T f##_up  (const T& x) { T y = base::f##_up(x); this->upward(); return y; }
  BOOST_NUMERIC_INTERVAL_new_func(exp)
  BOOST_NUMERIC_INTERVAL_new_func(exp2)
  BOOST_NUMERIC_INTERVAL_new_func(exp10)
  BOOST_NUMERIC_INTERVAL_new_func(log)
  BOOST_NUMERIC_INTERVAL_new_func(log2)
  BOOST_NUMERIC_INTERVAL_new_func(log10)
  BOOST_NUMERIC_INTERVAL_new_func(sin)
  BOOST_NUMERIC_INTERVAL_new_func(cos)
  BOOST_NUMERIC_INTERVAL_new_func(tan)
  BOOST_NUMERIC_INTERVAL_new_func(asin)
  BOOST_NUMERIC_INTERVAL_new_func(acos)
  BOOST_NUMERIC_INTERVAL_new_func(atan)
  BOOST_NUMERIC_INTERVAL_new_func(sinh)
  BOOST_NUMERIC_INTERVAL_new_func(cosh)
  BOOST_NUMERIC_INTERVAL_new_func(tanh)
  BOOST_NUMERIC_INTERVAL_new_func(asinh)
  BOOST_NUMERIC_INTERVAL_new_func(acosh)
  BOOST_NUMERIC_INTERVAL_new_func(atanh)
# undef BOOST_NUMERIC_INTERVAL_new_func
# define BOOST_NUMERIC_INTERVAL_new_func(f) \
    T f##_down(const T& x, const T& y) { T r = base::f##_down(x, y); this->upward(); return r; } \
    T f##_up  (const T& x, const T& y) { T r = base::f##_up(x, y); this->upward(); return r; }
  BOOST_NUMERIC_INTERVAL_new_func(pow)
  BOOST_NUMERIC_INTERVAL_new_func(atan2)
# undef BOOST_NUMERIC_INTERVAL_new_func
};

# undef BOOST_NUMERIC_INTERVAL_using_pow

namespace detail {

// Round to nearest is set once, by init(), and not again for each bound.
template<class Rounding> struct libm_mode: Rounding
{
  void init() { Rounding::to_nearest(); }
  static void to_nearest() {}
};

// For a scope inside rounded_arith_opp, which expects upward afterwards.
template<class Rounding> struct libm_unprotected: Rounding
{
  libm_unprotected() { this->init(); }
  ~libm_unprotected() { this->upward(); }
};

// Matches Rounding exactly; a pointer would also match a policy derived from it.
template<class Rounding> struct exactly {};

template<class T, class Rounding, class Fast> using if_builtin =
  typename std::conditional<is_builtin_float<T>::value, Fast, Rounding>::type;
template<class T, class Rounding> using libm_bounds = rounded_transc_std<T, libm_mode<Rounding> >;

// Declared only. Any other policy is used as it is: it may have its own functions.
template<class Rounding>
Rounding libm_scope(exactly<Rounding>);
template<class T, class R, class Rounding = save_state<rounded_transc_std<T, R> > >
if_builtin<T, Rounding, save_state<libm_bounds<T, R> > >
libm_scope(exactly<save_state<rounded_transc_std<T, R> > >);
template<class T, class R, class Rounding = save_state<rounded_transc_opp<T, R> > >
if_builtin<T, Rounding, save_state<libm_bounds<T, R> > >
libm_scope(exactly<save_state<rounded_transc_opp<T, R> > >);
template<class T, class R, class Rounding = save_state_unprotected<rounded_transc_opp<T, R> > >
if_builtin<T, Rounding, libm_unprotected<libm_bounds<T, R> > >
libm_scope(exactly<save_state_unprotected<rounded_transc_opp<T, R> > >);

// The rounding object for calls to the elementary functions only.
template<class Rounding> using libm_scope_t = decltype(detail::libm_scope(exactly<Rounding>()));

} // namespace detail

} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_ROUNDED_TRANSC_HPP

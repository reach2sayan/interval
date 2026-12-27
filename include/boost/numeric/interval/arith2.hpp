/* Boost interval/arith2.hpp template implementation file
 *
 * This header provides some auxiliary arithmetic
 * functions: fmod, sqrt, square, pov, inverse, sign,
 * rounding to an integer, fma, cancellative subtraction
 * and addition, and a multi-interval division.
 *
 * Copyright 2002-2003 Hervé Brönnimann, Guillaume Melquiond, Sylvain Pion
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_ARITH2_HPP
#define BOOST_NUMERIC_INTERVAL_ARITH2_HPP

#include <boost/config.hpp>
#include <boost/numeric/interval/detail/interval_prototype.hpp>
#include <boost/numeric/interval/detail/test_input.hpp>
#include <boost/numeric/interval/detail/bugs.hpp>
#include <boost/numeric/interval/detail/division.hpp>
#include <boost/numeric/interval/arith.hpp>
#include <boost/numeric/interval/policies.hpp>
#include <boost/limits.hpp>
#include <type_traits>
#include <algorithm>
#include <cassert>
#include <boost/config/no_tr1/cmath.hpp>

namespace boost {
namespace numeric {

template<class T, class Policies> inline
interval<T, Policies> fmod(const interval<T, Policies>& x,
                           const interval<T, Policies>& y)
{
  if (interval_lib::detail::test_input(x, y))
    return interval<T, Policies>::empty();
  typename Policies::rounding rnd;
  typedef typename interval_lib::unprotect<interval<T, Policies> >::type I;
  T const &yb = interval_lib::user::is_neg(x.lower()) ? y.lower() : y.upper();
  T n = rnd.int_down(rnd.div_down(x.lower(), yb));
  return (const I&)x - n * (const I&)y;
}

template<class T, class Policies> inline
interval<T, Policies> fmod(const interval<T, Policies>& x, const T& y)
{
  if (interval_lib::detail::test_input(x, y))
    return interval<T, Policies>::empty();
  typename Policies::rounding rnd;
  typedef typename interval_lib::unprotect<interval<T, Policies> >::type I;
  T n = rnd.int_down(rnd.div_down(x.lower(), y));
  return (const I&)x - n * I(y);
}

template<class T, class Policies> inline
interval<T, Policies> fmod(const T& x, const interval<T, Policies>& y)
{
  if (interval_lib::detail::test_input(x, y))
    return interval<T, Policies>::empty();
  typename Policies::rounding rnd;
  typedef typename interval_lib::unprotect<interval<T, Policies> >::type I;
  T const &yb = interval_lib::user::is_neg(x) ? y.lower() : y.upper();
  T n = rnd.int_down(rnd.div_down(x, yb));
  return x - n * (const I&)y;
}

namespace interval_lib {
namespace detail {

// On one bound. Every step is exact, whatever the rounding mode.
template<class Rounding, class T> inline T sign(Rounding&, const T& x)
{ return static_cast<T>(user::is_pos(x) - user::is_neg(x)); }
template<class Rounding, class T> inline T floor(Rounding& rnd, const T& x)
{ return rnd.int_down(x); }
template<class Rounding, class T> inline T ceil(Rounding& rnd, const T& x)
{ return rnd.int_up(x); }
template<class Rounding, class T> inline T trunc(Rounding& rnd, const T& x)
{ return user::is_neg(x) ? rnd.int_up(x) : rnd.int_down(x); }

template<class Rounding, class T> inline
T round_to_nearest(Rounding& rnd, const T& x, bool ties_to_even)
{
  const T one = static_cast<T>(1), two = static_cast<T>(2);
  const T a = user::is_neg(x) ? -x : x;
  const T n = rnd.int_down(a);
  if (a == n) return x;
  const T d = two * (a - n);
  const bool down = d < one || (d == one && ties_to_even && rnd.int_down(n / two) == n / two);
  return sign(rnd, x) * (down ? n : n + one);
}
template<class Rounding, class T> inline T round_ties_to_even(Rounding& rnd, const T& x)
{ return round_to_nearest(rnd, x, true); }
template<class Rounding, class T> inline T round_ties_to_away(Rounding& rnd, const T& x)
{ return round_to_nearest(rnd, x, false); }

// Stands in for the rounding policy where floor and ceil are exact, so no mode is saved.
template<class T> struct exact_int_rounding
{
  T int_down(const T& x) { BOOST_NUMERIC_INTERVAL_using_math(floor); return floor(x); }
  T int_up  (const T& x) { BOOST_NUMERIC_INTERVAL_using_math(ceil); return ceil(x); }
};
template<class T> inline T trunc(exact_int_rounding<T>&, const T& x)
{ using std::trunc; return trunc(x); }
template<class T> inline T round_ties_to_away(exact_int_rounding<T>&, const T& x)
{ using std::round; return round(x); }
// x - floor(x) is exact except in (-1, 0), where its rounding cannot change the result.
template<class T> inline T round_ties_to_even(exact_int_rounding<T>&, const T& x)
{
  using std::floor;
  const T n = floor(x), d = x - n, half = static_cast<T>(0.5);
  const bool up = (d == half) ? n - 2 * floor(n / 2) != 0 // odd
                              : d > half;
  return n + static_cast<T>(up);
}

template<class T, class Policies> struct int_rounding
  : std::conditional<has_exact_floor<T>::value, exact_int_rounding<T>,
                       typename Policies::rounding> {};

} // namespace detail
} // namespace interval_lib

# define BOOST_NUMERIC_INTERVAL_new_func(f)                                    \
    template<class T, class Policies> inline                                   \
    interval<T, Policies> f(const interval<T, Policies>& x)                    \
    {                                                                          \
      using I = interval<T, Policies>;                                         \
      if (interval_lib::detail::test_input(x)) return I::empty();              \
      typename interval_lib::detail::int_rounding<T, Policies>::type rnd;      \
      return I(interval_lib::detail::f(rnd, x.lower()),                        \
               interval_lib::detail::f(rnd, x.upper()), true);                 \
    }
  BOOST_NUMERIC_INTERVAL_new_func(sign)
  BOOST_NUMERIC_INTERVAL_new_func(floor)
  BOOST_NUMERIC_INTERVAL_new_func(ceil)
  BOOST_NUMERIC_INTERVAL_new_func(trunc)
  BOOST_NUMERIC_INTERVAL_new_func(round_ties_to_even)
  BOOST_NUMERIC_INTERVAL_new_func(round_ties_to_away)
# undef BOOST_NUMERIC_INTERVAL_new_func

// x * y + z, rounded once at each bound: the extremes of x * y are at corners, as in operator*.
template<class T, class Policies> inline
interval<T, Policies> fma(const interval<T, Policies>& x, const interval<T, Policies>& y,
                          const interval<T, Policies>& z)
{
  BOOST_USING_STD_MIN();
  BOOST_USING_STD_MAX();
  BOOST_NUMERIC_INTERVAL_begin(interval_lib::detail::test_input(x, y) ||
                               interval_lib::detail::test_input(z))
  using interval_lib::user::is_neg;
  using interval_lib::user::is_pos;
  const T& xl = x.lower();
  const T& xu = x.upper();
  const T& yl = y.lower();
  const T& yu = y.upper();
  const T& zl = z.lower();
  const T& zu = z.upper();
  const bool xn = is_neg(xl), xp = is_pos(xu), yn = is_neg(yl), yp = is_pos(yu);

  if (!(xn || xp) || !(yn || yp)) // a factor is [0, 0]
    return z;
  if (xn && xp)
    return (yn && yp) ? I(min BOOST_PREVENT_MACRO_SUBSTITUTION(rnd.fma_down(xl, yu, zl), rnd.fma_down(xu, yl, zl)),
                          max BOOST_PREVENT_MACRO_SUBSTITUTION(rnd.fma_up  (xl, yl, zu), rnd.fma_up  (xu, yu, zu)), true) // M * M
         : yn         ? I(rnd.fma_down(xu, yl, zl), rnd.fma_up(xl, yl, zu), true)  // M * N
                      : I(rnd.fma_down(xl, yu, zl), rnd.fma_up(xu, yu, zu), true); // M * P
  if (xn)
    return (yn && yp) ? I(rnd.fma_down(xl, yu, zl), rnd.fma_up(xl, yl, zu), true)  // N * M
         : yn         ? I(rnd.fma_down(xu, yu, zl), rnd.fma_up(xl, yl, zu), true)  // N * N
                      : I(rnd.fma_down(xl, yu, zl), rnd.fma_up(xu, yl, zu), true); // N * P
  return   (yn && yp) ? I(rnd.fma_down(xu, yl, zl), rnd.fma_up(xu, yu, zu), true)  // P * M
         : yn         ? I(rnd.fma_down(xu, yl, zl), rnd.fma_up(xl, yu, zu), true)  // P * N
                      : I(rnd.fma_down(xl, yl, zl), rnd.fma_up(xu, yu, zu), true); // P * P
}

namespace interval_lib {
namespace detail {

// 2Sum is exact only without excess precision.
#if defined(__FLT_EVAL_METHOD__)
const bool exact_two_sum = __FLT_EVAL_METHOD__ == 0;
#elif defined(_M_X64) || defined(_M_ARM64) || defined(_M_ARM) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
const bool exact_two_sum = true;
#else
const bool exact_two_sum = false;
#endif

template<class T> inline bool is_unbounded(const T& l, const T& u)
{
  using lim = std::numeric_limits<T>;
  return lim::has_infinity && (l == -lim::infinity() || u == lim::infinity());
}

// s + e == a + b exactly, in round to nearest.
template<class Rounding, class T> inline
void two_sum(Rounding& rnd, const T& a, const T& b, T& s, T& e)
{
  const T a0 = reload_operand(a);
  s = rnd.force_rounding(a0 + b);
  const T b1 = rnd.force_rounding(s - a0);
  const T a1 = rnd.force_rounding(s - b1);
  e = rnd.force_rounding(rnd.force_rounding(a0 - a1) + rnd.force_rounding(b - b1));
}

// Whether xu - xl >= yu - yl exactly, for bounded x and y; false where it cannot tell.
template<class Rounding, class T> inline
bool not_narrower(Rounding& rnd, const T& xl, const T& xu, const T& yl, const T& yu)
{
  if (!(rnd.sub_down(xu, xl) < rnd.sub_up(yu, yl))) return true;
  if (rnd.sub_up(xu, xl) < rnd.sub_down(yu, yl)) return false;

  using lim = std::numeric_limits<T>;
  if (!(lim::is_iec559 && exact_two_sum)) return false;
  rnd.to_nearest();
  T sx, ex, sy, ey;
  two_sum(rnd, xu, -xl, sx, ex);
  two_sum(rnd, yu, -yl, sy, ey);
  bool r;
  if (sx != sy || sx != lim::infinity())
  {
    r = sx > sy || (sx == sy && ex >= ey);
  }
  else
  {
    // Both widths overflow, so xl, yl < 0 < xu, yu: compare xu - yu with xl - yl.
    two_sum(rnd, xu, -yu, sx, ex);
    two_sum(rnd, xl, -yl, sy, ey);
    r = sx > sy || (sx == sy && ex >= ey);
  }
  rnd.init();
  return r;
}

} // namespace detail
} // namespace interval_lib

// The tightest z with y + z containing x, or Entire if there is none (IEEE 1788.1, 6.7.3).
template<class T, class Policies> inline
interval<T, Policies> cancel_minus(const interval<T, Policies>& x, const interval<T, Policies>& y)
{
  using I = interval<T, Policies>;
  using interval_lib::detail::is_unbounded;
  const bool x_empty = interval_lib::detail::test_input(x);
  const bool y_empty = interval_lib::detail::test_input(y);
  if (!y_empty && is_unbounded(y.lower(), y.upper())) return I::whole();
  if (x_empty) return I::empty();
  if (y_empty || is_unbounded(x.lower(), x.upper()))  return I::whole();

  typename Policies::rounding rnd;
  return interval_lib::detail::not_narrower(rnd, x.lower(), x.upper(), y.lower(), y.upper())
    ? I(rnd.sub_down(x.lower(), y.lower()), rnd.sub_up(x.upper(), y.upper()), true)
    : I::whole();
}

template<class T, class Policies> inline
interval<T, Policies> cancel_plus(const interval<T, Policies>& x, const interval<T, Policies>& y)
{
  return cancel_minus(x, -y);
}

namespace interval_lib {

template<class T, class Policies> inline
interval<T, Policies> division_part1(const interval<T, Policies>& x,
                                     const interval<T, Policies>& y, bool& b)
{
  typedef interval<T, Policies> I;
  b = false;
  if (detail::test_input(x, y)) return I::empty();
  if (zero_in(y))
  {
    if (!user::is_zero(y.lower()))
      return (!user::is_zero(y.upper())) ? detail::div_zero_part1(x, y, b)
                                         : detail::div_negative(x, y.lower());
    else
      return (!user::is_zero(y.upper())) ? detail::div_positive(x, y.upper())
                                         : I::empty();
  }
  else return detail::div_non_zero(x, y);
}

template<class T, class Policies> inline
interval<T, Policies> division_part2(const interval<T, Policies>& x,
                                     const interval<T, Policies>& y, bool b = true)
{
  return (!b) ? interval<T, Policies>::empty() : detail::div_zero_part2(x, y);
}

template<class T, class Policies> inline
interval<T, Policies> multiplicative_inverse(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin(detail::test_input(x))
  T one = static_cast<T>(1);
  if (zero_in(x)) {
    typedef typename Policies::checking checking;
    if (!user::is_zero(x.lower()))
    {
      return (!user::is_zero(x.upper()))
           ? I::whole()
           : I(checking::neg_inf(), rnd.div_up(one, x.lower()), true);
    }
    else
    {
      return (!user::is_zero(x.upper()))
           ? I(rnd.div_down(one, x.upper()), checking::pos_inf(), true)
           : I::empty();
    }
  }
  else return I(rnd.div_down(one, x.upper()), rnd.div_up(one, x.lower()), true);
}

namespace detail {

template<class T, class Rounding> inline
T pow_dn(const T& x_, int pwr, Rounding& rnd) // x and pwr are positive
{
  T x = x_;
  T y = (pwr & 1) ? x_ : static_cast<T>(1);
  pwr >>= 1;
  while (pwr > 0) {
    x = rnd.mul_down(x, x);
    if (pwr & 1) y = rnd.mul_down(x, y);
    pwr >>= 1;
  }
  return y;
}

template<class T, class Rounding> inline
T pow_up(const T& x_, int pwr, Rounding& rnd) // x and pwr are positive
{
  T x = x_;
  T y = (pwr & 1) ? x_ : static_cast<T>(1);
  pwr >>= 1;
  while (pwr > 0) {
    x = rnd.mul_up(x, x);
    if (pwr & 1) y = rnd.mul_up(x, y);
    pwr >>= 1;
  }
  return y;
}

// An exponent that must not convert to int.
template<class T, class U> using enable_if_real = typename std::enable_if<
  std::is_floating_point<U>::value ||
  (std::is_same<T, U>::value && !std::numeric_limits<U>::is_integer), int>::type;

template<class U> bool is_whole_number(const U& y)
{
  BOOST_NUMERIC_INTERVAL_using_math(floor);
  return y - y == 0 && floor(y) == y;
}

template<class U> bool fits_int(const U& y) // 2^30 is exact in every type
{
  return is_whole_number(y) && y >= -(1 << 30) && y <= (1 << 30);
}

} // namespace detail
} // namespace interval_lib

template<class T, class Policies> inline
interval<T, Policies> pow(const interval<T, Policies>& x, int pwr)
{
  BOOST_USING_STD_MAX();
  using interval_lib::detail::pow_dn;
  using interval_lib::detail::pow_up;
  typedef interval<T, Policies> I;

  if (interval_lib::detail::test_input(x))
    return I::empty();

  if (pwr == 0)
  {
#ifdef BOOST_NUMERIC_INTERVAL_IEEE1788
    return I(static_cast<T>(1));
#else
    return (interval_lib::user::is_zero(x.lower()) &&
            interval_lib::user::is_zero(x.upper()))
               ? I::empty()
               : I(static_cast<T>(1));
#endif
  }

  else if (pwr < 0) {
    return interval_lib::multiplicative_inverse(pow(x, -pwr));
  }


  typename Policies::rounding rnd;
  
  if (interval_lib::user::is_neg(x.upper()))
  {        // [-2,-1]
    T yl = pow_dn(static_cast<T>(-x.upper()), pwr, rnd);
    T yu = pow_up(static_cast<T>(-x.lower()), pwr, rnd);
    return (pwr & 1) ? I(-yu, -yl, true)              /* [-2,-1]^1*/
                     : I(yl, yu, true);               /* [-2,-1]^2*/
  }
  else if (interval_lib::user::is_neg(x.lower()))
  { // [-1,1]
    return (pwr & 1) ? I(-pow_up(static_cast<T>(-x.lower()), pwr, rnd),
                         pow_up(x.upper(), pwr, rnd), true) // [-1,1]^1
                     : I(static_cast<T>(0),
                         pow_up(max BOOST_PREVENT_MACRO_SUBSTITUTION(
                                    static_cast<T>(-x.lower()), x.upper()),
                                pwr, rnd), /* [-1,1]^2 */
                         true);
  }
  else
  { // [1,2]
    return I(pow_dn(x.lower(), pwr, rnd), pow_up(x.upper(), pwr, rnd), true);
  }
}

// As with std::pow, a negative x has a power if y is a whole number.
// Needs transc.hpp and its rounding policies.
template<class T, class Policies, class U, interval_lib::detail::enable_if_real<T, U> = 0> inline
interval<T, Policies> pow(const interval<T, Policies>& x, const U& y)
{
  using I = interval<T, Policies>;
  if (interval_lib::detail::fits_int(y)) return pow(x, static_cast<int>(y));
  const I p(y);
  if (interval_lib::detail::test_input(x) || !interval_lib::user::is_neg(x.lower()) ||
      !interval_lib::detail::is_whole_number(y))
    return pow(x, p);

  BOOST_NUMERIC_INTERVAL_using_math(fmod);
  const I a = pow(-x, p), n = fmod(y, static_cast<U>(2)) == 0 ? a : -a;
  return interval_lib::user::is_pos(x.upper()) ? hull(n, pow(x, p)) : n;
}

template<class T, class Policies> inline
interval<T, Policies> sqrt(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin(interval_lib::detail::test_input(x)
    || interval_lib::user::is_neg(x.upper()))
  T l = !interval_lib::user::is_pos(x.lower()) ? static_cast<T>(0) : rnd.sqrt_down(x.lower());
  return I(l, rnd.sqrt_up(x.upper()), true);
}

template<class T, class Policies> inline
interval<T, Policies> square(const interval<T, Policies>& x)
{
  BOOST_NUMERIC_INTERVAL_begin(interval_lib::detail::test_input(x))
  const T& xl = x.lower();
  const T& xu = x.upper();
  if (interval_lib::detail::is_builtin_float<T>::value) {
    const I a = abs(x);
    return I(rnd.mul_down(a.lower(), a.lower()), rnd.mul_up(a.upper(), a.upper()), true);
  }
  return interval_lib::user::is_neg(xu) ? I(rnd.mul_down(xu, xu), rnd.mul_up(xl, xl), true)
       : interval_lib::user::is_pos(xl) ? I(rnd.mul_down(xl, xl), rnd.mul_up(xu, xu), true)
       : I(static_cast<T>(0), -xl > xu ? rnd.mul_up(xl, xl) : rnd.mul_up(xu, xu), true);
}

namespace interval_lib {
namespace detail {

template< class I > inline
I root_aux(typename I::base_type const &x, int k) // x and k are bigger than one
{
  typedef typename I::base_type T;
  T tk(k);
  I y(static_cast<T>(1), x, true);
  for(;;) {
    T y0 = median(y);
    I yy = intersect(y, y0 - (pow(I(y0, y0, true), k) - x) / (tk * pow(y, k - 1)));
    if (equal(y, yy)) return y;
    y = yy;
  }
}

template< class I > inline // x is positive and k bigger than one
typename I::base_type root_aux_dn(typename I::base_type const &x, int k)
{
  typedef typename I::base_type T;
  typedef typename I::traits_type Policies;
  typename Policies::rounding rnd;
  T one(1);
  if (x > one) return root_aux<I>(x, k).lower();
  return (x == one) ? one
                    : rnd.div_down(one, root_aux<I>(rnd.div_up(one, x), k).upper());
}

template< class I > inline // x is positive and k bigger than one
typename I::base_type root_aux_up(typename I::base_type const &x, int k)
{
  typedef typename I::base_type T;
  typedef typename I::traits_type Policies;
  typename Policies::rounding rnd;
  T one(1);
  if (x > one) return root_aux<I>(x, k).upper();
  return (x == one) ? one
                    : rnd.div_up(one, root_aux<I>(rnd.div_down(one, x), k).lower());
}

} // namespace detail
} // namespace interval_lib

template< class T, class Policies > inline
interval<T, Policies> nth_root(interval<T, Policies> const &x, int k)
{
  typedef interval<T, Policies> I;
  if (interval_lib::detail::test_input(x)) return I::empty();
  assert(k > 0);
  if (k == 1) return x;
  typename Policies::rounding rnd;
  typedef typename interval_lib::unprotect<I>::type R;
  if (!interval_lib::user::is_pos(x.upper()))
  {
    if (interval_lib::user::is_zero(x.upper()))
    {
      T zero(0);
      return (!(k & 1) || interval_lib::user::is_zero(x.lower()))
           ? I(zero, zero, true)                                                  // [-1,0]^/2 or [0,0]
           : I(-interval_lib::detail::root_aux_up<R>(-x.lower(), k), zero, true); // [-1,0]^/3
    }
    return !(k & 1) ? I::empty()                                                  // [-2,-1]^/2
                    : I(-interval_lib::detail::root_aux_up<R>(-x.lower(), k),
                        -interval_lib::detail::root_aux_dn<R>(-x.upper(), k), true); // [-2,-1]^/3
  }
  T u = interval_lib::detail::root_aux_up<R>(x.upper(), k);
  if (!interval_lib::user::is_pos(x.lower()))
    return (!(k & 1) || interval_lib::user::is_zero(x.lower()))
         ? I(static_cast<T>(0), u, true)                                          // [-1,1]^/2 or [0,1]
         : I(-interval_lib::detail::root_aux_up<R>(-x.lower(), k), u, true);      // [-1,1]^/3
  return I(interval_lib::detail::root_aux_dn<R>(x.lower(), k), u, true);          // [1,2]
}

} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_ARITH2_HPP

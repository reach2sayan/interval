/* Boost test/cancel.cpp
 * test cancel_minus and cancel_plus (IEEE 1788.1, 6.7.3)
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cmath>
#include <limits>

namespace il = boost::numeric::interval_lib;

template<class I> bool is(I const& x, typename I::base_type l, typename I::base_type u)
{
  return x.lower() == l && x.upper() == u;
}

template<class I> bool is_whole(I const& x)
{
  return is(x, -std::numeric_limits<typename I::base_type>::infinity(),
               std::numeric_limits<typename I::base_type>::infinity());
}

template<class I> void test()
{
  using T = typename I::base_type;
  using limits = std::numeric_limits<T>;
  T const inf = limits::infinity(), eps = limits::epsilon();
  I const none = I::empty(), whole = I::whole();

  BOOST_TEST(is(cancel_minus(I(1, 5), I(1, 2)), 0, 3));
  BOOST_TEST(is(cancel_minus(I(1, 3), I(0, 2)), 1, 1));
  BOOST_TEST(is_whole(cancel_minus(I(0, 1), I(0, 2))));
  BOOST_TEST(is(cancel_plus(I(1, 5), I(-2, -1)), 0, 3));

  // Empty and unbounded
  BOOST_TEST(empty(cancel_minus(none, I(1, 2))) && empty(cancel_minus(none, none)));
  BOOST_TEST(is_whole(cancel_minus(none, I(0, inf))) && is_whole(cancel_minus(I(1, 2), none)));
  BOOST_TEST(is_whole(cancel_minus(I(1, inf), I(1, 2))) && is_whole(cancel_minus(I(1, 2), whole)));
  BOOST_TEST(is_whole(cancel_minus(whole, whole)));

  // The widths 1 + t and 1 + s both round to 1, and only 2Sum tells them apart.
  T const t = std::ldexp(eps, -8), s = std::ldexp(eps, -9);
  I const r = cancel_minus(I(-t, 1), I(-s, 1));
  BOOST_TEST(il::detail::exact_two_sum ? is(r, -s, 0) : is_whole(r));
  BOOST_TEST(is_whole(cancel_minus(I(-s, 1), I(-t, 1))));

  // Both widths overflow when rounded to nearest; they differ by ulp(max).
  T const big = (limits::max)(), ulp = std::ldexp(eps, limits::max_exponent - 1);
  I const r2 = cancel_minus(I(-big, big), I(-big, big - ulp));
  BOOST_TEST(il::detail::exact_two_sum ? is(r2, 0, ulp) : is_whole(r2));
  BOOST_TEST(is_whole(cancel_minus(I(-big, big - ulp), I(-big, big))));

  // Both widths overflow and big - p, big - q round to the same number.
  T const h = ulp / 2, p = h * (1 + 2 * eps), q = h * (1 + eps);
  I const r3 = cancel_minus(I(-p, big), I(-big, q));
  BOOST_TEST(il::detail::exact_two_sum ? is(r3, big - ulp, big) : is_whole(r3));
  BOOST_TEST(is_whole(cancel_minus(I(-q, big), I(-big, p))));
}

template<class T> void test_policies()
{
  test<boost::numeric::interval<T,
    il::policies<il::save_state<il::rounded_arith_std<T> >, il::checking_base<T> > > >();
  test<boost::numeric::interval<T,
    il::policies<il::save_state<il::rounded_arith_opp<T> >, il::checking_base<T> > > >();
}

int main()
{
  test_policies<float>();
  test_policies<double>();
  test_policies<long double>();
  return boost::report_errors();
}

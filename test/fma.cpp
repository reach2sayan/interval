/* Boost test/fma.cpp
 * test fma(x, y, z) on intervals: each case of the product, and one rounding per bound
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

template<class I> bool same(I const& x, I const& y)
{
  return is(x, y.lower(), y.upper());
}

template<class I> void test()
{
  using T = typename I::base_type;
  using limits = std::numeric_limits<T>;
  T const inf = limits::infinity();

  // M, N, P and Z, with zero as a bound too; small integers, so x * y + z is exact
  I const v[] = { I(-2, 3), I(-3, -1), I(-2, 0), I(1, 2), I(0, 3), I(0, 0) };
  int const n = sizeof(v) / sizeof(v[0]);
  I const z(1, 5);
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      BOOST_TEST(same(fma(v[i], v[j], z), v[i] * v[j] + z));

  // a zero product gives z itself
  BOOST_TEST(is(fma(I(0, 0), I::whole(), I(1, 2)), 1, 2));
  BOOST_TEST(is(fma(I(-1, 1), I(0, 0), I(-inf, 2)), -inf, 2));

  // one rounding: (1 + h)^2 - (1 + 2h) is h^2, but x * y + z gives [0, ulp(1)]
  T const h = std::ldexp(T(1), -(limits::digits / 2 + 1));
  I const x(1 + h);
  BOOST_TEST(is(fma(x, x, I(-(1 + 2 * h))), h * h, h * h));
  BOOST_TEST(!is(x * x + I(-(1 + 2 * h)), h * h, h * h));

  // unbounded
  BOOST_TEST(is(fma(I(1, 2), I(1, inf), I(-1, 1)), 0, inf));
  BOOST_TEST(is(fma(I(-inf, 1), I(2, 3), I(0, 0)), -inf, 3));
  BOOST_TEST(is(fma(I::whole(), I::whole(), I(1, 1)), -inf, inf));
  BOOST_TEST(is(fma(I(1, 1), I(1, 1), I::whole()), -inf, inf));

  // overflow rounds outward, to the largest number or to infinity
  T const big = (limits::max)();
  BOOST_TEST(is(fma(I(big), I(2), I(0)), big, inf));
  BOOST_TEST(is(fma(I(big), I(2), I(-big)), big, big));

  I const none = I::empty();
  BOOST_TEST(empty(fma(none, v[0], z)) && empty(fma(v[0], none, z)) && empty(fma(v[0], v[0], none)));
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

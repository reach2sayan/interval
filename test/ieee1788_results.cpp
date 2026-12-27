/* Boost test/ieee1788_results.cpp
 * the results that BOOST_NUMERIC_INTERVAL_IEEE1788 changes
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval.hpp>
#include <boost/core/lightweight_test.hpp>
#include <limits>

using I = boost::numeric::interval<double>;

#ifdef BOOST_NUMERIC_INTERVAL_IEEE1788
bool const ieee1788 = true;
#else
bool const ieee1788 = false;
#endif

bool is(I const& x, double l, double u) { return x.lower() == l && x.upper() == u; }

int main()
{
  double const inf = std::numeric_limits<double>::infinity();
  I const x(-30, 0), up(0, 3), down(-3, 0);

  BOOST_TEST(is(x / up, -inf, ieee1788 ? 0 : inf));
  BOOST_TEST(is(x / down, ieee1788 ? 0 : -inf, inf));
  if (ieee1788) BOOST_TEST(is(pow(I(0), 0), 1, 1));

  // the same either way
  BOOST_TEST(is(I(-30, -3) / up, -inf, -1) && is(I(-30, 3) / up, -inf, inf) && is(I(3, 30) / up, 1, inf));
  BOOST_TEST(is(I(0) / up, 0, 0) && is(x / I(-3, 3), -inf, inf) && is(pow(I(0, 1), 0), 1, 1));
  return boost::report_errors();
}

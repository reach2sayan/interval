/* Boost test/conv_narrow.cpp
 * an interval built from a wider floating type is the tightest enclosure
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

template<class T, class Rounding, class U> void check(U v)
{
  Rounding rnd;
  volatile T const dn = rnd.conv_down(v), up = rnd.conv_up(v);
  T const inf = std::numeric_limits<T>::infinity();
  BOOST_TEST(U(dn) <= v && v <= U(up));
  if (U(static_cast<T>(dn)) == v) BOOST_TEST(up == dn);
  else BOOST_TEST(up == std::nextafter(static_cast<T>(dn), inf));
}

template<class T, class U> void test()
{
  using lim = std::numeric_limits<T>;
  volatile U const three = 3, tiny = lim::denorm_min(), min = (lim::min)(), max = (lim::max)();
  U const values[] = { 0, 1, 1 / three, 2 / three, min, min / three, tiny, tiny / three,
                       tiny * 5 / three, max, max * (1 + std::numeric_limits<U>::epsilon()),
                       max * 2, std::numeric_limits<U>::infinity() };
  for (U v : values)
    for (U x : { v, U(-v) })
    {
      check<T, il::save_state<il::rounded_arith_std<T> > >(x);
      check<T, il::save_state<il::rounded_arith_opp<T> > >(x);
    }
}

int main()
{
  test<float, double>();
  test<float, long double>();
  test<double, long double>();
  return boost::report_errors();
}

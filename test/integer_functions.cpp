/* Boost test/integer_functions.cpp
 * test sign and the functions that round to an integer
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

namespace il = boost::numeric::interval_lib;

// x, sign, floor, ceil, trunc, round_ties_to_even, round_ties_to_away
double const table[][7] = {
  { -2.75, -1, -3, -2, -2, -3, -3 },
  { -2.5,  -1, -3, -2, -2, -2, -3 },
  { -2.25, -1, -3, -2, -2, -2, -2 },
  { -2,    -1, -2, -2, -2, -2, -2 },
  { -1.5,  -1, -2, -1, -1, -2, -2 },
  { -0.75, -1, -1,  0,  0, -1, -1 },
  { -0.5,  -1, -1,  0,  0,  0, -1 },
  { -0.25, -1, -1,  0,  0,  0,  0 },
  {  0,     0,  0,  0,  0,  0,  0 },
  {  0.25,  1,  0,  1,  0,  0,  0 },
  {  0.5,   1,  0,  1,  0,  0,  1 },
  {  0.75,  1,  0,  1,  0,  1,  1 },
  {  1.5,   1,  1,  2,  1,  2,  2 },
  {  2,     1,  2,  2,  2,  2,  2 },
  {  2.25,  1,  2,  3,  2,  2,  2 },
  {  2.5,   1,  2,  3,  2,  2,  3 },
  {  3.5,   1,  3,  4,  3,  4,  4 }
};
int const rows = sizeof(table) / sizeof(table[0]);

template<class I> bool is(I const& x, typename I::base_type l, typename I::base_type u)
{
  return x.lower() == l && x.upper() == u;
}

template<class I> void check(I const& x, double const* l, double const* u)
{
  typedef typename I::base_type T;
  BOOST_TEST(is(sign(x),               T(l[1]), T(u[1])));
  BOOST_TEST(is(floor(x),              T(l[2]), T(u[2])));
  BOOST_TEST(is(ceil(x),               T(l[3]), T(u[3])));
  BOOST_TEST(is(trunc(x),              T(l[4]), T(u[4])));
  BOOST_TEST(is(round_ties_to_even(x), T(l[5]), T(u[5])));
  BOOST_TEST(is(round_ties_to_away(x), T(l[6]), T(u[6])));
}

// a value that all the rounding functions must return unchanged
template<class I> void check_unchanged(typename I::base_type v)
{
  I const x(v);
  BOOST_TEST(is(floor(x), v, v) && is(ceil(x), v, v) && is(trunc(x), v, v));
  BOOST_TEST(is(round_ties_to_even(x), v, v) && is(round_ties_to_away(x), v, v));
}

template<class T> void test()
{
  typedef boost::numeric::interval<T,
    il::policies<il::save_state<il::rounded_transc_std<T> >, il::checking_base<T> > > I;
  typedef std::numeric_limits<T> limits;
  T const inf = limits::infinity(), eps = limits::epsilon();

  for (int i = 0; i < rows; ++i)
    for (int j = i; j < rows; ++j)
      check(I(T(table[i][0]), T(table[j][0])), table[i], table[j]);

  // the odd integers where adding 1/2 is no longer exact
  check_unchanged<I>(1 / eps + 1);
  check_unchanged<I>(-(1 / eps) - 1);
  check_unchanged<I>((limits::max)());

  // just below and above a tie; the smallest numbers
  T const step = std::numeric_limits<float>::epsilon(), tiny = (limits::min)();
  T const below = T(0.5) - step, above = T(0.5) + step;
  BOOST_TEST(is(round_ties_to_even(I(below, above)), 0, 1));
  BOOST_TEST(is(round_ties_to_away(I(-above, -below)), -1, 0));
  BOOST_TEST(is(floor(I(-tiny, tiny)), -1, 0) && is(ceil(I(-tiny, tiny)), 0, 1));
  BOOST_TEST(is(sign(I(-tiny, tiny)), -1, 1));
  BOOST_TEST(is(round_ties_to_even(I(-tiny, tiny)), 0, 0));

  I const whole = I::whole();
  BOOST_TEST(is(sign(whole), -1, 1) && is(floor(whole), -inf, inf) && is(ceil(whole), -inf, inf));
  BOOST_TEST(is(trunc(whole), -inf, inf) && is(round_ties_to_even(whole), -inf, inf) &&
             is(round_ties_to_away(whole), -inf, inf));

  I const none = I::empty();
  BOOST_TEST(empty(sign(none)) && empty(floor(none)) && empty(ceil(none)));
  BOOST_TEST(empty(trunc(none)) && empty(round_ties_to_even(none)) &&
             empty(round_ties_to_away(none)));
}

int main()
{
  test<float>();
  test<double>();
  test<long double>();
  return boost::report_errors();
}

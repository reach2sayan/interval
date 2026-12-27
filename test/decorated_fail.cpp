/* Boost test/decorated_fail.cpp
 * uses of decorated intervals that must not compile
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval/ext/decorated_ops.hpp>

// BOOST_NUMERIC_INTERVAL_TEST_FAIL selects one use that must be rejected.
// Without it this file has to compile.

namespace il = boost::numeric::interval_lib;
using namespace il::decorations;

template<class T>
using interval = boost::numeric::interval<T,
  il::policies<il::rounded_math<T>, il::checking_base<T> > >;

using I = interval<double>;
using Any = decorated<I>;
using Trv = decorated<I, trv_dec_t>;

int main()
{
  Any const x = new_dec(I(1, 2));
  (void)x;
#if !defined(BOOST_NUMERIC_INTERVAL_TEST_FAIL)
  int const r = visit(make_overloads([](Trv const&) { return 1; },
                                     [](nai<I> const&) { return 0; }), x);
  return r == 1 && !is_nai(constant<interval<float>, 16777216>()) ? 0 : 1;
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 1
  // no handler for NaI
  visit(make_overloads([](Trv const&) { return 1; }), x);
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 2
  // handlers with different result types
  visit(make_overloads([](Trv const&) { return 1; }, [](nai<I> const&) { return 1.5; }), x);
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 3
  // the default checking policy throws on Empty
  new_dec(boost::numeric::interval<double>(1, 2));
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 4
  // not an interval
  make_nai<int>();
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 5
  // decorated twice
  make_nai<Any>();
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 6
  // a bare interval does not become decorated implicitly
  Any const y = I(1, 2);
  (void)y;
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 7
  // the static bound is never strengthened implicitly
  Trv const y = x;
  (void)y;
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 8
  // integers have neither NaN nor infinity
  new_dec(interval<int>(1, 2));
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 9
  // not exact in float
  constant<interval<float>, 16777217>();
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 10
  // bind needs a function that returns an interval
  x & [](I const& v) { return v.lower(); };
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 11
  // the result has a weaker static bound than y
  Trv y = empty<I>();
  y &= [](I const& v) { return new_dec(v); };
#elif BOOST_NUMERIC_INTERVAL_TEST_FAIL == 12
  // no handler for an interval
  visit(make_overloads([](nai<I> const&) { return 0; }), x);
#endif
}

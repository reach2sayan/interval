/* Boost test/decorated_functions.cpp
 * numeric and boolean functions, against tables written from IEEE 1788.1
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval/ext/decorated_functions.hpp>
#include <boost/numeric/interval/ext/decorated_ops.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cfloat>
#include <cmath>

namespace dec = boost::numeric::interval_lib::decorations;
namespace il = boost::numeric::interval_lib;

using I = boost::numeric::interval<double,
    il::policies<il::save_state<il::rounded_transc_std<double> >, il::checking_base<double> > >;

double const oo = std::numeric_limits<double>::infinity();
double const no = std::numeric_limits<double>::quiet_NaN();
double const tiny = std::numeric_limits<double>::denorm_min();

// Equal including the sign of zero; NaN equals NaN.
bool same(double x, double y)
{
  return std::isnan(y) ? std::isnan(x) : x == y && std::signbit(x) == std::signbit(y);
}

struct numeric_case { I x; double inf, sup, mid, rad, wid, mag, mig; };

numeric_case const numeric_cases[] = {
  // x                   inf        sup       mid       rad   wid   mag      mig
  { I::empty(),          oo,        -oo,      no,       no,   no,   no,      no },
  { I::whole(),          -oo,       oo,       0.,       oo,   oo,   oo,      0. },
  { I(-oo, 2),           -oo,       2,        -DBL_MAX, oo,   oo,   oo,      0. },
  { I(-oo, -2),          -oo,       -2,       -DBL_MAX, oo,   oo,   oo,      2 },
  { I(3, oo),            3,         oo,       DBL_MAX,  oo,   oo,   oo,      3 },
  { I(0., oo),           -0.,       oo,       DBL_MAX,  oo,   oo,   oo,      0. },
  { I(DBL_MAX, oo),      DBL_MAX,   oo,       DBL_MAX,  oo,   oo,   oo,      DBL_MAX },
  { I(1, 3),             1,         3,        2,        1,    2,    3,       1 },
  { I(-3, -1),           -3,        -1,       -2,       1,    2,    3,       1 },
  { I(-1, 3),            -1,        3,        1,        2,    4,    3,       0. },
  { I(-3, 3),            -3,        3,        0.,       3,    6,    3,       0. },
  { I(5, 5),             5,         5,        5,        0.,   0.,   5,       5 },
  { I(0., 0.),           -0.,       0.,       0.,       0.,   0.,   0.,      0. },
  { I(-0., -0.),         -0.,       0.,       0.,       0.,   0.,   0.,      0. },
  { I(0., -0.),          -0.,       0.,       0.,       0.,   0.,   0.,      0. },
  { I(-2, -0.),          -2,        0.,       -1,       1,    2,    2,       0. },
  { I(-2 * tiny, tiny),  -2 * tiny, tiny,     0.,       2 * tiny, 3 * tiny, 2 * tiny, 0. },
  { I(-DBL_MAX, DBL_MAX), -DBL_MAX, DBL_MAX,  0.,       DBL_MAX, oo, DBL_MAX, 0. },
  { I(DBL_MAX / 2, DBL_MAX), DBL_MAX / 2, DBL_MAX, 0.75 * DBL_MAX, std::ldexp(1., 1022),
    DBL_MAX / 2,
    DBL_MAX, DBL_MAX / 2 },
  { I(1, 1 + DBL_EPSILON), 1,       1 + DBL_EPSILON, 1, DBL_EPSILON, DBL_EPSILON,
    1 + DBL_EPSILON, 1 }
};

#define CHECK_NUMERIC(f)                                                         \
  if (!BOOST_TEST(same(dec::f(c.x), c.f) && same(dec::f(d), c.f)))               \
    std::cerr << "  " #f " of [" << c.x.lower() << "," << c.x.upper() << "] is " \
              << dec::f(c.x) << "\n"

void test_numeric()
{
  for (numeric_case const& c : numeric_cases) {
    dec::decorated<I> const d = dec::new_dec(c.x);
    CHECK_NUMERIC(inf);
    CHECK_NUMERIC(sup);
    CHECK_NUMERIC(mid);
    CHECK_NUMERIC(rad);
    CHECK_NUMERIC(wid);
    CHECK_NUMERIC(mag);
    CHECK_NUMERIC(mig);
  }
}

// rad is the smallest r with x inside [m - r, m + r], and wid is rounded up: check exactly.
void test_rounding()
{
  double const v[] = { -1e300, -3.3, -1, -0.1, -tiny, 0, tiny, 0.1, 0.3, 1, 7e15, 1e300 };
  for (double l : v)
    for (double u : v) {
      if (l > u) continue;
      // exact sum of doubles as an unevaluated pair (two-sum)
      I const x(l, u);
      double const m = dec::mid(x), r = dec::rad(x), w = dec::wid(x);
      BOOST_TEST(l <= m && m <= u);
      struct exact {
        static int cmp(double a, double b, double c) // sign of (a - b) - c
        {
          double const s = a - b, t = s - a;
          double const e = (a - (s - t)) - (b + t);
          double const d = s - c;
          return d > 0 || (d == 0 && e > 0) ? 1 : d < 0 || (d == 0 && e < 0) ? -1 : 0;
        }
      };
      BOOST_TEST(exact::cmp(u, l, w) <= 0);
      BOOST_TEST(exact::cmp(u, m, r) <= 0 && exact::cmp(m, l, r) <= 0);
      if (w > 0) BOOST_TEST(exact::cmp(u, l, std::nextafter(w, 0.)) > 0);
      if (r > 0) {
        double const q = std::nextafter(r, 0.);
        BOOST_TEST(exact::cmp(u, m, q) > 0 || exact::cmp(m, l, q) > 0);
      }
    }
}

struct boolean_case { I x, y; bool equal, subset, interior, disjoint; };

boolean_case const boolean_cases[] = {
  // Table 4.6
  { I::empty(),  I(1, 2),     false, true,  true,  true  },
  { I(1, 2),     I::empty(),  false, false, false, true  },
  { I::empty(),  I::empty(),  true,  true,  true,  true  },
  // Table 4.5
  { I(1, 2),     I(1, 2),     true,  true,  false, false },
  { I(1, 2),     I(0, 3),     false, true,  true,  false },
  { I(1, 2),     I(1, 3),     false, true,  false, false },
  { I(1, 2),     I(0, 2),     false, true,  false, false },
  { I(0, 3),     I(1, 2),     false, false, false, false },
  { I(1, 2),     I(2, 3),     false, false, false, false },
  { I(1, 2),     I(3, 4),     false, false, false, true  },
  { I(3, 4),     I(1, 2),     false, false, false, true  },
  { I::whole(),  I::whole(),  true,  true,  true,  false },
  { I(1, oo),    I(0, oo),    false, true,  true,  false },
  { I(0, oo),    I(0, oo),    true,  true,  false, false },
  { I(-oo, 1),   I(-oo, 2),   false, true,  true,  false },
  { I(-oo, 1),   I(2, oo),    false, false, false, true  },
  { I(1, 2),     I::whole(),  false, true,  true,  false },
  { I(-0., 0.),  I(0., -0.),  true,  true,  false, false }
};

void test_boolean()
{
  for (boolean_case const& c : boolean_cases) {
    dec::decorated<I> const x = dec::new_dec(c.x);
    dec::decorated<I> const y = dec::set_dec(c.y, dec::decoration::trv);
    BOOST_TEST_EQ(dec::equal(x, y), c.equal); // the decoration is ignored
    BOOST_TEST_EQ(dec::subset(x, y), c.subset);
    BOOST_TEST_EQ(dec::interior(x, y), c.interior);
    BOOST_TEST_EQ(dec::disjoint(x, y), c.disjoint);
    BOOST_TEST_EQ(dec::interior(c.x, c.y), c.interior);
    BOOST_TEST_EQ(dec::disjoint(c.x, c.y), c.disjoint);
  }
  BOOST_TEST(dec::is_empty(dec::empty<I>()) && !dec::is_entire(dec::empty<I>()));
  BOOST_TEST(dec::is_entire(dec::entire<I>()) && !dec::is_empty(dec::entire<I>()));
  BOOST_TEST(!dec::is_entire(dec::new_dec(I(-oo, 1))) && !dec::is_entire(dec::new_dec(I(1, oo))));
}

void test_nai()
{
  dec::clear_exceptions();
  dec::nai<I> const n = dec::make_nai<I>();
  dec::decorated<I> const a = n, x = dec::new_dec(I(1, 2));
  BOOST_TEST(std::isnan(dec::inf(n)) && std::isnan(dec::sup(n)) && std::isnan(dec::mid(n)) &&
             std::isnan(dec::rad(n)) && std::isnan(dec::wid(n)) && std::isnan(dec::mag(n)) &&
             std::isnan(dec::mig(n)) && std::isnan(dec::inf(a)) && std::isnan(dec::sup(a)));
  BOOST_TEST(!dec::is_empty(n) && !dec::is_entire(n) && dec::is_nai(n));
  BOOST_TEST(!dec::equal(n, n) && !dec::equal(a, n) && !dec::equal(n, dec::empty<I>()));
  BOOST_TEST(!dec::subset(n, x) && !dec::subset(x, n) && !dec::subset(n, n));
  BOOST_TEST(!dec::interior(n, x) && !dec::interior(x, n) && !dec::interior(n, n));
  BOOST_TEST(!dec::disjoint(n, x) && !dec::disjoint(x, n) && !dec::disjoint(n, n));
  BOOST_TEST_EQ(dec::test_exceptions(), 0u);
}

// Unqualified calls find the decorated versions.
void test_adl()
{
  dec::decorated<I, dec::com_dec_t> const c = dec::constant<I, 4>();
  BOOST_TEST(mid(sqrt(c)) == 2 && wid(c) == 0 && subset(c, c + c - c) && equal(c, c));
}

int main()
{
  test_numeric();
  test_rounding();
  test_boolean();
  test_nai();
  test_adl();
  return boost::report_errors();
}

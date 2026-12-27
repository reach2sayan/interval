/* Boost test/decorated_interchange.cpp
 * interchange encoding, against the octets printed in IEEE 1788.1
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval/ext/decorated_interchange.hpp>
#include <boost/core/lightweight_test.hpp>
#include <algorithm>
#include <cfloat>
#include <iterator>

namespace dec = boost::numeric::interval_lib::decorations;
namespace il = boost::numeric::interval_lib;
using boost::endian::order;
using dec::decoration;

using I = boost::numeric::interval<double,
    il::policies<il::save_state<il::rounded_transc_std<double> >, il::checking_base<double> > >;
using Any = dec::decorated<I>;

double const oo = std::numeric_limits<double>::infinity();
double const no = std::numeric_limits<double>::quiet_NaN();

// The example of 7.3: [-1, 3]_com
unsigned char const big[17] = { 0xbf, 0xf0, 0, 0, 0, 0, 0, 0, 0x40, 0x08, 0, 0, 0, 0, 0, 0, 0x10 };
unsigned char const little[17] = { 0, 0, 0, 0, 0, 0, 0xf0, 0xbf,
                                   0, 0, 0, 0, 0, 0, 0x08, 0x40, 0x10 };

static_assert(dec::detail::is_decoration(16) && !dec::detail::is_decoration(5) &&
              !dec::detail::is_decoration(20), "");
static_assert(dec::detail::is_interval_pair(1., 2.) && !dec::detail::is_interval_pair(2., 1.) &&
              !dec::detail::is_empty_pair(1, 2), "");

bool same(double x, double y)
{
  return x != x ? y != y : x == y && std::signbit(x) == std::signbit(y);
}

template<order Order> dec::decorated_octets raw(double l, double u, int d)
{
  dec::decorated_octets r;
  boost::endian::endian_store<double, 8, Order>(r.data(), l);
  boost::endian::endian_store<double, 8, Order>(r.data() + 8, u);
  r[16] = static_cast<unsigned char>(d);
  return r;
}

template<order Order> dec::bare_octets raw(double l, double u)
{
  dec::decorated_octets const d = raw<Order>(l, u, 0);
  dec::bare_octets r;
  std::copy(d.begin(), d.begin() + 16, r.begin());
  return r;
}

template<order Order> void test_example(unsigned char const (&octets)[17])
{
  dec::decorated_octets const d = dec::to_octets<Order>(dec::new_dec(I(-1, 3)));
  dec::bare_octets const b = dec::to_octets<Order>(I(-1, 3));
  BOOST_TEST_ALL_EQ(d.begin(), d.end(), std::begin(octets), std::end(octets));
  BOOST_TEST_ALL_EQ(b.begin(), b.end(), std::begin(octets), std::end(octets) - 1);

  Any const x = dec::from_octets<Order, I>(d);
  BOOST_TEST(dec::equal(x, dec::new_dec(I(-1, 3))) && decoration_part(x) == decoration::com);
  BOOST_TEST(boost::numeric::equal(dec::from_octets<Order, I>(b), I(-1, 3)));
}

// The unique representative of each special datum
template<order Order> void test_special()
{
  BOOST_TEST(dec::to_octets<Order>(dec::empty<I>()) == raw<Order>(oo, -oo, 4));
  BOOST_TEST(dec::to_octets<Order>(dec::entire<I>()) == raw<Order>(-oo, oo, 12));
  BOOST_TEST(dec::to_octets<Order>(dec::make_nai<I>()) == raw<Order>(no, no, 0));
  BOOST_TEST(dec::to_octets<Order>(dec::new_dec(I(0., 0.))) == raw<Order>(-0., 0., 16));
  BOOST_TEST(dec::to_octets<Order>(dec::new_dec(I(0., -0.))) == raw<Order>(-0., 0., 16));
  BOOST_TEST(dec::to_octets<Order>(I::empty()) == raw<Order>(oo, -oo));
  BOOST_TEST(dec::to_octets<Order>(I(0., -0.)) == raw<Order>(-0., 0.));
}

template<order Order> void test_round_trip()
{
  double const v[] = { -oo, -DBL_MAX, -1.1, -DBL_MIN, -std::numeric_limits<double>::denorm_min(),
                       0, std::numeric_limits<double>::denorm_min(), 0.1, 3, DBL_MAX, oo };
  decoration const ds[] = { decoration::ill, decoration::trv, decoration::def,
                            decoration::dac, decoration::com };
  dec::clear_exceptions();
  for (double l : v)
    for (double u : v)
      for (decoration d : ds) {
        if (l == oo || u == -oo) continue;
        Any const x = l <= u ? dec::set_dec(I(l, u), d) : dec::set_dec(I::empty(), d);
        if (d == decoration::ill) dec::clear_exceptions(); // set_dec signals
        dec::decorated_octets const o = dec::to_octets<Order>(x);
        Any const y = dec::from_octets<Order, I>(o);
        BOOST_TEST(same(dec::inf(x), dec::inf(y)) && same(dec::sup(x), dec::sup(y)));
        BOOST_TEST(decoration_part(x) == decoration_part(y) && is_nai(x) == is_nai(y));
        BOOST_TEST(dec::to_octets<Order>(y) == o);

        I const b = l <= u ? I(l, u) : I::empty();
        BOOST_TEST(boost::numeric::equal(dec::from_octets<Order, I>(dec::to_octets<Order>(b)), b));
      }
  BOOST_TEST_EQ(dec::test_exceptions(), 0u);
}

template<order Order> void invalid(int line, double l, double u, int d)
{
  dec::clear_exceptions();
  Any const x = dec::from_octets<Order, I>(raw<Order>(l, u, d));
  bool const rejected = is_nai(x) && nai_reason(x) == unsigned(dec::invalid_operand);
  if (!BOOST_TEST(rejected && dec::test_exceptions() == unsigned(dec::invalid_operand)))
    std::cerr << "  line " << line << ": " << l << " " << u << " " << d << "\n";
}

template<order Order> void test_invalid()
{
  int const valid[] = { 4, 8, 12, 16 };
  for (int d : valid) {
    invalid<Order>(__LINE__, 2, 1, d);
    invalid<Order>(__LINE__, no, no, d);
    invalid<Order>(__LINE__, no, 1, d);
    invalid<Order>(__LINE__, 1, no, d);
    invalid<Order>(__LINE__, oo, oo, d);
    invalid<Order>(__LINE__, -oo, -oo, d);
    if (d != 4) invalid<Order>(__LINE__, oo, -oo, d); // 5.4
  }
  invalid<Order>(__LINE__, -oo, 1, 16); // 5.4
  invalid<Order>(__LINE__, 1, oo, 16);
  invalid<Order>(__LINE__, -oo, oo, 16);
  // NaI is (NaN, NaN, ill) only
  invalid<Order>(__LINE__, 1, 2, 0);
  invalid<Order>(__LINE__, oo, -oo, 0);
  invalid<Order>(__LINE__, no, 1, 0);
  for (int d = 0; d < 256; ++d)
    if (d != 0 && d != 4 && d != 8 && d != 12 && d != 16) invalid<Order>(__LINE__, 1, 2, d);

  double const bad[][2] = { {2, 1}, {no, no}, {no, 1}, {1, no}, {oo, oo}, {-oo, -oo} };
  for (double const (&b)[2] : bad) {
    dec::clear_exceptions();
    BOOST_TEST(boost::numeric::empty(dec::from_octets<Order, I>(raw<Order>(b[0], b[1]))));
    BOOST_TEST_EQ(dec::test_exceptions(), unsigned(dec::invalid_operand));
  }

  // the wrong sign of zero is signaled, but the interval is kept
  double const zeros[][2] = { {0., 0.}, {-0., -0.}, {0., 1}, {-1, -0.} };
  for (double const (&z)[2] : zeros) {
    dec::clear_exceptions();
    Any const x = dec::from_octets<Order, I>(raw<Order>(z[0], z[1], 16));
    BOOST_TEST_EQ(dec::test_exceptions(), unsigned(dec::invalid_operand));
    BOOST_TEST(dec::equal(x, dec::new_dec(I(z[0], z[1]))) && decoration_part(x) == decoration::com);
  }
  dec::clear_exceptions();
}

int main()
{
  test_example<order::big>(big);
  test_example<order::little>(little);
  test_special<order::big>();
  test_special<order::little>();
  test_round_trip<order::big>();
  test_round_trip<order::little>();
  test_invalid<order::big>();
  test_invalid<order::little>();
  return boost::report_errors();
}

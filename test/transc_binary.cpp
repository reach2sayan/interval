/* Boost test/transc_binary.cpp
 * pow(x, y) and atan2(y, x) must contain the exact result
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
#include <iostream>
#include <limits>

namespace il = boost::numeric::interval_lib;

enum function { f_pow, f_atan2 };

// f(a, b) = r + rest, computed with 400 bits. Each number is m * 2^e with an integer m.
struct row { function f; double a_m; int a_e; double b_m; int b_e; double r_m; int r_e; double rest_m; int rest_e; };
row const table[] = {
  { f_pow, 9886556.0, -23, 12033771.0, -25, 4776944256373598.0, -52, -4889748722842966.0, -109 },
  { f_pow, 15823564.0, -23, -13831109.0, -26, 7902886691409911.0, -53, -6711571591915712.0, -108 },
  { f_pow, 15501434.0, -25, 11173049.0, -21, 4709100187091776.0, -58, -6111398093959520.0, -116 },
  { f_pow, 11700276.0, -26, 9764312.0, -21, 5419555440657907.0, -64, -7700740389474349.0, -118 },
  { f_pow, 9573006.0, -24, -16294920.0, -23, 6696736574901328.0, -51, -7041224688506277.0, -107 },
  { f_pow, 12585580.0, -27, -13211489.0, -21, 6421730063180691.0, -31, 6103355054432357.0, -85 },
  { f_pow, 9605597.0, -20, 15321449.0, -21, 5721795528291796.0, -29, 7258340523630765.0, -84 },
  { f_pow, 16448666.0, -18, 15862354.0, -25, 7966798430638613.0, -50, -4868653929269428.0, -104 },
  { f_pow, 11588992.0, -17, -13879984.0, -25, 5642272356570814.0, -55, 4637168086421969.0, -109 },
  { f_pow, 15527763.0, -18, -14770208.0, -22, 5408816177272835.0, -73, -5153782041825008.0, -128 },
  { f_pow, 16662290.0, -24, -12586825.0, -17, 8714224995739973.0, -52, 8855602512708258.0, -109 },
  { f_pow, 8393370.0, -23, -11430642.0, -17, 8572264670291951.0, -53, 5214486736349476.0, -108 },
  { f_pow, 13126661.0, -36, 16745244.0, -26, 8505897282464864.0, -56, 7753662547505083.0, -110 },
  { f_pow, 8535648.0, -38, 15746931.0, -25, 8836142834981619.0, -60, 7669020187529188.0, -115 },
  { f_pow, 14114899.0, -5, 14146800.0, -23, 6929961046155872.0, -21, -4532148314869814.0, -76 },
  { f_pow, 16627360.0, -5, 10772487.0, -23, 5872137657673725.0, -28, -5780903255414424.0, -82 },
  { f_atan2, 9537808.0, -21, 12574106.0, -21, 5845100802298508.0, -53, 7791944992320917.0, -111 },
  { f_atan2, 8745619.0, -21, 10803058.0, -22, 4582487557891644.0, -52, -6451997036238668.0, -109 },
  { f_atan2, 9415311.0, -20, -9284135.0, -26, 7143620614950921.0, -52, -7983294501542777.0, -106 },
  { f_atan2, 15892047.0, -21, -11326694.0, -22, 8615966989979867.0, -52, 5145341784678062.0, -110 },
  { f_atan2, -12989828.0, -21, -14587734.0, -21, -5436006941837108.0, -51, 6083231366957333.0, -108 },
  { f_atan2, -13479538.0, -21, -8781835.0, -20, -5600239723453880.0, -51, 6886371061694347.0, -110 },
  { f_atan2, -9143741.0, -22, 15366077.0, -22, -4834878872015303.0, -53, -5314781515109801.0, -107 },
  { f_atan2, -12292715.0, -23, 14847712.0, -22, -7070337155693389.0, -54, -7834133310258357.0, -109 },
  { f_atan2, 13173001.0, -37, -11923421.0, -19, 7074228261864756.0, -51, -4758555910023137.0, -105 },
  { f_atan2, 9270631.0, -43, -10502201.0, -17, 7074237722408863.0, -51, -5834525268693620.0, -105 },
  { f_atan2, 11917653.0, -17, -16499670.0, -38, 7074240725161785.0, -52, -8349291449873722.0, -107 },
  { f_atan2, 12744433.0, -17, -14097885.0, -36, 7074247254209513.0, -52, 7060361721754507.0, -111 }
};

// double-double has 106 digits, but its epsilon() is the smallest number
template<class T> T eps() { return std::ldexp(T(1), 1 - std::numeric_limits<T>::digits); }

template<class I> I call(function f, I const& a, I const& b)
{
  return f == f_pow ? pow(a, b) : atan2(a, b);
}

template<class I> void test_table()
{
  using T = typename I::base_type;
  for (row const& r : table)
  {
    I const z = call(r.f, I(static_cast<T>(std::ldexp(r.a_m, r.a_e))),
                          I(static_cast<T>(std::ldexp(r.b_m, r.b_e))));
    long double const l = z.lower(), u = z.upper(), y = std::ldexp(r.r_m, r.r_e);
    long double const rest = std::ldexp(r.rest_m, r.rest_e);
    long double const error = std::fabs(rest) * std::numeric_limits<double>::epsilon();
    if (!BOOST_TEST(l - y <= rest + error && u - y >= rest - error))
      std::cerr << "  row " << &r - table << ", " << std::numeric_limits<T>::digits << " digits\n";
    BOOST_TEST(width(z) <= norm(z) * std::ldexp(T(1), 14 - std::numeric_limits<T>::digits));
  }
}

// A box contains the result of every point in it.
template<class I> void test_inclusion()
{
  using T = typename I::base_type;
  T const inf = std::numeric_limits<T>::infinity(), max_ = (std::numeric_limits<T>::max)();
  T const v[] = { -inf, -max_, -3, -1, -T(0.5), -T(0), 0, T(0.25), 1, T(1.5), 4, max_, inf };
  int const n = sizeof(v) / sizeof(v[0]);
  auto const is_number = [&](T x) { return x != inf && x != -inf; };
  int checks = 0, failures = 0;
  for (function f : { f_pow, f_atan2 })
    for (int i = 0; i < n - 1; ++i) for (int j = i; j < n; ++j)
      for (int k = 0; k < n - 1; ++k) for (int l = k; l < n; ++l)
      {
        if (j == 0 || l == 0) continue;
        I const box = call(f, I(v[i], v[j]), I(v[k], v[l]));
        for (int p = i; p <= j; ++p) for (int q = k; q <= l; ++q)
        {
          if (!is_number(v[p]) || !is_number(v[q])) continue;
          ++checks;
          I const z = call(f, I(v[p]), I(v[q]));
          // after an overflow, z.lower() is only some number near the largest one
          // libm need not be monotonic within its error
          bool const ok = z.upper() == inf ? box.upper() == inf && box.lower() <= max_
            : subset(z, widen(box, 4 * eps<T>() * norm(z)));
          if (!ok && ++failures <= 5)
            std::cerr << "f" << f << " [" << v[i] << "," << v[j] << "] [" << v[k] << "," << v[l]
                      << "] at " << v[p] << ", " << v[q] << "\n";
        }
      }
  BOOST_TEST_EQ(failures, 0);
  BOOST_TEST_GT(checks, 10000);
}

template<class I> bool is(I const& x, typename I::base_type l, typename I::base_type u)
{
  return x.lower() == l && x.upper() == u;
}

template<class I> void test_special()
{
  using T = typename I::base_type;
  T const inf = std::numeric_limits<T>::infinity(), nzero = -T(0);
  I const pi = atan2(I(0), I(-1));
  T const pi_l = pi.lower(), pi_u = pi.upper();
  I const none = I::empty(), whole = I::whole(), zero(0), one(1), half_up(0, T(0.5));

  // the domain: x > 0, or x = 0 and y > 0
  BOOST_TEST(empty(pow(none, one)) && empty(pow(one, none)) && empty(pow(I(-2, -1), one)));
  BOOST_TEST(empty(pow(zero, zero)) && empty(pow(zero, I(-1, 0))) && is(pow(zero, I(-1, 1)), 0, 0));
  BOOST_TEST(is(pow(I(-1, nzero), one), 0, 0) && is(pow(I(-3, 4), one), 0, 4));
  // exact
  BOOST_TEST(is(pow(I(2, 3), zero), 1, 1) && is(pow(I(0, 3), zero), 1, 1) && is(pow(one, whole), 1, 1));
  BOOST_TEST(is(pow(I(T(0.3f), 7), one), T(0.3f), 7));
  // never across 1
  BOOST_TEST(pow(half_up, I(0, 5)).upper() == 1 && pow(half_up, I(-5, 0)).lower() == 1);
  BOOST_TEST(pow(I(2, 3), I(T(0.0001f), 1)).lower() >= 1 && pow(I(2, 3), I(-1, -T(0.0001f))).upper() <= 1);
  // unbounded; -0 is not a negative number
  BOOST_TEST(is(pow(I(0, 2), I(-1, 1)), 0, inf) && is(pow(whole, whole), 0, inf));
  BOOST_TEST(pow(I(nzero, T(0.5)), I(-1)).upper() == inf && pow(I(nzero, T(0.5)), I(-1)).lower() > 1);
  BOOST_TEST(is(pow(I(2, inf), I(-inf, 0)), 0, 1) && is(pow(I(0, 1), I(0, inf)), 0, 1));
  BOOST_TEST(pow(I(2), I(100000)).lower() <= (std::numeric_limits<T>::max)());
  BOOST_TEST(pow(I(2), I(100000)).upper() == inf);
  BOOST_TEST(pow(I(2), I(-100000)).lower() == 0 && pow(I(2), I(-100000)).upper() > 0);

  BOOST_TEST(subset(pi, il::pi<I>()) && width(pi) <= 100 * eps<T>());
  BOOST_TEST(empty(atan2(none, one)) && empty(atan2(one, none)) && empty(atan2(zero, zero)));
  BOOST_TEST(is(atan2(zero, I(1, 2)), 0, 0) && is(atan2(I(nzero), I(-2, -1)), pi_l, pi_u));
  BOOST_TEST(is(atan2(zero, I(-1, 1)), 0, pi_u) && is(atan2(zero, I(-1, 0)), pi_l, pi_u));
  // the negative x axis: touched from above, from below, crossed
  BOOST_TEST(is(atan2(I(nzero, 1), I(-1, 1)), 0, pi_u) && is(atan2(I(-1, 0), I(-1, 1)), -pi_u, pi_u));
  BOOST_TEST(is(atan2(I(-1, 1), I(-2, -1)), -pi_u, pi_u) && is(atan2(whole, whole), -pi_u, pi_u));
  I const right = atan2(whole, I(0, inf)), below = atan2(I(-1, 0), I(0, 1));
  BOOST_TEST(right.upper() > T(1.57) && right.upper() < T(1.58) && right.lower() == -right.upper());
  BOOST_TEST(below.lower() == right.lower() && below.upper() == 0);
}

// pow(x, y) for a number y
template<class I> void test_real_exponent()
{
  using T = typename I::base_type;
  T const inf = std::numeric_limits<T>::infinity();
  double const big = 1099511627776.; // 2^40 does not fit int
  auto const encloses = [](I const& z, double v)
  { return z.lower() <= v && v <= z.upper() && width(z) <= 64 * eps<T>() * T(v); };

  BOOST_TEST(encloses(pow(I(4), 0.5), 2) && encloses(pow(I(4), 0.5f), 2) && encloses(pow(I(4), 0.5L), 2));
  BOOST_TEST(encloses(pow(I(4), -1.5), 0.125) && encloses(pow(I(4), T(2.5)), 32));
  BOOST_TEST(equal(pow(I(2, 3), T(0.75)), pow(I(2, 3), I(T(0.75)))));
  // 0.1 is not a number of a shorter type; a variable has no excess precision
  double const tenth = 0.1;
  BOOST_TEST(subset(pow(I(2, 3), I(T(tenth))), pow(I(2, 3), tenth)));
  BOOST_TEST(empty(pow(I(-3, -2), 0.5)) && pow(I(-3, 4), 0.5).lower() == 0);

  // a whole number is the same as an int
  for (int k = -5; k <= 5; ++k)
    for (I const& x : { I(2, 3), I(-3, 2), I(-3, -2), I(0, 2), I(-2, 0) })
      BOOST_TEST(equal(pow(x, static_cast<double>(k)), pow(x, k)) &&
                 equal(pow(x, static_cast<float>(k)), pow(x, k)));

  // and so is one that does not fit
  BOOST_TEST(is(pow(I(-1), big), 1, 1) && is(pow(I(-1), big + 1), -1, -1));
  BOOST_TEST(is(pow(I(-1, 1), big + 1), -1, 1) && is(pow(I(-1, T(0.5)), big), 0, 1));
  BOOST_TEST(is(pow(I(-1, 0), -big - 1), -inf, -1) && is(pow(I(-1, T(-0.5)), big + 1), -1, 0));
  BOOST_TEST(pow(I(-2), big).upper() == inf && pow(I(-2), big + 1).lower() == -inf);

  BOOST_TEST(empty(pow(I::empty(), 0.5)) && empty(pow(I(2), std::numeric_limits<double>::quiet_NaN())));
}

template<class Rounding> void test()
{
  using T = decltype(Rounding().add_up(1, 1));
  using I = boost::numeric::interval<T, il::policies<il::save_state<Rounding>, il::checking_base<T> > >;
  test_table<I>();
  test_inclusion<I>();
  test_special<I>();
  test_real_exponent<I>();
  typename I::traits_type::rounding rnd BOOST_ATTRIBUTE_UNUSED;
  test_table<typename il::unprotect<I>::type>();
}

template<class T> void test_policies()
{
  test<il::rounded_transc_std<T> >();
  test<il::rounded_transc_opp<T> >();
}

int main()
{
  test_policies<float>();
  test_policies<double>();
  test_policies<long double>();
  return boost::report_errors();
}

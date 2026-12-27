/* Boost test/multiprecision.cpp
 * interval bounds other than float, double and long double
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/core/lightweight_test_trait.hpp>
#include <boost/multiprecision/cpp_bin_float.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#ifdef BOOST_NUMERIC_INTERVAL_TEST_FLOAT128
#include <boost/multiprecision/float128.hpp>
#endif
#ifdef BOOST_NUMERIC_INTERVAL_TEST_MPFR
#include <boost/multiprecision/mpfr.hpp>
#endif
#include <algorithm>
#include <iostream>
#include <limits>
#include <type_traits>
#include <vector>

namespace bn = boost::numeric;
namespace il = boost::numeric::interval_lib;
namespace mp = boost::multiprecision;
using rational = mp::cpp_rational;

// Exact types and types without directed rounding.
template<class T> using exact = bn::interval<T, il::policies<
  il::save_state_nothing<il::rounded_transc_exact<T> >, il::checking_base<T> > >;

template<class T> bool is(exact<T> const& x, T const& l, T const& u)
{
  return x.lower() == l && x.upper() == u;
}

int failures = 0;
template<class I, class R> void contains(char const* what, I const& z, R const& exact_value)
{
  if (!(R(z.lower()) <= exact_value && exact_value <= R(z.upper())) && ++failures <= 5)
    std::cerr << what << ": [" << z.lower() << "," << z.upper() << "] misses " << exact_value << "\n";
}

// + - * and what is built on them, against every pair of integers in the intervals
template<class T> void test_integer()
{
  using I = exact<T>;
  int const n = 4, step = 2;
  for (int a = -n; a <= n; a += step) for (int b = a; b <= n; b += step)
    for (int c = -n; c <= n; c += step) for (int d = c; d <= n; d += step)
    {
      I const x((T(a)), T(b)), y((T(c)), T(d)), z = fma(x, y, I(T(3)));
      BOOST_TEST(is<T>(x + y, T(a + c), T(b + d)) && is<T>(x - y, T(a - d), T(b - c)));
      BOOST_TEST(is<T>(-x, T(-b), T(-a)) && is<T>(hull(x, y), T((std::min)(a, c)), T((std::max)(b, d))));
      BOOST_TEST_EQ(overlap(x, y), a <= d && c <= b);
      BOOST_TEST_EQ(subset(x, y), c <= a && b <= d);
      I const p = x * y, i = intersect(x, y);
      BOOST_TEST_EQ(empty(i), !overlap(x, y));
      int lo = a * c, hi = lo;
      for (int s = a; s <= b; ++s) for (int t = c; t <= d; ++t)
      {
        lo = (std::min)(lo, s * t);
        hi = (std::max)(hi, s * t);
      }
      BOOST_TEST(is<T>(p, T(lo), T(hi)) && is<T>(z, T(lo + 3), T(hi + 3)));
      for (int s = a; s <= b; ++s)
      {
        contains("square", square(x), T(s * s));
        contains("abs", abs(x), T(s < 0 ? -s : s));
        contains("sign", sign(x), T((s > 0) - (s < 0)));
        contains("pow 3", pow(x, 3), T(s * s * s));
        contains("pow 4", pow(x, 4), T(s * s * s * s));
      }
    }
  BOOST_TEST(empty(I::empty() + I(T(1))) && empty(square(I::empty())));
}

// / as well, against exact rational points
template<class T> void test_quotient(rational const& relative_error)
{
  using I = exact<T>;
  std::vector<int> const v = { -6, -3, -1, 1, 2, 5 };
  for (int a : v) for (int b : v) for (int c : v) for (int d : v)
  {
    if (a > b || c > d || (c < 0 && d > 0)) continue;
    I const x((T(a)), T(b)), y((T(c)), T(d)), q = x / y, r = il::multiplicative_inverse(y), p = pow(y, -3);
    I const wide_q = widen(q, T(relative_error * 100)), wide_r = widen(r, T(relative_error * 100)),
            wide_p = widen(p, T(relative_error * 100));
    for (int s : v) for (int t : v)
    {
      if (s < a || s > b || t < c || t > d) continue;
      contains("quotient", wide_q, rational(s, t));
      contains("inverse", wide_r, rational(1, t));
      contains("pow -3", wide_p, rational(1, t * t * t));
    }
  }
}

template<class T> bool near(T const& x, T const& y)
{
  T const d = x - y, e = 200 * std::numeric_limits<T>::epsilon();
  return d <= e && -d <= e;
}

// pow(x, y) and atan2(y, x): every box contains its points, up to the error of the type
template<class T> void test_transcendental()
{
  using I = exact<T>;
  T const half = T(1) / 2, quarter = T(1) / 4, e = 1000 * std::numeric_limits<T>::epsilon();
  T const v[] = { T(-3), T(-1), T(-half), T(0), quarter, T(1), T(1 + half), T(4) };
  int const n = sizeof(v) / sizeof(v[0]);
  int checks = 0;
  for (int i = 0; i < n; ++i) for (int j = i; j < n; ++j)
    for (int k = 0; k < n; ++k) for (int l = k; l < n; ++l)
    {
      I const x(v[i], v[j]), y(v[k], v[l]);
      I const p = widen(pow(x, y), e), a = widen(atan2(x, y), e);
      for (int s = i; s <= j; ++s) for (int t = k; t <= l; ++t)
      {
        ++checks;
        if (v[s] > 0) contains("pow", p, T(pow(v[s], v[t])));
        else if (v[s] == 0 && v[t] > 0) contains("pow", p, T(0));
        if (v[s] != 0 || v[t] > 0) contains("atan2", a, T(atan2(v[s], v[t])));
      }
    }
  BOOST_TEST_GT(checks, 1000);

  I const one(T(1)), zero(T(0)), two(T(2));
  BOOST_TEST(empty(pow(zero, zero)) && empty(pow(I(T(-2), T(-1)), one)) && empty(atan2(zero, zero)));
  BOOST_TEST(is<T>(pow(zero, two), T(0), T(0)) && is<T>(pow(two, zero), T(1), T(1)));
  BOOST_TEST(near(T(pow(two, I(half)).lower()), T(sqrt(T(2)))));
  BOOST_TEST(near(pow(two, half).upper(), T(sqrt(T(2)))) && is<T>(pow(-two, T(3)), T(-8), T(-8)));
  T const pi = 4 * atan(T(1));
  I const left = atan2(zero, -one), all = atan2(I(T(-1), T(1)), I(T(-1), T(1)));
  BOOST_TEST(near(left.lower(), pi) && near(left.upper(), pi));
  BOOST_TEST(near(all.upper(), pi) && near(all.lower(), T(-pi)));
  BOOST_TEST(near(T(atan2(one, zero).upper()), T(pi / 2)));

  // the functions that pow and atan2 share their rounding classes with
  I const x(quarter, half);
  BOOST_TEST(near(exp(log(x)).lower(), quarter) && near(exp2(log2(x)).upper(), half));
  BOOST_TEST(near(exp10(log10(x)).lower(), quarter));
  contains("sin", sin(x), T(sin(half))); // wide: pi is only known as [3, 4] here
}

template<class T> void test_float()
{
  test_integer<T>();
  test_quotient<T>(rational(1, mp::pow(mp::cpp_int(10), std::numeric_limits<T>::digits10)));
  test_transcendental<T>();
}

// To a wider type the conversion is exact. To a built-in type Multiprecision has only
// explicit conversions, which round to nearest, so there must be no constructor for it.
template<class T> void test_conversion()
{
  using I = bn::interval<double>;
  BOOST_TEST_TRAIT_FALSE((std::is_constructible<I, T>));
  BOOST_TEST_TRAIT_FALSE((std::is_constructible<I, T, T>));
  exact<T> const x(-3), y(1, 7);
  BOOST_TEST(is<T>(x, T(-3), T(-3)) && is<T>(y, T(1), T(7)));
}

int main()
{
  test_integer<int>();
  test_integer<long long>();
  test_integer<mp::int128_t>();
  test_integer<mp::checked_int256_t>();
  test_integer<mp::cpp_int>();

  test_integer<rational>();
  test_quotient<rational>(0);

  test_float<mp::cpp_bin_float_50>();
  test_float<mp::cpp_bin_float_quad>();
  test_float<mp::cpp_dec_float_50>();
  test_float<mp::number<mp::cpp_bin_float<100>, mp::et_on> >();
#ifdef BOOST_NUMERIC_INTERVAL_TEST_FLOAT128
  test_float<mp::float128>();
#endif
#ifdef BOOST_NUMERIC_INTERVAL_TEST_MPFR
  test_float<mp::mpfr_float_50>();
#endif

  test_conversion<mp::cpp_int>();
  test_conversion<rational>();
  test_conversion<mp::cpp_bin_float_50>();
  test_conversion<mp::cpp_dec_float_50>();
  BOOST_TEST(is<mp::cpp_bin_float_50>(exact<mp::cpp_bin_float_50>(0.1), 0.1, 0.1));

  BOOST_TEST_EQ(failures, 0);
  return boost::report_errors();
}

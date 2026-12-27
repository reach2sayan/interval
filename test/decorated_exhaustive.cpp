/* Boost test/decorated_exhaustive.cpp
 * every decorated operation on every pair of edge-case datums
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

// Expected values are written from the clauses, not taken from the decorated headers.
#include <boost/numeric/interval/ext/decorated_functions.hpp>
#include <boost/numeric/interval/ext/decorated_interchange.hpp>
#include <boost/numeric/interval/ext/decorated_ops.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace bn = boost::numeric;
namespace dec = boost::numeric::interval_lib::decorations;
namespace il = boost::numeric::interval_lib;
using dec::decoration;

// 1788.1 defines double only; the others check that nothing depends on it
#ifndef BOOST_NUMERIC_INTERVAL_TEST_BOUND_TYPE
#define BOOST_NUMERIC_INTERVAL_TEST_BOUND_TYPE double
#endif
using T = BOOST_NUMERIC_INTERVAL_TEST_BOUND_TYPE;
using I = bn::interval<T,
    il::policies<il::save_state<il::rounded_transc_std<T> >, il::checking_base<T> > >;
using Any = dec::decorated<I>;

T const oo = std::numeric_limits<T>::infinity();
T const largest = (std::numeric_limits<T>::max)();

// A datum as the standard sees it: Empty has lo > hi, NaI has d == 0.
struct datum
{
  T lo, hi;
  int d;
  bool nai() const { return d == 0; }
  bool empty() const { return !(lo <= hi); }
  bool bounded() const { return !empty() && lo != -oo && hi != oo; }
};

std::ostream& operator<<(std::ostream& os, datum const& x)
{
  return os << "[" << x.lo << "," << x.hi << "]_" << x.d;
}

I bare(datum const& x) { return x.empty() ? I::empty() : I(x.lo, x.hi); }
Any make(datum const& x)
{
  return x.nai() ? Any(dec::make_nai<I>()) : dec::set_dec(bare(x), static_cast<decoration>(x.d));
}

std::vector<datum> all_datums()
{
  std::vector<datum> r;
  datum const nai = { 1, 0, 0 }, empty = { 1, 0, 4 };
  r.push_back(nai);
  r.push_back(empty); // 5.4: Empty is trv only
  T const v[] = { -oo, -largest, -1, -T(0), 0, 1, 4, largest, oo };
  for (T l : v)
    for (T u : v) {
      if (!(l <= u) || l == oo || u == -oo) continue;
      for (int d = 4; d <= 16; d += 4) {
        datum const x = { l, u, d };
        if (d < 16 || x.bounded()) r.push_back(x); // 5.4: com is bounded
      }
    }
  return r;
}

long checks = 0, failures = 0;
std::string current;

void require(bool ok, char const* what, datum const& x, datum const& y)
{
  ++checks;
  if (!ok && ++failures <= 20)
    std::cerr << current << "(" << x << ", " << y << "): " << what << "\n";
}

/*
 * Expected decoration, 5.2 and 5.6
 */

enum kind { everywhere, square_root, quotient, reciprocal, set_operation,
            logarithm, inverse_sine, area_cosine, area_tangent, tangent,
            power, angle };

int expected(kind k, datum const& x, datum const& y, bool unary, I const& r)
{
  if (x.nai() || (!unary && y.nai())) return 0;           // 5.3
  int local = 16;
  datum const& divisor = k == quotient ? y : x;
  if (k == set_operation) local = 4;                      // 5.7.1
  if (k == square_root && x.lo < 0) local = 4;            // Table 4.1: [0, oo)
  if ((k == quotient || k == reciprocal) && divisor.lo <= 0 && divisor.hi >= 0) local = 4;
  if (k == logarithm && x.lo <= 0) local = 4;             // (0, oo)
  if (k == inverse_sine && !(x.lo >= -1 && x.hi <= 1)) local = 4;
  if (k == area_cosine && x.lo < 1) local = 4;            // [1, oo)
  if (k == area_tangent && !(x.lo > -1 && x.hi < 1)) local = 4;
  if (k == power && !(x.lo > 0 || (x.lo == 0 && y.lo > 0))) local = 4;
  if (k == angle && y.lo < 0) {                           // atan2(x, y) jumps at x = 0, y < 0
    if (x.lo < 0 && x.hi >= 0) local = 8;                 // (5): f restricted to the box
    else if (x.lo == 0) local = 12;                       // (5): f at each point of it
  }
  if (k == angle && x.lo <= 0 && x.hi >= 0 && y.lo <= 0 && y.hi >= 0) local = 4;
  // of the datums, only [-1, 1] and its parts are certain to be free of poles
  if (k == tangent && !(x.lo >= -1 && x.hi <= 1) && !(x.lo == x.hi && x.hi == 4)) local = 4;
  if (x.empty() || (!unary && y.empty())) local = 4;      // (5): x must be nonempty
  bool const bounded = x.bounded() && (unary || y.bounded()) &&
                       r.lower() > -oo && r.upper() < oo;
  if (local == 16 && !bounded) local = 12;                // (5): com needs bounded x and f(x)
  int d = local < x.d ? local : x.d;                      // (10), the min-rule
  if (!unary && y.d < d) d = y.d;
  return d;
}

bool same_interval(I const& a, I const& b)
{
  return (bn::empty(a) && bn::empty(b)) || (a.lower() == b.lower() && a.upper() == b.upper());
}

/*
 * Operations: how to call the decorated and the existing version
 */

// (min)(x, y) suppresses argument-dependent lookup
using bn::min;
using bn::max;
using dec::min;
using dec::max;

#define UNARY(name, k, call)                                              \
  struct name {                                                           \
    static char const* text() { return #name; }                           \
    static kind const type = k;                                           \
    template<class T> auto operator()(T const& x) const -> decltype(call) \
    { return call; }                                                      \
  };
#define BINARY(name, k, call)                                             \
  struct name {                                                           \
    static char const* text() { return #name; }                           \
    static kind const type = k;                                           \
    template<class T, class U>                                            \
    auto operator()(T const& x, U const& y) const -> decltype(call)       \
    { return call; }                                                      \
  };

UNARY(op_neg, everywhere, -x)
UNARY(op_abs, everywhere, abs(x))
UNARY(op_square, everywhere, square(x))
UNARY(op_sqrt, square_root, sqrt(x))
UNARY(op_inverse, reciprocal, multiplicative_inverse(x))
UNARY(op_exp, everywhere, exp(x))
UNARY(op_log, logarithm, log(x))
UNARY(op_sin, everywhere, sin(x))
UNARY(op_cos, everywhere, cos(x))
UNARY(op_tan, tangent, tan(x))
UNARY(op_asin, inverse_sine, asin(x))
UNARY(op_acos, inverse_sine, acos(x))
UNARY(op_atan, everywhere, atan(x))
UNARY(op_sinh, everywhere, sinh(x))
UNARY(op_cosh, everywhere, cosh(x))
UNARY(op_tanh, everywhere, tanh(x))
UNARY(op_asinh, everywhere, asinh(x))
UNARY(op_acosh, area_cosine, acosh(x))
UNARY(op_atanh, area_tangent, atanh(x))
UNARY(op_exp2, everywhere, exp2(x))
UNARY(op_exp10, everywhere, exp10(x))
UNARY(op_log2, logarithm, log2(x))
UNARY(op_log10, logarithm, log10(x))
BINARY(op_add, everywhere, x + y)
BINARY(op_sub, everywhere, x - y)
BINARY(op_mul, everywhere, x * y)
BINARY(op_div, quotient, x / y)
BINARY(op_pow, power, pow(x, y))
BINARY(op_atan2, angle, atan2(x, y))
BINARY(op_min, everywhere, (min)(x, y))
BINARY(op_max, everywhere, (max)(x, y))
BINARY(op_intersect, set_operation, intersect(x, y))
BINARY(op_hull, set_operation, hull(x, y))

template<class B> bool above_bound(decoration d)
{
  return std::is_same<B, dec::any_dec_t>::value ||
         (std::is_same<B, dec::ill_dec_t>::value ? d == decoration::ill
          : d >= (std::is_same<B, dec::com_dec_t>::value ? decoration::com :
                  std::is_same<B, dec::dac_dec_t>::value ? decoration::dac :
                  std::is_same<B, dec::def_dec_t>::value ? decoration::def : decoration::trv));
}

int seen[17];

// r is the decorated result, b what the existing function returns
template<class B>
void check(kind k, dec::decorated<I, B> const& r, I const& b, datum const& x, datum const& y,
           bool unary)
{
  require(dec::test_exceptions() == 0, "raised an exception", x, y);
  int const d = static_cast<int>(decoration_part(r)), e = expected(k, x, y, unary, b);
  ++seen[d];
  require(d == e, "decoration", x, y);
  require(is_nai(r) == (x.nai() || (!unary && y.nai())), "NaI", x, y);
  require(above_bound<B>(decoration_part(r)), "below the static bound", x, y);
  I const i = interval_part(r);
  require(dec::test_exceptions() == (e == 0 ? unsigned(dec::intvl_part_of_nai) : 0u),
          "interval_part flag", x, y);
  dec::clear_exceptions();
  require(same_interval(i, e == 0 ? I::empty() : b), "interval part", x, y);
  bool const empty = bn::empty(i), bounded = !empty && i.lower() > -oo && i.upper() < oo;
  require(!(empty && d > 4) && !(d == 16 && !bounded), "forbidden pair", x, y); // 5.4
}

/*
 * visit gives each argument its strongest static type
 */

template<class Op> struct typed_unary
{
  datum const& dx;
  template<class B> void operator()(dec::decorated<I, B> const& x) const
  {
    require(above_bound<B>(decoration_part(x)), "visit type", dx, dx);
    check(Op::type, Op()(x), Op()(bare(dx)), dx, dx, true);
  }
};

template<class Op, class B> struct typed_second
{
  datum const& dx;
  datum const& dy;
  dec::decorated<I, B> const& x;
  template<class C> void operator()(dec::decorated<I, C> const& y) const
  {
    check(Op::type, Op()(x, y), Op()(bare(dx), bare(dy)), dx, dy, false);
  }
};

template<class Op> struct typed_first
{
  datum const& dx;
  datum const& dy;
  Any const& y;
  template<class B> void operator()(dec::decorated<I, B> const& x) const
  {
    typed_second<Op, B> const next = { dx, dy, x };
    visit(next, y);
  }
};

template<class Op> void run_unary(std::vector<datum> const& all)
{
  current = Op::text();
  for (datum const& x : all) {
    Any const a = make(x);
    check(Op::type, Op()(a), Op()(bare(x)), x, x, true);
    typed_unary<Op> const t = { x };
    visit(t, a);
  }
}

template<class Op> void run_binary(std::vector<datum> const& all)
{
  current = Op::text();
  for (datum const& x : all)
    for (datum const& y : all) {
      Any const a = make(x), b = make(y);
      check(Op::type, Op()(a, b), Op()(bare(x), bare(y)), x, y, false);
      typed_first<Op> const t = { x, y, b };
      visit(t, a);
    }
}

/*
 * Numeric and boolean functions, 6.7.6 and 6.7.7
 */

bool same_number(T x, T y)
{
  return x != x ? y != y : x == y && std::signbit(x) == std::signbit(y);
}

bool strictly(T x, T y) // <' of Table 4.5
{
  return x < y || (x == y && (x == oo || x == -oo));
}

// 7.3 is binary64 only
template<class P>
void check_interchange(dec::decorated<bn::interval<double, P> > const& a, datum const& x)
{
  using J = bn::interval<double, P>;
  using boost::endian::order;
  dec::decorated<J> const c = dec::from_octets<order::big, J>(dec::to_octets<order::big>(a));
  require(same_number(dec::inf(c), dec::inf(a)) && same_number(dec::sup(c), dec::sup(a)) &&
          decoration_part(c) == decoration_part(a), "interchange", x, x);
}
template<class J> void check_interchange(dec::decorated<J> const&, datum const&) {}

void run_functions(std::vector<datum> const& all)
{
  T const nan = std::numeric_limits<T>::quiet_NaN();
  current = "functions";
  for (datum const& x : all) {
    Any const a = make(x);
    I const b = bare(x);
    bool const none = x.nai() || x.empty();
    require(same_number(dec::inf(a), x.nai() ? nan : x.empty() ? oo : x.lo == 0 ? -T(0) : x.lo),
            "inf", x, x);
    require(same_number(dec::sup(a), x.nai() ? nan : x.empty() ? -oo : x.hi == 0 ? T(0) : x.hi),
            "sup", x, x);
    T const n[] = { dec::mid(a), dec::rad(a), dec::wid(a), dec::mag(a), dec::mig(a) };
    T const m[] = { dec::mid(b), dec::rad(b), dec::wid(b), dec::mag(b), dec::mig(b) };
    for (int k = 0; k < 5; ++k) {
      require((n[k] != n[k]) == none, "NaN exactly for Empty and NaI", x, x);
      require(none || same_number(n[k], m[k]), "numeric function", x, x);
      require(none || k == 0 || !std::signbit(n[k]), "negative or -0", x, x);
    }
    if (!none) {
      T const lo = std::fabs(x.lo), hi = std::fabs(x.hi);
      require(n[3] == (lo < hi ? hi : lo), "mag", x, x);
      require(n[4] == (x.lo <= 0 && x.hi >= 0 ? 0 : lo < hi ? lo : hi), "mig", x, x);
      require(x.lo <= n[0] && n[0] <= x.hi && std::fabs(n[0]) != oo, "mid", x, x);
      require(x.bounded() || (n[1] == oo && n[2] == oo), "rad, wid", x, x);
    }
    require(dec::is_empty(a) == (!x.nai() && x.empty()), "is_empty", x, x);
    require(dec::is_entire(a) == (!none && x.lo == -oo && x.hi == oo), "is_entire", x, x);
    require(is_nai(a) == x.nai(), "is_nai", x, x);

    check_interchange(a, x);

    for (datum const& y : all) {
      Any const q = make(y);
      bool const e = x.empty(), f = y.empty(), ok = !x.nai() && !y.nai();
      bool const equal = e || f ? e && f : x.lo == y.lo && x.hi == y.hi;
      bool const subset = e || (!f && y.lo <= x.lo && x.hi <= y.hi);
      bool const interior = e || (!f && strictly(y.lo, x.lo) && strictly(x.hi, y.hi));
      bool const disjoint = e || f || x.hi < y.lo || y.hi < x.lo;
      require(dec::equal(a, q) == (ok && equal), "equal", x, y);
      require(dec::subset(a, q) == (ok && subset), "subset", x, y);
      require(dec::interior(a, q) == (ok && interior), "interior", x, y);
      require(dec::disjoint(a, q) == (ok && disjoint), "disjoint", x, y);
    }
  }
  datum const none = { 0, 0, 0 };
  require(dec::test_exceptions() == 0, "raised an exception", none, none);
}

// Newton's iteration for the root of 2: one type for every step
void run_loop()
{
  Any x = dec::new_dec(I(1, 2));
  dec::decorated<I, dec::com_dec_t> const half_num = dec::constant<I, 1>(),
                                             two = dec::constant<I, 2>();
  for (int k = 0; k < 10; ++k) {
    Any const m = dec::new_dec(I(dec::mid(x)));
    x = intersect(x, m - (m * m - two) / (two * x));
    if (is_nai(x) || dec::is_empty(x)) break;
    x = dec::set_dec(interval_part(x), decoration::com); // 5.7.1: the user restores it
  }
  Any const root = sqrt(half_num * two);
  BOOST_TEST(dec::subset(root, x));
  BOOST_TEST(decoration_part(x) == decoration::com);
  BOOST_TEST_LT(dec::wid(x), 32 * std::numeric_limits<T>::epsilon());
}

int main()
{
  dec::clear_exceptions();
  std::vector<datum> const all = all_datums();

  run_unary<op_neg>(all);
  run_unary<op_abs>(all);
  run_unary<op_square>(all);
  run_unary<op_sqrt>(all);
  run_unary<op_inverse>(all);
  run_unary<op_exp>(all);
  run_unary<op_log>(all);
  run_unary<op_sin>(all);
  run_unary<op_cos>(all);
  run_unary<op_tan>(all);
  run_unary<op_asin>(all);
  run_unary<op_acos>(all);
  run_unary<op_atan>(all);
  run_unary<op_sinh>(all);
  run_unary<op_cosh>(all);
  run_unary<op_tanh>(all);
  run_unary<op_asinh>(all);
  run_unary<op_acosh>(all);
  run_unary<op_atanh>(all);
  run_unary<op_exp2>(all);
  run_unary<op_exp10>(all);
  run_unary<op_log2>(all);
  run_unary<op_log10>(all);
  run_binary<op_add>(all);
  run_binary<op_sub>(all);
  run_binary<op_mul>(all);
  run_binary<op_div>(all);
  run_binary<op_pow>(all);
  run_binary<op_atan2>(all);
  run_binary<op_min>(all);
  run_binary<op_max>(all);
  run_binary<op_intersect>(all);
  run_binary<op_hull>(all);
  run_functions(all);
  run_loop();

  std::cout << all.size() << " datums, " << checks << " checks, results: " << seen[16] << " com, "
            << seen[12] << " dac, " << seen[8] << " def, " << seen[4] << " trv, "
            << seen[0] << " NaI\n";
  BOOST_TEST_EQ(failures, 0);
  for (int d = 0; d <= 16; d += 4) BOOST_TEST_GT(seen[d], 0);
  return boost::report_errors();
}

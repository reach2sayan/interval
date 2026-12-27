/* Boost test/decorated_ops.cpp
 * decorated operations and their layers
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval/ext/decorated_functions.hpp>
#include <boost/numeric/interval/ext/decorated_ops.hpp>
#include <boost/core/bit.hpp>
#include <boost/core/lightweight_test.hpp>
#include <algorithm>
#include <cfloat>

using namespace boost::numeric::interval_lib::decorations;
namespace il = boost::numeric::interval_lib;

using I = boost::numeric::interval<double,
    il::policies<il::save_state<il::rounded_transc_std<double> >, il::checking_base<double> > >;
using Any = decorated<I>;
using Trv = decorated<I, trv_dec_t>;
using Dac = decorated<I, dac_dec_t>;
using Com = decorated<I, com_dec_t>;
using Nai = nai<I>;

constexpr double oo = std::numeric_limits<double>::infinity();
decoration const trv = decoration::trv, def = decoration::def,
                 dac = decoration::dac, com = decoration::com;

template<class R, class T> constexpr bool is(T const&) { return std::is_same<R, T>::value; }

template<class B> void check(int line, decorated<I, B> const& x, double l, double u, decoration d)
{
  I const i = interval_part(x);
  if (!BOOST_TEST(i.lower() == l && i.upper() == u && decoration_part(x) == d))
    std::cerr << "  line " << line << ": [" << i.lower() << "," << i.upper() << "] "
              << int(decoration_part(x)) << "\n";
}
template<class B> void check_empty(int line, decorated<I, B> const& x)
{
  if (!BOOST_TEST(boost::numeric::empty(interval_part(x)) && decoration_part(x) == trv))
    std::cerr << "  line " << line << "\n";
}
#define CHECK(...) check(__LINE__, __VA_ARGS__)
#define CHECK_EMPTY(x) check_empty(__LINE__, x)

Any dec(double l, double u, decoration d = com) { return set_dec(I(l, u), d); }

// Any function on bare intervals can be decorated.
template<class J> J sum3(J const& x, J const& y, J const& z) { return x + y + z; }
int count = 0;
I counted(I const& x) { ++count; return x; }
I sqrt_plus_1(I const& x) { return sqrt(x) + 1.0; }

template<class X> void test_std_names(X const& x)
{
  BOOST_USING_STD_MIN();
  BOOST_USING_STD_MAX();
  BOOST_TEST(is<X>(min BOOST_PREVENT_MACRO_SUBSTITUTION (x, x)));
  BOOST_TEST(is<X>(max BOOST_PREVENT_MACRO_SUBSTITUTION (x, x)));
}

static_assert(detail::weaker(com) == com && detail::weaker(com, trv, dac) == trv, "");
static_assert(detail::reasons(undefined_operation, 0, invalid_operand) == 5, "");
static_assert(continuous_everywhere::defined(1) && continuous_everywhere::continuous(1), "");
static_assert(!no_point_function::defined(1) && nonnegative::continuous(1), "");
static_assert(detail::plus_zero(-2.0) == -2 && detail::nan<double>() != detail::nan<double>(), "");
static_assert(detail::less_or_same_infinity(oo, oo) && !detail::less_or_same_infinity(1., 1.), "");

struct jumps_at_zero: continuous_everywhere
{
  using always_continuous = std::false_type;
  static bool continuous(I const&, I const& x) { return !zero_in(x); }
};

// Bit k stands for the decoration 4 * k.
using bounds = boost::mp11::mp_list<com_dec_t, dac_dec_t, def_dec_t, trv_dec_t, ill_dec_t,
                                    any_dec_t>;

template<class Tag> struct mask
{ static constexpr unsigned value = (31u << (static_cast<int>(Tag::value()) / 4)) & 31u; };
template<> struct mask<ill_dec_t> { static constexpr unsigned value = 1; };
template<> struct mask<any_dec_t> { static constexpr unsigned value = 31; };

struct tightest
{
  unsigned needed; int& size;
  template<class Tag> void operator()(boost::mp11::mp_identity<Tag>) const
  {
    if ((needed & ~mask<Tag>::value) == 0)
      size = (std::min)(size, boost::core::popcount(mask<Tag>::value));
  }
};

// The bound must hold for every possible result, and no other bound may be tighter.
template<class Bound> void check_bound(unsigned needed)
{
  int size = 5;
  boost::mp11::mp_for_each<boost::mp11::mp_transform<boost::mp11::mp_identity, bounds> >(
    tightest{needed, size});
  BOOST_TEST_EQ(needed & ~mask<Bound>::value, 0u);
  BOOST_TEST_EQ(boost::core::popcount(mask<Bound>::value), size);
}

struct check_pair
{
  template<class A, class B> void operator()(boost::mp11::mp_list<A, B>) const
  {
    unsigned const a = mask<A>::value, b = mask<B>::value;
    unsigned both = 0;
    for (int i = 0; i < 5; ++i)
      for (int j = 0; j < 5; ++j)
        if ((a >> i & 1) && (b >> j & 1)) both |= 1u << (std::min)(i, j);
    check_bound<weakest<A, B> >(both);
  }
};

void test_static_bounds()
{
  boost::mp11::mp_for_each<
    boost::mp11::mp_product<boost::mp11::mp_list, bounds, bounds> >(check_pair());
}

// Expected decorations straight from the definition, on a grid of eighths.
template<class F, class G> void check_steps(int line, F f, G g)
{
  for (int l = -24; l <= 24; ++l)
    for (int u = l; u <= 24; ++u)
    {
      bool constant = true;
      for (int k = l; k <= u; ++k) constant = constant && g(k / 8.0) == g(l / 8.0);
      bool const around = constant && g((l - 0.5) / 8) == g(l / 8.0) && g((u + 0.5) / 8) == g(l / 8.0);
      check(line, f(dec(l / 8.0, u / 8.0)), g(l / 8.0), g(u / 8.0),
            around ? com : constant ? dac : def);
    }
  BOOST_TEST(is_nai(f(Any(make_nai<I>()))));
  BOOST_TEST(decoration_part(f(Any(empty<I>()))) == trv);
  BOOST_TEST(decoration_part(f(dec(1, 1, trv))) == trv);
  BOOST_TEST(decoration_part(f(dec(-oo, oo, dac))) == def);
  double const large = 9007199254740994.0; // 2^53 + 2: neighbours are 2 apart
  bool const at_integers = g(0.875) != g(1) || g(1.125) != g(1);
  check(line, f(dec(large, large)), g(large), g(large), at_integers ? dac : com);
}

int main()
{
  test_static_bounds();
  clear_exceptions();

  CHECK(dec(1, 2) + dec(3, 5), 4, 7, com);
  CHECK(dec(1, 2) - dec(3, 5), -4, -1, com);
  CHECK(dec(1, 2) * dec(-3, 5), -6, 10, com);
  CHECK(dec(1, 2) / dec(4, 8), 0.125, 0.5, com);
  CHECK(-dec(1, 2), -2, -1, com);
  CHECK(abs(dec(-3, 2)), 0, 3, com);
  CHECK(square(dec(-3, 2)), 0, 9, com);
  CHECK((min)(dec(1, 5), dec(2, 3)), 1, 3, com);
  CHECK((max)(dec(1, 5), dec(2, 3)), 2, 5, com);
  CHECK(multiplicative_inverse(dec(2, 4)), 0.25, 0.5, com);

  // same interval, different decoration
  CHECK(sqrt(dec(-1, 4)), 0, 2, trv);
  CHECK(sqrt(dec(0, 4)), 0, 2, com);
  CHECK(sqrt(dec(-0.0, 4)), 0, 2, com);
  CHECK(sqrt(dec(0, oo)), 0, oo, dac);
  CHECK_EMPTY(sqrt(dec(-4, -1)));

  CHECK(dec(1, 2) / dec(0, 1), 1, oo, trv);
  CHECK(dec(1, 2) / dec(-1, 1), -oo, oo, trv);
  CHECK_EMPTY(dec(1, 2) / dec(0, 0));
  CHECK_EMPTY(multiplicative_inverse(dec(0, 0)));
  CHECK(multiplicative_inverse(dec(0, 1)), 1, oo, trv);

  // overflow
  CHECK(dec(0, DBL_MAX) + dec(0, DBL_MAX), 0, oo, dac);
  CHECK(square(dec(0, DBL_MAX)), 0, oo, dac);
  CHECK(dec(1, 2) / dec(std::numeric_limits<double>::denorm_min(), 1), 1, oo, dac);

  // min-rule
  CHECK(dec(1, 2, def) + dec(3, 5), 4, 7, def);
  CHECK(dec(1, 2) + dec(3, 5, trv), 4, 7, trv);
  CHECK(sqrt(dec(-1, 4, def)), 0, 2, trv);
  CHECK(sqrt(dec(1, 4, dac)), 1, 2, dac);

  // set operations are always trv
  CHECK(intersect(dec(1, 3), dec(2, 4)), 2, 3, trv);
  CHECK(hull(dec(1, 2), dec(3, 4)), 1, 4, trv);
  CHECK_EMPTY(intersect(dec(1, 2), dec(3, 4)));
  CHECK(hull(empty<I>(), dec(3, 4)), 3, 4, trv);
  CHECK_EMPTY(empty<I>() + dec(1, 2));
  CHECK_EMPTY((min)(empty<I>(), dec(1, 2)));

  // static bounds
  Com const c = constant<I, 2>();
  Dac const e = entire<I>();
  Any const a = dec(1, 2);
  Nai const n = make_nai<I>();
  BOOST_TEST(is<Com>(-c) && is<Com>(abs(c)) && is<Com>((min)(c, c)) && is<Com>((max)(c, c)));
  BOOST_TEST(is<Dac>(c + c) && is<Dac>(c - e) && is<Dac>(c * e) && is<Dac>(square(c)));
  BOOST_TEST(is<Dac>((min)(c, e)) && is<Dac>(-e));
  BOOST_TEST(is<Trv>(sqrt(c)) && is<Trv>(c / c) && is<Trv>(multiplicative_inverse(c)));
  BOOST_TEST(is<Trv>(hull(c, c)) && is<Trv>(intersect(c, e)) && is<Trv>(c + empty<I>()));
  BOOST_TEST(is<Any>(a + c) && is<Any>(sqrt(a)) && is<Any>(hull(a, c)));
  BOOST_TEST(is<Nai>(n + c) && is<Nai>(c / n) && is<Nai>(sqrt(n)) && is<Nai>(hull(a, n)));
  CHECK(c + c, 4, 4, com); // stronger than its static bound

  // NaI propagates, silently
  Any const bad = n;
  BOOST_TEST(is_nai(bad + a) && is_nai(a - bad) && is_nai(a * bad) && is_nai(bad / a));
  BOOST_TEST(is_nai(-bad) && is_nai(abs(bad)) && is_nai(square(bad)) && is_nai(sqrt(bad)));
  BOOST_TEST(is_nai(multiplicative_inverse(bad)) && is_nai((min)(a, bad)) && is_nai((max)(bad, a)));
  BOOST_TEST(is_nai(intersect(a, bad)) && is_nai(hull(bad, a)) && is_nai(hull(empty<I>(), bad)));
  BOOST_TEST_EQ(test_exceptions(), 0u);
  BOOST_TEST(boost::numeric::empty(interval_part(hull(bad, a)))); // NaI is (Empty, ill)
  Any const undefined = nums_to_interval<I>(2, 1), invalid = new_dec(I(oo, oo));
  BOOST_TEST_EQ(nai_reason(sqrt(-undefined) * a), unsigned(undefined_operation));
  BOOST_TEST_EQ(nai_reason(a + undefined), nai_reason(undefined + a));
  BOOST_TEST_EQ(nai_reason(undefined + invalid), unsigned(undefined_operation | invalid_operand));
  BOOST_TEST_EQ(nai_reason(a + a), 0u);
  clear_exceptions();

  // decorate on user functions
  CHECK(decorate<continuous_everywhere>(sum3, a, c, c), 5, 6, com);
  CHECK(decorate<continuous_everywhere>(sum3, a, e, c), -oo, oo, dac);
  BOOST_TEST(is<Dac>(decorate<continuous_everywhere>(sum3, c, e, c)));
  BOOST_TEST(is<Any>(decorate<continuous_everywhere>(sum3, c, a, e)));
  BOOST_TEST(is<Nai>(decorate<continuous_everywhere>(sum3, a, n, c)));
  BOOST_TEST(is<Com>(decorate<continuous_everywhere, stays_bounded>(counted, c)));
  BOOST_TEST_EQ(count, 1);
  CHECK(decorate<nonnegative>(sqrt_plus_1, a),
        2, 2.4142135623730954, com);

  check_steps(__LINE__, [](Any const& x) { return sign(x); },
              [](double x) { return double(x > 0) - double(x < 0); });
  check_steps(__LINE__, [](Any const& x) { return floor(x); },
              [](double x) { return double(std::floor(x)); });
  check_steps(__LINE__, [](Any const& x) { return ceil(x); },
              [](double x) { return double(std::ceil(x)); });
  check_steps(__LINE__, [](Any const& x) { return trunc(x); },
              [](double x) { return double(x < 0 ? std::ceil(x) : std::floor(x)); });
  check_steps(__LINE__, [](Any const& x) { return round_ties_to_even(x); },
              [](double x) { return double(x - std::remainder(x, 1.0)); });
  check_steps(__LINE__, [](Any const& x) { return round_ties_to_away(x); },
              [](double x) { return double(x < 0 ? std::ceil(x - 0.5) : std::floor(x + 0.5)); });
  // the ends of the domains
  double const below_one = 1 - DBL_EPSILON / 2;
  auto const decoration_of = [](Any const& x) { return decoration_part(x); };
  BOOST_TEST(decoration_of(log(dec(DBL_MIN, 1))) == com && decoration_of(log(dec(0, 1))) == trv);
  BOOST_TEST(decoration_of(log(dec(1, oo))) == dac && decoration_of(acosh(dec(1, 2))) == com);
  BOOST_TEST(decoration_of(acosh(dec(below_one, 2))) == trv);
  BOOST_TEST(decoration_of(asin(dec(-1, 1))) == com && decoration_of(acos(dec(-1, 1))) == com);
  BOOST_TEST(decoration_of(asin(dec(-1, 1 + DBL_EPSILON))) == trv);
  BOOST_TEST(decoration_of(atanh(dec(-below_one, below_one))) == com);
  BOOST_TEST(decoration_of(atanh(dec(0, 1))) == trv && decoration_of(atanh(dec(-1, 0))) == trv);
  // tan has a pole in [1.5, 1.6] and in [1.6, 4.8], but none in [1.6, 4.7]
  BOOST_TEST(decoration_of(tan(dec(1.5, 1.6))) == trv && decoration_of(tan(dec(1.6, 4.8))) == trv);
  BOOST_TEST(decoration_of(tan(dec(1.6, 4.7))) == com && decoration_of(tan(dec(0, oo))) == trv);
  BOOST_TEST(decoration_of(exp(dec(0, 1000))) == dac && decoration_of(sin(dec(0, oo))) == dac);
  BOOST_TEST(is<Com>(sin(c)) && is<Com>(cos(c)) && is<Com>(atan(c)) && is<Com>(tanh(c)));
  BOOST_TEST(is<Com>(asinh(c)) && is<Dac>(exp(c)) && is<Dac>(sinh(c)) && is<Dac>(cosh(c)));
  BOOST_TEST(is<Dac>(exp2(c)) && is<Dac>(exp10(c)) && is<Trv>(log2(c)) && is<Trv>(log10(c)));
  BOOST_TEST(is<Trv>(log(c)) && is<Trv>(tan(c)) && is<Trv>(asin(c)) && is<Trv>(atanh(c)));

  // next to a jump, but not on it
  CHECK(sign(dec(DBL_MIN, 1)), 1, 1, com);
  CHECK(round_ties_to_even(dec(1, 1.5 - DBL_EPSILON)), 1, 1, com);
  using Def = decorated<I, def_dec_t>;
  BOOST_TEST(is<Def>(floor(c)) && is<Def>(sign(c)));

  // each layer adds one level to the one it wraps
  using L0 = layer<trv_dec_t, continuous_everywhere, stays_bounded>;
  using L1 = layer<def_dec_t, continuous_everywhere, stays_bounded>;
  using L2 = layer<dac_dec_t, continuous_everywhere, stays_bounded>;
  using L3 = layer<com_dec_t, continuous_everywhere, stays_bounded>;
  I const b(1, 2);
  detail::function_of<I, I> const id = [](I const& x) { return x; };
  BOOST_TEST(decoration_part(L0::apply(id, b)) == trv);
  BOOST_TEST(decoration_part(L1::apply(id, b)) == def);
  BOOST_TEST(decoration_part(L2::apply(id, b)) == dac);
  BOOST_TEST(decoration_part(L3::apply(id, b)) == com);
  BOOST_TEST(decoration_part(L3::apply(id, I(1, oo))) == dac);
  BOOST_TEST(decoration_part(L3::apply(id, I::empty())) == trv);
  // a bounded result of an unbounded input, and a function that jumps
  detail::function_of<I, I> const one = [](I const&) { return I(1); };
  BOOST_TEST(decoration_part(L3::apply(one, I(1, oo))) == dac);
  BOOST_TEST(decoration_part(layers<jumps_at_zero, stays_bounded>::apply(one, I(-1, 1))) == def);
  BOOST_TEST(decoration_part(layers<jumps_at_zero, stays_bounded>::apply(one, b)) == com);
  BOOST_TEST((std::is_same<L0::bound, trv_dec_t>::value));
  BOOST_TEST((std::is_same<L1::bound, def_dec_t>::value));
  BOOST_TEST((std::is_same<L2::bound, dac_dec_t>::value));
  BOOST_TEST((std::is_same<L3::bound, com_dec_t>::value));
  BOOST_TEST((std::is_same<layers<nonnegative, stays_bounded>::bound, trv_dec_t>::value));

  // opt-in: bare and decorated intervals do not mix
  BOOST_TEST((!std::is_convertible<I, Any>::value && !std::is_convertible<Any, I>::value));

  // the argument type selects: bare calls stay bare, even with this header included
  BOOST_TEST(is<I>(sqrt(I(1, 4))) && is<I>(I(1, 2) + I(1, 2)) && is<I>(hull(I(1, 2), I(3, 4))));

  test_std_names(Any(a));
  test_std_names(c);

  return boost::report_errors();
}

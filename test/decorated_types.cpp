/* Boost test/decorated_types.cpp
 * decorated intervals: tags, NaI, exceptions, constructors, visit
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval/ext/decorated.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cfloat>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace boost::numeric::interval_lib::decorations;
namespace il = boost::numeric::interval_lib;

using I = boost::numeric::interval<double,
    il::policies<il::save_state<il::rounded_transc_std<double> >, il::checking_base<double> > >;
using Any = decorated<I>;
using Trv = decorated<I, trv_dec_t>;
using Def = decorated<I, def_dec_t>;
using Dac = decorated<I, dac_dec_t>;
using Com = decorated<I, com_dec_t>;
using Nai = nai<I>;

double const inf = std::numeric_limits<double>::infinity();
double const nan_ = std::numeric_limits<double>::quiet_NaN();

// order (10)
static_assert(decoration::com > decoration::dac && decoration::dac > decoration::def &&
              decoration::def > decoration::trv && decoration::trv > decoration::ill, "");

// conversions only weaken, and NaI is disjoint from the others
template<class From, class To> constexpr bool conv()
{
  return std::is_convertible<From, To>::value;
}
static_assert(conv<Com, Dac>() && conv<Dac, Def>() && conv<Def, Trv>() && conv<Trv, Any>() &&
              conv<Com, Any>() && conv<Nai, Any>(), "");
static_assert(!conv<Any, Trv>() && !conv<Trv, Def>() && !conv<Def, Dac>() && !conv<Dac, Com>(), "");
static_assert(!conv<Nai, Trv>() && !conv<Nai, Com>() && !conv<Any, Nai>() && !conv<Trv, Nai>(), "");
static_assert(!std::is_constructible<Com, Dac>::value && !std::is_assignable<Dac&, Trv>::value &&
              !std::is_constructible<Com, I, decoration>::value && !conv<I, Any>(), "");
struct packed { I x; unsigned char decoration, reason; };
static_assert(sizeof(Any) == sizeof(packed) && sizeof(Com) == sizeof(packed) &&
              sizeof(Nai) == sizeof(packed), "");
// a stronger object is never assigned through a weaker type
static_assert(!conv<Com&, Any&>() && !std::is_assignable<Trv&, Com>::value &&
              !std::is_assignable<Com&, Com>::value && std::is_assignable<Any&, Com>::value, "");

template<class R, class... T> constexpr bool weak()
{
  return std::is_same<R, weakest<T...> >::value;
}
static_assert(detail::satisfies(decoration::com, trv_dec_t()) &&
              !detail::satisfies(decoration::trv, def_dec_t()) &&
              detail::satisfies(decoration::ill, any_dec_t()) &&
              !detail::satisfies(decoration::trv, ill_dec_t()), "");
// the nearest base wins
static_assert(std::is_base_of<Dac, Com>::value &&
              std::is_base_of<Trv, Dac>::value && !std::is_base_of<Trv, Nai>::value, "");
static_assert(weak<dac_dec_t, com_dec_t, dac_dec_t>() &&
              weak<dac_dec_t, dac_dec_t, com_dec_t>() && weak<def_dec_t, def_dec_t>(), "");
static_assert(weak<any_dec_t, any_dec_t, com_dec_t>() &&
              weak<any_dec_t, trv_dec_t, any_dec_t>(), "");
static_assert(weak<ill_dec_t, ill_dec_t, any_dec_t>() &&
              weak<ill_dec_t, any_dec_t, com_dec_t, ill_dec_t>(), "");
static_assert(weak<trv_dec_t, com_dec_t, trv_dec_t, dac_dec_t>(), "");

// new_dec and set_dec take an interval and nothing else
template<class T> using new_dec_t = decltype(new_dec(std::declval<T>()));
template<class T> using set_dec_t = decltype(set_dec(std::declval<T>(), decoration::trv));
using boost::mp11::mp_valid;
static_assert(mp_valid<new_dec_t, I>::value && mp_valid<set_dec_t, I>::value, "");
static_assert(!mp_valid<new_dec_t, int>::value && !mp_valid<new_dec_t, double>::value &&
              !mp_valid<new_dec_t, Any>::value && !mp_valid<set_dec_t, int>::value, "");

Any make(double l, double u, decoration d) { return set_dec(I(l, u), d); }

void test_visit()
{
  std::vector<Any> all;
  all.push_back(make_nai<I>());
  all.push_back(make(1, 2, decoration::trv));
  all.push_back(make(1, 2, decoration::def));
  all.push_back(make(1, 2, decoration::dac));
  all.push_back(make(1, 2, decoration::com));

  int const full[]   = { 0, 1, 1, 3, 3 };
  int const catch_[] = { 9, 9, 9, 3, 3 };
  int const each[]   = { 0, 1, 2, 3, 4 };
  int const mixed[]  = { 0, 9, 2, 2, 2 };
  for (int k = 0; k < 5; ++k) {
    BOOST_TEST_EQ(full[k], visit(make_overloads(
      [](Dac const&) { return 3; }, [](Trv const&) { return 1; },
      [](Nai const&) { return 0; }), all[k]));
    BOOST_TEST_EQ(catch_[k], visit(make_overloads(
      [](Any const&) { return 9; }, [](Dac const&) { return 3; }), all[k]));
    BOOST_TEST_EQ(each[k], visit(make_overloads(
      [](Nai) { return 0; }, [](Trv) { return 1; }, [](Def) { return 2; },
      [](Dac) { return 3; }, [](Com) { return 4; }), all[k]));
    BOOST_TEST_EQ(mixed[k], visit(make_overloads(
      [](Def const&) { return 2; }, [](Any const&) { return 9; },
      [](Nai const&) { return 0; }), all[k]));
  }

  // a strong static bound needs no NaI handler
  Dac const e = entire<I>();
  BOOST_TEST_EQ(3, visit(make_overloads([](Dac const&) { return 3; }), e));
  BOOST_TEST_EQ(0, visit(make_overloads([](Nai const&) { return 0; }), make_nai<I>()));

  // void result, state in the handler, value passed through
  double u = 0;
  static_assert(std::is_same<Any, decltype(visit(
    std::declval<Any const& (*)(Any const&)>(), all[0]))>::value, "");
  visit(make_overloads([&u](Dac const& x) { u = interval_part(x).upper(); },
                       [](Any const&) {}), all[4]);
  BOOST_TEST_EQ(u, 2.0);

  // the loop x = f(x) keeps one type
  Any x = all[4];
  for (int k = 0; k < 3; ++k)
    x = visit(make_overloads([](Com const&) -> Any { return entire<I>(); },
                             [](Any const& y) -> Any { return y; }), x);
  BOOST_TEST(decoration_part(x) == decoration::dac);
}

void test_constructors()
{
  clear_exceptions();
  BOOST_TEST(decoration_part(new_dec(I(1, 2))) == decoration::com);
  BOOST_TEST(decoration_part(new_dec(I(-DBL_MAX, DBL_MAX))) == decoration::com);
  BOOST_TEST(decoration_part(new_dec(I(1, inf))) == decoration::dac);
  BOOST_TEST(decoration_part(new_dec(I::whole())) == decoration::dac);
  BOOST_TEST(decoration_part(new_dec(I::empty())) == decoration::trv);

  decoration const d[] = { decoration::ill, decoration::trv, decoration::def,
                           decoration::dac, decoration::com };
  for (int k = 0; k < 5; ++k) {
    bool const ill = k == 0;
    BOOST_TEST(decoration_part(set_dec(I(1, 2), d[k])) == d[k]);
    BOOST_TEST(decoration_part(set_dec(I(-inf, 2), d[k])) == (k == 4 ? decoration::dac : d[k]));
    BOOST_TEST(decoration_part(set_dec(I::empty(), d[k])) ==
               (ill ? decoration::ill : decoration::trv));
    clear_exceptions();
    BOOST_TEST_EQ(is_nai(set_dec(I(1, 2), d[k])), ill);
    BOOST_TEST_EQ(test_exceptions(), ill ? unsigned(undefined_operation) : 0u);
  }
  BOOST_TEST(decoration_part(empty<I>()) == decoration::trv);
  BOOST_TEST(boost::numeric::empty(interval_part(empty<I>())));
  BOOST_TEST(decoration_part(entire<I>()) == decoration::dac);
  BOOST_TEST_EQ(interval_part(entire<I>()).lower(), -inf);
  BOOST_TEST_EQ(interval_part(entire<I>()).upper(), inf);
  BOOST_TEST(decoration_part(constant<I, -3>()) == decoration::com);
  BOOST_TEST_EQ(interval_part(constant<I, -3>()).lower(), -3.0);
  BOOST_TEST_EQ(interval_part(nums_to_interval<I>(1, 2)).upper(), 2.0);
  BOOST_TEST(decoration_part(nums_to_interval<I>(1, 2)) == decoration::com);
  BOOST_TEST(decoration_part(nums_to_interval<I>(-inf, inf)) == decoration::dac);
  // bounds of a wider type
  using F = boost::numeric::interval<float,
    il::policies<il::save_state<il::rounded_transc_std<float> >, il::checking_base<float> > >;
  F const tenth = interval_part(nums_to_interval<F>(0.1, 0.1));
  BOOST_TEST(tenth.lower() < 0.1 && 0.1 < tenth.upper());
  F const large = interval_part(nums_to_interval<F>(1e300, 1e300));
  BOOST_TEST(large.lower() == FLT_MAX && large.upper() > FLT_MAX);
  BOOST_TEST(is_nai(nums_to_interval<F>(inf, inf)) && is_nai(nums_to_interval<F>(1, nan_)));
  clear_exceptions();
  BOOST_TEST_EQ(test_exceptions(), 0u);

  double const bad[][2] = { {2, 1}, {nan_, 1}, {1, nan_}, {nan_, nan_},
                              {inf, inf}, {-inf, -inf}, {inf, -inf} };
  for (double const (&b)[2] : bad) {
    clear_exceptions();
    BOOST_TEST(is_nai(nums_to_interval<I>(b[0], b[1])));
    BOOST_TEST_EQ(test_exceptions(), unsigned(undefined_operation));
  }

  clear_exceptions();
  BOOST_TEST(is_nai(new_dec(I(inf, inf))));
  BOOST_TEST_EQ(test_exceptions(), unsigned(invalid_operand));
  clear_exceptions();
  BOOST_TEST(is_nai(set_dec(I(-inf, -inf), decoration::trv)));
  BOOST_TEST_EQ(test_exceptions(), unsigned(invalid_operand));
}

void test_exceptions_()
{
  clear_exceptions();
  Any const n = make_nai<I>();
  Any copy = n;
  copy = n;
  BOOST_TEST(is_nai(copy));
  BOOST_TEST(decoration_part(n) == decoration::ill);
  BOOST_TEST_EQ(test_exceptions(), 0u);

  BOOST_TEST(boost::numeric::empty(interval_part(n)));
  BOOST_TEST_EQ(test_exceptions(), unsigned(intvl_part_of_nai));
  interval_part(new_dec(I(1, 2)));
  BOOST_TEST_EQ(test_exceptions(), unsigned(intvl_part_of_nai)); // sticky

  nums_to_interval<I>(2, 1);
  BOOST_TEST_EQ(test_exceptions(), unsigned(intvl_part_of_nai | undefined_operation));
  clear_exceptions(intvl_part_of_nai);
  BOOST_TEST_EQ(test_exceptions(), unsigned(undefined_operation));

  unsigned other = 99;
  std::thread([&other] { other = test_exceptions(); }).join();
  BOOST_TEST_EQ(other, 0u); // per thread

  clear_exceptions();

  // the reason stays with NaI
  BOOST_TEST_EQ(nai_reason(n), 0u);
  BOOST_TEST_EQ(nai_reason(new_dec(I(1, 2))), 0u);
  Any const failed = nums_to_interval<I>(2, 1);
  BOOST_TEST_EQ(nai_reason(failed), unsigned(undefined_operation));
  BOOST_TEST_EQ(nai_reason(set_dec(I(1, 2), decoration::ill)), unsigned(undefined_operation));
  BOOST_TEST_EQ(nai_reason(new_dec(I(inf, inf))), unsigned(invalid_operand));
  BOOST_TEST_EQ(visit(make_overloads([](Trv const&) { return 0u; },
                                     [](Nai const& x) { return nai_reason(x); }), failed),
                unsigned(undefined_operation));
  clear_exceptions();
}

// Counts instead of setting a flag.
int counted = 0;
struct exception_count { void operator()(exception_flag) const { ++counted; } };

template<class Exception> using signaling = boost::numeric::interval<double,
  il::policies<il::save_state<il::rounded_transc_std<double> >,
               checking_signal<double, Exception> > >;

void test_policies()
{
  using S = signaling<exception_set_flag>;
  using X = signaling<exception_throw>;
  using C = signaling<exception_count>;
  static_assert(sizeof(decorated<X>) == sizeof(packed), "");

  BOOST_TEST(is_nai(nums_to_interval<S>(2, 1)));
  BOOST_TEST_EQ(test_exceptions(), unsigned(undefined_operation));
  clear_exceptions();

  decorated<X> const n = make_nai<X>(), y = new_dec(X(1, 2));
  BOOST_TEST(is_nai(n) && !is_nai(y) && decoration_part(n) == decoration::ill);
  BOOST_TEST_EQ(test_exceptions(), 0u);
  BOOST_TEST_THROWS(interval_part(n), std::invalid_argument);
  BOOST_TEST_EQ(test_exceptions(), unsigned(intvl_part_of_nai));
  clear_exceptions();
  BOOST_TEST_THROWS(nums_to_interval<X>(2, 1), std::invalid_argument);
  BOOST_TEST_EQ(test_exceptions(), unsigned(undefined_operation));
  clear_exceptions();
  BOOST_TEST_THROWS(new_dec(X(inf, inf)), std::invalid_argument);
  BOOST_TEST_EQ(test_exceptions(), unsigned(invalid_operand));
  clear_exceptions();

  // each interval type has its own reaction
  BOOST_TEST(boost::numeric::empty(interval_part(make_nai<C>())));
  BOOST_TEST_EQ(counted, 1);
  BOOST_TEST_EQ(test_exceptions(), 0u);
  interval_part(make_nai<I>());
  BOOST_TEST_EQ(counted, 1);
  BOOST_TEST_EQ(test_exceptions(), unsigned(intvl_part_of_nai));
  clear_exceptions();
}

int main()
{
  test_visit();
  test_constructors();
  test_exceptions_();
  test_policies();
  return boost::report_errors();
}

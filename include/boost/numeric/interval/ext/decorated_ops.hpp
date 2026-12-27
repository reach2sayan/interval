/* Boost interval/ext/decorated_ops.hpp header file
 * Decorated operations after IEEE Std 1788.1-2017, 5.6, 5.7 and 6.7.2.
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_EXT_DECORATED_OPS_HPP
#define BOOST_NUMERIC_INTERVAL_EXT_DECORATED_OPS_HPP

#include <boost/numeric/interval/ext/decorated.hpp>
#include <type_traits>

namespace boost {
namespace numeric {
namespace interval_lib {
namespace decorations {

/*
 * Domain policies: where an operation is defined and, where defined, continuous.
 * always_* say what holds for every nonempty input.
 */

struct continuous_everywhere
{
  using always_defined = std::true_type;
  using always_continuous = std::true_type;
  template<class... X> static constexpr bool defined(X const&...) { return true; }
  template<class... X> static constexpr bool continuous(X const&...) { return true; }
};

struct nonnegative: continuous_everywhere
{
  using always_defined = std::false_type;
  template<class T, class Policies>
  static bool defined(interval<T, Policies> const& x)
  { return !(x.lower() < 0); }
};

struct nonzero_divisor: continuous_everywhere
{
  using always_defined = std::false_type;
  template<class T, class Policies>
  static bool defined(interval<T, Policies> const& y)
  { return !zero_in(y); }
  template<class T, class Policies>
  static bool defined(interval<T, Policies> const&, interval<T, Policies> const& y)
  { return !zero_in(y); }
};

// Not an extension of a point function (5.7.1).
struct no_point_function: continuous_everywhere
{
  using always_defined = std::false_type;
  template<class... X> static constexpr bool defined(X const&...) { return false; }
};

/*
 * Range policies: whether bounded inputs always give a bounded result.
 */

struct stays_bounded { using always_bounded = std::true_type ; };
struct may_overflow  { using always_bounded = std::false_type; };

/*
 * The layers, one per decoration. Each calls the layer it wraps and adds one condition
 * of 5.2: apply() raises the decoration, bound is what is known before running.
 */

namespace detail {

inline bool none_empty() { return true; }
template<class T, class Policies, class... X>
bool none_empty(interval<T, Policies> const& x, X const&... y)
{
  return !numeric::empty(x) && none_empty(y...);
}

inline bool all_bounded() { return true; }
template<class T, class Policies, class... X>
bool all_bounded(interval<T, Policies> const& x, X const&... y)
{
  return is_bounded(x) && all_bounded(y...);
}

// bound is Tag if Base already guarantees the tag below it and Condition always holds.
template<class Base, class Below, class Condition, class Tag>
struct raise: std::conditional<
  std::is_same<typename Base::bound, Below>::value && Condition::value, Tag, typename Base::bound>
{};

} // namespace detail

// Innermost: the existing function on bare intervals.
template<class Domain, class Range>
struct trv_layer
{
  using domain = Domain;
  using range = Range;
  using bound = trv_dec_t;

  template<class T, class Policies, class... X>
  static decorated<interval<T, Policies> >
  apply(detail::function_of<interval<T, Policies>, X...> f, X const&... x)
  {
    return detail::access::make<any_dec_t>(f(x...), decoration::trv);
  }
};

template<class Base>
struct def_layer: Base
{
  using bound = typename detail::raise<
    Base, trv_dec_t, typename Base::domain::always_defined, def_dec_t>::type;

  template<class T, class Policies, class... X>
  static decorated<interval<T, Policies> >
  apply(detail::function_of<interval<T, Policies>, X...> f, X const&... x)
  {
    decorated<interval<T, Policies> > r = Base::apply(f, x...);
    if (decoration_part(r) == decoration::trv && detail::none_empty(x...) &&
        Base::domain::defined(x...))
      r = detail::access::make<any_dec_t>(detail::access::bare(r), decoration::def);
    return r;
  }
};

template<class Base>
struct dac_layer: Base
{
  using bound = typename detail::raise<
    Base, def_dec_t, typename Base::domain::always_continuous, dac_dec_t>::type;

  template<class T, class Policies, class... X>
  static decorated<interval<T, Policies> >
  apply(detail::function_of<interval<T, Policies>, X...> f, X const&... x)
  {
    decorated<interval<T, Policies> > r = Base::apply(f, x...);
    if (decoration_part(r) == decoration::def && Base::domain::continuous(x...))
      r = detail::access::make<any_dec_t>(detail::access::bare(r), decoration::dac);
    return r;
  }
};

template<class Base>
struct com_layer: Base
{
  using bound = typename detail::raise<
    Base, dac_dec_t, typename Base::range::always_bounded, com_dec_t>::type;

  template<class T, class Policies, class... X>
  static decorated<interval<T, Policies> >
  apply(detail::function_of<interval<T, Policies>, X...> f, X const&... x)
  {
    decorated<interval<T, Policies> > r = Base::apply(f, x...);
    if (decoration_part(r) == decoration::dac &&
        detail::all_bounded(detail::access::bare(r), x...))
      r = detail::access::make<any_dec_t>(detail::access::bare(r), decoration::com);
    return r;
  }
};

template<class Domain, class Range>
using layers = com_layer<dac_layer<def_layer<trv_layer<Domain, Range> > > >;

/*
 * decorate: runs an existing function through the layers, then applies the min-rule (5.6)
 */

namespace detail {

constexpr decoration weaker(decoration a) { return a; }
template<class... D> constexpr decoration weaker(decoration a, decoration b, D... c)
{
  return weaker(b < a ? b : a, c...);
}

// Only NaI has a reason, so this is 0 for the others.
constexpr unsigned reasons(unsigned a) { return a; }
template<class... R> constexpr unsigned reasons(unsigned a, unsigned b, R... c)
{
  return reasons(a | b, c...);
}

// The min-rule: y, weakened by the decorations of the inputs x.
template<class Bound, class T, class Policies, class C, class U, class UPolicies, class... B>
decorated<interval<T, Policies>, Bound>
combine(decorated<interval<T, Policies>, C> const& y,
        decorated<interval<U, UPolicies>, B> const&... x)
{
  decoration const d = weaker(access::dec(y), access::dec(x)...);
  return access::make<Bound>(d == decoration::ill ? interval<T, Policies>::empty()
                                                  : access::bare(y),
                             d, reasons(access::reason(y), access::reason(x)...));
}

} // namespace detail

template<class T, class Policies, class Domain, class Range, class... B>
using result = decorated<interval<T, Policies>,
                         weakest<typename layers<Domain, Range>::bound, B...> >;

template<class Domain, class Range = may_overflow, class T, class Policies, class... B>
result<T, Policies, Domain, Range, B...>
decorate(detail::bare_function<interval<T, Policies>, B...> f,
         decorated<interval<T, Policies>, B> const&... x)
{
  using bound = typename result<T, Policies, Domain, Range, B...>::bound;
  return detail::combine<bound>(
    layers<Domain, Range>::apply(f, detail::access::bare(x)...), x...);
}

/*
 * The monad: NaI, or an interval and its decoration. new_dec is the unit, & is bind and
 * | handles NaI, as for boost::system::result.
 */

namespace detail {

// Nothing is known about a function that returns a bare interval (5.7.1).
template<class T, class Policies>
decorated<interval<T, Policies> > lift(interval<T, Policies> const& y)
{
  return set_dec(y, decoration::trv);
}
template<class T, class Policies, class B>
decorated<interval<T, Policies>, B> lift(decorated<interval<T, Policies>, B> const& y)
{
  return y;
}

template<class F, class T, class Policies>
using lifted = decltype(lift(std::declval<F&>()(std::declval<interval<T, Policies> const&>())));

template<class Y, class B>
using bound_result = decorated<typename Y::interval_type, weakest<typename Y::bound, B> >;

// The bound of x | f: A unless x may be NaI, then what holds for a value of either.
template<class A, class B> using either =
  mp11::mp_if<std::is_same<A, ill_dec_t>, B,
  mp11::mp_if<std::is_same<A, any_dec_t>,
              mp11::mp_if<std::is_base_of<trv_dec_t, B>, trv_dec_t, any_dec_t>, A> >;

// The type of x | f, from the type that f returns, and its value for each case.
template<class R, class B> struct alternative;
template<class T, class Policies, class B>
struct alternative<interval<T, Policies>, B>
{
  using type = interval<T, Policies>;
  static type value(decorated<type, B> const& x) { return access::bare(x); }
  static type other(type const& y) { return y; }
};
template<class T, class Policies, class C, class B>
struct alternative<decorated<interval<T, Policies>, C>, B>
{
  using type = decorated<interval<T, Policies>, either<B, C> >;
  static type value(decorated<interval<T, Policies>, B> const& x)
  { return access::cast<either<B, C> >(x); }
  static type other(decorated<interval<T, Policies>, C> const& y)
  { return access::cast<either<B, C> >(y); }
};

template<class F, class B>
using alternative_to = alternative<
  typename std::decay<decltype(std::declval<F&>()())>::type, B>;

} // namespace detail

// f must follow 5.2: com, for example, only for a bounded nonempty input.
template<class T, class Policies, class B, class F>
detail::bound_result<detail::lifted<F, T, Policies>, B>
operator&(decorated<interval<T, Policies>, B> const& x, F&& f)
{
  using result = detail::bound_result<detail::lifted<F, T, Policies>, B>;
  using bound = typename result::bound;
  if (!x)
    return detail::access::make<bound>(result::interval_type::empty(), decoration::ill,
                                       nai_reason(x));
  return detail::combine<bound>(detail::lift(f(detail::access::bare(x))), x);
}

template<class T, class Policies, class B>
interval<T, Policies>
operator|(decorated<interval<T, Policies>, B> const& x, interval<T, Policies> const& y)
{
  return x ? detail::access::bare(x) : y;
}

template<class T, class Policies, class B, class F>
typename detail::alternative_to<F, B>::type
operator|(decorated<interval<T, Policies>, B> const& x, F&& f)
{
  using result = detail::alternative_to<F, B>;
  return x ? result::value(x) : result::other(f());
}

template<class T, class Policies, class B, class F>
auto operator&=(decorated<interval<T, Policies>, B>& x, F&& f) -> decltype(x = x & f)
{
  return x = x & f;
}

template<class T, class Policies, class B>
decorated<interval<T, Policies>, B>&
operator|=(decorated<interval<T, Policies>, B>& x, interval<T, Policies> const& y)
{
  if (!x) x = new_dec(y);
  return x;
}

template<class T, class Policies, class B, class F>
auto operator|=(decorated<interval<T, Policies>, B>& x, F&& f) -> decltype(x = x | f)
{
  return x = x | f;
}

/*
 * The existing operations, decorated
 */

template<class T, class Policies, class B>
result<T, Policies, continuous_everywhere, stays_bounded, B>
operator-(decorated<interval<T, Policies>, B> const& x)
{ return decorate<continuous_everywhere, stays_bounded>(numeric::operator-, x); }

template<class T, class Policies, class B>
result<T, Policies, continuous_everywhere, stays_bounded, B>
abs(decorated<interval<T, Policies>, B> const& x)
{ return decorate<continuous_everywhere, stays_bounded>(numeric::abs, x); }

template<class T, class Policies, class B>
result<T, Policies, continuous_everywhere, may_overflow, B>
square(decorated<interval<T, Policies>, B> const& x)
{ return decorate<continuous_everywhere>(numeric::square, x); }

template<class T, class Policies, class B>
result<T, Policies, nonnegative, may_overflow, B>
sqrt(decorated<interval<T, Policies>, B> const& x)
{ return decorate<nonnegative>(numeric::sqrt, x); }

template<class T, class Policies, class B>
result<T, Policies, nonzero_divisor, may_overflow, B>
multiplicative_inverse(decorated<interval<T, Policies>, B> const& x)
{ return decorate<nonzero_divisor>(interval_lib::multiplicative_inverse, x); }

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, may_overflow, B, C>
operator+(decorated<interval<T, Policies>, B> const& x,
          decorated<interval<T, Policies>, C> const& y)
{ return decorate<continuous_everywhere>(numeric::operator+, x, y); }

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, may_overflow, B, C>
operator-(decorated<interval<T, Policies>, B> const& x,
          decorated<interval<T, Policies>, C> const& y)
{ return decorate<continuous_everywhere>(numeric::operator-, x, y); }

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, may_overflow, B, C>
operator*(decorated<interval<T, Policies>, B> const& x,
          decorated<interval<T, Policies>, C> const& y)
{ return decorate<continuous_everywhere>(numeric::operator*, x, y); }

template<class T, class Policies, class B, class C>
result<T, Policies, nonzero_divisor, may_overflow, B, C>
operator/(decorated<interval<T, Policies>, B> const& x,
          decorated<interval<T, Policies>, C> const& y)
{ return decorate<nonzero_divisor>(numeric::operator/, x, y); }

template<class T, class Policies, class B, class C>
result<T, Policies, no_point_function, may_overflow, B, C>
intersect(decorated<interval<T, Policies>, B> const& x,
          decorated<interval<T, Policies>, C> const& y)
{ return decorate<no_point_function>(numeric::intersect, x, y); }

template<class T, class Policies, class B, class C>
result<T, Policies, no_point_function, may_overflow, B, C>
hull(decorated<interval<T, Policies>, B> const& x,
     decorated<interval<T, Policies>, C> const& y)
{ return decorate<no_point_function>(numeric::hull, x, y); }

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, stays_bounded, B, C>
(min)(decorated<interval<T, Policies>, B> const& x,
      decorated<interval<T, Policies>, C> const& y)
{ return decorate<continuous_everywhere, stays_bounded>(numeric::min, x, y); }

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, stays_bounded, B, C>
(max)(decorated<interval<T, Policies>, B> const& x,
      decorated<interval<T, Policies>, C> const& y)
{ return decorate<continuous_everywhere, stays_bounded>(numeric::max, x, y); }

// numeric::hull(T, T), std::min and std::max take any type; these overloads outrank them.
template<class T, class Policies, class B>
result<T, Policies, no_point_function, may_overflow, B, B>
hull(decorated<interval<T, Policies>, B> const& x,
     decorated<interval<T, Policies>, B> const& y)
{ return decorate<no_point_function>(numeric::hull, x, y); }

template<class T, class Policies, class B>
result<T, Policies, continuous_everywhere, stays_bounded, B, B>
(min)(decorated<interval<T, Policies>, B> const& x,
      decorated<interval<T, Policies>, B> const& y)
{ return decorate<continuous_everywhere, stays_bounded>(numeric::min, x, y); }

template<class T, class Policies, class B>
result<T, Policies, continuous_everywhere, stays_bounded, B, B>
(max)(decorated<interval<T, Policies>, B> const& x,
      decorated<interval<T, Policies>, B> const& y)
{ return decorate<continuous_everywhere, stays_bounded>(numeric::max, x, y); }

} // namespace decorations
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_EXT_DECORATED_OPS_HPP

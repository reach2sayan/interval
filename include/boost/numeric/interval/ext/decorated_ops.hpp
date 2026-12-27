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
 * The layers, one per decoration tag, each around the layer of the next weaker tag.
 * apply() raises the decoration if the condition of 5.2 holds; bound is known before running.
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

// What Tag needs beyond the next weaker tag: always, or for given inputs x and result y.
template<class Tag, class Domain, class Range> struct condition;

template<class Domain, class Range> struct condition<def_dec_t, Domain, Range>
{
  using always = typename Domain::always_defined;
  template<class Y, class... X> static bool holds(Y const&, X const&... x)
  { return none_empty(x...) && Domain::defined(x...); }
};

template<class Domain, class Range> struct condition<dac_dec_t, Domain, Range>
{
  using always = typename Domain::always_continuous;
  template<class Y, class... X> static bool holds(Y const&, X const&... x)
  { return Domain::continuous(x...); }
};

template<class Domain, class Range> struct condition<com_dec_t, Domain, Range>
{
  using always = typename Range::always_bounded;
  template<class Y, class... X> static bool holds(Y const& y, X const&... x)
  { return all_bounded(y, x...); }
};

} // namespace detail

template<class Tag, class Domain, class Range>
struct layer: layer<typename Tag::weaker, Domain, Range>
{
  using base = layer<typename Tag::weaker, Domain, Range>;
  using condition = detail::condition<Tag, Domain, Range>;
  using bound = typename std::conditional<
    std::is_same<typename base::bound, typename Tag::weaker>::value && condition::always::value,
    Tag, typename base::bound>::type;

  template<class T, class Policies, class... X>
  static dec_interval<T, Policies>
  apply(detail::function_of<interval<T, Policies>, X...> f, X const&... x)
  {
    dec_interval<T, Policies> r = base::apply(f, x...);
    if (decoration_part(r) == Tag::weaker::value() &&
        condition::holds(detail::access::bare(r), x...))
    {
      r = detail::access::make<any_dec_t>(detail::access::bare(r), Tag::value());
    }
    return r;
  }
};

// Innermost: the existing function on bare intervals.
template<class Domain, class Range>
struct layer<trv_dec_t, Domain, Range>
{
  using bound = trv_dec_t;

  template<class T, class Policies, class... X>
  static dec_interval<T, Policies>
  apply(detail::function_of<interval<T, Policies>, X...> f, X const&... x)
  {
    return detail::access::make<any_dec_t>(f(x...), decoration::trv);
  }
};

template<class Domain, class Range> using layers = layer<com_dec_t, Domain, Range>;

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

} // namespace detail

template<class T, class Policies, class Domain, class Range, class... B>
using result = dec_interval<T, Policies,
                            weakest<typename layers<Domain, Range>::bound, B...> >;

template<class Domain, class Range = may_overflow, class T, class Policies, class... B>
result<T, Policies, Domain, Range, B...>
decorate(detail::bare_function<interval<T, Policies>, B...> f,
         dec_interval<T, Policies, B> const&... x)
{
  using bound = typename result<T, Policies, Domain, Range, B...>::bound;
  dec_interval<T, Policies> const y =
    layers<Domain, Range>::apply(f, detail::access::bare(x)...);
  decoration const d = detail::weaker(decoration_part(y), detail::access::dec(x)...);
  return detail::access::make<bound>(
    d == decoration::ill ? interval<T, Policies>::empty() : detail::access::bare(y),
    d, detail::reasons(detail::access::reason(x)...));
}

/*
 * The existing operations, decorated
 */

template<class T, class Policies, class B>
result<T, Policies, continuous_everywhere, stays_bounded, B>
operator-(dec_interval<T, Policies, B> const& x)
{
  return decorate<continuous_everywhere, stays_bounded>(numeric::operator-, x);
}

template<class T, class Policies, class B>
result<T, Policies, continuous_everywhere, stays_bounded, B>
abs(dec_interval<T, Policies, B> const& x)
{
  return decorate<continuous_everywhere, stays_bounded>(numeric::abs, x);
}

template<class T, class Policies, class B>
result<T, Policies, continuous_everywhere, may_overflow, B>
square(dec_interval<T, Policies, B> const& x)
{
  return decorate<continuous_everywhere>(numeric::square, x);
}

template<class T, class Policies, class B>
result<T, Policies, nonnegative, may_overflow, B>
sqrt(dec_interval<T, Policies, B> const& x)
{
  return decorate<nonnegative>(numeric::sqrt, x);
}

template<class T, class Policies, class B>
result<T, Policies, nonzero_divisor, may_overflow, B>
multiplicative_inverse(dec_interval<T, Policies, B> const& x)
{
  return decorate<nonzero_divisor>(interval_lib::multiplicative_inverse, x);
}

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, may_overflow, B, C>
operator+(dec_interval<T, Policies, B> const& x,
          dec_interval<T, Policies, C> const& y)
{
  return decorate<continuous_everywhere>(numeric::operator+, x, y);
}

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, may_overflow, B, C>
operator-(dec_interval<T, Policies, B> const& x,
          dec_interval<T, Policies, C> const& y)
{
  return decorate<continuous_everywhere>(numeric::operator-, x, y);
}

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, may_overflow, B, C>
operator*(dec_interval<T, Policies, B> const& x,
          dec_interval<T, Policies, C> const& y)
{
  return decorate<continuous_everywhere>(numeric::operator*, x, y);
}

template<class T, class Policies, class B, class C>
result<T, Policies, nonzero_divisor, may_overflow, B, C>
operator/(dec_interval<T, Policies, B> const& x,
          dec_interval<T, Policies, C> const& y)
{
  return decorate<nonzero_divisor>(numeric::operator/, x, y);
}

template<class T, class Policies, class B, class C>
result<T, Policies, no_point_function, may_overflow, B, C>
intersect(dec_interval<T, Policies, B> const& x,
          dec_interval<T, Policies, C> const& y)
{
  return decorate<no_point_function>(numeric::intersect, x, y);
}

template<class T, class Policies, class B, class C>
result<T, Policies, no_point_function, may_overflow, B, C>
hull(dec_interval<T, Policies, B> const& x,
     dec_interval<T, Policies, C> const& y)
{
  return decorate<no_point_function>(numeric::hull, x, y);
}

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, stays_bounded, B, C>
(min)(dec_interval<T, Policies, B> const& x,
      dec_interval<T, Policies, C> const& y)
{
  return decorate<continuous_everywhere, stays_bounded>(numeric::min, x, y);
}

template<class T, class Policies, class B, class C>
result<T, Policies, continuous_everywhere, stays_bounded, B, C>
(max)(dec_interval<T, Policies, B> const& x,
      dec_interval<T, Policies, C> const& y)
{
  return decorate<continuous_everywhere, stays_bounded>(numeric::max, x, y);
}

// numeric::hull(T, T), std::min and std::max take any type; these overloads outrank them.
template<class T, class Policies, class B>
auto hull(dec_interval<T, Policies, B> const& x,
          dec_interval<T, Policies, B> const& y)
  -> decltype(decorations::hull<T, Policies, B, B>(x, y))
{
  return decorations::hull<T, Policies, B, B>(x, y);
}

template<class T, class Policies, class B>
auto (min)(dec_interval<T, Policies, B> const& x,
           dec_interval<T, Policies, B> const& y)
  -> decltype(decorations::min<T, Policies, B, B>(x, y))
{
  return decorations::min<T, Policies, B, B>(x, y);
}

template<class T, class Policies, class B>
auto (max)(dec_interval<T, Policies, B> const& x,
           dec_interval<T, Policies, B> const& y)
  -> decltype(decorations::max<T, Policies, B, B>(x, y))
{
  return decorations::max<T, Policies, B, B>(x, y);
}

} // namespace decorations
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_EXT_DECORATED_OPS_HPP

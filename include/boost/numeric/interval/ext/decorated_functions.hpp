/* Boost interval/ext/decorated_functions.hpp header file
 * Numeric (6.7.6) and boolean (6.7.7) functions of IEEE Std 1788.1-2017.
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_EXT_DECORATED_FUNCTIONS_HPP
#define BOOST_NUMERIC_INTERVAL_EXT_DECORATED_FUNCTIONS_HPP

#include <boost/numeric/interval/ext/decorated.hpp>
#include <limits>

namespace boost {
namespace numeric {
namespace interval_lib {
namespace decorations {

/*
 * Bare intervals: the existing function wherever it returns the standard's value
 */

namespace detail {

template<class T> constexpr T infinity() { return std::numeric_limits<T>::infinity(); }
template<class T> constexpr T nan() { return std::numeric_limits<T>::quiet_NaN(); }

// 0 is returned as +0, except by inf.
template<class T> constexpr T plus_zero(T x) { return x == 0 ? T(0) : x; }

// <', which also holds between equal infinities (Table 4.5)
template<class T> constexpr bool less_or_same_infinity(T x, T y)
{
  return x < y || (x == y && (x == infinity<T>() || x == -infinity<T>()));
}

} // namespace detail

template<class T, class Policies> T inf(interval<T, Policies> const& x)
{
  if (numeric::empty(x)) return detail::infinity<T>();
  return x.lower() == 0 ? -T(0) : x.lower();
}

template<class T, class Policies> T sup(interval<T, Policies> const& x)
{
  return numeric::empty(x) ? -detail::infinity<T>() : detail::plus_zero(x.upper());
}

template<class T, class Policies> bool is_entire(interval<T, Policies> const& x)
{
  return x.lower() == -detail::infinity<T>() && x.upper() == detail::infinity<T>();
}

// Bounded intervals: the exact midpoint rounded to nearest, ties to even.
template<class T, class Policies> T mid(interval<T, Policies> const& x)
{
  if (numeric::empty(x)) return detail::nan<T>();
  if (is_entire(x)) return T(0);
  if (x.lower() == -detail::infinity<T>()) return -(std::numeric_limits<T>::max)();
  if (x.upper() == detail::infinity<T>()) return (std::numeric_limits<T>::max)();
  return detail::plus_zero(numeric::median(x));
}

template<class T, class Policies> T wid(interval<T, Policies> const& x)
{
  return numeric::empty(x) ? detail::nan<T>() : detail::plus_zero(numeric::width(x));
}

// norm and abs return NaN bounds for Empty.
template<class T, class Policies> T rad(interval<T, Policies> const& x)
{
  return detail::plus_zero(numeric::norm(x - mid(x)));
}

template<class T, class Policies> T mag(interval<T, Policies> const& x)
{
  return detail::plus_zero(numeric::norm(x));
}

template<class T, class Policies> T mig(interval<T, Policies> const& x)
{
  return detail::plus_zero(numeric::abs(x).lower());
}

template<class T, class Policies>
bool interior(interval<T, Policies> const& x, interval<T, Policies> const& y)
{
  if (numeric::empty(x)) return true;
  return !numeric::empty(y) && detail::less_or_same_infinity(y.lower(), x.lower())
                            && detail::less_or_same_infinity(x.upper(), y.upper());
}

template<class T, class Policies>
bool disjoint(interval<T, Policies> const& x, interval<T, Policies> const& y)
{
  return !numeric::overlap(x, y);
}

/*
 * Decorated intervals: the decoration is discarded, NaI gives a fixed value (5.7.2)
 */

namespace detail {

inline bool any_nai() { return false; }
template<class T, class Policies, class B, class... X>
bool any_nai(decorated<interval<T, Policies>, B> const& x, X const&... y)
{
  return is_nai(x) || any_nai(y...);
}

template<class R, class T, class Policies, class... B>
R undecorate(R on_nai,
             bare_query<R, interval<T, Policies>, B...> f,
             decorated<interval<T, Policies>, B> const&... x)
{
  return any_nai(x...) ? on_nai : f(access::bare(x)...);
}

} // namespace detail

template<class T, class Policies, class B>
T inf(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(detail::nan<T>(), decorations::inf, x); }

template<class T, class Policies, class B>
T sup(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(detail::nan<T>(), decorations::sup, x); }

template<class T, class Policies, class B>
T mid(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(detail::nan<T>(), decorations::mid, x); }

template<class T, class Policies, class B>
T rad(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(detail::nan<T>(), decorations::rad, x); }

template<class T, class Policies, class B>
T wid(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(detail::nan<T>(), decorations::wid, x); }

template<class T, class Policies, class B>
T mag(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(detail::nan<T>(), decorations::mag, x); }

template<class T, class Policies, class B>
T mig(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(detail::nan<T>(), decorations::mig, x); }

template<class T, class Policies, class B>
bool is_empty(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(false, numeric::empty, x); }

template<class T, class Policies, class B>
bool is_entire(decorated<interval<T, Policies>, B> const& x)
{ return detail::undecorate(false, decorations::is_entire, x); }

template<class T, class Policies, class B, class C>
bool equal(decorated<interval<T, Policies>, B> const& x,
           decorated<interval<T, Policies>, C> const& y)
{ return detail::undecorate(false, numeric::equal, x, y); }

template<class T, class Policies, class B, class C>
bool subset(decorated<interval<T, Policies>, B> const& x,
            decorated<interval<T, Policies>, C> const& y)
{ return detail::undecorate(false, numeric::subset, x, y); }

template<class T, class Policies, class B, class C>
bool interior(decorated<interval<T, Policies>, B> const& x,
              decorated<interval<T, Policies>, C> const& y)
{ return detail::undecorate(false, decorations::interior, x, y); }

template<class T, class Policies, class B, class C>
bool disjoint(decorated<interval<T, Policies>, B> const& x,
              decorated<interval<T, Policies>, C> const& y)
{ return detail::undecorate(false, decorations::disjoint, x, y); }

} // namespace decorations
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_EXT_DECORATED_FUNCTIONS_HPP

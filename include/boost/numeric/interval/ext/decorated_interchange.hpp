/* Boost interval/ext/decorated_interchange.hpp header file
 * Interchange encoding of IEEE Std 1788.1-2017, 7.3.
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_EXT_DECORATED_INTERCHANGE_HPP
#define BOOST_NUMERIC_INTERVAL_EXT_DECORATED_INTERCHANGE_HPP

#include <boost/endian/conversion.hpp>
#include <boost/numeric/interval/ext/decorated_functions.hpp>
#include <array>
#include <cmath>
#include <limits>

namespace boost {
namespace numeric {
namespace interval_lib {
namespace decorations {

// inf, sup and, if decorated, the decoration
using bare_octets = std::array<unsigned char, 16>;
using decorated_octets = std::array<unsigned char, 17>;

namespace detail {

static_assert(std::numeric_limits<double>::is_iec559 && sizeof(double) == 8,
              "the encoding needs binary64");

constexpr bool is_empty_pair(double l, double u)
{
  return l == infinity<double>() && u == -infinity<double>();
}
constexpr bool is_interval_pair(double l, double u)
{
  return l <= u && l < infinity<double>() && u > -infinity<double>();
}

// inf is never +0 and sup never -0 (6.7.6). The interval is clear, so it is kept.
template<class I> I checked_zeros(double l, double u)
{
  static_assert(std::is_same<typename I::base_type, double>::value,
                "the encoding is defined for binary64 bounds only");
  I const x(l, u);
  if ((l == 0 && !std::signbit(l)) || (u == 0 && std::signbit(u)))
    signal<typename I::traits_type>(invalid_operand);
  return x;
}

constexpr bool is_decoration(unsigned char d) { return d <= 16 && d % 4 == 0; }

} // namespace detail

template<endian::order Order, class Policies>
bare_octets to_octets(interval<double, Policies> const& x)
{
  bare_octets r;
  endian::endian_store<double, 8, Order>(r.data(), inf(x));
  endian::endian_store<double, 8, Order>(r.data() + 8, sup(x));
  return r;
}

template<endian::order Order, class Policies, class B>
decorated_octets to_octets(decorated<interval<double, Policies>, B> const& x)
{
  decorated_octets r;
  endian::endian_store<double, 8, Order>(r.data(), inf(x));
  endian::endian_store<double, 8, Order>(r.data() + 8, sup(x));
  r[16] = static_cast<unsigned char>(decoration_part(x));
  return r;
}

// Octets that encode no datum give Empty and signal InvalidOperand (7.2).
template<endian::order Order, class I> I from_octets(bare_octets const& from)
{
  double const l = endian::endian_load<double, 8, Order>(from.data());
  double const u = endian::endian_load<double, 8, Order>(from.data() + 8);
  if (detail::is_interval_pair(l, u))
    return detail::checked_zeros<I>(l, u);
  if (!detail::is_empty_pair(l, u))
    detail::signal<typename I::traits_type>(invalid_operand);
  return I::empty();
}

// Octets that encode no datum give NaI and signal InvalidOperand (7.2).
template<endian::order Order, class I> decorated<I> from_octets(decorated_octets const& from)
{
  double const l = endian::endian_load<double, 8, Order>(from.data());
  double const u = endian::endian_load<double, 8, Order>(from.data() + 8);
  if (detail::is_decoration(from[16])) {
    decoration const d = static_cast<decoration>(from[16]);
    if (d == decoration::ill) {
      if (l != l && u != u)
        return make_nai<I>();
    } else if (detail::is_empty_pair(l, u)) {
      if (d == decoration::trv)
        return empty<I>();
    } else if (detail::is_interval_pair(l, u)) {
      if (d != decoration::com || detail::is_bounded(I(l, u)))
        return set_dec(detail::checked_zeros<I>(l, u), d);
    }
  }
  detail::signal<typename I::traits_type>(invalid_operand);
  return detail::access::make<any_dec_t>(I::empty(), decoration::ill, invalid_operand);
}

} // namespace decorations
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_EXT_DECORATED_INTERCHANGE_HPP

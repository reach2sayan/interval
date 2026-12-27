/* Boost interval/detail/x86gcc_rounding_control.hpp file
 *
 * This header provides a rounding control policy
 * that avoids flushing results to memory. In
 * order for this optimization to be reliable, it
 * should be used only when no underflow or
 * overflow would happen without it. Indeed, only
 * values in range are correctly rounded.
 *
 * Copyright 2002 Hervé Brönnimann, Guillaume Melquiond, Sylvain Pion
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_EXT_X86_FAST_ROUNDING_CONTROL_HPP
#define BOOST_NUMERIC_INTERVAL_EXT_X86_FAST_ROUNDING_CONTROL_HPP

#include <boost/numeric/interval/rounding.hpp>
#include <boost/numeric/interval/detail/x86_rounding_control.hpp>

namespace boost {
namespace numeric {
namespace interval_lib {

namespace detail {

// All exceptions masked; precision and rounding are added below.
BOOST_INLINE_CONSTEXPR unsigned short x87_cw_base = x87_ic_affine | x87_reserved | x87_em_all;
// The base | the precision of each type, so results need no rounding to memory.
BOOST_INLINE_CONSTEXPR unsigned short x87_cw_f = x87_cw_base | x87_pc_24;
BOOST_INLINE_CONSTEXPR unsigned short x87_cw_d = x87_cw_base | x87_pc_53;
BOOST_INLINE_CONSTEXPR unsigned short x87_cw_l = x87_cw_base | x87_pc_64;

// Sets both units as x86_rounding_control does, with the x87 precision in cw.
template<unsigned short cw>
struct x86_fast_rounding: x86_rounding_control
{
  static void to_nearest()  { set(cw | x87_rc_nearest); }
  static void downward()    { set(cw | x87_rc_down); }
  static void upward()      { set(cw | x87_rc_up); }
  static void toward_zero() { set(cw | x87_rc_zero); }
  template<class T> static const T& force_rounding(const T& r) { return r; }
};

} // namespace detail

template<class T>
struct x86_fast_rounding_control;

template<>
struct x86_fast_rounding_control<float>: detail::x86_fast_rounding<detail::x87_cw_f> {};
template<>
struct x86_fast_rounding_control<double>: detail::x86_fast_rounding<detail::x87_cw_d> {};
template<>
struct x86_fast_rounding_control<long double>: detail::x86_fast_rounding<detail::x87_cw_l> {};

} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_EXT_X86_FAST_ROUNDING_CONTROL_HPP

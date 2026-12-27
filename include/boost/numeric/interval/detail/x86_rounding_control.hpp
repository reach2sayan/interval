/* Boost interval/detail/x86_rounding_control.hpp file
 *
 * Copyright 2000 Jens Maurer
 * Copyright 2002 Hervé Brönnimann, Guillaume Melquiond, Sylvain Pion
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_DETAIL_X86_ROUNDING_CONTROL_HPP
#define BOOST_NUMERIC_INTERVAL_DETAIL_X86_ROUNDING_CONTROL_HPP

#include <boost/numeric/interval/detail/x86_common.hpp>
#include <boost/numeric/interval/detail/value_barrier.hpp>
#include <boost/limits.hpp>
#include <cmath>
#include <boost/limits.hpp>
#include <math.h>

#if defined(__GNUC__) || defined(__BORLANDC__) && defined(__clang__)
#  include <boost/numeric/interval/detail/x86gcc_rounding_control.hpp>
#elif defined(__BORLANDC__)
#  include <boost/numeric/interval/detail/bcc_rounding_control.hpp>
#elif defined(_MSC_VER)
#  include <boost/numeric/interval/detail/msvc_rounding_control.hpp>
#elif defined(__MWERKS__) || defined(__ICC) || defined (__SUNPRO_CC)
#  define BOOST_NUMERIC_INTERVAL_USE_C99_SUBSYSTEM
#  include <boost/numeric/interval/detail/c99sub_rounding_control.hpp>
#else
#  error Unsupported C++ compiler.
#endif

namespace boost {
namespace numeric {
namespace interval_lib {

namespace detail {

#ifdef BOOST_NUMERIC_INTERVAL_USE_C99_SUBSYSTEM
typedef c99_rounding_control x86_rounding_control;
#undef BOOST_NUMERIC_INTERVAL_USE_C99_SUBSYSTEM
#else
// Every field but rounding: all exceptions masked, extended precision.  The
// hardware default 0x037f is the same without x87_ic_affine (287 only).
BOOST_INLINE_CONSTEXPR unsigned short x87_cw_extended =
  x87_pc_64 | x87_reserved | x87_em_all;

// Sets the x87 unit and MXCSR: every exception masked, FTZ/DAZ off.  Restoring
// puts back the caller's state exactly, flags included: flags raised inside
// are dropped.  MXCSR is written last, since _control87 changes it.
struct x86_rounding_control: x86_rounding, x86_x87_restore, x86_mxcsr
{
  struct rounding_mode
  {
    x86_rounding::rounding_mode x87_cw;
    unsigned short x87_flags;
    unsigned mxcsr;
  };

  static void get_rounding_mode(rounding_mode& mode)
  {
    x86_rounding::get_rounding_mode(mode.x87_cw);
    mode.x87_flags = x87_flags_get();
    mxcsr_get(mode.mxcsr);
  }

  static void set_rounding_mode(const rounding_mode& mode)
  {
    x87_restore(mode.x87_cw, mode.x87_flags);
    mxcsr_set(mode.mxcsr);
  }

  // Both units get the rounding control held in cw.
  static void set(const x86_rounding::rounding_mode& cw)
  {
    x86_rounding::set_rounding_mode(cw);
    unsigned rc = (cw & x87_rc_mask) >> x87_rc_shift;
    mxcsr_set(mxcsr_masked | rc << mxcsr_rc_shift);
  }

  static void to_nearest()  { set(x87_cw_extended | x87_rc_nearest); }
  static void downward()    { set(x87_cw_extended | x87_rc_down); }
  static void upward()      { set(x87_cw_extended | x87_rc_up); }
  static void toward_zero() { set(x87_cw_extended | x87_rc_zero); }
};
#endif // BOOST_NUMERIC_INTERVAL_USE_C99_SUBSYSTEM

#if defined(__GNUC__) && defined(__x86_64__) && defined(__SSE2_MATH__)
// float and double use only the SSE unit on x86-64, so the x87 unit is left alone.
struct x86_sse_rounding_control: x86_mxcsr
{
  using rounding_mode = unsigned;
  static void get_rounding_mode(rounding_mode& mode) { mxcsr_get(mode); }
  static void set_rounding_mode(const rounding_mode& mode) { mxcsr_set(mode); }
  static void set(unsigned short cw)
  { mxcsr_set(mxcsr_masked | ((cw & x87_rc_mask) >> x87_rc_shift) << mxcsr_rc_shift); }
  static void to_nearest()  { set(x87_rc_nearest); }
  static void downward()    { set(x87_rc_down); }
  static void upward()      { set(x87_rc_up); }
  static void toward_zero() { set(x87_rc_zero); }
  template<class T> static T to_int(T r) { return std::rint(r); }
};
#else
using x86_sse_rounding_control = x86_rounding_control;
#endif

} // namespace detail

template<>
struct rounding_control<float>: detail::x86_sse_rounding_control
{
  static float force_rounding(float r) { return detail::value_barrier(r); }
};

template<>
struct rounding_control<double>: detail::x86_sse_rounding_control
{
  static double force_rounding(double r) { return detail::value_barrier(r); }
};

namespace detail {

// How long double is computed, from its precision.
struct long_double_sse {};   // the format of double
struct long_double_x87 {};   // 80-bit extended
struct long_double_soft {};  // binary128, in software (Android x86-64)

template<int digits> struct long_double_tag { typedef long_double_sse type; };
template<> struct long_double_tag<64>  { typedef long_double_x87 type; };
template<> struct long_double_tag<113> { typedef long_double_soft type; };

template<class Tag>
struct x86_rounding_control_long_double;

template<>
struct x86_rounding_control_long_double<long_double_sse>: x86_rounding_control
{
  static long double force_rounding(long double r) { return value_barrier(r); }
};

// An x87 long double needs no rounding to memory, but the result must still be
// computed before the next change of rounding mode.
template<>
struct x86_rounding_control_long_double<long_double_x87>: x86_rounding_control
{
#if defined(__GNUC__)
  static long double force_rounding(long double r) { return value_barrier(r); }
#else
  static long double const &force_rounding(long double const &r)
  { return r; }
#endif
};

// No frndint for binary128.
template<>
struct x86_rounding_control_long_double<long_double_soft>:
  x86_rounding_control_long_double<long_double_sse>
{
  template<class T> static T to_int(const T& r) { return rintl(r); }
};

} // namespace detail

template<>
struct rounding_control<long double>:
  detail::x86_rounding_control_long_double<
    detail::long_double_tag<std::numeric_limits<long double>::digits>::type>
{};

} // namespace interval_lib
} // namespace numeric
} // namespace boost

#undef BOOST_NUMERIC_INTERVAL_NO_HARDWARE

#endif /* BOOST_NUMERIC_INTERVAL_DETAIL_X86_ROUNDING_CONTROL_HPP */

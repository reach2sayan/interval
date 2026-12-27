/* Boost interval/detail/value_barrier.hpp file
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_DETAIL_VALUE_BARRIER_HPP
#define BOOST_NUMERIC_INTERVAL_DETAIL_VALUE_BARRIER_HPP

// The constraint for each type: the register it is computed in, or memory,
// which also drops the excess precision of x87.
#if defined(__SSE_MATH__) && !defined(__SSE2_MATH__)
#  define BOOST_NUMERIC_INTERVAL_barrier_f "+x"
#  define BOOST_NUMERIC_INTERVAL_barrier_d "+m"
#elif defined(__SSE2_MATH__)
#  define BOOST_NUMERIC_INTERVAL_barrier_f "+x"
#  define BOOST_NUMERIC_INTERVAL_barrier_d "+x"
#elif defined(__aarch64__)
#  define BOOST_NUMERIC_INTERVAL_barrier_f "+w"
#  define BOOST_NUMERIC_INTERVAL_barrier_d "+w"
#  define BOOST_NUMERIC_INTERVAL_barrier_l "+w"
#else
#  define BOOST_NUMERIC_INTERVAL_barrier_f "+m"
#  define BOOST_NUMERIC_INTERVAL_barrier_d "+m"
#endif
#if (defined(__i386__) || defined(__x86_64__)) && __LDBL_MANT_DIG__ == 64
#  define BOOST_NUMERIC_INTERVAL_barrier_l "+t"
#elif !defined(BOOST_NUMERIC_INTERVAL_barrier_l)
#  define BOOST_NUMERIC_INTERVAL_barrier_l "+m"
#endif

namespace boost {
namespace numeric {
namespace interval_lib {
namespace detail {

// Returns x. The compiler can neither reuse an earlier result computed from
// it, nor move its computation across a change of rounding mode.
#if defined(__GNUC__)
#  define BOOST_NUMERIC_INTERVAL_new_func(T, constraint) \
  inline T value_barrier(T x) \
  { __asm__ __volatile__ ("" : constraint(x) : : "memory"); return x; }
#else
#  define BOOST_NUMERIC_INTERVAL_new_func(T, constraint) \
  inline T value_barrier(T x) { volatile T r = x; return r; }
#endif
BOOST_NUMERIC_INTERVAL_new_func(float, BOOST_NUMERIC_INTERVAL_barrier_f)
BOOST_NUMERIC_INTERVAL_new_func(double, BOOST_NUMERIC_INTERVAL_barrier_d)
BOOST_NUMERIC_INTERVAL_new_func(long double, BOOST_NUMERIC_INTERVAL_barrier_l)
#undef BOOST_NUMERIC_INTERVAL_new_func

#undef BOOST_NUMERIC_INTERVAL_barrier_f
#undef BOOST_NUMERIC_INTERVAL_barrier_d
#undef BOOST_NUMERIC_INTERVAL_barrier_l

} // namespace detail
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_DETAIL_VALUE_BARRIER_HPP

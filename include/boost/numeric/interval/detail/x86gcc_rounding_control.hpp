/* Boost interval/detail/x86gcc_rounding_control.hpp file
 *
 * Copyright 2000 Jens Maurer
 * Copyright 2002 Hervé Brönnimann, Guillaume Melquiond, Sylvain Pion
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_DETAIL_X86GCC_ROUNDING_CONTROL_HPP
#define BOOST_NUMERIC_INTERVAL_DETAIL_X86GCC_ROUNDING_CONTROL_HPP

#if !defined(__GNUC__) && !(defined(__BORLANDC__) && defined(__clang__))
#  error This header only works with GNU CC.
#endif

#if !defined(__i386__) && !defined(__x86_64__)
#  error This header only works on x86 CPUs.
#endif

#include <boost/numeric/interval/detail/x86_common.hpp>

namespace boost {
namespace numeric {
namespace interval_lib {
namespace detail {

struct x86_rounding
{
  typedef unsigned short rounding_mode;

  // The "memory" clobber keeps GCC from moving x87 arithmetic across the
  // change of rounding mode (issue #41).
  static void set_rounding_mode(const rounding_mode& mode)
  { __asm__ __volatile__ ("fldcw %0" : : "m"(mode) : "memory"); }

  static void get_rounding_mode(rounding_mode& mode)
  { __asm__ __volatile__ ("fnstcw %0" : "=m"(mode)); }

  template<class T>
  static T to_int(T r)
  {
    T r_;
    __asm__ __volatile__ ("frndint" : "=&t"(r_) : "0"(r));
    return r_;
  }
};

struct x87_restore_asm
{
  static unsigned short x87_flags_get()
  {
    unsigned short s;
    __asm__ __volatile__ ("fnstsw %0" : "=m"(s) : : "memory");
    return s & x87_flags_mask;
  }

  // Loads the control word and the flags together, so that no flag raised
  // inside is pending while cw unmasks it (it would trap).
  static void x87_restore(const x86_rounding::rounding_mode& cw, unsigned short flags)
  {
    if (x87_flags_get() == flags) {
      x86_rounding::set_rounding_mode(cw);
      return;
    }
    if (flags == 0) {
      __asm__ __volatile__ ("fnclex\n\tfldcw %0" : : "m"(cw) : "memory");
      return;
    }
    struct { unsigned short w[x87_env_words]; } env;  // GCC < 4.8 rejects an array "m"
    __asm__ __volatile__ ("fnstenv %0" : "=m"(env));
    x87_env_patch(env.w, cw, flags);
    __asm__ __volatile__ ("fldenv %0" : : "m"(env) : "memory");
  }
};
typedef x87_restore_asm x86_x87_restore;

struct mxcsr_asm
{
  // A 32-bit CPU may lack SSE, whatever the compiler flags say.
  static bool present()
  {
#if defined(__x86_64__)
    return true;
#else
    return __builtin_cpu_supports("sse");
#endif
  }

  // By reference: a copy through a register delays the later ldmxcsr.
  static void mxcsr_get(unsigned& r)
  {
    if (present())
      __asm__ __volatile__ ("stmxcsr %0" : "=m"(r));
    else
      r = 0;
  }

  static void mxcsr_set(const unsigned& r)
  {
    if (present())
      __asm__ __volatile__ ("ldmxcsr %0" : : "m"(r) : "memory");
  }
};
typedef mxcsr_asm x86_mxcsr;

} // namespace detail
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif /* BOOST_NUMERIC_INTERVAL_DETAIL_X86GCC_ROUNDING_CONTROL_HPP */

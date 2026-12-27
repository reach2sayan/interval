/* Boost test/x86_rounding.cpp
 * interval code on x87 gives back the caller's control word and flags
 * exactly: flags raised inside are dropped, so none is left to trap.
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval.hpp>
#include <boost/core/lightweight_test.hpp>

#if defined(__i386__) && defined(__GNUC__)
#include <csignal>
#include <cstdio>
#include <cstdlib>

namespace {

unsigned short const invalid = 0x01, inexact = 0x20;
// A caller's word: 53-bit precision, divide-by-zero unmasked.
unsigned short const user_cw = 0x027b;

unsigned short cw() { unsigned short r; __asm__ __volatile__ ("fnstcw %0" : "=m"(r)); return r; }
unsigned short sw() { unsigned short r; __asm__ __volatile__ ("fnstsw %0" : "=m"(r)); return r & 0x3f; }
void enter(unsigned short c) { __asm__ __volatile__ ("fnclex\n\tfldcw %0" : : "m"(c) : "memory"); }
template<class T> T hide(T x) { __asm__ __volatile__ ("" : "+m"(x)); return x; }

// Each restore path: no flag saved, the same flags as inside, other flags.
template<class T> void test_restore()
{
  typedef boost::numeric::interval<T> I;
  for (int saved = 0; saved < 2; ++saved)
    for (int exact = 0; exact < 2; ++exact) {
      enter(user_cw);
      if (saved) { volatile long double z = hide(0.0L), n = z / z; (void)n; }
      I q = exact ? I(hide(T(1))) + I(hide(T(2))) : I(hide(T(1))) / I(hide(T(3)));
      unsigned short const c = cw(), s = sw();
      enter(0x037f);
      BOOST_TEST(exact ? q.lower() == q.upper() : q.lower() < q.upper());
      BOOST_TEST_EQ(c, user_cw);
      BOOST_TEST_EQ(s, saved ? invalid : 0);
    }
}

extern "C" void on_sigfpe(int)
{
  std::fputs("SIGFPE: inexact trapped after interval code\n", stderr);
  std::abort();
}

// Inexact unmasked by the caller: the next x87 operation must not trap.
enum operation { convert, convert_two, assign, divide };
template<class T, class U> void test_unmasked(U v, operation op)
{
  typedef boost::numeric::interval<T> I;
  enter(user_cw & ~inexact);
  I q = op == convert_two ? I(v, v) : op == assign ? I() : I(v);
  if (op == assign) q = v;
  if (op == divide) q /= hide(T(3));
  volatile long double two = hide(2.0L), four = two + two;
  (void)four;
  unsigned short const s = sw();
  enter(0x037f);
  BOOST_TEST(q.lower() < q.upper());
  BOOST_TEST_EQ(s, 0);
}

} // namespace

int main()
{
  test_restore<long double>();
#if !defined(__SSE2_MATH__)
  test_restore<double>();
#endif
  std::signal(SIGFPE, on_sigfpe);
  test_unmasked<long double>(1.0L, divide);
  // From a long double: the conversion must run inside the scope too.
  test_unmasked<double>(hide(1.0L) / 3, convert);
  test_unmasked<double>(hide(1.0L) / 3, convert_two);
  test_unmasked<double>(hide(1.0L) / 3, assign);
  return boost::report_errors();
}

#else

int main() { return boost::report_errors(); }

#endif

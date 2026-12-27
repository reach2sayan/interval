/* Boost interval/ext/decorated.hpp header file
 * IEEE Std 1788.1-2017 decorated intervals: types, NaI and exceptions (clause 5)
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#ifndef BOOST_NUMERIC_INTERVAL_EXT_DECORATED_HPP
#define BOOST_NUMERIC_INTERVAL_EXT_DECORATED_HPP

#include <boost/assert.hpp>
#include <boost/config.hpp>
#include <boost/mp11/algorithm.hpp>
#include <boost/mp11/list.hpp>
#include <boost/mp11/utility.hpp>
#include <boost/numeric/interval.hpp>
#include <boost/throw_exception.hpp>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace boost {
namespace numeric {
namespace interval_lib {
namespace decorations {

/*
 * Exceptions (6.1.4)
 */

enum exception_flag : unsigned
{
  undefined_operation = 1,
  intvl_part_of_nai   = 2,
  invalid_operand     = 4,
  all_exceptions      = 7
};

namespace detail {

// Visible, so that shared libraries built with hidden symbols use the same flags.
BOOST_SYMBOL_VISIBLE inline unsigned& flags()
{
  static thread_local unsigned f = 0;
  return f;
}

} // namespace detail

inline unsigned test_exceptions(unsigned mask = all_exceptions)
{
  return detail::flags() & mask;
}

inline void clear_exceptions(unsigned mask = all_exceptions)
{
  detail::flags() &= ~mask;
}

// The default: sets a sticky flag, per thread.
struct exception_set_flag
{
  void operator()(exception_flag e) const { detail::flags() |= e; }
};

// Throws instead of returning a value, which 6.1.4 does not allow. The flag tells which it was.
struct exception_throw
{
  void operator()(exception_flag e) const
  {
    exception_set_flag()(e);
    BOOST_THROW_EXCEPTION(std::invalid_argument("boost::interval: IEEE 1788 exception"));
  }
};

// Checking policy that chooses the reaction to an exception. checking_base means the default.
template<class T, class Exception = exception_set_flag>
struct checking_signal: checking_base<T>
{
  static void signal(exception_flag e) { Exception()(e); }
};

namespace detail {

// Never defined. mp_identity keeps policies derived from checking_base out.
template<class T>
checking_signal<T> signaling(mp11::mp_identity<checking_base<T> >);
template<class T, class Exception>
checking_signal<T, Exception> signaling(mp11::mp_identity<checking_signal<T, Exception> >);
void signaling(...);

template<class Policies> using signaling_t =
  decltype(signaling(mp11::mp_identity<typename Policies::checking>()));

template<class Policies> void signal(exception_flag e)
{
  signaling_t<Policies>::signal(e);
}

} // namespace detail

/*
 * Decorations (5.2)
 */

// Propagation order (10), encoded as in 7.3.
enum class decoration : unsigned char { ill = 0, trv = 4, def = 8, dac = 12, com = 16 };

// Containment order (7): a derived tag implies its base. any_dec_t is not a decoration.
struct any_dec_t {};
struct ill_dec_t : any_dec_t
{
  using weaker = any_dec_t;
  static constexpr decoration value() { return decoration::ill; }
};
struct trv_dec_t : any_dec_t
{
  using weaker = any_dec_t;
  static constexpr decoration value() { return decoration::trv; }
};
struct def_dec_t : trv_dec_t
{
  using weaker = trv_dec_t;
  static constexpr decoration value() { return decoration::def; }
};
struct dac_dec_t : def_dec_t
{
  using weaker = def_dec_t;
  static constexpr decoration value() { return decoration::dac; }
};
struct com_dec_t : dac_dec_t
{
  using weaker = dac_dec_t;
  static constexpr decoration value() { return decoration::com; }
};

// The min-rule (5.6) on static bounds: NaI wins, then the weaker tag.
template<class A, class B>
using weaker_tag = mp11::mp_if_c<
  std::is_same<A, ill_dec_t>::value || std::is_same<B, ill_dec_t>::value, ill_dec_t,
  mp11::mp_if<std::is_base_of<A, B>, A, B> >;

template<class... B>
using weakest = mp11::mp_fold<mp11::mp_list<B...>, com_dec_t, weaker_tag>;

namespace detail {

struct access;

constexpr bool satisfies(decoration, any_dec_t)   { return true; }
constexpr bool satisfies(decoration d, ill_dec_t) { return d == decoration::ill; }
template<class Tag> constexpr bool satisfies(decoration d, Tag) { return d >= Tag::value(); }

} // namespace detail

/*
 * decorated: a bare interval, its decoration, and what is statically known of the latter
 */

// Defined for interval<T, Policies> only.
template<class I, class AtLeast = any_dec_t> class decorated;

template<class T, class Policies, class AtLeast = any_dec_t>
using dec_interval = decorated<interval<T, Policies>, AtLeast>;

namespace detail {

// The data. Assignment is protected, or it could break the static bound of a derived type.
template<class I> class datum
{
  static_assert(std::numeric_limits<typename I::base_type>::is_iec559,
                "NaI and Empty need IEEE 754 bounds");
  static_assert(!std::is_void<signaling_t<typename I::traits_type> >::value,
                "IEEE 1788.1 needs Empty as a value: use checking_base<T> or checking_signal<T>");
public:
  using interval_type = I;

protected:
  datum(I const& x, decoration d, unsigned reason_)
    : bare_interval{x}, decor{d}, reason{static_cast<unsigned char>(reason_)} {}
  datum(datum const&) = default;
  datum& operator=(datum const&) = default;

private:
  friend struct access;

  I bare_interval;
  decoration decor;
  unsigned char reason; // of NaI: the exceptions that led to it (5.3)
};

template<class I, class Weaker> using parent_of =
  mp11::mp_if<std::is_same<Weaker, any_dec_t>, datum<I>, decorated<I, Weaker> >;

} // namespace detail

// Any decoration. The other types convert to it, and only this one can be assigned to.
template<class T, class Policies>
class decorated<interval<T, Policies>, any_dec_t>: public detail::datum<interval<T, Policies> >
{
  using data = detail::datum<interval<T, Policies> >;
public:
  using bound = any_dec_t;

  template<class B> decorated(dec_interval<T, Policies, B> const& r): data(r) {}

private:
  friend struct detail::access;
  decorated(interval<T, Policies> const& x, decoration d, unsigned reason): data(x, d, reason) {}
};

// com, dac, def and trv inherit like the tags, so C++ picks the handler with the nearest base.
template<class T, class Policies, class AtLeast>
class decorated<interval<T, Policies>, AtLeast>
  : public detail::parent_of<interval<T, Policies>, typename AtLeast::weaker>
{
  using parent = detail::parent_of<interval<T, Policies>, typename AtLeast::weaker>;
public:
  using bound = AtLeast;

  decorated(decorated const&) = default;
  decorated& operator=(decorated const&) = delete;

private:
  template<class, class> friend class decorated;
  friend struct detail::access;

  decorated(interval<T, Policies> const& x, decoration d, unsigned reason): parent(x, d, reason)
  {
    BOOST_ASSERT(detail::satisfies(d, AtLeast()));
  }
};

// Not an Interval: (Empty, ill) (6.1.2)
template<class I> using nai = decorated<I, ill_dec_t>;

namespace detail {

// For the library's own use: reads NaI without signaling.
struct access
{
  template<class B, class T, class Policies>
  static dec_interval<T, Policies, B> make(interval<T, Policies> const& x, decoration d,
                                           unsigned reason = 0)
  {
    return dec_interval<T, Policies, B>(x, d, reason);
  }
  template<class Tag, class T, class Policies, class B>
  static dec_interval<T, Policies, Tag> cast(dec_interval<T, Policies, B> const& x)
  {
    return dec_interval<T, Policies, Tag>(x.bare_interval, x.decor, x.reason);
  }
  template<class T, class Policies, class B>
  static interval<T, Policies> const& bare(dec_interval<T, Policies, B> const& x)
  {
    return x.bare_interval;
  }
  template<class T, class Policies, class B>
  static decoration dec(dec_interval<T, Policies, B> const& x)
  {
    return x.decor;
  }
  template<class T, class Policies, class B>
  static unsigned reason(dec_interval<T, Policies, B> const& x) { return x.reason; }
};

template<class R, class... X> using function_of = R (*)(X const&...);
// Not deduced, so the other arguments select an overload. One I for each B.
template<class R, class I, class... B>
using bare_query = typename mp11::mp_identity<R>::type (*)(mp11::mp_if_c<true, I, B> const&...);
template<class I, class... B> using bare_function = bare_query<I, I, B...>;

template<class T> constexpr T infinity() { return std::numeric_limits<T>::infinity(); }

// [inf,inf] and [-inf,-inf] are no intervals, but checking_base accepts them.
template<class T> constexpr bool is_interval_pair(T l, T u)
{
  return l <= u && l < infinity<T>() && u > -infinity<T>();
}

template<class T, class Policies> bool is_bounded(interval<T, Policies> const& x)
{
  return -infinity<T>() < x.lower() && x.upper() < infinity<T>();
}

// Signals e and returns NaI with that reason.
template<class I> decorated<I> invalid(exception_flag e)
{
  signal<typename I::traits_type>(e);
  return access::make<any_dec_t>(I::empty(), decoration::ill, e);
}

} // namespace detail

/*
 * Constants (6.7.1) and constructors (5.5, 6.7.5)
 */

template<class I> nai<I> make_nai()
{
  return detail::access::make<ill_dec_t>(I::empty(), decoration::ill);
}

template<class I> decorated<I, trv_dec_t> empty()
{
  return detail::access::make<trv_dec_t>(I::empty(), decoration::trv);
}

template<class I> decorated<I, dac_dec_t> entire()
{
  return detail::access::make<dac_dec_t>(I::whole(), decoration::dac);
}

// Extension: an exact constant keeps the static bound of an expression.
template<class I, int N> decorated<I, com_dec_t> constant()
{
  using T = typename I::base_type;
  static_assert(static_cast<long long>(static_cast<T>(N)) == N, "N is not exact in this type");
  return detail::access::make<com_dec_t>(I(static_cast<T>(N)), decoration::com);
}

// setDec (5.5.2). The exception for ill is allowed by 5.3.
template<class T, class Policies>
dec_interval<T, Policies> set_dec(interval<T, Policies> const& x, decoration d)
{
  using I = interval<T, Policies>;
  if (d == decoration::ill)
  {
    return detail::invalid<I>(undefined_operation);
  }
  else if (numeric::empty(x))
  {
    return empty<I>();
  }
  else if (!detail::is_interval_pair(x.lower(), x.upper()))
  {
    return detail::invalid<I>(invalid_operand);
  }
  else if (d == decoration::com && !detail::is_bounded(x))
  {
    d = decoration::dac;
  }
  return detail::access::make<any_dec_t>(x, d);
}

template<class T, class Policies>
dec_interval<T, Policies> new_dec(interval<T, Policies> const& x)
{
  return set_dec(x, decoration::com);
}

// Bounds of another type are rounded outward.
template<class I, class L, class U> decorated<I> nums_to_interval(L const& l, U const& u)
{
  using common = typename std::common_type<L, U, typename I::base_type>::type;
  return l <= u && detail::is_interval_pair<common>(l, u)
    ? new_dec(I(l, u)) : detail::invalid<I>(undefined_operation);
}

// The same for the bare interval: Empty if l and u are no bounds.
template<class I, class L, class U> I bare_nums_to_interval(L const& l, U const& u)
{
  using common = typename std::common_type<L, U, typename I::base_type>::type;
  if (l <= u && detail::is_interval_pair<common>(l, u)) return I(l, u);
  detail::signal<typename I::traits_type>(undefined_operation);
  return I::empty();
}

/*
 * Parts (6.7.8)
 */

template<class T, class Policies, class B>
bool is_nai(dec_interval<T, Policies, B> const& x)
{
  return detail::access::dec(x) == decoration::ill;
}

// The exceptions that led to NaI, or 0.
template<class T, class Policies, class B>
unsigned nai_reason(dec_interval<T, Policies, B> const& x)
{
  return detail::access::reason(x);
}

template<class T, class Policies, class B>
decoration decoration_part(dec_interval<T, Policies, B> const& x)
{
  return detail::access::dec(x);
}

// interval_part(NaI) returns Empty and signals.
template<class T, class Policies, class B>
interval<T, Policies> interval_part(dec_interval<T, Policies, B> const& x)
{
  if (is_nai(x))
  {
    detail::signal<Policies>(intvl_part_of_nai);
  }
  return detail::access::bare(x);
}

/*
 * visit: calls the handler for the strongest type that x's decoration allows
 */

template<class... F> struct overloads;

template<class F> struct overloads<F>: F
{
  explicit overloads(F f): F(std::move(f)) {}
  using F::operator();
};

template<class F, class... G> struct overloads<F, G...>: F, overloads<G...>
{
  explicit overloads(F f, G... g): F(std::move(f)), overloads<G...>(std::move(g)...) {}
  using F::operator();
  using overloads<G...>::operator();
};

template<class... F> overloads<F...> make_overloads(F... f)
{
  return overloads<F...>(std::move(f)...);
}

namespace detail {

// Decayed, because a reference to the argument would dangle.
template<class F, class I, class Tag> using call_result = typename std::decay<
  decltype(std::declval<F&>()(std::declval<decorated<I, Tag> const&>()))>::type;

// void without a handler, so that handle can report it.
template<class F, class I, class Tag>
using handler_result = mp11::mp_eval_or<void, call_result, F, I, Tag>;

// Tag, or Bound where Bound rules Tag out.
template<class Tag, class Bound>
using possible = mp11::mp_if<std::is_base_of<Bound, Tag>, Tag, Bound>;

template<class R, class Tag, class F, class T, class Policies, class B>
R handle(F& f, dec_interval<T, Policies, B> const& x)
{
  using tag = possible<Tag, B>;
  static_assert(mp11::mp_valid<call_result, F, interval<T, Policies>, tag>::value,
                "no handler accepts one of the decorations that x may have");
  static_assert(std::is_same<R, handler_result<F, interval<T, Policies>, tag> >::value,
                "all handlers must return the same type");
  return f(access::cast<tag>(x));
}

template<class F, class T, class Policies, class B>
using visit_result = handler_result<typename std::remove_reference<F>::type,
                                    interval<T, Policies>, possible<com_dec_t, B> >;

} // namespace detail

template<class F, class T, class Policies, class B>
detail::visit_result<F, T, Policies, B>
visit(F&& f, dec_interval<T, Policies, B> const& x)
{
  using result = detail::visit_result<F, T, Policies, B>;
  switch (detail::access::dec(x)) {
  case decoration::com: return detail::handle<result, com_dec_t>(f, x);
  case decoration::dac: return detail::handle<result, dac_dec_t>(f, x);
  case decoration::def: return detail::handle<result, def_dec_t>(f, x);
  case decoration::trv: return detail::handle<result, trv_dec_t>(f, x);
  default:              return detail::handle<result, ill_dec_t>(f, x);
  }
}

} // namespace decorations
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_EXT_DECORATED_HPP

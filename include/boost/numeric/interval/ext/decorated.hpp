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
#include <boost/mp11/algorithm.hpp>
#include <boost/mp11/bind.hpp>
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

inline unsigned& flags()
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
struct ill_dec_t : any_dec_t { static constexpr decoration value() { return decoration::ill; } };
struct trv_dec_t : any_dec_t { static constexpr decoration value() { return decoration::trv; } };
struct def_dec_t : trv_dec_t { static constexpr decoration value() { return decoration::def; } };
struct dac_dec_t : def_dec_t { static constexpr decoration value() { return decoration::dac; } };
struct com_dec_t : dac_dec_t { static constexpr decoration value() { return decoration::com; } };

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

template<class T, class Policies, class AtLeast>
class decorated<interval<T, Policies>, AtLeast>
{
  static_assert(std::numeric_limits<T>::is_iec559, "NaI and Empty need IEEE 754 bounds");
  static_assert(!std::is_void<detail::signaling_t<Policies> >::value,
                "IEEE 1788.1 needs Empty as a value: use checking_base<T> or checking_signal<T>");
  static_assert(std::is_base_of<any_dec_t, AtLeast>::value, "AtLeast is not a decoration tag");
public:
  using interval_type = interval<T, Policies>;
  using bound = AtLeast;

  // Conversions only weaken the static bound; visit() strengthens it.
  template<class B, class = typename std::enable_if<
    std::is_base_of<AtLeast, B>::value && !std::is_same<AtLeast, B>::value>::type>
  decorated(decorated<interval_type, B> const& r)
    : bare_interval{r.bare_interval}, decor{r.decor}, reason{r.reason} {}

  // False for NaI only; Empty is a value.
  explicit operator bool() const { return decor != decoration::ill; }

private:
  template<class, class> friend class decorated;
  friend struct detail::access;

  decorated(interval_type const& x, decoration d, unsigned reason_)
    : bare_interval{x}, decor{d}, reason{static_cast<unsigned char>(reason_)}
  {
    BOOST_ASSERT(detail::satisfies(d, AtLeast()));
  }

  interval_type bare_interval;
  decoration decor;
  unsigned char reason; // of NaI: the exceptions that led to it (5.3)
};

// Not an Interval: (Empty, ill) (6.1.2)
template<class I> using nai = decorated<I, ill_dec_t>;

namespace detail {

// For the library's own use: reads NaI without signaling.
struct access
{
  template<class B, class T, class Policies>
  static decorated<interval<T, Policies>, B> make(interval<T, Policies> const& x, decoration d,
                                                  unsigned reason = 0)
  {
    return decorated<interval<T, Policies>, B>(x, d, reason);
  }
  template<class Tag, class T, class Policies, class B>
  static decorated<interval<T, Policies>, Tag> cast(decorated<interval<T, Policies>, B> const& x)
  {
    return decorated<interval<T, Policies>, Tag>(x.bare_interval, x.decor, x.reason);
  }
  template<class T, class Policies, class B>
  static interval<T, Policies> const& bare(decorated<interval<T, Policies>, B> const& x)
  {
    return x.bare_interval;
  }
  template<class T, class Policies, class B>
  static decoration dec(decorated<interval<T, Policies>, B> const& x)
  {
    return x.decor;
  }
  template<class T, class Policies, class B>
  static unsigned reason(decorated<interval<T, Policies>, B> const& x) { return x.reason; }
};

template<class R, class... X> using function_of = R (*)(X const&...);
// Not deduced, so the other arguments select an overload. One I for each B.
template<class R, class I, class... B>
using bare_query = typename mp11::mp_identity<R>::type (*)(mp11::mp_if_c<true, I, B> const&...);
template<class I, class... B> using bare_function = bare_query<I, I, B...>;

template<class T, class Policies> bool is_bounded(interval<T, Policies> const& x)
{
  T const inf = std::numeric_limits<T>::infinity();
  return -inf < x.lower() && x.upper() < inf;
}

// setDec (5.5.2). [inf,inf] and [-inf,-inf] are no intervals, but checking_base accepts them.
template<class B, class T, class Policies>
decorated<interval<T, Policies>, B> assemble(interval<T, Policies> const& x, decoration d)
{
  using I = interval<T, Policies>;
  T const inf = std::numeric_limits<T>::infinity();
  if (d == decoration::ill)
  {
    return access::make<B>(I::empty(), decoration::ill);
  }
  else if (numeric::empty(x))
  {
    return access::make<B>(I::empty(), decoration::trv);
  }
  else if (x.lower() == inf || x.upper() == -inf)
  {
    signal<Policies>(invalid_operand);
    return access::make<B>(I::empty(), decoration::ill, invalid_operand);
  }
  else if (d == decoration::com && !is_bounded(x))
  {
    d = decoration::dac;
  }
  return access::make<B>(x, d);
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

template<class T, class Policies>
decorated<interval<T, Policies> > set_dec(interval<T, Policies> const& x, decoration d)
{
  if (d == decoration::ill) {
    detail::signal<Policies>(undefined_operation); // allowed by 5.3
    return detail::access::make<any_dec_t>(
      interval<T, Policies>::empty(), d, undefined_operation);
  }
  return detail::assemble<any_dec_t>(x, d);
}

template<class T, class Policies>
decorated<interval<T, Policies> > new_dec(interval<T, Policies> const& x)
{
  return detail::assemble<any_dec_t>(x, decoration::com);
}

template<class I>
decorated<I> nums_to_interval(typename I::base_type l, typename I::base_type u)
{
  typename I::base_type const inf = std::numeric_limits<typename I::base_type>::infinity();
  if (!(l <= u) || l == inf || u == -inf)
  {
    detail::signal<typename I::traits_type>(undefined_operation);
    return detail::access::make<any_dec_t>(I::empty(), decoration::ill, undefined_operation);
  }
  return new_dec(I(l, u));
}

/*
 * Parts (6.7.8)
 */

template<class T, class Policies, class B>
bool is_nai(decorated<interval<T, Policies>, B> const& x)
{
  return detail::access::dec(x) == decoration::ill;
}

// The exceptions that led to NaI, or 0.
template<class T, class Policies, class B>
unsigned nai_reason(decorated<interval<T, Policies>, B> const& x)
{
  return detail::access::reason(x);
}

template<class T, class Policies, class B>
decoration decoration_part(decorated<interval<T, Policies>, B> const& x)
{
  return detail::access::dec(x);
}

// interval_part(NaI) returns Empty and signals.
template<class T, class Policies, class B>
interval<T, Policies> interval_part(decorated<interval<T, Policies>, B> const& x)
{
  if (is_nai(x))
  {
    detail::signal<Policies>(intvl_part_of_nai);
  }
  return detail::access::bare(x);
}

template<class T, class Policies, class B>
interval<T, Policies> operator*(decorated<interval<T, Policies>, B> const& x)
{
  return interval_part(x);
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

// The tags still possible under a static bound, strongest first.
using all_tags = mp11::mp_list<com_dec_t, dac_dec_t, def_dec_t, trv_dec_t, ill_dec_t>;
template<class Bound>
using candidates = mp11::mp_filter_q<mp11::mp_bind_front<std::is_base_of, Bound>, all_tags>;

template<class F, class I, class Tag>
using handler_result = decltype(std::declval<F&>()(std::declval<decorated<I, Tag> const&>()));

// The tags at or below Tag that f accepts, strongest first. An ambiguous call is left out.
template<class F, class I, class Tag>
using handler_tags = mp11::mp_filter_q<
  mp11::mp_bind_front<mp11::mp_valid_q, mp11::mp_quote<handler_result>, F, I>,
  mp11::mp_filter_q<mp11::mp_bind_back<std::is_base_of, Tag>,
                    mp11::mp_push_back<all_tags, any_dec_t> > >;
template<class F, class I, class Tag>
using handler_tag = mp11::mp_front<handler_tags<F, I, Tag> >;

template<class F, class I> struct has_handler
{
  template<class Tag> using fn = mp11::mp_not<mp11::mp_empty<handler_tags<F, I, Tag> > >;
};

template<class Tag, class F, class T, class Policies, class B>
using call_result = handler_result<F, interval<T, Policies>,
                                   handler_tag<F, interval<T, Policies>, Tag> >;

template<class Tag, class F, class T, class Policies, class B>
call_result<Tag, F, T, Policies, B> call(F& f, decorated<interval<T, Policies>, B> const& x)
{
  return f(access::cast<handler_tag<F, interval<T, Policies>, Tag> >(x));
}

template<class R, class Tag, class F, class T, class Policies, class B>
R visit_step(F& f, decorated<interval<T, Policies>, B> const& x, mp11::mp_list<Tag>)
{
  static_assert(std::is_same<R, call_result<Tag, F, T, Policies, B> >::value,
                "all handlers must return the same type");
  return call<Tag>(f, x);
}

template<class R, class Tag, class Next, class... More, class F, class T, class Policies, class B>
R visit_step(F& f, decorated<interval<T, Policies>, B> const& x,
             mp11::mp_list<Tag, Next, More...>)
{
  static_assert(std::is_same<R, call_result<Tag, F, T, Policies, B> >::value,
                "all handlers must return the same type");
  return access::dec(x) == Tag::value() ? call<Tag>(f, x)
                                        : visit_step<R>(f, x, mp11::mp_list<Next, More...>());
}

// The strongest tag decides the result type; visit_step checks that the others agree.
// void without a handler, so that visit can report it.
template<class F, class T, class Policies, class B>
using visit_result =
  mp11::mp_eval_or<void, call_result, mp11::mp_first<candidates<B> >, F, T, Policies, B>;

} // namespace detail

template<class F, class T, class Policies, class B>
detail::visit_result<typename std::remove_reference<F>::type, T, Policies, B>
visit(F&& f, decorated<interval<T, Policies>, B> const& x)
{
  using handlers = typename std::remove_reference<F>::type;
  static_assert(mp11::mp_all_of_q<detail::candidates<B>,
                                  detail::has_handler<handlers, interval<T, Policies> > >::value,
                "no handler accepts one of the decorations that x may have");
  using result = detail::visit_result<handlers, T, Policies, B>;
  return detail::visit_step<result>(f, x, detail::candidates<B>());
}

} // namespace decorations
} // namespace interval_lib
} // namespace numeric
} // namespace boost

#endif // BOOST_NUMERIC_INTERVAL_EXT_DECORATED_HPP

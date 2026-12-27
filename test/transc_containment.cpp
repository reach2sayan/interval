/* Boost test/transc_containment.cpp
 * test that the elementary functions contain the exact result
 *
 * Copyright 2026 Sayan Samanta
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cmath>
#include <iostream>
#include <limits>

namespace il = boost::numeric::interval_lib;

enum function { f_exp, f_log, f_sin, f_cos, f_tan, f_asin, f_acos,
                f_atan, f_sinh, f_cosh, f_tanh, f_asinh, f_acosh, f_atanh,
                f_exp2, f_exp10, f_log2, f_log10 };

// f(x) = y + rest, computed with 240 bits. Each number is m * 2^e with an integer m:
// some compilers get tables of inexact constants wrong with -frounding-math.
struct row { function f; double x_m; int x_e; double y_m; int y_e; double rest_m; int rest_e; };
row const table[] = {
  { f_exp, -8210927.0, -25, 7052057944229875.0, -53, 4208502987706111.0, -108 },
  { f_exp, -12378257.0, -18, 8270784138231165.0, -121, 2893740707407603.0, -174 },
  { f_exp, -1368773.0, -16, 8220418417291147.0, -83, 6973842556200933.0, -141 },
  { f_exp, 13182995.0, -27, 4968400518079505.0, -52, 7096860504922445.0, -111 },
  { f_exp, 8513219.0, -18, 8129178959070663.0, -6, 936782170232905.0, -59 },
  { f_exp, 8971669.0, -19, 7253218214014559.0, -28, 8865274994393745.0, -85 },
  { f_log, 12478581.0, -15, 6690453598416683.0, -50, -3303319154940899.0, -103 },
  { f_log, 6106729.0, -13, 7446689023211597.0, -50, -66085398487341.0, -97 },
  { f_log, 4271793.0, -22, 2638205934075315.0, -57, -1479776204688505.0, -120 },
  { f_log, 15871127.0, -24, -4000654119634887.0, -56, -2672579259588251.0, -117 },
  { f_log, 13752249.0, -24, -1790805961420857.0, -53, 7593911081800863.0, -118 },
  { f_log, 15782831.0, -24, -8805304229260109.0, -57, 8874833099689009.0, -112 },
  { f_sin, -2160149.0, -29, -4638872138049399.0, -60, 2835676113468093.0, -114 },
  { f_sin, -5310251.0, -20, 8455354723956911.0, -53, -947069411054065.0, -104 },
  { f_sin, 1066783.0, -19, 8055142993485621.0, -53, -1144031962406533.0, -106 },
  { f_sin, 6569971.0, -22, 9007112335419489.0, -53, 4569343630815939.0, -112 },
  { f_sin, 9816339.0, -21, -9002704282237551.0, -53, -3084006000003691.0, -106 },
  { f_sin, 8743691.0, -21, -1927822344021445.0, -51, -2923177902387019.0, -107 },
  { f_cos, -7050295.0, -24, 8223527856744609.0, -53, -8318834312898275.0, -107 },
  { f_cos, -1315473.0, -18, 2711176972315903.0, -53, -2390382289526203.0, -107 },
  { f_cos, 14300539.0, -33, 4503593386361937.0, -52, 4538501401555747.0, -107 },
  { f_cos, 16455693.0, -23, -3431722188561559.0, -53, 4443727750814517.0, -111 },
  { f_cos, 12053901.0, -34, 9007197037691991.0, -53, -3803108490106245.0, -106 },
  { f_cos, -2436741.0, -28, 4503414075310251.0, -52, 5543027748594365.0, -107 },
  { f_tan, -11030381.0, -26, -746975249299709.0, -52, -2534161171637345.0, -108 },
  { f_tan, -12188145.0, -24, -8003621799693781.0, -53, 6862885291190223.0, -111 },
  { f_tan, 10604847.0, -30, 5693619011467835.0, -59, -1008594754015887.0, -111 },
  { f_tan, 2634397.0, -29, 5657369886203027.0, -60, -8082493518765663.0, -114 },
  { f_tan, 193001.0, -18, 8162494759495355.0, -53, -922342018754521.0, -104 },
  { f_tan, 3394279.0, -28, 7289547156601701.0, -59, -7552141480243761.0, -113 },
  { f_asin, -4988939.0, -30, -5356851735943279.0, -60, 4479235230937847.0, -114 },
  { f_asin, -8464261.0, -24, -2381564308545405.0, -52, 6058421659491733.0, -108 },
  { f_asin, 11604147.0, -26, 1565349943546635.0, -53, -4624000309541815.0, -111 },
  { f_asin, -1959219.0, -21, -678968108767527.0, -49, -3677284482914983.0, -105 },
  { f_asin, -565581.0, -22, -2436574411581845.0, -54, 5672554011211661.0, -109 },
  { f_asin, -1763799.0, -21, -9000100539752257.0, -53, -2834501641955649.0, -106 },
  { f_acos, -13432921.0, -32, 221510100423833.0, -47, -3407930744781005.0, -106 },
  { f_acos, -2998685.0, -23, 2180141913844149.0, -50, 7906484266860977.0, -110 },
  { f_acos, 10896365.0, -24, 1945338632830761.0, -51, 3223138585354997.0, -118 },
  { f_acos, -4346813.0, -24, 4127270942553387.0, -51, 4224713323886629.0, -119 },
  { f_acos, 3785079.0, -22, 8023832746971249.0, -54, -6734580789338019.0, -116 },
  { f_acos, 15319805.0, -24, 7564165366057785.0, -54, -5158215886570677.0, -114 },
  { f_atan, -4958521.0, -23, -300531389408843.0, -49, -4615151386565897.0, -108 },
  { f_atan, -4148959.0, -17, -6932009412065673.0, -52, -7785405222390415.0, -107 },
  { f_atan, 6172831.0, -27, 6623359564393745.0, -57, -487707013023211.0, -107 },
  { f_atan, 16721165.0, -20, 6792188574212705.0, -52, -5460662398275795.0, -106 },
  { f_atan, -7554575.0, -19, -3381093991630079.0, -51, -1739781897204521.0, -104 },
  { f_atan, -9359437.0, -19, -53298615551493.0, -45, 937536492798197.0, -105 },
  { f_sinh, -2811027.0, -24, -3032459343769403.0, -54, 7937884808734881.0, -111 },
  { f_sinh, -12002783.0, -18, -1170993116302405.0, 15, -6347072697499333.0, -41 },
  { f_sinh, 5153775.0, -28, 691770468609561.0, -55, 2980500617090593.0, -111 },
  { f_sinh, 7257453.0, -17, 2074930372825407.0, 28, -7969278929382943.0, -30 },
  { f_sinh, -4736645.0, -17, -4947869424159951.0, -1, -7175643584407515.0, -55 },
  { f_sinh, -4005099.0, -18, -4636126565767933.0, -31, -1121045138808631.0, -83 },
  { f_cosh, -5548101.0, -25, 2282651431131541.0, -51, -522929041227499.0, -102 },
  { f_cosh, -2606953.0, -15, 1930339501492481.0, 63, -3071752631121291.0, 8 },
  { f_cosh, -6752873.0, -17, 5653743935714017.0, 21, 5181763695864363.0, -36 },
  { f_cosh, -8121429.0, -18, 455939718990159.0, -5, 8078856709269821.0, -66 },
  { f_cosh, 16457023.0, -18, 6687174126178681.0, 37, 2286338135017173.0, -18 },
  { f_cosh, -4293645.0, -17, 673969546946947.0, -3, 7435266888673995.0, -67 },
  { f_tanh, -4003543.0, -21, -1077491340205523.0, -50, 7556282195793465.0, -110 },
  { f_tanh, -955941.0, -17, -1125898865263621.0, -50, 3047408854582685.0, -110 },
  { f_tanh, 191699.0, -23, 3292790567189865.0, -57, 8088260166336851.0, -113 },
  { f_tanh, 12165401.0, -22, 2238218473406131.0, -51, -8976324908443789.0, -107 },
  { f_tanh, -14255609.0, -36, -1913355423789897.0, -63, -3782454979860793.0, -120 },
  { f_tanh, -13256049.0, -21, -9007141005840797.0, -53, 8630587117009441.0, -108 },
  { f_asinh, -1212361.0, -13, -3203368477208355.0, -49, -134845142160365.0, -102 },
  { f_asinh, -4515417.0, -13, -7887202165837167.0, -50, -8321611994122165.0, -104 },
  { f_asinh, -10779451.0, -18, -4964991094332337.0, -50, -6279299039358289.0, -105 },
  { f_asinh, -15716525.0, -14, -8511026637539551.0, -50, -6770718962711649.0, -106 },
  { f_asinh, 13837587.0, -18, 5246115735687803.0, -50, 603572192324891.0, -101 },
  { f_asinh, 5456801.0, -13, 8100408111384085.0, -50, -4237438492596085.0, -103 },
  { f_acosh, 10954807.0, -21, 328911217092575.0, -47, 4029743630426473.0, -105 },
  { f_acosh, 11265389.0, -15, 3677855076779955.0, -49, -7831594356289041.0, -104 },
  { f_acosh, 4847315.0, -21, 833459997512965.0, -49, 8020740986563889.0, -108 },
  { f_acosh, 7044667.0, -13, 2096992778873169.0, -48, -2559002372256637.0, -103 },
  { f_acosh, 1236125.0, -20, 5309961577406865.0, -53, 8923946582957039.0, -107 },
  { f_acosh, 10970519.0, -14, 1013282927928997.0, -47, -2266566805418281.0, -103 },
  { f_atanh, -13251845.0, -32, -3557276343765233.0, -60, -39382800394873.0, -112 },
  { f_atanh, -6830961.0, -24, -486612271524995.0, -50, 5829210635636195.0, -108 },
  { f_atanh, -1820245.0, -29, -7817922702229801.0, -61, 6282709927172853.0, -116 },
  { f_atanh, -16443033.0, -25, -4828883164685183.0, -53, -5893203348661657.0, -107 },
  { f_atanh, 7408441.0, -25, 8087928983564313.0, -55, 2976583257519131.0, -108 },
  { f_atanh, 15726103.0, -24, 7727034407322929.0, -52, 1364164552756831.0, -106 },
  { f_exp2, 11292155.0, -28, 4636850241772851.0, -52, 6119831062051353.0, -107 },
  { f_exp2, -5166659.0, -31, 1124023862488137.0, -50, 5486620855725013.0, -108 },
  { f_exp2, 11811609.0, -19, 406107859696243.0, -26, 3710996881394821.0, -83 },
  { f_exp2, -4429789.0, -16, 46644882990705.0, -113, 6636026666811397.0, -174 },
  { f_exp2, 9475655.0, -20, 2309799109416647.0, -42, 7917450001864665.0, -97 },
  { f_exp2, -2525559.0, -18, 5803147365368139.0, -62, -3225468036618297.0, -115 },
  { f_exp10, 4356225.0, -29, 2294266586973805.0, -51, 5437483258295577.0, -107 },
  { f_exp10, -2884755.0, -26, 1019796656925339.0, -50, -8108121185326893.0, -107 },
  { f_exp10, 780509.0, -15, 2456996320928451.0, 28, 6312015962074601.0, -28 },
  { f_exp10, -13813345.0, -21, 2446096061638253.0, -73, 6262602020680767.0, -133 },
  { f_exp10, 6538947.0, -22, 2549096361668327.0, -46, -7177031842927307.0, -101 },
  { f_exp10, -8991737.0, -19, 2295420511732899.0, -108, 2633851929842973.0, -162 },
  { f_log2, 8273103.0, -23, -1441359902488197.0, -56, -6660425478799377.0, -113 },
  { f_log2, 8611177.0, -23, 5444529428038077.0, -57, -2838528429178765.0, -110 },
  { f_log2, 5452693.0, -31, -4853451912913485.0, -49, -2824012400984973.0, -103 },
  { f_log2, 6052113.0, -37, -8146444557253753.0, -49, 8945791319601817.0, -107 },
  { f_log2, 15113.0, 5, 2657616706175957.0, -47, 5402050386931699.0, -102 },
  { f_log2, 3747793.0, -25, -7121069571153747.0, -51, 6594954860310847.0, -106 },
  { f_log10, 8171613.0, -23, -6561339467039935.0, -59, 8897115434427301.0, -113 },
  { f_log10, 8389821.0, -23, 2316719916594413.0, -65, 8269784135640525.0, -120 },
  { f_log10, 7268255.0, -32, -1560232518630601.0, -49, 5398016573078177.0, -106 },
  { f_log10, 3124989.0, -33, -7744257882581083.0, -51, -4919112674432113.0, -105 },
  { f_log10, 55317.0, -34, -6183623821205339.0, -50, 4720419321251797.0, -104 },
  { f_log10, 4535087.0, -8, 2391605990042903.0, -49, -8584660985508869.0, -106 }
};

template<class I> I call(function f, I const& x)
{
  switch (f) {
  case f_exp: return exp(x);
  case f_log: return log(x);
  case f_sin: return sin(x);
  case f_cos: return cos(x);
  case f_tan: return tan(x);
  case f_asin: return asin(x);
  case f_acos: return acos(x);
  case f_atan: return atan(x);
  case f_sinh: return sinh(x);
  case f_cosh: return cosh(x);
  case f_tanh: return tanh(x);
  case f_asinh: return asinh(x);
  case f_acosh: return acosh(x);
  case f_atanh: return atanh(x);
  case f_exp2: return exp2(x);
  case f_exp10: return exp10(x);
  case f_log2: return log2(x);
  case f_log10: return log10(x);
  }
  return I::empty();
}

template<class I> void test()
{
  using T = typename I::base_type;
  T const inf = std::numeric_limits<T>::infinity(), max_ = (std::numeric_limits<T>::max)();

  for (std::size_t i = 0; i < sizeof(table) / sizeof(table[0]); ++i)
  {
    row const& r = table[i];
    I const z = call(r.f, I(static_cast<T>(std::ldexp(r.x_m, r.x_e))));
    long double const l = z.lower(), u = z.upper(), y = std::ldexp(r.y_m, r.y_e);
    long double const rest = std::ldexp(r.rest_m, r.rest_e);
    // rest has 53 bits, which matters for a long double of 113
    long double const error = std::fabs(rest) * std::numeric_limits<double>::epsilon();
    if (!BOOST_TEST(l - y <= rest + error && u - y >= rest - error))
      std::cerr << "  row " << i << ", " << std::numeric_limits<T>::digits << " digits\n";
    // and not much wider than the error allowed to libm; sin and cos also reduce x
    if (r.f != f_sin && r.f != f_cos && r.f != f_tan)
      BOOST_TEST(width(z) <= norm(z) * std::ldexp(T(1), 6 - std::numeric_limits<T>::digits));
  }

  // exact values stay exact
  I const zero(0), one(1);
  BOOST_TEST(equal(exp(zero), one) && equal(cosh(zero), one) && equal(log(one), zero));
  BOOST_TEST(equal(atan(zero), zero) && equal(sinh(zero), zero) && equal(tanh(zero), zero));
  BOOST_TEST(equal(asin(zero), zero) && equal(asinh(zero), zero) && equal(atanh(zero), zero));

  BOOST_TEST(equal(exp2(zero), one) && equal(exp10(zero), one));
  BOOST_TEST(equal(log2(one), zero) && equal(log10(one), zero));

  // overflow, underflow and infinite bounds
  T const large = 20000;
  I const o = exp(I(large)), v = exp(I(-large)), s = sinh(I(-large));
  BOOST_TEST(o.lower() > 0 && o.lower() <= max_ && o.upper() == inf);
  BOOST_TEST(v.lower() == 0 && v.upper() > 0);
  BOOST_TEST(s.lower() == -inf && s.upper() >= -max_ && s.upper() < 0);
  I const whole = I::whole();
  BOOST_TEST(exp(whole).lower() == 0 && exp(whole).upper() == inf);
  BOOST_TEST(exp2(whole).lower() == 0 && exp10(whole).lower() == 0);
  BOOST_TEST(exp2(I(large)).upper() == inf && exp10(I(-large)).lower() == 0);
  BOOST_TEST(log2(I(0, 1)).lower() == -inf && log10(I(-1, 1)).lower() == -inf);
  BOOST_TEST(empty(log2(I(-1, 0))) && empty(log10(I(-2, -1))));
  BOOST_TEST(equal(sinh(whole), whole) && equal(asinh(whole), whole));
  BOOST_TEST(equal(tanh(whole), I(-1, 1)) && equal(cosh(whole), I(1, inf)));

  // never outside the range of the function
  BOOST_TEST(cos(I(T(0.001f))).upper() <= 1 && tanh(I(large)).upper() == 1);
  BOOST_TEST(cosh(I(T(0.001f))).lower() >= 1 && acosh(I(1, 2)).lower() == 0);
}

template<class T> void test_policies()
{
  using boost::numeric::interval;
  test<interval<T, il::policies<il::save_state<il::rounded_transc_std<T> >,
                                il::checking_base<T> > > >();
  test<interval<T, il::policies<il::save_state<il::rounded_transc_opp<T> >,
                                il::checking_base<T> > > >();
}

int switches = 0;
bool is_upward = false;
template<class T> struct counting: il::rounding_control<T>
{
  using base = il::rounding_control<T>;
  static void upward()     { ++switches; is_upward = true; base::upward(); }
  static void downward()   { ++switches; is_upward = false; base::downward(); }
  static void to_nearest() { ++switches; is_upward = false; base::to_nearest(); }
};

// A policy with its own exp must keep it.
template<class T> struct own_exp: il::save_state<il::rounded_transc_opp<T> >
{
  T exp_down(T const&) { return 42; }
  T exp_up(T const&) { return 43; }
};

template<class T> void test_switches()
{
  using checking = il::checking_base<T>;
  using opp = il::rounded_transc_opp<T, il::rounded_arith_opp<T, counting<T> > >;
  using I = boost::numeric::interval<T, il::policies<il::save_state<opp>, checking> >;
  using R = typename il::unprotect<I>::type;
  I const x(T(0), T(1));
  switches = 0;
  I const y = exp(x);
  BOOST_TEST_EQ(switches, 1); // and one to restore the caller's mode
  {
    typename I::traits_type::rounding rnd BOOST_ATTRIBUTE_UNUSED;
    R const xr(T(0), T(1));
    switches = 0;
    R const z = exp(xr);
    BOOST_TEST_EQ(switches, 2);
    BOOST_TEST(is_upward);
    BOOST_TEST(z.lower() == y.lower() && z.upper() == y.upper());
    cos(R(1, 2));
    BOOST_TEST(is_upward);
    tan(R(0, 1));
    BOOST_TEST(is_upward);
  }
  using J = boost::numeric::interval<T, il::policies<own_exp<T>, checking> >;
  J const w = exp(J(0, 1));
  BOOST_TEST(w.lower() == 42 && w.upper() == 43);
}

int main()
{
  test_switches<float>();
  test_switches<double>();
  test_switches<long double>();
  test_policies<float>();
  test_policies<double>();
  test_policies<long double>();
  return boost::report_errors();
}

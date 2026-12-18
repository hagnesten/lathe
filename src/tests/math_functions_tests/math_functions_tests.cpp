#include "tests/math_functions_tests/math_functions_tests.h"
#include "tests/math_tools/math_tools.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/hyperbolic/hyperbolic.h"
#include "stock/math/roots/roots.h"
#include "stock/strings/writer/writer.h"

double tests::math_ulps ( double got, double expected, double expected_low ) {

	if ( stock::is_nan ( expected ) )
		return stock::is_nan ( got ) ? 0.0 : 1e9;

	if ( stock::is_infinite ( expected ) ) {

		if ( got == expected )
			return 0.0;

		return stock::abs ( got ) == stock::double_most && stock::is_negative ( got ) == stock::is_negative ( expected ) ? 1.0 : 1e9;

	}

	if ( !stock::is_finite ( got ) )
		return 1e9;

	double size = stock::abs ( expected );
	double gap = size == stock::double_most ? size - stock::next_after ( size, 0.0 ) : stock::next_after ( size, stock::double_infinity ) - size;

	return stock::abs ( ( got - expected ) - expected_low ) / gap;

}

double tests::math_worst ( const math_reference* cases, int32_t count, math_function run ) {

	double worst = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {

		double error = math_ulps ( run ( cases [ i ].input, cases [ i ].other ), cases [ i ].expected, cases [ i ].expected_low );

		if ( error > worst )
			worst = error;

	}

	return worst;

}

bool tests::math_within ( check& report, const math_reference* cases, int32_t count, math_function run, const char* what ) {

	double worst = 0.0;
	int32_t worst_at = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		double error = math_ulps ( run ( cases [ i ].input, cases [ i ].other ), cases [ i ].expected, cases [ i ].expected_low );

		if ( error > worst ) {

			worst = error;
			worst_at = i;

		}

	}

	if ( worst <= MATH_FUNCTIONS_BOUND )
		return true;

	stock::writer line;

	line.add ( what ).add ( ": worst error " ).real ( worst ).add ( " ulp at " ).real ( cases [ worst_at ].input );

	if ( cases [ worst_at ].other != 0.0 )
		line.add ( ", " ).real ( cases [ worst_at ].other );

	report.failures.push ( line.take ( ) );

	return false;

}

bool tests::math_same_bits ( double got, double wanted ) {

	if ( stock::is_nan ( wanted ) )
		return stock::is_nan ( got );

	return stock::double_bits ( got ) == stock::double_bits ( wanted );

}

bool tests::math_same_bits_float ( float got, float wanted ) {

	if ( stock::is_nan ( wanted ) )
		return stock::is_nan ( got );

	return stock::float_bits ( got ) == stock::float_bits ( wanted );

}

uint64_t tests::math_sweep_hash ( math_function run, math_function_float run_float, int32_t least_exponent, int32_t most_exponent, bool two ) {

	math_random random;
	math_hash hash;

	for ( int32_t i = 0; i < MATH_FUNCTIONS_SWEEP; i++ ) {

		double input = random.any_double ( least_exponent, most_exponent );
		double other = two ? random.any_double ( least_exponent, most_exponent ) : 0.0;

		hash.add ( run ( input, other ) );
		hash.add ( run_float ( static_cast < float > ( input ), static_cast < float > ( other ) ) );

	}

	return hash.value;

}

void tests::trigonometry_is_within_one_ulp ( check& report ) {

	math_within ( report, sin_references, MATH_REFERENCES_SIN, [ ] ( double x, double ) { return stock::sin ( x ); }, "sin" );
	math_within ( report, cos_references, MATH_REFERENCES_COS, [ ] ( double x, double ) { return stock::cos ( x ); }, "cos" );
	math_within ( report, tan_references, MATH_REFERENCES_TAN, [ ] ( double x, double ) { return stock::tan ( x ); }, "tan" );
	math_within ( report, sin_references, MATH_REFERENCES_SIN, [ ] ( double x, double ) { double s = 0.0; double c = 0.0; stock::sin_cos ( x, s, c ); return s; }, "sin_cos sine" );
	math_within ( report, cos_references, MATH_REFERENCES_COS, [ ] ( double x, double ) { double s = 0.0; double c = 0.0; stock::sin_cos ( x, s, c ); return c; }, "sin_cos cosine" );

}

void tests::exponentials_are_within_one_ulp ( check& report ) {

	math_within ( report, exp_references, MATH_REFERENCES_EXP, [ ] ( double x, double ) { return stock::exp ( x ); }, "exp" );
	math_within ( report, exp2_references, MATH_REFERENCES_EXP2, [ ] ( double x, double ) { return stock::exp2 ( x ); }, "exp2" );

}

void tests::logarithms_are_within_one_ulp ( check& report ) {

	math_within ( report, log_references, MATH_REFERENCES_LOG, [ ] ( double x, double ) { return stock::log ( x ); }, "log" );
	math_within ( report, log2_references, MATH_REFERENCES_LOG2, [ ] ( double x, double ) { return stock::log2 ( x ); }, "log2" );
	math_within ( report, log10_references, MATH_REFERENCES_LOG10, [ ] ( double x, double ) { return stock::log10 ( x ); }, "log10" );

}

void tests::powers_and_roots_are_within_one_ulp ( check& report ) {

	math_within ( report, pow_references, MATH_REFERENCES_POW, [ ] ( double x, double y ) { return stock::pow ( x, y ); }, "pow" );
	math_within ( report, cbrt_references, MATH_REFERENCES_CBRT, [ ] ( double x, double ) { return stock::cbrt ( x ); }, "cbrt" );
	math_within ( report, hypot_references, MATH_REFERENCES_HYPOT, [ ] ( double x, double y ) { return stock::hypot ( x, y ); }, "hypot" );

}

void tests::hyperbolics_are_within_one_ulp ( check& report ) {

	math_within ( report, sinh_references, MATH_REFERENCES_SINH, [ ] ( double x, double ) { return stock::sinh ( x ); }, "sinh" );
	math_within ( report, cosh_references, MATH_REFERENCES_COSH, [ ] ( double x, double ) { return stock::cosh ( x ); }, "cosh" );
	math_within ( report, tanh_references, MATH_REFERENCES_TANH, [ ] ( double x, double ) { return stock::tanh ( x ); }, "tanh" );

}

void tests::inverse_trigonometry_is_within_one_ulp ( check& report ) {

	math_within ( report, asin_references, MATH_REFERENCES_ASIN, [ ] ( double x, double ) { return stock::asin ( x ); }, "asin" );
	math_within ( report, acos_references, MATH_REFERENCES_ACOS, [ ] ( double x, double ) { return stock::acos ( x ); }, "acos" );
	math_within ( report, atan_references, MATH_REFERENCES_ATAN, [ ] ( double x, double ) { return stock::atan ( x ); }, "atan" );
	math_within ( report, atan2_references, MATH_REFERENCES_ATAN2, [ ] ( double y, double x ) { return stock::atan2 ( y, x ); }, "atan2" );

}

void tests::trigonometry_handles_special_values ( check& report ) {

	double infinity = stock::double_infinity;
	double nan = stock::double_nan;

	report.expect ( math_same_bits ( stock::sin ( 0.0 ), 0.0 ) && math_same_bits ( stock::sin ( -0.0 ), -0.0 ), "sin keeps the sign of zero" );
	report.expect ( math_same_bits ( stock::tan ( 0.0 ), 0.0 ) && math_same_bits ( stock::tan ( -0.0 ), -0.0 ), "tan keeps the sign of zero" );
	report.expect ( math_same_bits ( stock::cos ( 0.0 ), 1.0 ) && math_same_bits ( stock::cos ( -0.0 ), 1.0 ), "cos of zero is one" );
	report.expect ( stock::is_nan ( stock::sin ( infinity ) ) && stock::is_nan ( stock::sin ( -infinity ) ) && stock::is_nan ( stock::sin ( nan ) ), "sin of infinity or NaN is NaN" );
	report.expect ( stock::is_nan ( stock::cos ( infinity ) ) && stock::is_nan ( stock::cos ( -infinity ) ) && stock::is_nan ( stock::cos ( nan ) ), "cos of infinity or NaN is NaN" );
	report.expect ( stock::is_nan ( stock::tan ( infinity ) ) && stock::is_nan ( stock::tan ( nan ) ), "tan of infinity or NaN is NaN" );
	report.expect ( math_same_bits ( stock::sin ( 5e-324 ), 5e-324 ) && math_same_bits ( stock::sin ( -1e-300 ), -1e-300 ), "sin of a tiny value is the value" );

	double sine = 1.0;
	double cosine = 1.0;

	stock::sin_cos ( infinity, sine, cosine );
	report.expect ( stock::is_nan ( sine ) && stock::is_nan ( cosine ), "sin_cos of infinity gives two NaNs" );
	stock::sin_cos ( -0.0, sine, cosine );
	report.expect ( math_same_bits ( sine, -0.0 ) && math_same_bits ( cosine, 1.0 ), "sin_cos of negative zero" );
	stock::sin_cos ( 0x1.7adeac4b1255fp-27, sine, cosine );
	report.expect ( math_same_bits ( cosine, 0x1.fffffffffffffp-1 ), "sin_cos rounds the cosine of 1.1e-8 below one, as cos does" );

	report.expect ( math_same_bits_float ( stock::sin ( -0.0f ), -0.0f ) && math_same_bits_float ( stock::cos ( 0.0f ), 1.0f ), "float zeros" );
	report.expect ( stock::is_nan ( stock::sin ( stock::float_infinity ) ) && stock::is_nan ( stock::tan ( stock::float_nan ) ), "float infinities and NaNs" );

}

void tests::exponentials_and_logarithms_handle_special_values ( check& report ) {

	double infinity = stock::double_infinity;
	double nan = stock::double_nan;

	report.expect ( math_same_bits ( stock::exp ( 0.0 ), 1.0 ) && math_same_bits ( stock::exp ( -0.0 ), 1.0 ), "exp of zero is one" );
	report.expect ( math_same_bits ( stock::exp ( infinity ), infinity ) && math_same_bits ( stock::exp ( -infinity ), 0.0 ), "exp of infinities" );
	report.expect ( math_same_bits ( stock::exp ( 1000.0 ), infinity ) && math_same_bits ( stock::exp ( -1000.0 ), 0.0 ), "exp overflows to infinity and underflows to zero" );
	report.expect ( math_ulps ( stock::exp ( 709.0 ), 0x1.d422d2be5dc9bp+1022, 0.0 ) <= 1.0, "exp just below overflow" );
	report.expect ( stock::is_nan ( stock::exp ( nan ) ) && stock::is_nan ( stock::exp2 ( nan ) ), "exp of NaN" );
	report.expect ( math_same_bits ( stock::exp2 ( 0.0 ), 1.0 ) && math_same_bits ( stock::exp2 ( infinity ), infinity ) && math_same_bits ( stock::exp2 ( -infinity ), 0.0 ), "exp2 of zero and infinities" );
	report.expect ( math_same_bits ( stock::exp2 ( 1024.0 ), infinity ) && math_same_bits ( stock::exp2 ( -1075.0 ), 0.0 ) && math_same_bits ( stock::exp2 ( -1074.0 ), 5e-324 ), "exp2 at the edges" );

	report.expect ( math_same_bits ( stock::log ( 1.0 ), 0.0 ) && math_same_bits ( stock::log2 ( 1.0 ), 0.0 ) && math_same_bits ( stock::log10 ( 1.0 ), 0.0 ), "the logarithm of one is positive zero" );
	report.expect ( math_same_bits ( stock::log ( 0.0 ), -infinity ) && math_same_bits ( stock::log ( -0.0 ), -infinity ), "log of zero is negative infinity" );
	report.expect ( math_same_bits ( stock::log2 ( 0.0 ), -infinity ) && math_same_bits ( stock::log10 ( -0.0 ), -infinity ), "log2 and log10 of zero" );
	report.expect ( stock::is_nan ( stock::log ( -1.0 ) ) && stock::is_nan ( stock::log2 ( -5e-324 ) ) && stock::is_nan ( stock::log10 ( -infinity ) ), "logarithms of negative values are NaN" );
	report.expect ( math_same_bits ( stock::log ( infinity ), infinity ) && math_same_bits ( stock::log10 ( infinity ), infinity ), "logarithms of infinity" );
	report.expect ( stock::is_nan ( stock::log ( nan ) ) && stock::is_nan ( stock::log2 ( nan ) ), "logarithms of NaN" );
	report.expect ( math_same_bits_float ( stock::exp ( 0.0f ), 1.0f ) && math_same_bits_float ( stock::log ( 0.0f ), -stock::float_infinity ) && math_same_bits_float ( stock::exp ( 100.0f ), stock::float_infinity ), "float edges" );

}

void tests::powers_follow_every_c99_special_case ( check& report ) {

	double infinity = stock::double_infinity;
	double nan = stock::double_nan;

	report.expect ( math_same_bits ( stock::pow ( nan, 0.0 ), 1.0 ) && math_same_bits ( stock::pow ( 3.0, -0.0 ), 1.0 ) && math_same_bits ( stock::pow ( -infinity, 0.0 ), 1.0 ), "anything to the power zero is one" );
	report.expect ( math_same_bits ( stock::pow ( 1.0, nan ), 1.0 ) && math_same_bits ( stock::pow ( 1.0, infinity ), 1.0 ) && math_same_bits ( stock::pow ( 1.0, -7.5 ), 1.0 ), "one to any power is one" );
	report.expect ( math_same_bits ( stock::pow ( 0.0, -3.0 ), infinity ) && math_same_bits ( stock::pow ( -0.0, -3.0 ), -infinity ), "zero to a negative odd whole power" );
	report.expect ( math_same_bits ( stock::pow ( 0.0, -2.0 ), infinity ) && math_same_bits ( stock::pow ( -0.0, -0.5 ), infinity ) && math_same_bits ( stock::pow ( -0.0, -infinity ), infinity ), "zero to other negative powers" );
	report.expect ( math_same_bits ( stock::pow ( -0.0, 3.0 ), -0.0 ) && math_same_bits ( stock::pow ( 0.0, 3.0 ), 0.0 ), "zero to a positive odd whole power keeps its sign" );
	report.expect ( math_same_bits ( stock::pow ( -0.0, 2.0 ), 0.0 ) && math_same_bits ( stock::pow ( -0.0, 0.5 ), 0.0 ), "zero to other positive powers is positive zero" );
	report.expect ( math_same_bits ( stock::pow ( -1.0, infinity ), 1.0 ) && math_same_bits ( stock::pow ( -1.0, -infinity ), 1.0 ), "minus one to an infinite power is one" );
	report.expect ( math_same_bits ( stock::pow ( 0.5, -infinity ), infinity ) && math_same_bits ( stock::pow ( -0.5, infinity ), 0.0 ), "small bases to infinite powers" );
	report.expect ( math_same_bits ( stock::pow ( 2.0, -infinity ), 0.0 ) && math_same_bits ( stock::pow ( -2.0, infinity ), infinity ), "large bases to infinite powers" );
	report.expect ( math_same_bits ( stock::pow ( -infinity, -3.0 ), -0.0 ) && math_same_bits ( stock::pow ( -infinity, -2.0 ), 0.0 ), "negative infinity to negative powers" );
	report.expect ( math_same_bits ( stock::pow ( -infinity, 3.0 ), -infinity ) && math_same_bits ( stock::pow ( -infinity, 2.5 ), infinity ), "negative infinity to positive powers" );
	report.expect ( math_same_bits ( stock::pow ( infinity, -1.0 ), 0.0 ) && math_same_bits ( stock::pow ( infinity, 0.5 ), infinity ), "positive infinity to any power" );
	report.expect ( stock::is_nan ( stock::pow ( -2.0, 0.5 ) ) && stock::is_nan ( stock::pow ( -8.0, 1.0 / 3.0 ) ), "a negative base to a fractional power is NaN" );
	report.expect ( stock::is_nan ( stock::pow ( nan, 1.0 ) ) && stock::is_nan ( stock::pow ( 2.0, nan ) ), "NaN otherwise spreads" );
	report.expect ( math_same_bits ( stock::pow ( -2.0, 3.0 ), -8.0 ) && math_same_bits ( stock::pow ( -2.0, 2.0 ), 4.0 ) && math_same_bits ( stock::pow ( -2.0, -1.0 ), -0.5 ), "negative bases to whole powers" );
	report.expect ( math_same_bits ( stock::pow ( 10.0, 309.0 ), infinity ) && math_same_bits ( stock::pow ( 10.0, -400.0 ), 0.0 ) && math_same_bits ( stock::pow ( -10.0, 309.0 ), -infinity ), "pow overflows and underflows with the right sign" );
	report.expect ( math_same_bits ( stock::pow ( 2.0, 1e300 ), infinity ) && math_same_bits ( stock::pow ( 0.5, 1e300 ), 0.0 ), "huge powers" );
	report.expect ( math_same_bits_float ( stock::pow ( -0.0f, -1.0f ), -stock::float_infinity ) && math_same_bits_float ( stock::pow ( 2.0f, 10.0f ), 1024.0f ), "float powers" );

}

void tests::roots_and_hyperbolics_handle_special_values ( check& report ) {

	double infinity = stock::double_infinity;
	double nan = stock::double_nan;

	report.expect ( math_same_bits ( stock::cbrt ( 0.0 ), 0.0 ) && math_same_bits ( stock::cbrt ( -0.0 ), -0.0 ), "cbrt keeps the sign of zero" );
	report.expect ( math_same_bits ( stock::cbrt ( infinity ), infinity ) && math_same_bits ( stock::cbrt ( -infinity ), -infinity ) && stock::is_nan ( stock::cbrt ( nan ) ), "cbrt of infinities and NaN" );
	report.expect ( math_same_bits ( stock::hypot ( infinity, nan ), infinity ) && math_same_bits ( stock::hypot ( nan, -infinity ), infinity ), "hypot with an infinity is infinity even beside NaN" );
	report.expect ( stock::is_nan ( stock::hypot ( nan, 1.0 ) ) && stock::is_nan ( stock::hypot ( 2.0, nan ) ), "hypot with NaN and a finite value is NaN" );
	report.expect ( math_same_bits ( stock::hypot ( -3.0, 0.0 ), 3.0 ) && math_same_bits ( stock::hypot ( -0.0, -0.0 ), 0.0 ), "hypot with a zero is the other size" );
	report.expect ( math_ulps ( stock::hypot ( 1e308, 1e308 ), 0x1.92c80954c51f5p+1023, 0.0 ) <= 1.0, "hypot does not overflow early" );
	report.expect ( stock::hypot ( 5e-324, 5e-324 ) > 0.0, "hypot does not underflow early" );

	report.expect ( math_same_bits ( stock::sinh ( -0.0 ), -0.0 ) && math_same_bits ( stock::tanh ( -0.0 ), -0.0 ) && math_same_bits ( stock::cosh ( -0.0 ), 1.0 ), "hyperbolics at zero" );
	report.expect ( math_same_bits ( stock::sinh ( -infinity ), -infinity ) && math_same_bits ( stock::cosh ( -infinity ), infinity ), "sinh and cosh of infinities" );
	report.expect ( math_same_bits ( stock::tanh ( infinity ), 1.0 ) && math_same_bits ( stock::tanh ( -infinity ), -1.0 ) && math_same_bits ( stock::tanh ( 40.0 ), 1.0 ), "tanh reaches one" );
	report.expect ( math_same_bits ( stock::sinh ( 711.0 ), infinity ) && math_same_bits ( stock::cosh ( -711.0 ), infinity ), "sinh and cosh overflow" );
	report.expect ( stock::is_nan ( stock::sinh ( nan ) ) && stock::is_nan ( stock::cosh ( nan ) ) && stock::is_nan ( stock::tanh ( nan ) ), "hyperbolics of NaN" );
	report.expect ( math_same_bits ( stock::sinh ( 1e-300 ), 1e-300 ) && math_same_bits ( stock::tanh ( -1e-300 ), -1e-300 ), "tiny values pass through" );

}

void tests::inverse_trigonometry_handles_special_values ( check& report ) {

	double infinity = stock::double_infinity;
	double nan = stock::double_nan;

	report.expect ( math_same_bits ( stock::asin ( -0.0 ), -0.0 ) && math_same_bits ( stock::atan ( -0.0 ), -0.0 ), "asin and atan keep the sign of zero" );
	report.expect ( math_same_bits ( stock::acos ( 1.0 ), 0.0 ), "acos of one is positive zero" );
	report.expect ( math_same_bits ( stock::asin ( 1.0 ), stock::half_pi ) && math_same_bits ( stock::asin ( -1.0 ), -stock::half_pi ), "asin of one is a quarter turn" );
	report.expect ( math_same_bits ( stock::acos ( -1.0 ), stock::pi ) && math_same_bits ( stock::acos ( 0.0 ), stock::half_pi ), "acos of minus one and zero" );
	report.expect ( stock::is_nan ( stock::asin ( 1.0000000000000002 ) ) && stock::is_nan ( stock::acos ( -2.0 ) ) && stock::is_nan ( stock::asin ( infinity ) ), "outside the unit range is NaN" );
	report.expect ( math_same_bits ( stock::atan ( infinity ), stock::half_pi ) && math_same_bits ( stock::atan ( -infinity ), -stock::half_pi ), "atan of infinities" );
	report.expect ( stock::is_nan ( stock::asin ( nan ) ) && stock::is_nan ( stock::acos ( nan ) ) && stock::is_nan ( stock::atan ( nan ) ), "inverse functions of NaN" );
	report.expect ( math_same_bits ( stock::atan ( 1e-300 ), 1e-300 ) && math_same_bits ( stock::asin ( 5e-324 ), 5e-324 ), "tiny values pass through" );

}

void tests::atan2_follows_every_c99_special_case ( check& report ) {

	double infinity = stock::double_infinity;
	double nan = stock::double_nan;
	double pi = stock::pi;
	double half = stock::half_pi;
	double quarter = stock::quarter_pi;
	double three_quarters = 0x1.2d97c7f3321d2p+1;

	report.expect ( math_same_bits ( stock::atan2 ( 0.0, -0.0 ), pi ) && math_same_bits ( stock::atan2 ( -0.0, -0.0 ), -pi ), "zero over negative zero" );
	report.expect ( math_same_bits ( stock::atan2 ( 0.0, 0.0 ), 0.0 ) && math_same_bits ( stock::atan2 ( -0.0, 0.0 ), -0.0 ), "zero over positive zero" );
	report.expect ( math_same_bits ( stock::atan2 ( 0.0, -2.0 ), pi ) && math_same_bits ( stock::atan2 ( -0.0, -2.0 ), -pi ), "zero over a negative value" );
	report.expect ( math_same_bits ( stock::atan2 ( 0.0, 2.0 ), 0.0 ) && math_same_bits ( stock::atan2 ( -0.0, 2.0 ), -0.0 ), "zero over a positive value" );
	report.expect ( math_same_bits ( stock::atan2 ( -3.0, 0.0 ), -half ) && math_same_bits ( stock::atan2 ( -3.0, -0.0 ), -half ), "a negative value over zero" );
	report.expect ( math_same_bits ( stock::atan2 ( 3.0, 0.0 ), half ) && math_same_bits ( stock::atan2 ( 3.0, -0.0 ), half ), "a positive value over zero" );
	report.expect ( math_same_bits ( stock::atan2 ( 3.0, -infinity ), pi ) && math_same_bits ( stock::atan2 ( -3.0, -infinity ), -pi ), "a value over negative infinity" );
	report.expect ( math_same_bits ( stock::atan2 ( 3.0, infinity ), 0.0 ) && math_same_bits ( stock::atan2 ( -3.0, infinity ), -0.0 ), "a value over positive infinity" );
	report.expect ( math_same_bits ( stock::atan2 ( infinity, 5.0 ), half ) && math_same_bits ( stock::atan2 ( -infinity, -5.0 ), -half ), "infinity over a value" );
	report.expect ( math_same_bits ( stock::atan2 ( infinity, -infinity ), three_quarters ) && math_same_bits ( stock::atan2 ( -infinity, -infinity ), -three_quarters ), "infinity over negative infinity" );
	report.expect ( math_same_bits ( stock::atan2 ( infinity, infinity ), quarter ) && math_same_bits ( stock::atan2 ( -infinity, infinity ), -quarter ), "infinity over positive infinity" );
	report.expect ( stock::is_nan ( stock::atan2 ( nan, 1.0 ) ) && stock::is_nan ( stock::atan2 ( 1.0, nan ) ), "NaN spreads" );
	report.expect ( math_same_bits ( stock::atan2 ( 1.0, 1.0 ), quarter ) && math_same_bits ( stock::atan2 ( -1.0, -1.0 ), -three_quarters ), "the diagonals" );

}

void tests::functions_keep_their_symmetries ( check& report ) {

	math_random random;
	int32_t broken [ 8 ] = { };

	for ( int32_t i = 0; i < 20000; i++ ) {

		double x = random.any_double ( -30, 30 );
		double y = random.any_double ( -30, 30 );
		double sine = 0.0;
		double cosine = 0.0;

		stock::sin_cos ( x, sine, cosine );

		if ( !math_same_bits ( stock::sin ( -x ), -stock::sin ( x ) ) || !math_same_bits ( stock::cos ( -x ), stock::cos ( x ) ) || !math_same_bits ( stock::tan ( -x ), -stock::tan ( x ) ) )
			broken [ 0 ]++;

		if ( !math_same_bits ( sine, stock::sin ( x ) ) || !math_same_bits ( cosine, stock::cos ( x ) ) )
			broken [ 1 ]++;

		if ( !math_same_bits ( stock::sinh ( -x ), -stock::sinh ( x ) ) || !math_same_bits ( stock::cosh ( -x ), stock::cosh ( x ) ) || !math_same_bits ( stock::tanh ( -x ), -stock::tanh ( x ) ) )
			broken [ 2 ]++;

		if ( !math_same_bits ( stock::atan ( -x ), -stock::atan ( x ) ) )
			broken [ 3 ]++;

		if ( !math_same_bits ( stock::cbrt ( -x ), -stock::cbrt ( x ) ) )
			broken [ 4 ]++;

		if ( !math_same_bits ( stock::atan2 ( -y, x ), -stock::atan2 ( y, x ) ) )
			broken [ 5 ]++;

		if ( !math_same_bits ( stock::hypot ( x, y ), stock::hypot ( y, x ) ) || !math_same_bits ( stock::hypot ( -x, y ), stock::hypot ( x, -y ) ) )
			broken [ 6 ]++;

		double unit = random.spread ( -1.0, 1.0 );

		if ( !math_same_bits ( stock::asin ( -unit ), -stock::asin ( unit ) ) )
			broken [ 7 ]++;

	}

	report.same ( broken [ 0 ], 0, "sin and tan are odd and cos is even" );
	report.same ( broken [ 1 ], 0, "sin_cos matches sin and cos" );
	report.same ( broken [ 2 ], 0, "sinh and tanh are odd and cosh is even" );
	report.same ( broken [ 3 ], 0, "atan is odd" );
	report.same ( broken [ 4 ], 0, "cbrt is odd" );
	report.same ( broken [ 5 ], 0, "atan2 is odd in y" );
	report.same ( broken [ 6 ], 0, "hypot is symmetric" );
	report.same ( broken [ 7 ], 0, "asin is odd" );

}

void tests::functions_agree_with_their_identities ( check& report ) {

	math_random random;
	int32_t circle = 0;
	int32_t inverse = 0;
	int32_t complement = 0;
	int32_t ratio = 0;

	for ( int32_t i = 0; i < 20000; i++ ) {

		double x = random.spread ( -100.0, 100.0 );
		double sine = stock::sin ( x );
		double cosine = stock::cos ( x );

		if ( stock::abs ( sine * sine + cosine * cosine - 1.0 ) > 4.0 * stock::double_epsilon )
			circle++;

		if ( stock::abs ( cosine ) > 1e-3 && stock::abs ( stock::tan ( x ) - sine / cosine ) > 4.0 * stock::double_epsilon * stock::abs ( sine / cosine ) )
			ratio++;

		double positive = random.any_double ( -300, 300 );
		double logarithm = stock::log ( positive );

		if ( stock::abs ( stock::exp ( logarithm ) - positive ) > ( 2.0 + stock::abs ( logarithm ) ) * stock::double_epsilon * positive )
			inverse++;

		double unit = random.spread ( -1.0, 1.0 );

		if ( stock::abs ( stock::asin ( unit ) + stock::acos ( unit ) - stock::half_pi ) > 4.0 * stock::double_epsilon )
			complement++;

	}

	report.same ( circle, 0, "sine squared plus cosine squared is one" );
	report.same ( ratio, 0, "tan is sin over cos" );
	report.same ( inverse, 0, "exp undoes log" );
	report.same ( complement, 0, "asin plus acos is a quarter turn" );

	int32_t falling = 0;
	double last_exp = 0.0;
	double last_log = -stock::double_infinity;
	double last_atan = -stock::half_pi;

	for ( int32_t i = 0; i <= 200000; i++ ) {

		double along = -700.0 + 1400.0 * ( static_cast < double > ( i ) / 200000.0 );
		double now_exp = stock::exp ( along );
		double now_atan = stock::atan ( along );
		double now_log = stock::log ( stock::exp2 ( along * 1.4 ) );

		if ( now_exp < last_exp || now_atan < last_atan || now_log < last_log )
			falling++;

		last_exp = now_exp;
		last_atan = now_atan;
		last_log = now_log;

	}

	report.same ( falling, 0, "exp, log and atan never fall over a dense sweep" );

}

void tests::exact_results_come_out_exact ( check& report ) {

	int32_t wrong = 0;

	for ( int32_t k = -1074; k <= 1023; k++ ) {

		double power = stock::scale_exponent ( 1.0, k );

		if ( stock::log2 ( power ) != static_cast < double > ( k ) || stock::exp2 ( static_cast < double > ( k ) ) != power || stock::pow ( 2.0, static_cast < double > ( k ) ) != power )
			wrong++;

	}

	report.same ( wrong, 0, "log2, exp2 and pow are exact on powers of two" );

	double ten = 1.0;
	wrong = 0;

	for ( int32_t k = 0; k <= 22; k++ ) {

		if ( stock::log10 ( ten ) != static_cast < double > ( k ) || stock::pow ( 10.0, static_cast < double > ( k ) ) != ten )
			wrong++;

		ten *= 10.0;

	}

	report.same ( wrong, 0, "log10 and pow are exact on exact powers of ten" );

	wrong = 0;

	for ( int32_t k = 1; k <= 20000; k++ ) {

		double whole = static_cast < double > ( k );

		if ( stock::cbrt ( whole * whole * whole ) != whole || stock::cbrt ( -whole * whole * whole ) != -whole )
			wrong++;

	}

	report.same ( wrong, 0, "cbrt is exact on cubes" );
	report.expect ( stock::hypot ( 3.0, 4.0 ) == 5.0 && stock::hypot ( 5.0, 12.0 ) == 13.0 && stock::hypot ( 8.0, 15.0 ) == 17.0, "hypot is exact on Pythagorean triples" );
	report.expect ( stock::pow ( 7.0, 2.0 ) == 49.0 && stock::pow ( 3.0, 5.0 ) == 243.0 && stock::pow ( 2.5, 2.0 ) == 6.25, "small whole powers are exact" );
	report.expect ( stock::exp ( 1.0 ) == 0x1.5bf0a8b145769p+1, "exp of one is e" );
	report.expect ( stock::log ( 0x1.5bf0a8b145769p+1 ) == 1.0, "log of e is one" );

}

void tests::float_functions_round_the_double_results ( check& report ) {

	math_random random;
	int32_t wrong = 0;

	for ( int32_t i = 0; i < 20000; i++ ) {

		float x = random.any_float ( -20, 20 );
		float y = random.any_float ( -20, 20 );
		float unit = static_cast < float > ( random.spread ( -1.0, 1.0 ) );
		double wide = static_cast < double > ( x );

		bool same = math_same_bits_float ( stock::sin ( x ), static_cast < float > ( stock::sin ( wide ) ) ) && math_same_bits_float ( stock::cos ( x ), static_cast < float > ( stock::cos ( wide ) ) );

		same = same && math_same_bits_float ( stock::tan ( x ), static_cast < float > ( stock::tan ( wide ) ) );
		same = same && math_same_bits_float ( stock::exp ( x ), static_cast < float > ( stock::exp ( wide ) ) ) && math_same_bits_float ( stock::exp2 ( x ), static_cast < float > ( stock::exp2 ( wide ) ) );
		same = same && math_same_bits_float ( stock::log ( stock::abs ( x ) ), static_cast < float > ( stock::log ( stock::abs ( wide ) ) ) );
		same = same && math_same_bits_float ( stock::log2 ( stock::abs ( x ) ), static_cast < float > ( stock::log2 ( stock::abs ( wide ) ) ) );
		same = same && math_same_bits_float ( stock::log10 ( stock::abs ( x ) ), static_cast < float > ( stock::log10 ( stock::abs ( wide ) ) ) );
		same = same && math_same_bits_float ( stock::pow ( stock::abs ( x ), y ), static_cast < float > ( stock::pow ( stock::abs ( wide ), static_cast < double > ( y ) ) ) );
		same = same && math_same_bits_float ( stock::cbrt ( x ), static_cast < float > ( stock::cbrt ( wide ) ) );
		same = same && math_same_bits_float ( stock::hypot ( x, y ), static_cast < float > ( stock::hypot ( wide, static_cast < double > ( y ) ) ) );
		same = same && math_same_bits_float ( stock::sinh ( x ), static_cast < float > ( stock::sinh ( wide ) ) ) && math_same_bits_float ( stock::cosh ( x ), static_cast < float > ( stock::cosh ( wide ) ) );
		same = same && math_same_bits_float ( stock::tanh ( x ), static_cast < float > ( stock::tanh ( wide ) ) );
		same = same && math_same_bits_float ( stock::asin ( unit ), static_cast < float > ( stock::asin ( static_cast < double > ( unit ) ) ) );
		same = same && math_same_bits_float ( stock::acos ( unit ), static_cast < float > ( stock::acos ( static_cast < double > ( unit ) ) ) );
		same = same && math_same_bits_float ( stock::atan ( x ), static_cast < float > ( stock::atan ( wide ) ) );
		same = same && math_same_bits_float ( stock::atan2 ( y, x ), static_cast < float > ( stock::atan2 ( static_cast < double > ( y ), wide ) ) );

		if ( !same )
			wrong++;

	}

	report.same ( wrong, 0, "every float function is its double function rounded once" );

}

void tests::function_outputs_match_their_golden_hashes ( check& report ) {

	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::sin ( x ); }, [ ] ( float x, float ) { return stock::sin ( x ); }, -40, 60, false ), 0x1829b5f6e4942523ull, "sin" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::cos ( x ); }, [ ] ( float x, float ) { return stock::cos ( x ); }, -40, 60, false ), 0x772c1fe56e388150ull, "cos" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::tan ( x ); }, [ ] ( float x, float ) { return stock::tan ( x ); }, -40, 60, false ), 0x94ffeb88516b84f0ull, "tan" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::exp ( x ); }, [ ] ( float x, float ) { return stock::exp ( x ); }, -30, 10, false ), 0xf62e7172e77ef8a5ull, "exp" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::exp2 ( x ); }, [ ] ( float x, float ) { return stock::exp2 ( x ); }, -30, 10, false ), 0xc91c076d957cd90cull, "exp2" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::log ( x ); }, [ ] ( float x, float ) { return stock::log ( x ); }, -120, 120, false ), 0xe3ffbe767df0b3daull, "log" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::log2 ( x ); }, [ ] ( float x, float ) { return stock::log2 ( x ); }, -120, 120, false ), 0x31bc18c6a5c1092bull, "log2" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::log10 ( x ); }, [ ] ( float x, float ) { return stock::log10 ( x ); }, -120, 120, false ), 0xe7572f8f77238454ull, "log10" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double y ) { return stock::pow ( x, y ); }, [ ] ( float x, float y ) { return stock::pow ( x, y ); }, -6, 6, true ), 0x415761d1521ad39bull, "pow" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::cbrt ( x ); }, [ ] ( float x, float ) { return stock::cbrt ( x ); }, -120, 120, false ), 0x4b5d1c4bad9dc7a3ull, "cbrt" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double y ) { return stock::hypot ( x, y ); }, [ ] ( float x, float y ) { return stock::hypot ( x, y ); }, -120, 120, true ), 0xa673900c6a8b99beull, "hypot" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::sinh ( x ); }, [ ] ( float x, float ) { return stock::sinh ( x ); }, -30, 9, false ), 0x24f117afbd469176ull, "sinh" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::cosh ( x ); }, [ ] ( float x, float ) { return stock::cosh ( x ); }, -30, 9, false ), 0x72d677b849877c2eull, "cosh" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::tanh ( x ); }, [ ] ( float x, float ) { return stock::tanh ( x ); }, -30, 6, false ), 0x4cd0035a799faf59ull, "tanh" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::asin ( x ); }, [ ] ( float x, float ) { return stock::asin ( x ); }, -30, -1, false ), 0xd172d181201fbf18ull, "asin" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::acos ( x ); }, [ ] ( float x, float ) { return stock::acos ( x ); }, -30, -1, false ), 0x41db25aaf12fb1a7ull, "acos" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double x, double ) { return stock::atan ( x ); }, [ ] ( float x, float ) { return stock::atan ( x ); }, -60, 60, false ), 0x9f8812ce14eba3d8ull, "atan" );
	math_same_hash ( report, math_sweep_hash ( [ ] ( double y, double x ) { return stock::atan2 ( y, x ); }, [ ] ( float y, float x ) { return stock::atan2 ( y, x ); }, -60, 60, true ), 0x13df936fe4eb94afull, "atan2" );

}

void tests::math_functions_tests ( suite& into ) {

	into.add ( "trigonometry_is_within_one_ulp", trigonometry_is_within_one_ulp );
	into.add ( "exponentials_are_within_one_ulp", exponentials_are_within_one_ulp );
	into.add ( "logarithms_are_within_one_ulp", logarithms_are_within_one_ulp );
	into.add ( "powers_and_roots_are_within_one_ulp", powers_and_roots_are_within_one_ulp );
	into.add ( "hyperbolics_are_within_one_ulp", hyperbolics_are_within_one_ulp );
	into.add ( "inverse_trigonometry_is_within_one_ulp", inverse_trigonometry_is_within_one_ulp );
	into.add ( "trigonometry_handles_special_values", trigonometry_handles_special_values );
	into.add ( "exponentials_and_logarithms_handle_special_values", exponentials_and_logarithms_handle_special_values );
	into.add ( "powers_follow_every_c99_special_case", powers_follow_every_c99_special_case );
	into.add ( "roots_and_hyperbolics_handle_special_values", roots_and_hyperbolics_handle_special_values );
	into.add ( "inverse_trigonometry_handles_special_values", inverse_trigonometry_handles_special_values );
	into.add ( "atan2_follows_every_c99_special_case", atan2_follows_every_c99_special_case );
	into.add ( "functions_keep_their_symmetries", functions_keep_their_symmetries );
	into.add ( "functions_agree_with_their_identities", functions_agree_with_their_identities );
	into.add ( "exact_results_come_out_exact", exact_results_come_out_exact );
	into.add ( "float_functions_round_the_double_results", float_functions_round_the_double_results );
	into.add ( "function_outputs_match_their_golden_hashes", function_outputs_match_their_golden_hashes );

}
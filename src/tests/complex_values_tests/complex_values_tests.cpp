#include "tests/complex_values_tests/complex_values_tests.h"
#include "tests/c_language_tests/c_language_tests.h"
#include "tests/language_tests/language_tests.h"
#include "tests/system_names_tests/system_names_tests.h"
#include "code/compile/front/predefined/predefined.h"
#include "code/compile/front/translate/translate.h"

void tests::complex_values_compute ( check& report ) {

	c_language_runs ( R"(
		static double _Complex start = 1.0 + 2.0i;
		static double _Complex table [ 2 ] = { 3.0, 4.0 - 1.0i };
		static _Complex int whole = 3 + 4i;
		static int is ( double _Complex z, double real, double other ) { return __real__ z == real && __imag__ z == other; }
		int failed ( void ) {
			double _Complex a = 3 - 4.0i;
			if ( !is ( start, 1, 2 ) || !is ( table [ 0 ], 3, 0 ) || !is ( table [ 1 ], 4, -1 ) ) return 1;
			if ( !is ( a + start, 4, -2 ) || !is ( a - start, 2, -6 ) || !is ( a * start, 11, 2 ) || !is ( a / start, -1, -2 ) ) return 2;
			if ( !is ( 2 - a, -1, 4 ) || !is ( a - 2, 1, -4 ) || !is ( 2 * a, 6, -8 ) || !is ( a / 2, 1.5, -2 ) || !is ( 50 / a, 6, 8 ) ) return 3;
			if ( !is ( -a, -3, 4 ) || !is ( ~a, 3, 4 ) || !is ( whole * whole, -7, 24 ) || !is ( whole * whole / ( 2 + 1i ), 2, 11 ) ) return 4;
			a += 1; a *= 2i;
			if ( !is ( a, 8, 8 ) || !is ( a++, 8, 8 ) || !is ( --a, 8, 8 ) ) return 5;
			__real__ a = 7; __imag__ a *= 2;
			if ( !is ( a, 7, 16 ) || a != 7 + 16i || a == 7 || !( start == 1 + 2i ) ) return 6;
			return sizeof ( float _Complex ) == 8 && _Alignof ( double _Complex ) == 8 ? 0 : 7;
		}
	)", LANGUAGE_C_17, "[6.2.5] complex values add, multiply, divide and compare", report );

}

void tests::complex_values_convert ( check& report ) {

	c_language_runs ( R"(
		static float _Complex twice ( float _Complex a ) { return a * 2; }
		static int is ( double _Complex z, double real, double other ) { return __real__ z == real && __imag__ z == other; }
		struct held { char c; float _Complex z; };
		int failed ( void ) {
			double real = 7 + 8i;
			int cut = 3.75 + 1i;
			_Bool set = 1i;
			double _Complex zero = 0, alone = { 2.0 + 1.0i }, both = { 5.0, 6.0 };
			struct held kept = { 1, 2 };
			int one = 1;
			if ( real != 7 || cut != 3 || !set || zero || !!zero ) return 1;
			if ( !is ( alone, 2, 1 ) || !is ( both, 5, 6 ) || !is ( kept.z, 2, 0 ) || !is ( twice ( 2.5 + 1i ), 5, 2 ) ) return 2;
			if ( !is ( one ? 2.5 : both, 2.5, 0 ) || !is ( one ? both : 2, 5, 6 ) || !is ( ( double _Complex ) 4, 4, 0 ) ) return 3;
			if ( !is ( __builtin_complex ( 1.0, -0.5 ), 1, -0.5 ) || __imag__ 5 != 0 ) return 4;
			return _Generic ( kept.z * 1.0, double _Complex: 0, default: 5 );
		}
	)", LANGUAGE_C_17, "[6.3.1.7] real and complex values convert into each other", report );

}

void tests::complex_values_reach_infinity ( check& report ) {

	c_language_runs ( R"(
		static double most = __builtin_inf ( );
		int failed ( void ) {
			double _Complex big, one = 1 + 1i, zero = 0, huge = 1e300 + 1e300i, tiny = 1e-310 + 1e-310i;
			__real__ big = most; __imag__ big = __builtin_nan ( "" );
			double _Complex made = big * ( 1 + 2i );
			if ( !__builtin_isinf ( __real__ made ) && !__builtin_isinf ( __imag__ made ) ) return 1;
			made = one / zero;
			if ( !__builtin_isinf ( __real__ made ) ) return 2;
			made = one / big;
			if ( __real__ made != 0 || __imag__ made != 0 ) return 3;
			if ( huge / huge != 1 || tiny / tiny != 1 ) return 4;
			float _Complex wide = 1e30f + 1e30fi;
			return wide / wide == 1 ? 0 : 5;
		}
	)", LANGUAGE_C_17, "[G.5.1] products and quotients with infinities keep them, and large and small ones do not overflow", report );

}

void tests::complex_values_have_names ( check& report ) {

	const char* letters = "_Complex float passed ( _Complex float a, const _Complex double& b ) { return a; }";

	system_names_compare ( letters, "_Z6passedCfRKCd", report );

	language_runs ( R"(
		template < typename kind > struct part { static int which ( ) { return 1; } };
		template < > struct part < _Complex double > { static int which ( ) { return 0; } };
		_Complex float add ( _Complex float a, const _Complex double& b ) { return static_cast < _Complex float > ( a + b ); }
		void raise ( _Complex double& a ) { a += 1; }
		int failed ( ) {
			_Complex float made = add ( 1.5f, 2 );
			_Complex double held = 3;
			raise ( held );
			if ( __real__ made != 3.5f || __imag__ made != 0 || __real__ held != 4 || __is_class ( _Complex double ) ) return 2;
			return part < _Complex double >::which ( );
		}
	)", "complex types pass by value and by reference and choose templates in C++", report );

}

void tests::complex_values_are_refused_with_reasons ( check& report ) {

	c_language_refuses ( "int f ( double _Complex a ) { return a < 1; }\n", "complex values have no order; they compare with == and !=", 1, 40, report );
	c_language_refuses ( "double _Complex f ( double _Complex a ) { return a % 2; }\n", "the operator % does not take complex values", 1, 52, report );
	c_language_refuses ( "double _Complex f ( double _Complex a, int* b ) { return a + b; }\n", "an operator on complex values does not take int*", 1, 60, report );
	c_language_refuses ( "struct p { int x; };\nstruct p _Complex a;\n", "_Complex needs a floating or an integer type", 2, 1, report );

}

void tests::complex_values_tests ( suite& into ) {

	into.add ( "complex_values_compute", complex_values_compute );
	into.add ( "complex_values_convert", complex_values_convert );
	into.add ( "complex_values_reach_infinity", complex_values_reach_infinity );
	into.add ( "complex_values_have_names", complex_values_have_names );
	into.add ( "complex_values_are_refused_with_reasons", complex_values_are_refused_with_reasons );

}
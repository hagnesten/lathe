#include "tests/sized_integers_tests/sized_integers_tests.h"
#include "tests/c_language_tests/c_language_tests.h"
#include "tests/language_tests/language_tests.h"
#include "tests/system_names_tests/system_names_tests.h"
#include "code/compile/front/predefined/predefined.h"
#include "code/compile/front/translate/translate.h"

void tests::sized_integers_wrap_at_their_width ( check& report ) {

	c_language_runs ( R"(
		typedef unsigned _BitInt ( 7 ) small;
		typedef _BitInt ( 37 ) middle;
		typedef unsigned _BitInt ( 100 ) large;
		static small start = 127;
		static large all = ~( large ) 0;
		static int is ( large value, unsigned long long high, unsigned long long low ) { return ( unsigned long long ) ( value >> 64 ) == high && ( unsigned long long ) value == low; }
		int failed ( void ) {
			small a = start;
			a++;
			if ( a != 0 ) return 1;
			a -= 5;
			if ( a != 123 || ( small ) ~a != 4 || ( small ) ( a << 3 ) != 88 ) return 2;
			int steps = 0;
			for ( small i = 120; i; i++ ) steps++;
			if ( steps != 8 ) return 3;
			middle b = 68719476735;
			b++;
			if ( b != -68719476736 || b / 3 != -22906492245 || b >> 30 != -64 ) return 4;
			large one = 1;
			if ( !is ( all, 0xFFFFFFFFF, 0xFFFFFFFFFFFFFFFF ) || !is ( -one, 0xFFFFFFFFF, 0xFFFFFFFFFFFFFFFF ) || !is ( one << 99, 0x800000000, 0 ) || one << 99 << 1 != 0 ) return 5;
			return all % 1000 == 375 && is ( all / 16, 0xFFFFFFFF, 0xFFFFFFFFFFFFFFFF ) ? 0 : 6;
		}
	)", LANGUAGE_C_23, "[6.2.5] sized integers keep the bits they are declared with", report );

}

void tests::sized_integers_convert_and_promote ( check& report ) {

	c_language_runs ( R"(
		static _Bool set = ( unsigned _BitInt ( 3 ) ) 8;
		int failed ( void ) {
			unsigned _BitInt ( 7 ) a = 100;
			_BitInt ( 37 ) b = -1;
			if ( _Generic ( a + a, unsigned _BitInt ( 7 ): 0, default: 1 ) || _Generic ( a + 1, int: 0, default: 1 ) || _Generic ( b + 1, _BitInt ( 37 ): 0, default: 1 ) ) return 1;
			if ( _Generic ( 5wb, _BitInt ( 4 ): 0, default: 1 ) || _Generic ( 5uwb, unsigned _BitInt ( 3 ): 0, default: 1 ) || _Generic ( +a, unsigned _BitInt ( 7 ): 0, default: 1 ) ) return 2;
			if ( _Generic ( ( _BitInt ( 32 ) ) 1 + 1, int: 0, default: 1 ) || _Generic ( ( unsigned _BitInt ( 32 ) ) 1 + 1, unsigned: 0, default: 1 ) ) return 3;
			if ( ( int ) ( a + a ) != 72 || a + 100 != 200 || set || !( b < 0u ) ) return 4;
			double real = b;
			unsigned _BitInt ( 7 ) cut = 100.9;
			return real == -1 && cut == 100 && ( unsigned _BitInt ( 7 ) ) 200 == 72 && __BITINT_MAXWIDTH__ >= 64 ? 0 : 5;
		}
	)", LANGUAGE_C_23, "[6.3.1.1] sized integers convert by their width and are not promoted", report );

}

void tests::sized_integers_live_in_objects_and_calls ( check& report ) {

	c_language_runs ( R"(
		struct held { char c; unsigned _BitInt ( 7 ) a; _BitInt ( 37 ) b; char d; unsigned _BitInt ( 100 ) e; };
		struct fields { unsigned _BitInt ( 9 ) x : 5; _BitInt ( 20 ) y : 11; };
		static _BitInt ( 37 ) row [ 3 ] = { [ 1 ] = -9 };
		static int rest ( int count, ... ) {
			__builtin_va_list list;
			__builtin_va_start ( list, count );
			_BitInt ( 37 ) a = __builtin_va_arg ( list, _BitInt ( 37 ) );
			unsigned _BitInt ( 100 ) b = __builtin_va_arg ( list, unsigned _BitInt ( 100 ) );
			__builtin_va_end ( list );
			return a + ( int ) ( b >> 90 );
		}
		static _BitInt ( 7 ) add ( _BitInt ( 7 ) a, _BitInt ( 7 ) b ) { return a + b; }
		int failed ( void ) {
			if ( sizeof ( unsigned _BitInt ( 7 ) ) != 1 || sizeof ( _BitInt ( 37 ) ) != 8 || sizeof ( _BitInt ( 100 ) ) != 16 || _Alignof ( _BitInt ( 100 ) ) != 8 || sizeof ( struct held ) != 40 ) return 1;
			struct held first = { 1, 100, -5, 2, 77 }, second = first;
			if ( second.a != 100 || second.b != -5 || second.e != 77 || row [ 1 ] != -9 || row [ 2 ] != 0 ) return 2;
			struct fields bits = { 17, -900 };
			bits.x += 20;
			bits.y -= 3;
			if ( bits.x != 5 || bits.y != -903 ) return 3;
			return add ( 60, 5 ) == -63 && rest ( 2, ( _BitInt ( 37 ) ) -7, ( unsigned _BitInt ( 100 ) ) 9 << 90 ) == 2 ? 0 : 4;
		}
	)", LANGUAGE_C_23, "[6.7.3.1] sized integers in structs, bit-fields, arrays and calls", report );

}

void tests::sized_integers_work_in_templates ( check& report ) {

	const char* letters = "template < int N > int width ( _BitInt ( N ) a ) { return N; }\n_BitInt ( 7 ) f ( unsigned _BitInt ( 100 ) a, const _BitInt ( 7 )* b, _BitInt ( 7 )& c ) { return *b + c; }\nint g ( ) { return width ( ( _BitInt ( 12 ) ) 3 ); }";

	system_names_compare ( letters, "_Z1fDU100_PKDB7_RS0_ _Z1gv _Z5widthILi12EEiDBT__", report );

	language_runs ( R"(
		template < int N > struct pair { _BitInt ( N ) held; unsigned _BitInt ( N + 1 ) other; };
		template < int N > int width ( _BitInt ( N ) ) { return N; }
		template < int N > _BitInt ( N ) most ( ) { return static_cast < _BitInt ( N ) > ( static_cast < unsigned _BitInt ( N ) > ( ~0 ) >> 1 ); }
		int failed ( ) {
			pair < 12 > a { 5, 8191 };
			a.other += 2;
			constexpr _BitInt ( 90 ) far = static_cast < _BitInt ( 90 ) > ( 1 ) << 80;
			static_assert ( __is_integral ( _BitInt ( 9 ) ) && __is_same ( decltype ( a.held + a.held ), _BitInt ( 12 ) ) );
			return a.other == 1 && width ( a.held ) == 12 && most < 20 > ( ) == 524287 && far >> 78 == 4 ? 0 : 1;
		}
	)", "sized integers take their width from template parameters", report );

}

void tests::sized_integers_are_refused_with_reasons ( check& report ) {

	c_language_said ( "_BitInt ( 1 ) a;\n", LANGUAGE_C_23, "_BitInt takes from 2 to 128 bits", 1, 1, true, report );
	c_language_said ( "int x;\nunsigned _BitInt ( 0 ) a;\n", LANGUAGE_C_23, "unsigned _BitInt takes from 1 to 128 bits", 2, 1, true, report );
	c_language_said ( "_BitInt ( 129 ) a;\n", LANGUAGE_C_23, "_BitInt takes from 2 to 128 bits", 1, 1, true, report );

}

void tests::sized_integers_tests ( suite& into ) {

	into.add ( "sized_integers_wrap_at_their_width", sized_integers_wrap_at_their_width );
	into.add ( "sized_integers_convert_and_promote", sized_integers_convert_and_promote );
	into.add ( "sized_integers_live_in_objects_and_calls", sized_integers_live_in_objects_and_calls );
	into.add ( "sized_integers_work_in_templates", sized_integers_work_in_templates );
	into.add ( "sized_integers_are_refused_with_reasons", sized_integers_are_refused_with_reasons );

}
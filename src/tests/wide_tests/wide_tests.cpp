#include "tests/wide_tests/wide_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/language_tests/language_tests.h"

void tests::integers_of_128_bits_match_worked_out_values ( check& report ) {

	language_runs ( R"(
		typedef unsigned __int128 big; typedef __int128 whole; typedef unsigned long long u64;
		bool is ( big v, u64 high, u64 low ) { return ( u64 ) ( v >> 64 ) == high && ( u64 ) v == low; }
		big power ( unsigned of, int times ) { big made = 1; while ( times-- ) made *= of; return made; }
		int failed ( ) {
			big product = 1;
			for ( unsigned i = 2; i <= 33; i++ ) product *= i;
			if ( !is ( product, 0x688589cc0e9505eull, 0x2f2fee5580000000ull ) ) return 1;
			for ( unsigned i = 33; i > 1; i-- ) { if ( product % i != 0 ) return 2; product /= i; }
			if ( product != 1 ) return 3;
			big ten = power ( 10, 38 );
			if ( !is ( ten, 0x4b3b4ca85a86c47aull, 0x098a224000000000ull ) ) return 4;
			big by = ( ( big ) 0x35ull << 64 ) | 0x8a750507e9690743ull;
			if ( !is ( ten / by, 0, 0x167b656a565dc57ull ) || !is ( ten % by, 0, 0x127bc5595ea1f43bull ) ) return 5;
			whole down = -( whole ) ten;
			if ( !is ( -( down / 7 ), 0x0abf54180ceeae5aull, 0x93a604e492492492ull ) || down % 7 != -2 || down % -7 != -2 || down / -7 != ( whole ) ( ten / 7 ) ) return 6;
			if ( !( down < 0 ) || !( ( big ) down > ten ) || down >> 127 != -1 || ( big ) down >> 127 != 1 ) return 7;
			big one = 1;
			for ( int i = 0; i < 128; i++ ) if ( !is ( one << i, i < 64 ? 0 : 1ull << ( i & 63 ), i < 64 ? 1ull << ( i & 63 ) : 0 ) || ( one << i ) >> i != 1 ) return 8;
			big carry = ~0ull; carry++;
			if ( !is ( carry, 1, 0 ) || !is ( --carry, 0, ~0ull ) || !is ( ~carry, ~0ull, 0 ) ) return 9;
			if ( ( double ) ( one << 100 ) != 1267650600228229401496703205376.0 || ( double ) -( whole ) ( one << 90 ) != -1237940039285380274899124224.0 ) return 10;
			if ( !is ( ( big ) 1267650600228229401496703205376.0, 1ull << 36, 0 ) || ( whole ) -3.75 != -3 ) return 11;
			return 0;
		}
	)", "33 factorial, ten to the 38th, division both ways, every shift, carries and doubles", report );

}

void tests::integers_of_128_bits_travel_through_calls_and_globals ( check& report ) {

	language_runs ( R"(
		typedef unsigned __int128 big; typedef unsigned long long u64;
		static_assert ( sizeof ( big ) == 16 && alignof ( big ) == 16 && __SIZEOF_INT128__ == 16 );
		static_assert ( ( ( big ) 1 << 100 ) / ( ( big ) 1 << 97 ) == 8 );
		struct holder { char a; big b; };
		static_assert ( sizeof ( holder ) == 32 );
		big start = 77; big shifted = ( big ) 3 << 70; __int128 below = -5;
		int which ( unsigned __int128 ) { return 1; } int which ( __int128 ) { return 2; } int which ( u64 ) { return 3; }
		big mixed ( int a, big b, double c, big d, big e ) { return b * a + d - e + ( u64 ) c; }
		template < typename type > type half ( type v ) { return v / 2; }
		int failed ( ) {
			if ( start != 77 || ( u64 ) ( shifted >> 64 ) != 192 || below != -5 || below >= 0 ) return 1;
			if ( which ( start ) != 1 || which ( below ) != 2 || which ( 5ull ) != 3 ) return 2;
			big made = mixed ( 3, shifted, 2.5, start, 1 );
			if ( ( u64 ) ( made >> 64 ) != 576 || ( u64 ) made != 78 ) return 3;
			holder h = { 1, shifted }; holder copy = h; copy.b += h.a;
			if ( copy.b - shifted != 1 || half ( copy.b ) != ( big ) 3 << 69 || half ( below ) != -2 ) return 4;
			big* at = &copy.b; *at = at [ 0 ] ? 6 : 7; bool set = *at;
			switch ( ( int ) *at ) { case 6: return set ? 0 : 5; default: return 6; }
		}
	)", "arguments, results, members, globals, templates and overloads of 128 bits", report );

}

void tests::integers_of_128_bits_are_checked ( check& report ) {

	conform_refused ( "bool f ( __int128 a, __int128* b ) {\n\treturn __builtin_add_overflow ( a, a, b );\n}\n", "needs two integers and a pointer to an integer, of 64 bits at most", 2, 9, report );
	conform_refused ( "constexpr __int128 a = 1;\nstatic_assert ( a / ( a - 1 ) );\n", "divi", 2, 17, report );

}

void tests::wide_tests ( suite& into ) {

	into.add ( "integers_of_128_bits_match_worked_out_values", integers_of_128_bits_match_worked_out_values );
	into.add ( "integers_of_128_bits_travel_through_calls_and_globals", integers_of_128_bits_travel_through_calls_and_globals );
	into.add ( "integers_of_128_bits_are_checked", integers_of_128_bits_are_checked );

}
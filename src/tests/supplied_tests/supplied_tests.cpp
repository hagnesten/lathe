#include "tests/supplied_tests/supplied_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::library_functions_run_at_compile_time ( check& report ) {

	language_runs ( R"(
		static_assert ( __builtin_strlen ( "lathe" ) == 5 && __builtin_wcslen ( L"ab\0c" ) == 2 && __builtin_strlen ( "" ) == 0 );
		static_assert ( __builtin_memcmp ( "abc", "abd", 3 ) < 0 && __builtin_memcmp ( "abc", "abd", 2 ) == 0 && __builtin_memcmp ( "\xFF", "a", 1 ) > 0 && __builtin_wmemcmp ( L"b", L"a", 1 ) > 0 );
		constexpr const char* word = "tool room"; static_assert ( __builtin_char_memchr ( word, 'o', 9 ) == word + 1 && __builtin_char_memchr ( word, 'z', 9 ) == nullptr && __builtin_char_memchr ( word, 'r', 5 ) == nullptr );
		struct four { char v [ 4 ]; };
		constexpr four moved ( ) { four x { { 'a', 'b', 'c', 'd' } }; __builtin_memmove ( x.v + 1, x.v, 3 ); return x; }
		constexpr four filled ( ) { four x { }; __builtin_memset ( x.v, 7, 2 ); four y { { 1, 1, 1, 1 } }; __builtin_memcpy ( y.v, x.v, 3 ); return y; }
		static_assert ( moved ( ).v [ 0 ] == 'a' && moved ( ).v [ 1 ] == 'a' && moved ( ).v [ 2 ] == 'b' && moved ( ).v [ 3 ] == 'c' );
		static_assert ( filled ( ).v [ 0 ] == 7 && filled ( ).v [ 1 ] == 7 && filled ( ).v [ 2 ] == 0 && filled ( ).v [ 3 ] == 1 );
		static_assert ( __builtin_floor ( -1.5 ) == -2 && __builtin_ceilf ( -1.5f ) == -1 && __builtin_trunc ( -1.75 ) == -1 && __builtin_round ( 2.5 ) == 3 && __builtin_round ( -2.5 ) == -3 && __builtin_copysign ( 3.0, -0.0 ) == -3 );
		int failed ( ) { return 0; }
	)", "functions of the C library in constants", report );
	conform_refused ( "constexpr char two [ 2 ] = { 'a', 'b' };\nstatic_assert ( __builtin_strlen ( two ) == 2 );\n", "expected an integer constant; evaluating the call reads or writes outside an object", 2, 17, report );

}

void tests::library_functions_are_called_by_name ( check& report ) {

	language_runs ( R"(
		int calls = 0;
		extern "C" unsigned long long strlen ( const char* at ) { calls++; unsigned long long n = 0; while ( at [ n ] ) n++; return n; }
		extern "C" double floor ( double x ) { calls += 10; long long whole = static_cast < long long > ( x ); return static_cast < double > ( whole > x ? whole - 1 : whole ); }
		char text [ 8 ] = "four"; double given = -2.25;
		int failed ( ) { return __builtin_strlen ( text ) == 4 && __builtin_floor ( given ) == -3 && calls == 11 ? 0 : 1; }
	)", "a built-in library function given a value known at run time calls the library's", report );

}

void tests::interlocked_functions_return_the_old_value ( check& report ) {

	language_runs ( R"(
		long a = 5; long long b = 1ll << 40; short c = 3; char d = 0x0F; void* p = &a; volatile int seen = 9;
		int failed ( ) {
			if ( _InterlockedExchange ( &a, 8 ) != 5 || _InterlockedCompareExchange ( &a, 20, 7 ) != 8 || _InterlockedCompareExchange ( &a, 21, 8 ) != 8 || a != 21 ) return 1;
			if ( _InterlockedExchangeAdd ( &a, 4 ) != 21 || _InterlockedIncrement ( &a ) != 26 || _InterlockedDecrement ( &a ) != 25 || _InterlockedExchangeSub ( &a, 5 ) != 25 || a != 20 ) return 2;
			if ( _InterlockedExchangeAdd64 ( &b, 1 ) != 1ll << 40 || _InterlockedIncrement64 ( &b ) != ( 1ll << 40 ) + 2 ) return 3;
			if ( _InterlockedIncrement16 ( &c ) != 4 || _InterlockedOr16 ( &c, 3 ) != 4 || c != 7 ) return 4;
			if ( _InterlockedAnd8 ( &d, 0x3C ) != 0x0F || _InterlockedXor8 ( &d, 0x0A ) != 0x0C || d != 0x06 ) return 5;
			if ( _InterlockedExchangePointer ( &p, &b ) != &a || _InterlockedCompareExchangePointer ( &p, nullptr, &b ) != &b || p ) return 6;
			__iso_volatile_store32 ( &seen, __iso_volatile_load32 ( &seen ) + 1 ); _ReadWriteBarrier ( ); _mm_mfence ( );
			return seen == 10 ? 0 : 7;
		}
	)", "_Interlocked functions of every width", report );

}

void tests::bit_functions_give_known_values ( check& report ) {

	language_runs ( R"(
		unsigned u = 0x00012340u; unsigned long long w = 0x0000400000000000ull; unsigned none = 0; unsigned short h = 0x0100; long words [ 2 ] = { 0, 8 };
		int failed ( ) {
			unsigned long at = 99;
			if ( _BitScanForward ( &at, u ) != 1 || at != 6 || _BitScanReverse ( &at, u ) != 1 || at != 16 || _BitScanForward ( &at, none ) != 0 ) return 1;
			if ( _BitScanForward64 ( &at, w ) != 1 || at != 46 || _BitScanReverse64 ( &at, w | 1 ) != 1 || at != 46 ) return 2;
			if ( __popcnt ( u ) != 5 || __popcnt64 ( w - 1 ) != 46 || __popcnt16 ( h ) != 1 ) return 3;
			if ( __lzcnt ( u ) != 15 || __lzcnt ( none ) != 32 || __lzcnt16 ( h ) != 7 || __lzcnt64 ( w ) != 17 || _tzcnt_u32 ( none ) != 32 || _tzcnt_u64 ( w ) != 46 ) return 4;
			if ( _bittest ( words, sizeof ( long ) * 8 + 3 ) != 1 || _bittest ( words, sizeof ( long ) * 8 + 2 ) != 0 || _bittest ( words + 1, 3 ) != 1 ) return 5;
			if ( _rotl ( 0x80000001u + none, 4 ) != 0x18u || _rotr ( u, 8 ) != 0x40000123u || _rotl8 ( static_cast < unsigned char > ( h >> 1 ), 1 ) != 1 || _rotr16 ( h, 9 ) != 0x8000 || _rotl64 ( w, 18 ) != 1 || _rotl ( u, 0 ) != u ) return 6;
			return __signbitvalue ( -0.0 ) == 1 && __signbitvaluef ( 2.0f ) == 0 ? 0 : 7;
		}
	)", "bits found, counted, tested and rotated", report );

}

void tests::wide_arithmetic_gives_known_values ( check& report ) {

	language_runs ( R"(
		unsigned long long all = ~0ull, two = 2; long long minus = -3;
		int failed ( ) {
			unsigned long long high = 0, rest = 0, sum = 0; long long top = 0; unsigned small = 0;
			if ( _umul128 ( all, two, &high ) != all - 1 || high != 1 || __umulh ( all, all ) != all - 1 ) return 1;
			if ( _mul128 ( minus, 5, &top ) != -15 || top != -1 || __mulh ( minus, 5 ) != -1 ) return 2;
			if ( _udiv128 ( 1, 5, two, &rest ) != ( 1ull << 63 ) + 2 || rest != 1 ) return 3;
			if ( __shiftleft128 ( 1ull << 63, 1, 1 ) != 3 || __shiftleft128 ( all, 7, 64 ) != 7 || __shiftright128 ( 4, 1, 1 ) != ( 1ull << 63 ) + 2 ) return 4;
			if ( _addcarry_u64 ( 1, all, 0, &sum ) != 1 || sum != 0 || _addcarry_u64 ( 1, all, all, &sum ) != 1 || sum != all || _addcarry_u64 ( 0, 2, 3, &sum ) != 0 || sum != 5 ) return 5;
			if ( _subborrow_u64 ( 1, 0, 0, &sum ) != 1 || sum != all || _subborrow_u32 ( 0, 9, 4, &small ) != 0 || small != 5 || _addcarry_u32 ( 1, 0xFFFFFFFFu, 0, &small ) != 1 || small != 0 ) return 6;
			return 0;
		}
	)", "products, quotients and sums of 128 bits in halves", report );

}

void tests::padding_is_zeroed ( check& report ) {

	language_runs ( R"(
		struct part { char a; int b; }; struct whole { part p [ 2 ]; unsigned bits : 5; char c; double d; };
		int failed ( ) {
			whole x; unsigned char* at = reinterpret_cast < unsigned char* > ( &x );
			for ( unsigned i = 0; i < sizeof ( x ); i++ ) at [ i ] = 0xFF;
			__builtin_zero_non_value_bits ( &x );
			#ifdef _WIN32
			const unsigned char wanted [ 32 ] = { 255, 0, 0, 0, 255, 255, 255, 255, 255, 0, 0, 0, 255, 255, 255, 255, 31, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255 };
			#else
			const unsigned char wanted [ 32 ] = { 255, 0, 0, 0, 255, 255, 255, 255, 255, 0, 0, 0, 255, 255, 255, 255, 31, 255, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255 };
			#endif
			for ( unsigned i = 0; i < sizeof ( x ); i++ ) if ( at [ i ] != wanted [ i ] ) return 1 + i;
			return sizeof ( x ) == 32 ? 0 : 100;
		}
	)", "bytes and bits that hold no value are zeroed, the rest kept", report );
	conform_refused ( "struct s;\nvoid f ( s* p ) { __builtin_clear_padding ( p ); }\n", "the type s is declared but not defined", 2, 19, report );

}

void tests::code_knows_when_it_runs_at_compile_time ( check& report ) {

	language_runs ( R"(
		constexpr int side ( int x ) { return __builtin_is_constant_evaluated ( ) ? x : -x; }
		constexpr int known = side ( 4 ); static_assert ( side ( 5 ) == 5 ); int sized [ side ( 3 ) ];
		int failed ( ) { int three = 3; int plain = side ( three ); const int fixed = side ( 6 ); return known == 4 && plain == -3 && fixed == 6 && sizeof ( sized ) == 12 ? 0 : 1; }
	)", "[expr.const] __builtin_is_constant_evaluated", report );

}

void tests::signaling_nans_keep_their_bits ( check& report ) {

	language_runs ( R"(
		static_assert ( __builtin_bit_cast ( unsigned, __builtin_nanf ( "" ) ) == 0x7FC00000u && __builtin_bit_cast ( unsigned, __builtin_nansf ( "1" ) ) == 0x7F800001u && __builtin_bit_cast ( unsigned, __builtin_nansf ( "" ) ) == 0x7FA00000u );
		static_assert ( __builtin_bit_cast ( unsigned long long, __builtin_nans ( "1" ) ) == 0x7FF0000000000001ull && __builtin_bit_cast ( unsigned long long, __builtin_nan ( "5" ) ) == 0x7FF8000000000005ull );
		int failed ( ) { return 0; }
	)", "NaNs with digits of their own, quiet and signaling", report );
	conform_refused ( "double x = __builtin_nan ( \"a\" );\n", "this built-in function takes a whole number in a string, or an empty string", 1, 28, report );

}

void tests::functions_know_their_caller ( check& report ) {

	language_runs ( R"(
		__declspec ( noinline ) unsigned char* where ( int a, int b, int c, int d, int e ) { volatile int room [ 20 ]; room [ a ] = e; void* held = _ReturnAddress ( ); return *static_cast < void** > ( _AddressOfReturnAddress ( ) ) == held && room [ a ] == 5 ? static_cast < unsigned char* > ( held ) : nullptr; }
		__declspec ( noinline ) int stops ( int n ) { if ( n ) __debugbreak ( ); return 7; }
		int failed ( ) {
			unsigned char* first = where ( 1, 2, 3, 4, 5 ); unsigned char* second = where ( 1, 2, 3, 4, 5 ); if ( !first || !second || first == second || first [ -5 ] != 0xE8 || second [ -5 ] != 0xE8 ) return 1;
			const unsigned char* code = reinterpret_cast < const unsigned char* > ( &stops ); while ( *code != 0xCC && *code != 0xC3 ) code++; return *code == 0xCC && stops ( 0 ) == 7 ? 0 : 2;
		}
	)", "the return address lies after the call that pushed it, and a breakpoint is one int3", report );

}

void tests::supplied_tests ( suite& into ) {

	into.add ( "library_functions_run_at_compile_time", library_functions_run_at_compile_time );
	into.add ( "library_functions_are_called_by_name", library_functions_are_called_by_name );
	into.add ( "interlocked_functions_return_the_old_value", interlocked_functions_return_the_old_value );
	into.add ( "bit_functions_give_known_values", bit_functions_give_known_values );
	into.add ( "wide_arithmetic_gives_known_values", wide_arithmetic_gives_known_values );
	into.add ( "padding_is_zeroed", padding_is_zeroed );
	into.add ( "code_knows_when_it_runs_at_compile_time", code_knows_when_it_runs_at_compile_time );
	into.add ( "signaling_nans_keep_their_bits", signaling_nans_keep_their_bits );
	into.add ( "functions_know_their_caller", functions_know_their_caller );

}
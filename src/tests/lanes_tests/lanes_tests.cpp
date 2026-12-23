#include "tests/lanes_tests/lanes_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

#define LANES_FLOATS "union __declspec ( intrin_type ) __declspec ( align ( 16 ) ) __m128 { float m128_f32 [ 4 ]; };\n"
#define LANES_INTEGERS "union __declspec ( intrin_type ) __declspec ( align ( 16 ) ) __m128i { int m128i_i32 [ 4 ]; unsigned char m128i_u8 [ 16 ]; short m128i_i16 [ 8 ]; };\n"

void tests::lanes_do_arithmetic_on_four_numbers ( check& report ) {

	const char* letters =
		LANES_FLOATS
		LANES_INTEGERS
		"extern \"C\" { __m128 _mm_setr_ps ( float, float, float, float ); __m128 _mm_add_ps ( __m128, __m128 ); __m128 _mm_mul_ps ( __m128, __m128 ); __m128 _mm_sub_ss ( __m128, __m128 );\n"
		"__m128 _mm_div_ps ( __m128, __m128 ); __m128 _mm_sqrt_ss ( __m128 ); __m128i _mm_set1_epi16 ( short ); __m128i _mm_adds_epi16 ( __m128i, __m128i ); __m128i _mm_madd_epi16 ( __m128i, __m128i ); }\n"
		"float mixed ( int k ) { __m128 a = _mm_setr_ps ( 1, 2, 3, 4 ), b = _mm_setr_ps ( 8, 6, 4, 2 ); return _mm_div_ps ( _mm_add_ps ( _mm_mul_ps ( a, b ), b ), a ).m128_f32 [ k ]; }\n"
		"float lowest ( int k ) { __m128 a = _mm_setr_ps ( 30, 2, 3, 4 ), b = _mm_setr_ps ( 5, 6, 7, 8 ); return _mm_sqrt_ss ( _mm_sub_ss ( a, b ) ).m128_f32 [ k ]; }\n"
		"int full ( int k ) { return _mm_adds_epi16 ( _mm_set1_epi16 ( 32000 ), _mm_set1_epi16 ( ( short ) k ) ).m128i_i16 [ 7 ]; }\n"
		"int joined ( int k ) { return _mm_madd_epi16 ( _mm_set1_epi16 ( 300 ), _mm_set1_epi16 ( ( short ) k ) ).m128i_i32 [ 3 ]; }\n";
	const float mixed [ 4 ] = { 16.0f, 9.0f, 16.0f / 3.0f, 2.5f };
	const float lowest [ 4 ] = { 5.0f, 2.0f, 3.0f, 4.0f };
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_float = float ( * ) ( int32_t );
		using one_int = int32_t ( * ) ( int32_t );

		int32_t wrong = 0;

		for ( int32_t i = 0; i < 4; i++ ) {

			wrong += reinterpret_cast < one_float > ( back_function ( program, "mixed(int)" ) ) ( i ) != mixed [ i ];
			wrong += reinterpret_cast < one_float > ( back_function ( program, "lowest(int)" ) ) ( i ) != lowest [ i ];

		}

		report.same ( wrong, 0, "a _ps function works on every lane, and a _ss function on the lowest while the others stay" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "full(int)" ) ) ( 1000 ), 32767, "an adds function stops at the largest number" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "joined(int)" ) ) ( -200 ), -120000, "madd adds two products of 16 bits in 32" );

	}

	back_release ( program );

}

void tests::lanes_compare_and_choose ( check& report ) {

	const char* letters =
		LANES_FLOATS
		"extern \"C\" { __m128 _mm_setr_ps ( float, float, float, float ); __m128 _mm_cmpgt_ps ( __m128, __m128 ); __m128 _mm_cmpgt_ss ( __m128, __m128 ); __m128 _mm_cmpnlt_ps ( __m128, __m128 ); __m128 _mm_and_ps ( __m128, __m128 );\n"
		"__m128 _mm_andnot_ps ( __m128, __m128 ); __m128 _mm_or_ps ( __m128, __m128 ); int _mm_movemask_ps ( __m128 ); int _mm_comilt_ss ( __m128, __m128 ); int _mm_ucomineq_ss ( __m128, __m128 ); __m128 _mm_set_ss ( float ); }\n"
		"int greater ( float x ) { return _mm_movemask_ps ( _mm_cmpgt_ps ( _mm_setr_ps ( 1, 5, x, 3 ), _mm_setr_ps ( 2, 4, 1, 3 ) ) ); }\n"
		"int not_less ( float x ) { return _mm_movemask_ps ( _mm_cmpnlt_ps ( _mm_setr_ps ( 1, 5, x, 3 ), _mm_setr_ps ( 2, 4, 1, 3 ) ) ); }\n"
		"float larger ( float x ) { __m128 a = _mm_setr_ps ( 1, 5, x, 3 ), b = _mm_setr_ps ( 2, 4, 8, 3 ), m = _mm_cmpgt_ps ( a, b ); __m128 r = _mm_or_ps ( _mm_and_ps ( m, a ), _mm_andnot_ps ( m, b ) ); return r.m128_f32 [ 0 ] * 100 + r.m128_f32 [ 1 ] * 10 + r.m128_f32 [ 2 ]; }\n"
		"float kept ( float x ) { return _mm_cmpgt_ss ( _mm_setr_ps ( x, 7, 0, 0 ), _mm_setr_ps ( 1, 9, 0, 0 ) ).m128_f32 [ 1 ]; }\n"
		"int ordered ( float x ) { return _mm_comilt_ss ( _mm_set_ss ( x ), _mm_set_ss ( 2 ) ) * 10 + _mm_ucomineq_ss ( _mm_set_ss ( x ), _mm_set_ss ( x ) ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( float );
		using one_float = float ( * ) ( float );

		float none = __builtin_nanf ( "" );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "greater(float)" ) ) ( 6.0f ), 6, "lanes 1 and 2 are greater" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "greater(float)" ) ) ( none ), 2, "a NaN is never greater" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "not_less(float)" ) ) ( none ), 14, "but it is not less either" );
		report.expect ( reinterpret_cast < one_float > ( back_function ( program, "larger(float)" ) ) ( 9.0f ) == 259.0f, "a mask chooses the larger number of each lane" );
		report.expect ( reinterpret_cast < one_float > ( back_function ( program, "kept(float)" ) ) ( 3.0f ) == 7.0f, "a _ss comparison keeps the upper lanes of its first argument, also when its operands are swapped" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "ordered(float)" ) ) ( 1.0f ), 10, "comi gives 1 or 0" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "ordered(float)" ) ) ( none ), 1, "a NaN differs from itself and is not less than 2" );

	}

	back_release ( program );

}

void tests::lanes_move_and_spread ( check& report ) {

	const char* letters =
		LANES_FLOATS
		LANES_INTEGERS
		"extern \"C\" { __m128 _mm_setr_ps ( float, float, float, float ); __m128 _mm_set_ps ( float, float, float, float ); __m128 _mm_shuffle_ps ( __m128, __m128, unsigned int ); __m128 _mm_loadu_ps ( const float* ); void _mm_storeu_ps ( float*, __m128 );\n"
		"__m128 _mm_load_ss ( const float* ); void _mm_store_ss ( float*, __m128 ); __m128 _mm_movehl_ps ( __m128, __m128 ); __m128i _mm_set1_epi8 ( char ); __m128i _mm_set1_epi32 ( int ); __m128i _mm_cvtsi32_si128 ( int ); int _mm_cvtsi128_si32 ( __m128i );\n"
		"__m128i _mm_castps_si128 ( __m128 ); int _mm_extract_epi16 ( __m128i, int ); __m128i _mm_insert_epi16 ( __m128i, int, int ); __m128i _mm_cvttps_epi32 ( __m128 ); __m128i _mm_shuffle_epi32 ( __m128i, int ); }\n"
		"int digits ( __m128 v ) { return ( int ) ( v.m128_f32 [ 0 ] * 1000 + v.m128_f32 [ 1 ] * 100 + v.m128_f32 [ 2 ] * 10 + v.m128_f32 [ 3 ] ); }\n"
		"int shuffled ( ) { return digits ( _mm_shuffle_ps ( _mm_setr_ps ( 1, 2, 3, 4 ), _mm_setr_ps ( 5, 6, 7, 8 ), 0x1B ) ); }\n"
		"int upper ( ) { return digits ( _mm_movehl_ps ( _mm_setr_ps ( 1, 2, 3, 4 ), _mm_set_ps ( 5, 6, 7, 8 ) ) ); }\n"
		"int unaligned ( ) { float all [ 6 ] = { 9, 1, 2, 3, 4, 9 }; _mm_storeu_ps ( all + 2, _mm_loadu_ps ( all + 1 ) ); return ( int ) ( all [ 1 ] * 1000 + all [ 2 ] * 100 + all [ 3 ] * 10 + all [ 5 ] ); }\n"
		"int single ( ) { float one = 6, two [ 2 ] = { 1, 2 }; __m128 v = _mm_load_ss ( &one ); _mm_store_ss ( two, v ); return digits ( v ) + ( int ) ( two [ 0 ] * 10 + two [ 1 ] ); }\n"
		"int bytes ( int k ) { __m128i v = _mm_set1_epi8 ( ( char ) k ); int sum = 0; for ( int i = 0; i < 16; i++ ) sum += v.m128i_u8 [ i ]; return sum; }\n"
		"int whole ( int k ) { return _mm_cvtsi128_si32 ( _mm_shuffle_epi32 ( _mm_set1_epi32 ( k ), 0xFF ) ) + _mm_cvtsi32_si128 ( k ).m128i_i32 [ 1 ]; }\n"
		"int halves ( int k ) { return _mm_extract_epi16 ( _mm_insert_epi16 ( _mm_set1_epi32 ( 0 ), k, 5 ), 5 ); }\n"
		"int cut ( int k ) { return _mm_cvttps_epi32 ( _mm_setr_ps ( 1.75f, -1.75f, 1e20f, 7 ) ).m128i_i32 [ k ]; }\n"
		"int bits ( int k ) { return _mm_castps_si128 ( _mm_setr_ps ( 1, -2, 0, 0 ) ).m128i_i32 [ k ]; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using none_int = int32_t ( * ) ( );
		using one_int = int32_t ( * ) ( int32_t );

		one_int cut = reinterpret_cast < one_int > ( back_function ( program, "cut(int)" ) );
		one_int bits = reinterpret_cast < one_int > ( back_function ( program, "bits(int)" ) );

		report.same ( reinterpret_cast < none_int > ( back_function ( program, "shuffled()" ) ) ( ), 4365, "0x1B takes lanes 3 and 2 of the first and 1 and 0 of the second" );
		report.same ( reinterpret_cast < none_int > ( back_function ( program, "upper()" ) ) ( ), 6534, "set lists the lanes from the highest, setr from the lowest" );
		report.same ( reinterpret_cast < none_int > ( back_function ( program, "unaligned()" ) ) ( ), 1124, "loadu and storeu take any address" );
		report.same ( reinterpret_cast < none_int > ( back_function ( program, "single()" ) ) ( ), 6062, "load_ss clears the upper lanes and store_ss writes four bytes" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "bytes(int)" ) ) ( 0x1C8 ), 3200, "a byte fills all sixteen" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "whole(int)" ) ) ( -77 ), -77, "a number fills four lanes, or one and zeros above" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "halves(int)" ) ) ( -1 ), 65535, "extract widens with zeros" );
		report.expect ( cut ( 0 ) == 1 && cut ( 1 ) == -1 && cut ( 2 ) == -2147483647 - 1 && cut ( 3 ) == 7, "cvttps rounds towards zero, and a number too large gives the lowest" );
		report.expect ( bits ( 0 ) == 0x3F800000 && bits ( 1 ) == static_cast < int32_t > ( 0xC0000000u ), "a cast keeps the bits" );

	}

	back_release ( program );

}

void tests::lanes_shift_by_constants_and_counts ( check& report ) {

	const char* letters =
		LANES_INTEGERS
		"extern \"C\" { __m128i _mm_set1_epi32 ( int ); __m128i _mm_setr_epi32 ( int, int, int, int ); __m128i _mm_slli_epi32 ( __m128i, int ); __m128i _mm_srai_epi32 ( __m128i, int ); __m128i _mm_srli_epi32 ( __m128i, int ); __m128i _mm_srli_si128 ( __m128i, int ); }\n"
		"int fixed ( int k ) { __m128i v = _mm_set1_epi32 ( k ); return _mm_slli_epi32 ( v, 4 ).m128i_i32 [ 2 ] + _mm_srai_epi32 ( v, 1 ).m128i_i32 [ 3 ] + v.m128i_i32 [ 0 ]; }\n"
		"int counted ( int k ) { return _mm_srli_epi32 ( _mm_set1_epi32 ( -1 ), k ).m128i_i32 [ 3 ]; }\n"
		"int past ( int k ) { return _mm_srai_epi32 ( _mm_set1_epi32 ( k ), 300 ).m128i_i32 [ 1 ] + _mm_slli_epi32 ( _mm_set1_epi32 ( k ), 256 ).m128i_i32 [ 1 ]; }\n"
		"int moved ( int k ) { return _mm_srli_si128 ( _mm_setr_epi32 ( 1, 2, k, 4 ), 8 ).m128i_i32 [ 0 ]; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		one_int counted = reinterpret_cast < one_int > ( back_function ( program, "counted(int)" ) );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "fixed(int)" ) ) ( -10 ), -175, "-160, -5 and the value itself, which a shift leaves alone" );
		report.expect ( counted ( 28 ) == 15 && counted ( 0 ) == -1 && counted ( 32 ) == 0, "a count known only when the program runs works too" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "past(int)" ) ) ( -3 ), -1, "a count past the width leaves the sign, or zeros" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "moved(int)" ) ) ( 42 ), 42, "srli_si128 counts bytes" );

	}

	back_release ( program );

}

void tests::lanes_pass_through_calls_and_loops ( check& report ) {

	const char* letters =
		LANES_FLOATS
		"extern \"C\" { __m128 _mm_setr_ps ( float, float, float, float ); __m128 _mm_add_ps ( __m128, __m128 ); __m128 _mm_mul_ps ( __m128, __m128 ); __m128 _mm_set_ps1 ( float ); __m128 _mm_setzero_ps ( ); }\n"
		"struct maker { float by; __m128 scaled ( __m128 v ) const; };\n"
		"__declspec ( noinline ) __m128 maker::scaled ( __m128 v ) const { return _mm_mul_ps ( v, _mm_set_ps1 ( by ) ); }\n"
		"__declspec ( noinline ) int busy ( int k ) { return k * 2; }\n"
		"float across ( int k ) { maker one = { 3 }; __m128 v = _mm_setr_ps ( 1, 2, 3, 4 ); __m128 ( maker::*through ) ( __m128 ) const = &maker::scaled; return ( one.*through ) ( one.scaled ( v ) ).m128_f32 [ k ]; }\n"
		"float crowded ( int k ) {\n"
		"	__m128 v [ 20 ]; for ( int i = 0; i < 20; i++ ) v [ i ] = _mm_set_ps1 ( ( float ) i );\n"
		"	__m128 a = v [ 0 ], b = v [ 1 ], c = v [ 2 ], d = v [ 3 ], e = v [ 4 ], f = v [ 5 ], g = v [ 6 ], h = v [ 7 ], i = v [ 8 ], j = v [ 9 ], l = v [ 10 ], m = v [ 11 ], n = v [ 12 ], o = v [ 13 ], p = v [ 14 ], q = v [ 15 ], r = v [ 16 ], s = v [ 17 ];\n"
		"	__m128 sum = _mm_setzero_ps ( );\n"
		"	for ( int t = 0; t < k; t++ ) { a = _mm_add_ps ( a, b ); b = _mm_add_ps ( b, c ); c = _mm_add_ps ( c, d ); d = _mm_add_ps ( d, e ); if ( busy ( t ) == 2 ) sum = _mm_add_ps ( sum, a ); }\n"
		"	sum = _mm_add_ps ( sum, _mm_add_ps ( a, _mm_add_ps ( b, _mm_add_ps ( c, d ) ) ) );\n"
		"	sum = _mm_add_ps ( sum, _mm_add_ps ( e, _mm_add_ps ( f, _mm_add_ps ( g, _mm_add_ps ( h, _mm_add_ps ( i, _mm_add_ps ( j, l ) ) ) ) ) ) );\n"
		"	sum = _mm_add_ps ( sum, _mm_add_ps ( m, _mm_add_ps ( n, _mm_add_ps ( o, _mm_add_ps ( p, _mm_add_ps ( q, _mm_add_ps ( r, s ) ) ) ) ) ) );\n"
		"	return sum.m128_f32 [ 0 ] + sum.m128_f32 [ 3 ];\n"
		"}\n";

	for ( int32_t level = 0; level < 2; level++ ) {

		back_program program;

		if ( back_build ( letters, program, report, level == 1 ) ) {

			using one_float = float ( * ) ( int32_t );

			report.expect ( reinterpret_cast < one_float > ( back_function ( program, "across(int)" ) ) ( 3 ) == 36.0f, "a member function gives all four lanes back, called by name or through a pointer" );
			report.expect ( reinterpret_cast < one_float > ( back_function ( program, "crowded(int)" ) ) ( 2 ) == 372.0f, "eighteen of them live at once, and across a call, keep every lane" );

		}

		back_release ( program );

	}

}

void tests::lanes_refuse_bytes_that_are_not_constant ( check& report ) {

	conform_refused ( LANES_INTEGERS "extern \"C\" __m128i _mm_shuffle_epi32 ( __m128i, int );\n__m128i turned ( __m128i v, int k ) { return _mm_shuffle_epi32 ( v, k ); }\n", "the last argument of _mm_shuffle_epi32 must be a constant", 3, 64, report );
	conform_refused ( LANES_INTEGERS "extern \"C\" __m128i _mm_slli_si128 ( __m128i, int );\n__m128i moved ( __m128i v, int k ) { return _mm_slli_si128 ( v, k ); }\n", "_mm_slli_si128 needs a constant", 3, 60, report );

}

void tests::lanes_multiply_and_add_with_one_rounding ( check& report ) {

	const char* letters =
		LANES_FLOATS
		"extern \"C\" { __m128 _mm_setr_ps ( float, float, float, float ); __m128 _mm_fmadd_ps ( __m128, __m128, __m128 ); __m128 _mm_fmsub_ps ( __m128, __m128, __m128 ); __m128 _mm_fnmadd_ps ( __m128, __m128, __m128 ); __m128 _mm_fnmsub_ps ( __m128, __m128, __m128 );\n"
		"__m128 _mm_fmaddsub_ps ( __m128, __m128, __m128 ); __m128 _mm_fmsubadd_ps ( __m128, __m128, __m128 ); __m128 _mm_fmsub_ss ( __m128, __m128, __m128 ); }\n"
		"int fused ( ) { unsigned int a = 1, b, c = 0, d; asm ( \"cpuid\" : \"+a\" ( a ), \"=b\" ( b ), \"+c\" ( c ), \"=d\" ( d ) ); return c >> 12 & 1; }\n"
		"float lane ( int which, int k ) {\n\t__m128 a = _mm_setr_ps ( 1 + 0x1p-12f, 2, 3, 4 ), b = _mm_setr_ps ( 1 + 0x1p-12f, 5, 6, 7 ), c = _mm_setr_ps ( 1, 10, 100, 1000 );\n"
		"\t__m128 all [ 7 ] = { _mm_fmadd_ps ( a, b, c ), _mm_fmsub_ps ( a, b, c ), _mm_fnmadd_ps ( a, b, c ), _mm_fnmsub_ps ( a, b, c ), _mm_fmaddsub_ps ( a, b, c ), _mm_fmsubadd_ps ( a, b, c ), _mm_fmsub_ss ( a, b, c ) };\n\treturn all [ which ].m128_f32 [ k ];\n}\n";
	const float left = 0x1p-11f + 0x1p-24f;
	const float right [ 7 ] [ 4 ] = {
		{ 2.0f + 0x1p-11f, 20.0f, 118.0f, 1028.0f },
		{ left, 0.0f, -82.0f, -972.0f },
		{ -left, 0.0f, 82.0f, 972.0f },
		{ -2.0f - 0x1p-11f, -20.0f, -118.0f, -1028.0f },
		{ left, 20.0f, -82.0f, 1028.0f },
		{ 2.0f + 0x1p-11f, 0.0f, 118.0f, -972.0f },
		{ left, 2.0f, 3.0f, 4.0f }
	};
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using none_int = int32_t ( * ) ( );
		using two_int = float ( * ) ( int32_t, int32_t );

		if ( reinterpret_cast < none_int > ( back_function ( program, "fused()" ) ) ( ) == 0 ) {

			report.skip ( "this processor has no FMA instructions" );

		} else {

			int32_t wrong = 0;

			for ( int32_t i = 0; i < 28; i++ )
				wrong += reinterpret_cast < two_int > ( back_function ( program, "lane(int,int)" ) ) ( i / 4, i % 4 ) != right [ i / 4 ] [ i % 4 ];

			report.same ( wrong, 0, "the last bit of the product is still there after 1 is taken away, and addsub takes away in the even lanes" );

		}

	}

	back_release ( program );

}

void tests::lanes_tests ( suite& into ) {

	into.add ( "lanes_do_arithmetic_on_four_numbers", lanes_do_arithmetic_on_four_numbers );
	into.add ( "lanes_compare_and_choose", lanes_compare_and_choose );
	into.add ( "lanes_move_and_spread", lanes_move_and_spread );
	into.add ( "lanes_shift_by_constants_and_counts", lanes_shift_by_constants_and_counts );
	into.add ( "lanes_pass_through_calls_and_loops", lanes_pass_through_calls_and_loops );
	into.add ( "lanes_refuse_bytes_that_are_not_constant", lanes_refuse_bytes_that_are_not_constant );
	into.add ( "lanes_multiply_and_add_with_one_rounding", lanes_multiply_and_add_with_one_rounding );

}
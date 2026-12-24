#include "tests/eight_lanes_tests/eight_lanes_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

#define EIGHT_LANES_TYPES \
	"union __declspec ( intrin_type ) __declspec ( align ( 16 ) ) __m128i { int m128i_i32 [ 4 ]; unsigned char m128i_u8 [ 16 ]; };\n" \
	"union __declspec ( intrin_type ) __declspec ( align ( 32 ) ) __m256i { int m256i_i32 [ 8 ]; };\n" \
	"struct __declspec ( intrin_type ) __declspec ( align ( 32 ) ) __m256d { double m256d_f64 [ 4 ]; };\n" \
	"extern \"C\" { __m256i _mm256_setr_epi32 ( int, int, int, int, int, int, int, int ); __m256d _mm256_setr_pd ( double, double, double, double ); }\n" \
	"int able ( ) { unsigned int a = 7, b, c = 0, d; asm ( \"cpuid\" : \"+a\" ( a ), \"=b\" ( b ), \"+c\" ( c ), \"=d\" ( d ) ); return b >> 5 & 1; }\n" \
	"__declspec ( noinline ) __m256i row ( int step ) { return _mm256_setr_epi32 ( step, step * 2, step * 3, step * 4, step * 5, step * 6, step * 7, step * 8 ); }\n"

void tests::eight_lanes_run ( check& report, const char* letters, const int32_t* right, int32_t count, const char* what ) {

	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using none_int = int32_t ( * ) ( );
		using one_int = int32_t ( * ) ( int32_t );

		if ( reinterpret_cast < none_int > ( back_function ( program, "able()" ) ) ( ) == 0 ) {

			report.skip ( "this processor has no AVX2 instructions" );

		} else {

			int32_t wrong = 0;

			for ( int32_t i = 0; i < count; i++ )
				wrong += reinterpret_cast < one_int > ( back_function ( program, "lane(int)" ) ) ( i ) != right [ i ];

			report.same ( wrong, 0, what );

		}

	}

	back_release ( program );

}

void tests::eight_lanes_work_in_halves_or_across ( check& report ) {

	const char* letters =
		EIGHT_LANES_TYPES
		"extern \"C\" { __m256i _mm256_add_epi32 ( __m256i, __m256i ); __m256i _mm256_unpacklo_epi32 ( __m256i, __m256i ); __m256i _mm256_shuffle_epi32 ( __m256i, int ); __m256i _mm256_permutevar8x32_epi32 ( __m256i, __m256i );\n"
		"__m256i _mm256_permute2x128_si256 ( __m256i, __m256i, int ); __m256i _mm256_hadd_epi32 ( __m256i, __m256i ); __m256i _mm256_sllv_epi32 ( __m256i, __m256i ); __m256i _mm256_alignr_epi8 ( __m256i, __m256i, int ); }\n"
		"int lane ( int k ) {\n\t__m256i a = row ( 1 ), b = row ( 10 );\n"
		"\t__m256i all [ 8 ] = { _mm256_add_epi32 ( a, b ), _mm256_unpacklo_epi32 ( a, b ), _mm256_shuffle_epi32 ( a, 0x1B ), _mm256_permutevar8x32_epi32 ( b, _mm256_setr_epi32 ( 7, 6, 5, 4, 3, 2, 1, 0 ) ),\n"
		"\t\t_mm256_permute2x128_si256 ( a, b, 0x21 ), _mm256_hadd_epi32 ( a, b ), _mm256_sllv_epi32 ( a, a ), _mm256_alignr_epi8 ( a, b, 4 ) };\n\treturn all [ k / 8 ].m256i_i32 [ k % 8 ];\n}\n";
	const int32_t right [ 64 ] = {
		11, 22, 33, 44, 55, 66, 77, 88,
		1, 10, 2, 20, 5, 50, 6, 60,
		4, 3, 2, 1, 8, 7, 6, 5,
		80, 70, 60, 50, 40, 30, 20, 10,
		5, 6, 7, 8, 10, 20, 30, 40,
		3, 7, 30, 70, 11, 15, 110, 150,
		2, 8, 24, 64, 160, 384, 896, 2048,
		20, 30, 40, 1, 60, 70, 80, 5
	};

	eight_lanes_run ( report, letters, right, 64, "shuffles, unpacks, pair sums and byte shifts stay in each half, and permutes cross" );

}

void tests::eight_lanes_load_and_store_where_the_mask_says ( check& report ) {

	const char* letters =
		EIGHT_LANES_TYPES
		"extern \"C\" { __m256i _mm256_i32gather_epi32 ( const int*, __m256i, int ); __m256i _mm256_mask_i32gather_epi32 ( __m256i, const int*, __m256i, __m256i, int );\n"
		"__m256i _mm256_maskload_epi32 ( const int*, __m256i ); void _mm256_maskstore_epi32 ( int*, __m256i, __m256i ); __m256i _mm256_blendv_epi8 ( __m256i, __m256i, __m256i ); }\n"
		"int lane ( int k ) {\n\tint squares [ 16 ];\n\tfor ( int i = 0; i < 16; i++ )\n\t\tsquares [ i ] = i * i;\n"
		"\t__m256i a = row ( 1 ), b = row ( 10 ), odd = _mm256_setr_epi32 ( 0, -1, 0, -1, 0, -1, 0, -1 ), places = _mm256_setr_epi32 ( 15, 0, 3, 3, 8, 1, 2, 4 ), kept = row ( 100 );\n"
		"\t_mm256_maskstore_epi32 ( kept.m256i_i32, odd, b );\n"
		"\t__m256i all [ 5 ] = { _mm256_i32gather_epi32 ( squares, places, 4 ), _mm256_mask_i32gather_epi32 ( a, squares, places, odd, 4 ), _mm256_maskload_epi32 ( squares, odd ), _mm256_blendv_epi8 ( a, b, odd ), kept };\n"
		"\treturn all [ k / 8 ].m256i_i32 [ k % 8 ];\n}\n";
	const int32_t right [ 40 ] = {
		225, 0, 9, 9, 64, 1, 4, 16,
		1, 0, 3, 9, 5, 1, 7, 16,
		0, 1, 0, 9, 0, 25, 0, 49,
		1, 20, 3, 40, 5, 60, 7, 80,
		100, 20, 300, 40, 500, 60, 700, 80
	};

	eight_lanes_run ( report, letters, right, 40, "lanes outside the mask keep the first value, are zero after a load and stay as they were in memory" );

}

void tests::eight_lanes_answer_yes_or_no ( check& report ) {

	const char* letters =
		EIGHT_LANES_TYPES
		"extern \"C\" { int _mm256_testz_si256 ( __m256i, __m256i ); int _mm256_testc_si256 ( __m256i, __m256i ); int _mm256_testnzc_si256 ( __m256i, __m256i ); int _mm256_testz_pd ( __m256d, __m256d ); int _mm256_testc_pd ( __m256d, __m256d );\n"
		"int _mm256_movemask_pd ( __m256d ); __m256i _mm256_cmpgt_epi32 ( __m256i, __m256i ); int _mm256_movemask_epi8 ( __m256i ); int _mm_cmpistri ( __m128i, __m128i, int ); int _mm_cmpistrc ( __m128i, __m128i, int ); }\n"
		"int lane ( int k ) {\n\t__m256i a = row ( 1 ), b = row ( 10 ), five = _mm256_setr_epi32 ( 5, 5, 5, 5, 5, 5, 5, 5 );\n\t__m256d x = _mm256_setr_pd ( -1, 2, -3, 4 ), y = _mm256_setr_pd ( 1, -2, 3, -4 );\n"
		"\t__m128i any = { }, text = { };\n\tfor ( int i = 0; i < 3; i++ )\n\t\tany.m128i_u8 [ i ] = \"xyz\" [ i ];\n\tfor ( int i = 0; i < 9; i++ )\n\t\ttext.m128i_u8 [ i ] = \"hello,yes\" [ i ];\n"
		"\tint all [ 11 ] = { _mm256_testz_si256 ( a, b ), _mm256_testz_si256 ( row ( 0 ), b ), _mm256_testc_si256 ( a, a ), _mm256_testnzc_si256 ( a, b ), _mm256_testnzc_si256 ( a, a ), _mm256_testz_pd ( x, y ), _mm256_testc_pd ( x, y ),\n"
		"\t\t_mm256_movemask_pd ( x ), _mm256_movemask_epi8 ( _mm256_cmpgt_epi32 ( a, five ) ), _mm_cmpistri ( any, text, 0 ), _mm_cmpistrc ( any, text, 0 ) };\n\treturn all [ k ];\n}\n";
	const int32_t right [ 11 ] = { 0, 1, 1, 1, 0, 1, 0, 5, -1048576, 6, 1 };

	eight_lanes_run ( report, letters, right, 11, "tests of all bits, of sign bits, masks of signs and the first letter out of a set" );

}

void tests::eight_lanes_have_four_lane_kin ( check& report ) {

	const char* letters =
		EIGHT_LANES_TYPES
		"union __declspec ( intrin_type ) __declspec ( align ( 16 ) ) __m128 { float m128_f32 [ 4 ]; };\n"
		"extern \"C\" { __m128 _mm_setr_ps ( float, float, float, float ); __m128i _mm_setr_epi32 ( int, int, int, int ); __m128 _mm_dp_ps ( __m128, __m128, int ); __m128i _mm_mullo_epi32 ( __m128i, __m128i ); __m128 _mm_round_ps ( __m128, int );\n"
		"__m128i _mm_shuffle_epi8 ( __m128i, __m128i ); int _mm_extract_epi32 ( __m128i, int ); __m128i _mm_insert_epi32 ( __m128i, int, int ); unsigned int _mm_crc32_u8 ( unsigned int, unsigned char ); }\n"
		"int lane ( int k ) {\n\t__m128 a = _mm_setr_ps ( 1, 2, 3, 4 ), halves = _mm_setr_ps ( 2.5f, -2.5f, 3.5f, -0.75f );\n\t__m128i n = _mm_setr_epi32 ( 100000, -3, 7, 0x01020304 );\n"
		"\tunsigned int sum = 0xFFFFFFFF;\n\tfor ( int i = 0; i < 9; i++ )\n\t\tsum = _mm_crc32_u8 ( sum, \"123456789\" [ i ] );\n"
		"\t__m128 dot = _mm_dp_ps ( a, _mm_setr_ps ( 5, 6, 7, 8 ), 0xF1 ), near = _mm_round_ps ( halves, 8 );\n\t__m128i turned = _mm_shuffle_epi8 ( n, _mm_setr_epi32 ( 0x0C0D0E0F, -1, 0x0B0A0908, 0x07060504 ) );\n"
		"\tint all [ 13 ] = { ( int ) dot.m128_f32 [ 0 ], ( int ) dot.m128_f32 [ 1 ], _mm_mullo_epi32 ( n, _mm_setr_epi32 ( 30000, 5, 6, 1 ) ).m128i_i32 [ 0 ], ( int ) near.m128_f32 [ 0 ], ( int ) near.m128_f32 [ 1 ], ( int ) near.m128_f32 [ 2 ], ( int ) near.m128_f32 [ 3 ],\n"
		"\t\tturned.m128i_i32 [ 0 ], turned.m128i_i32 [ 1 ], turned.m128i_i32 [ 2 ], _mm_extract_epi32 ( n, 1 ), _mm_insert_epi32 ( n, 9, 2 ).m128i_i32 [ 2 ], ( int ) ~sum };\n\treturn all [ k ];\n}\n";
	const int32_t right [ 13 ] = { 70, 0, -1294967296, 2, -2, 4, -1, 0x04030201, 0, 7, -3, 9, static_cast < int32_t > ( 0xE3069283u ) };

	eight_lanes_run ( report, letters, right, 13, "a dot product, a low product, rounding to even, bytes in another order and the check value of CRC-32C" );

}

void tests::eight_lanes_refuse_bytes_that_are_not_constant ( check& report ) {

	conform_refused ( EIGHT_LANES_TYPES "extern \"C\" __m256i _mm256_shuffle_epi32 ( __m256i, int );\n__m256i turned ( int by ) { return _mm256_shuffle_epi32 ( row ( 1 ), by ); }\n", "the last argument of _mm256_shuffle_epi32 must be a constant", 8, 57, report );

}

void tests::eight_lanes_tests ( suite& into ) {

	into.add ( "eight_lanes_work_in_halves_or_across", eight_lanes_work_in_halves_or_across );
	into.add ( "eight_lanes_load_and_store_where_the_mask_says", eight_lanes_load_and_store_where_the_mask_says );
	into.add ( "eight_lanes_answer_yes_or_no", eight_lanes_answer_yes_or_no );
	into.add ( "eight_lanes_have_four_lane_kin", eight_lanes_have_four_lane_kin );
	into.add ( "eight_lanes_refuse_bytes_that_are_not_constant", eight_lanes_refuse_bytes_that_are_not_constant );

}
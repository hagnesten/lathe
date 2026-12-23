#include "tests/vector_code_tests/vector_code_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/system_names_tests/system_names_tests.h"

#define VECTOR_TYPES "typedef float floats __attribute__ ( ( vector_size ( 16 ) ) ); typedef int ints __attribute__ ( ( vector_size ( 16 ) ) ); typedef double doubles __attribute__ ( ( vector_size ( 16 ) ) );\n"

void tests::vector_code_runs ( const char* letters, const char* rule, check& report ) {

	for ( int32_t level = 0; level < 2; level++ ) {

		back_program program;

		if ( back_build ( letters, program, report, level == 1 ) )
			report.same ( reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "failed(int)" ) ) ( 2 ), 0, rule );

		back_release ( program );

	}

}

void tests::vector_code_computes_every_lane ( check& report ) {

	vector_code_runs ( VECTOR_TYPES
		"typedef unsigned char bytes __attribute__ ( ( vector_size ( 16 ) ) ); typedef long long longs __attribute__ ( ( vector_size ( 16 ) ) );\n"
		"int failed ( int k ) {\n"
		"	float n = ( float ) k; floats a = { n, -3, 0.5f, 8 }, b = { 4, 2, n, 16 }, sum = a + b, less = a - b, product = a * b, part = a / b, flipped = -a;\n"
		"	if ( sum [ 0 ] != 6 || sum [ 1 ] != -1 || sum [ 2 ] != 2.5f || sum [ 3 ] != 24 || less [ 0 ] != -2 || less [ 3 ] != -8 ) return 1;\n"
		"	if ( product [ 1 ] != -6 || product [ 3 ] != 128 || part [ 0 ] != 0.5f || part [ 2 ] != 0.25f || flipped [ 1 ] != 3 || flipped [ 3 ] != -8 ) return 2;\n"
		"	floats scaled = 2 * a + 1; if ( scaled [ 0 ] != 5 || scaled [ 1 ] != -5 || scaled [ 2 ] != 2 || scaled [ 3 ] != 17 ) return 3;\n"
		"	ints i = { k, -7, 100, 65536 }, j = { 3, 2, -9, 65536 }, times = i * j, over = i / j, rest = i % j, moved = i << 2, back = i >> 1;\n"
		"	if ( times [ 0 ] != 6 || times [ 1 ] != -14 || times [ 2 ] != -900 || times [ 3 ] != 0 || over [ 1 ] != -3 || over [ 2 ] != -11 || rest [ 1 ] != -1 || rest [ 2 ] != 1 ) return 4;\n"
		"	if ( moved [ 1 ] != -28 || moved [ 3 ] != 262144 || back [ 1 ] != -4 || back [ 2 ] != 50 ) return 5;\n"
		"	ints bits = ( i & 6 ) | ( j ^ i ), turned = ~i; if ( bits [ 0 ] != 3 || bits [ 2 ] != -105 || turned [ 0 ] != -3 || turned [ 1 ] != 6 ) return 6;\n"
		"	bytes c = { 250, 1 }, d = { 10, 3 }, e = c + d; if ( e [ 0 ] != 4 || e [ 1 ] != 4 || e [ 15 ] != 0 ) return 7;\n"
		"	longs f = { 5000000000ll, -k }, g = f - 1, h = f * f; if ( g [ 0 ] != 4999999999ll || g [ 1 ] != -3 || h [ 1 ] != 4 ) return 8;\n"
		"	doubles p = { 9, 2.25 }, q = __builtin_elementwise_sqrt ( p ); if ( q [ 0 ] != 3 || q [ 1 ] != 1.5 ) return 9;\n"
		"	a += b; a *= 2; a [ k ] = 1; if ( a [ 0 ] != 12 || a [ 1 ] != -2 || a [ 2 ] != 1 || a [ 3 ] != 48 ) return 10;\n"
		"	return 0;\n"
		"}\n", "an operator works on each lane, and a single number stands for every lane", report );

}

void tests::vector_code_compares_into_masks ( check& report ) {

	vector_code_runs ( VECTOR_TYPES
		"typedef unsigned naturals __attribute__ ( ( vector_size ( 16 ) ) ); typedef long long longs __attribute__ ( ( vector_size ( 16 ) ) );\n"
		"bool is ( ints m, int a, int b, int c, int d ) { return m [ 0 ] == -a && m [ 1 ] == -b && m [ 2 ] == -c && m [ 3 ] == -d; }\n"
		"int failed ( int k ) {\n"
		"	float none = __builtin_nanf ( \"\" ); floats a = { ( float ) k, 5, none, -1 }, b = { 2, 4, 1, 7 };\n"
		"	if ( !is ( a == b, 1, 0, 0, 0 ) || !is ( a != b, 0, 1, 1, 1 ) || !is ( a < b, 0, 0, 0, 1 ) || !is ( a <= b, 1, 0, 0, 1 ) || !is ( a > b, 0, 1, 0, 0 ) || !is ( a >= b, 1, 1, 0, 0 ) || !is ( !floats { 0, 1, none, 0 }, 1, 0, 0, 1 ) ) return 1;\n"
		"	ints c = { k, -5, 9, 0 }, d = { 2, 4, -9, 1 };\n"
		"	if ( !is ( c == d, 1, 0, 0, 0 ) || !is ( c != d, 0, 1, 1, 1 ) || !is ( c < d, 0, 1, 0, 1 ) || !is ( c <= d, 1, 1, 0, 1 ) || !is ( c > d, 0, 0, 1, 0 ) || !is ( c >= d, 1, 0, 1, 0 ) ) return 2;\n"
		"	naturals e = { 1, 4000000000u, 7, 7 }, f = { 3000000000u, 2, 7, 8 }; if ( !is ( e < f, 1, 0, 0, 1 ) || !is ( e >= f, 0, 1, 1, 0 ) ) return 3;\n"
		"	longs g = { 1ll << 40, -k }, h = { 1, -2 }, m = g > h; if ( m [ 0 ] != -1 || m [ 1 ] != 0 ) return 4;\n"
		"	ints which = a > b; floats larger = reinterpret_cast < floats > ( ( which & reinterpret_cast < ints > ( a ) ) | ( ~which & reinterpret_cast < ints > ( b ) ) );\n"
		"	return larger [ 0 ] == 2 && larger [ 1 ] == 5 && larger [ 2 ] == 1 && larger [ 3 ] == 7 ? 0 : 5;\n"
		"}\n", "a comparison gives -1 in the lanes where it holds and 0 in the others", report );

}

void tests::vector_code_builds_reads_and_changes_lanes ( check& report ) {

	vector_code_runs ( VECTOR_TYPES
		"typedef float loose __attribute__ ( ( vector_size ( 16 ), aligned ( 4 ) ) );\n"
		"struct three { floats x = { }; floats y = { 1, 2 }; float z = 3; }; floats table [ 2 ] = { { 1, 2, 3, 4 }, { 5, 6, 7, 8 } }; const ints fixed = { 1, -2, 3, -4 };\n"
		"static_assert ( sizeof ( three ) == 48 && alignof ( floats ) == 16 && alignof ( loose ) == 4 && sizeof ( loose ) == 16 );\n"
		"int failed ( int k ) {\n"
		"	three one; if ( one.x [ 3 ] != 0 || one.y [ 1 ] != 2 || one.y [ 2 ] != 0 || one.z != 3 ) return 1;\n"
		"	three other = { { 1, 2, 3, 4 }, table [ 1 ] }; if ( other.x [ k ] != 3 || other.y [ k + 1 ] != 8 ) return 2;\n"
		"	int total = 0; for ( int i = 0; i < 4; i++ ) total += fixed [ i ] * ( i + 1 ); if ( total != -10 ) return 3;\n"
		"	table [ 0 ] [ k ] = 9; table [ 0 ] [ 0 ]++; if ( table [ 0 ] [ 2 ] != 9 || table [ 0 ] [ 0 ] != 2 || ( table [ 0 ] + table [ 1 ] ) [ 2 ] != 16 ) return 4;\n"
		"	table [ 0 ] = { 1, 2, 3, 4 }; float raw [ 7 ] = { 0, 1, 2, 3, 4, 5, 6 }; floats held = *reinterpret_cast < const loose* > ( raw + 1 );\n"
		"	*reinterpret_cast < loose* > ( raw + 3 ) = held; if ( raw [ 2 ] != 2 || raw [ 3 ] != 1 || raw [ 6 ] != 4 ) return 5;\n"
		"	floats copy = floats { }; copy = held; auto more = [ copy, &held ] ( float by ) { return copy * by + held; }; return more ( 2 ) [ 3 ] == 12 && floats ( ) [ 0 ] == 0 ? 0 : 6;\n"
		"}\n", "braces fill the lanes from the first, the rest are zero, and [ ] names one lane", report );

}

void tests::vector_code_shuffles_and_converts ( check& report ) {

	vector_code_runs ( VECTOR_TYPES
		"typedef unsigned naturals __attribute__ ( ( vector_size ( 16 ) ) ); typedef short shorts __attribute__ ( ( vector_size ( 16 ) ) ); typedef long long longs __attribute__ ( ( vector_size ( 16 ) ) );\n"
		"int digits ( floats v ) { return ( int ) ( v [ 0 ] * 1000 + v [ 1 ] * 100 + v [ 2 ] * 10 + v [ 3 ] ); }\n"
		"int failed ( int k ) {\n"
		"	floats a = { 0, 1, ( float ) k, 3 }, b = { 4, 5, 6, 7 };\n"
		"	if ( digits ( __builtin_shufflevector ( a, b, 0, 4, 1, 5 ) ) != 415 || digits ( __builtin_shufflevector ( a, b, 2, 6, 3, 7 ) ) != 2637 || digits ( __builtin_shufflevector ( a, b, 3, 1, 6, 4 ) ) != 3164 || digits ( __builtin_shufflevector ( a, b, 7, 1, 0, 6 ) ) != 7106 ) return 1;\n"
		"	doubles c = __builtin_shufflevector ( doubles { 1, 2 }, doubles { 3, 4 }, 1, 2 ); longs d = __builtin_shufflevector ( longs { 1, 2 }, longs { 3, 4 }, 3, 0 ); if ( c [ 0 ] != 2 || c [ 1 ] != 3 || d [ 0 ] != 4 || d [ 1 ] != 1 ) return 2;\n"
		"	shorts e = __builtin_shufflevector ( shorts { 0, 1, 2, 3, 4, 5, 6, 7 }, shorts { 8, 9, 10, 11, 12, 13, 14, 15 }, 15, 0, 14, 1, 13, 2, 12, 3 ); if ( e [ 0 ] != 15 || e [ 5 ] != 2 || e [ 6 ] != 12 ) return 3;\n"
		"	floats f = __builtin_convertvector ( ints { k, -3, 7, 0 }, floats ); ints g = __builtin_convertvector ( floats { 2.9f, -2.9f, 0, 8 }, ints ); if ( f [ 0 ] != 2 || f [ 1 ] != -3 || g [ 0 ] != 2 || g [ 1 ] != -2 || g [ 3 ] != 8 ) return 4;\n"
		"	floats h = __builtin_convertvector ( naturals { 4000000000u, 1, 2, 3 }, floats ); return h [ 0 ] == 4e9f && h [ 3 ] == 3 ? 0 : 5;\n"
		"}\n", "a shuffle takes any lanes of two vectors, and a conversion changes each lane's type", report );

}

void tests::vector_code_passes_vectors_to_functions ( check& report ) {

	const char* names [ 4 ] = { "?a@@YAXT__m128@@T?$__vector@H$03@__clang@@U__m128d@@0@Z", "?b@@YAXPEAT?$__vector@E$0BA@@__clang@@@Z", "?c@@YAXT?$__vector@J$03@__clang@@@Z", "?d@@YA?AT__m128@@T1@@Z" };
	const char* letters = VECTOR_TYPES
		"struct lone { doubles v; }; union both { floats v; float f [ 4 ]; }; struct wide { floats v; int k; };\n"
		"__attribute__ ( ( noinline ) ) lone turned ( lone a, int k ) { a.v [ k ] = 5; return a; }\n"
		"__attribute__ ( ( noinline ) ) both doubled ( both a ) { a.v = a.v + a.v; return a; }\n"
		"__attribute__ ( ( noinline ) ) wide grown ( wide a, floats b ) { a.v = a.v * b; a.k++; return a; }\n"
		"__attribute__ ( ( noinline ) ) floats many ( int k, floats a, floats b, floats c, floats d, floats e, floats f, floats g, floats h, floats i, float s, floats j, int m ) { return a + b * 2 + c + d + e + f + g + h * 3 + i * s - j + ( float ) ( k + m ); }\n"
		"int failed ( int k ) {\n"
		"	floats one = { 1, 2, 3, 4 }; if ( turned ( lone { { 1, 2 } }, k - 1 ).v [ 1 ] != 5 || doubled ( both { one } ).f [ 3 ] != 8 ) return 1;\n"
		"	wide big = grown ( wide { one, 7 }, one ); if ( big.v [ 3 ] != 16 || big.k != 8 ) return 2;\n"
		"	floats sum = many ( k, one, one, one, one, one, one, one, one, one * 10, 0.5f, one * 4, 3 ); return sum [ 0 ] == 17 && sum [ 3 ] == 53 ? 0 : 3;\n"
		"}\n";

	vector_code_runs ( letters, "vectors arrive whole in registers, on the stack and inside classes", report );
	system_names_compare ( VECTOR_TYPES "typedef unsigned char bytes __attribute__ ( ( vector_size ( 16 ) ) );\nvoid a ( floats, ints, doubles, floats ) { }\nvoid b ( const bytes* ) { }\nvoid c ( decltype ( floats { } < floats { } ) ) { }\n", "_Z1aDv4_fDv4_iDv2_dS_ _Z1bPKDv16_h _Z1cDv4_i", report );
	conform_names ( VECTOR_TYPES "typedef unsigned char bytes __attribute__ ( ( vector_size ( 16 ) ) );\nvoid a ( floats, ints, doubles, floats ) { }\nvoid b ( bytes* ) { }\nvoid c ( decltype ( floats { } < floats { } ) ) { }\nfloats d ( floats v ) { return v; }\n", names, 4, "vectors get the names clang gives them", report );

}

void tests::vector_code_is_refused_with_reasons ( check& report ) {

	conform_refused ( "typedef float eight __attribute__ ( ( vector_size ( 32 ) ) );\n", "vectors have 16 bytes here, and this one asks for 32", 1, 15, report );
	conform_refused ( "struct s { }; typedef s many __attribute__ ( ( vector_size ( 16 ) ) );\n", "vector_size needs a type of integers or floating numbers of 8 bytes at most", 1, 25, report );
	conform_refused ( VECTOR_TYPES "floats f ( floats a, doubles b ) { return a + b; }\n", "these vectors differ: float __attribute__((vector_size(16))) and double __attribute__((vector_size(16)))", 2, 45, report );
	conform_refused ( VECTOR_TYPES "float f ( floats a ) { return a [ 4 ]; }\n", "this vector has no such lane", 2, 33, report );
	conform_refused ( VECTOR_TYPES "floats f ( floats a ) { return ~a; }\n", "~ needs an integer", 2, 32, report );
	conform_refused ( VECTOR_TYPES "floats f ( floats a ) { return __builtin_shufflevector ( a, a, 0, 1, 2, 8 ); }\n", "__builtin_shufflevector needs two vectors of one type and, for each of its lanes, the number of a lane of the two", 2, 32, report );
	conform_refused ( VECTOR_TYPES "ints f ( floats a ) { return a; }\n", "cannot convert float __attribute__((vector_size(16))) to int __attribute__((vector_size(16)))", 2, 30, report );

}

void tests::vector_code_tests ( suite& into ) {

	into.add ( "vector_code_computes_every_lane", vector_code_computes_every_lane );
	into.add ( "vector_code_compares_into_masks", vector_code_compares_into_masks );
	into.add ( "vector_code_builds_reads_and_changes_lanes", vector_code_builds_reads_and_changes_lanes );
	into.add ( "vector_code_shuffles_and_converts", vector_code_shuffles_and_converts );
	into.add ( "vector_code_passes_vectors_to_functions", vector_code_passes_vectors_to_functions );
	into.add ( "vector_code_is_refused_with_reasons", vector_code_is_refused_with_reasons );

}
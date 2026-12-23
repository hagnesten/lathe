#include "tests/inlining_tests/inlining_tests.h"
#include "tests/repeats_tests/repeats_tests.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/middle/inlining/inlining.h"
#include "stock/memory/allocator/allocator.h"

int32_t tests::inlining_calls ( const back_program& program, const char* name ) {

	const code::ir_module& module = program.unit->module;
	int32_t symbol = code::ir_symbol_find_shown ( module, name, stock::length ( name ) );
	int32_t calls = 0;

	for ( const code::generated_function& one : program.made.functions ) {

		if ( one.symbol != symbol )
			continue;

		for ( const code::assembled_relocation& moved : one.code.relocations )
			calls += module.symbols [ moved.symbol ].kind == code::ir_symbol_kind::FUNCTION ? 1 : 0;

		return calls;

	}

	return -1;

}

int32_t tests::inlining_generated ( const back_program& program, const char* part ) {

	int32_t count = 0;

	for ( const code::generated_function& one : program.made.functions )
		count += program.unit->module.symbols [ one.symbol ].name.find ( part ) >= 0 ? 1 : 0;

	return count;

}

void tests::small_functions_take_the_place_of_their_calls ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct pair { int x, y; int sum ( ) const { return x + y; } };
		static int twice ( int a ) { return a + a; }
		static int four ( int a ) { return twice ( twice ( a ) ); }
		extern "C" int nested ( int a ) { return four ( a ) + twice ( a + 1 ); }
		extern "C" int member ( const pair& one ) { return one.sum ( ) * one.sum ( ); }
	)", program, report ) ) {

		int32_t ( *nested ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "nested" ) );
		int32_t ( *member ) ( const back_pair& ) = reinterpret_cast < int32_t ( * ) ( const back_pair& ) > ( back_function ( program, "member" ) );

		report.same ( inlining_calls ( program, "nested" ), 0, "calls of calls are gone" );
		report.same ( inlining_calls ( program, "member" ), 0, "calls of members are gone" );
		report.same ( inlining_generated ( program, "twice" ) + inlining_generated ( program, "four" ) + inlining_generated ( program, "sum" ), 0, "functions that nothing calls any more are left out" );
		report.same ( nested ( 5 ), 32, "20 + 12" );
		report.same ( member ( { 3, 4 } ), 49, "7 * 7" );

	}

	back_release ( program );

}

void tests::functions_that_must_stay_are_called ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		typedef int ( *asked ) ( int );
		static int down ( int n ) { return n ? n + down ( n - 1 ) : 0; }
		static int odd ( int n );
		static int even ( int n ) { return n ? odd ( n - 1 ) : 1; }
		static int odd ( int n ) { return n ? even ( n - 1 ) : 0; }
		__declspec ( noinline ) static int apart ( int n ) { return n + 1; }
		static int pointed ( int n ) { return n + 2; }
		static int long_one ( int n ) { for ( int i = 0; i < 3; i++ ) { n = n * 3 + i; n ^= n >> 3; n = n * 5 + i; n ^= n >> 5; n = n * 7 + i; n ^= n >> 7; n = n * 9 + i; n ^= n >> 9; n = n * 11 + i; n ^= n >> 11; n = n * 13 + i; n ^= n >> 13; n = n * 15 + i; n ^= n >> 15; n = n * 17 + i; n ^= n >> 17; n = n * 19 + i; n ^= n >> 19; n = n * 21 + i; n ^= n >> 21; n = n * 23 + i; n ^= n >> 23; n = n * 25 + i; n ^= n >> 25; n = n * 27 + i; n ^= n >> 27; n = n * 29 + i; n ^= n >> 29; n = n * 31 + i; n ^= n >> 6; n = n * 33 + i; n ^= n >> 10; } return n; }
		extern "C" int recursive ( int n ) { return down ( n ) * 10 + even ( n ); }
		extern "C" int marked ( int n ) { return apart ( n ); }
		extern "C" int large ( int n ) { return long_one ( n ) + long_one ( n + 1 ); }
		extern "C" int direct ( int n ) { return pointed ( n ); }
		extern "C" asked given ( ) { return pointed; }
	)", program, report ) ) {

		int32_t ( *recursive ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "recursive" ) );
		int32_t ( * ( *given ) ( ) ) ( int32_t ) = reinterpret_cast < int32_t ( * ( * ) ( ) ) ( int32_t ) > ( back_function ( program, "given" ) );

		report.same ( recursive ( 4 ), 101, "10 * 10 + 1" );
		report.same ( inlining_calls ( program, "marked" ), 1, "a function marked noinline is called" );
		report.same ( inlining_calls ( program, "large" ), 2, "a function past the size limit is called" );
		report.same ( inlining_calls ( program, "direct" ), 0, "a function whose address is taken is still put in place of its calls" );
		report.same ( given ( ) ( 5 ), 7, "and its address still leads to it" );

	}

	back_release ( program );

}

void tests::inlined_functions_keep_their_meaning ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct wide { double a, b, c; };
		static int sign ( int n ) { if ( n < 0 ) return -1; if ( n > 0 ) return 1; return 0; }
		static int first ( const int* list, int count, int wanted ) { for ( int i = 0; i < count; i++ ) if ( list [ i ] == wanted ) return i; return -1; }
		static wide scaled ( const wide& one, double by ) { wide made = { one.a * by, one.b * by, one.c * by }; return made; }
		static int next ( int& at ) { static int total = 100; int room [ 4 ] = { at, at + 1, at + 2, at + 3 }; at += 3; total += room [ at & 3 ]; return total; }
		static __int128 square ( __int128 a ) { return a * a; }
		extern "C" int signs ( int a, int b, int c ) { return sign ( a ) * 100 + sign ( b ) * 10 + sign ( c ); }
		extern "C" int found ( ) { int list [ 4 ] = { 4, 8, 15, 16 }; int sum = 0; for ( int i = 14; i < 17; i++ ) sum = sum * 10 + first ( list, 4, i ); return sum; }
		extern "C" double sized ( double a ) { wide one = { a, a + 1, a + 2 }; one = scaled ( scaled ( one, 2 ), 3 ); return one.a * 10000 + one.b * 100 + one.c; }
		extern "C" int walked ( ) { int at = 0; int last = 0; for ( int i = 0; i < 3; i++ ) last = next ( at ); return last * 10 + at; }
		extern "C" long long high ( long long a ) { return ( long long ) ( square ( a ) >> 64 ); }
	)", program, report ) ) {

		int32_t ( *signs ) ( int32_t, int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t, int32_t ) > ( back_function ( program, "signs" ) );
		int32_t ( *found ) ( ) = reinterpret_cast < int32_t ( * ) ( ) > ( back_function ( program, "found" ) );
		double ( *sized ) ( double ) = reinterpret_cast < double ( * ) ( double ) > ( back_function ( program, "sized" ) );
		int32_t ( *walked ) ( ) = reinterpret_cast < int32_t ( * ) ( ) > ( back_function ( program, "walked" ) );
		int64_t ( *high ) ( int64_t ) = reinterpret_cast < int64_t ( * ) ( int64_t ) > ( back_function ( program, "high" ) );

		const char* names [ ] = { "signs", "found", "sized", "walked", "high" };

		for ( const char* name : names )
			report.same ( inlining_calls ( program, name ), 0, name );

		report.same ( signs ( -7, 0, 9 ), -99, "-100 + 0 + 1" );
		report.same ( found ( ), -77, "-1, then -10 + 2, then -80 + 3" );
		report.expect ( sized ( 1.0 ) == 61218.0, "6, 12 and 18 come back through the hidden pointer" );
		report.same ( walked ( ), 1159, "3, 5 and 7 are added to 100, and 9 is reached" );
		report.expect ( high ( 1ll << 40 ) == 65536, "2 to the 80 has 2 to the 16 above its low 64 bits" );

	}

	back_release ( program );

}

void tests::calls_that_fold_away_count_for_less ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct triple { float x, y, z; };
		struct row { triple along [ 3 ], first [ 3 ], second [ 3 ]; };
		static float dot ( triple a, triple b ) { return a.x * b.x + a.y * b.y + a.z * b.z; }
		static triple less ( triple a, triple b ) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
		static float rate ( const row& one, int at, triple a, triple b, triple c, triple d ) { return dot ( one.along [ at ], less ( c, a ) ) + dot ( one.second [ at ], d ) - dot ( one.first [ at ], b ); }
		extern "C" float together ( const row& one, const triple* from ) {
			triple a = from [ 0 ], b = from [ 1 ], c = from [ 2 ], d = from [ 3 ];
			return rate ( one, 0, a, b, c, d ) * 100 + rate ( one, 2, a, b, c, d );
		}
	)", program, report ) ) {

		float ( *together ) ( const float*, const float* ) = reinterpret_cast < float ( * ) ( const float*, const float* ) > ( back_function ( program, "together" ) );
		const float from [ 12 ] = { 1, 1, 1, 1, 0, 0, 2, 3, 4, 0, 0, 1 };
		float rows [ 27 ];

		for ( int32_t i = 0; i < 27; i++ )
			rows [ i ] = static_cast < float > ( i % 9 );

		report.expect ( together ( rows, from ) == 1046.0f, "8 + 2 - 0 makes 10 and 44 + 8 - 6 makes 46" );
		report.same ( inlining_calls ( program, "together" ), 0, "the locals passed by address and the constant row leave nothing of the call" );

	}

	back_release ( program );

}

void tests::large_copies_count_for_their_size ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct small { int at [ 16 ]; };
		struct large { int at [ 192 ]; };
		static void keep ( small* to, const small* from ) { *to = *from; }
		static void keep ( large* to, const large* from ) { *to = *from; }
		extern "C" int near_by ( small* to, const small* from ) { keep ( to, from ); return to->at [ 15 ]; }
		extern "C" int far_off ( large* to, const large* from ) { keep ( to, from ); return to->at [ 191 ]; }
	)", program, report ) ) {

		int32_t from [ 192 ] = { };
		int32_t to [ 192 ] = { };

		from [ 15 ] = 7;
		from [ 191 ] = 9;

		report.same ( reinterpret_cast < int32_t ( * ) ( int32_t*, const int32_t* ) > ( back_function ( program, "near_by" ) ) ( to, from ), 7, "the last of 16 numbers" );
		report.same ( reinterpret_cast < int32_t ( * ) ( int32_t*, const int32_t* ) > ( back_function ( program, "far_off" ) ) ( to, from ), 9, "the last of 192" );
		report.same ( repeats_count ( program, "near_by", code::ir_op::CALL ), 0, "64 bytes take 4 reads and 4 writes" );
		report.same ( repeats_count ( program, "far_off", code::ir_op::CALL ), 1, "768 bytes take 48 of each, over the limit of 60 even without the call" );

	}

	code::ir_instruction one;

	one.op = code::ir_op::ZERO_MEMORY;
	one.number = 512;
	report.same ( code::inlining_cost ( one ), 33, "clearing 512 bytes takes 32 writes" );
	one.op = code::ir_op::COPY_MEMORY;
	one.number = 1ll << 40;
	report.same ( code::inlining_cost ( one ), 2001, "no size overflows the sum" );

	back_release ( program );

}

void tests::inlined_code_keeps_its_own_lines ( check& report ) {

	const char* letters = "int seen;\nstatic void note ( int a ) {\n\tseen = a;\n}\nextern \"C\" void twice ( int a ) {\n\tnote ( a );\n\tseen++;\n}\n";
	code::translation* unit = stock::create < code::translation > ( );
	code::unit_settings settings;
	code::generated_unit made;
	code::problems problems;
	stock::writer why;

	settings.debug = true;

	if ( report.expect ( code::translate_text ( "test.cpp", letters, stock::length ( letters ), settings, *unit, problems ) && code::generate_unit ( unit->module, made, why ) && made.functions.count ( ) == 1, "only the caller is left" ) ) {

		stock::writer lines;

		for ( const code::encoded_place& one : made.functions [ 0 ].code.places )
			lines.number ( unit->tokens [ one.place ].line ).letter ( ' ' );

		report.expect ( lines.take ( ).ends ( "3 7 8 " ), "the store in the inlined function names line 3, the one after it line 7 and the return line 8" );

	}

	stock::destroy ( unit );

}

void tests::inlining_tests ( suite& into ) {

	into.add ( "small_functions_take_the_place_of_their_calls", small_functions_take_the_place_of_their_calls );
	into.add ( "functions_that_must_stay_are_called", functions_that_must_stay_are_called );
	into.add ( "inlined_functions_keep_their_meaning", inlined_functions_keep_their_meaning );
	into.add ( "calls_that_fold_away_count_for_less", calls_that_fold_away_count_for_less );
	into.add ( "large_copies_count_for_their_size", large_copies_count_for_their_size );
	into.add ( "inlined_code_keeps_its_own_lines", inlined_code_keeps_its_own_lines );

}
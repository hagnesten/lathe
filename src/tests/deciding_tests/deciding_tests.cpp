#include "tests/deciding_tests/deciding_tests.h"
#include "tests/repeats_tests/repeats_tests.h"
#include "code/compile/middle/deciding/deciding.h"
#include "code/compile/middle/inlining/inlining.h"
#include "code/compile/middle/optimize/optimize.h"

int32_t tests::deciding_branches ( const code::ir_function& from ) {

	int32_t count = 0;

	for ( const code::ir_block& block : from.blocks )
		for ( int32_t at : block.code )
			count += from.values [ at ].op == code::ir_op::BRANCH ? 1 : 0;

	return count;

}

void tests::values_are_chosen_without_a_branch ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int most ( int a, int b ) { return a > b ? a : b; }
		extern "C" long long least ( long long a, long long b ) { if ( b < a ) a = b; return a; }
		extern "C" unsigned held ( unsigned value ) { if ( value > 100 ) value = 100; return value; }
		extern "C" int ordered ( int a, int b ) { int low = a, high = b; if ( b < a ) { low = b; high = a; } return low * 100 + high; }
		extern "C" int clamped ( int value, int low, int high ) { return value < low ? low : value > high ? high : value; }
		extern "C" int nearer ( float a, float b ) { return a < b ? 1 : 7; }
	)", program, report ) ) {

		int32_t ( *most ) ( int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t ) > ( back_function ( program, "most" ) );
		int64_t ( *least ) ( int64_t, int64_t ) = reinterpret_cast < int64_t ( * ) ( int64_t, int64_t ) > ( back_function ( program, "least" ) );
		uint32_t ( *held ) ( uint32_t ) = reinterpret_cast < uint32_t ( * ) ( uint32_t ) > ( back_function ( program, "held" ) );
		int32_t ( *ordered ) ( int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t ) > ( back_function ( program, "ordered" ) );
		int32_t ( *nearer ) ( float, float ) = reinterpret_cast < int32_t ( * ) ( float, float ) > ( back_function ( program, "nearer" ) );

		report.same ( most ( -3, 2 ) * 10 + most ( 5, 4 ), 25, "2 is over -3 and 5 over 4" );
		report.expect ( least ( 1ll << 40, 7 ) == 7 && least ( -1, 1ll << 40 ) == -1, "7 and -1" );
		report.expect ( held ( 0xFFFFFFFFu ) == 100 && held ( 99 ) == 99 && held ( 0 ) == 0, "at most 100, without a sign" );
		int32_t ( *clamped ) ( int32_t, int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t, int32_t ) > ( back_function ( program, "clamped" ) );

		report.same ( clamped ( 1, 2, 5 ) * 100 + clamped ( 4, 2, 5 ) * 10 + clamped ( 9, 2, 5 ), 245, "held between 2 and 5" );
		report.same ( ordered ( 9, 4 ) - ordered ( 4, 9 ), 0, "4 and 9 either way" );
		report.same ( ordered ( 9, 4 ), 409, "the lower one first" );
		report.same ( nearer ( 1.0f, 2.0f ) * 100 + nearer ( 2.0f, 1.0f ) * 10 + nearer ( __builtin_nanf ( "" ), 1.0f ), 177, "nothing is less than 1 when it is no number" );

		const char* names [ ] = { "most", "least", "held", "ordered", "nearer" };

		for ( const char* name : names ) {

			code::ir_function chosen = repeats_function ( program, name );

			report.expect ( code::deciding_run ( chosen ), name );
			report.same ( deciding_branches ( chosen ), 0, name );

		}

	}

	back_release ( program );

}

void tests::only_finished_values_are_chosen ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int read ( const int* a ) { return a ? *a : -1; }
		extern "C" int divided ( int a, int b ) { return b ? a / b : 0; }
		extern "C" int same ( float a, float b ) { return a == b ? 5 : 6; }
		extern "C" int three ( int a, int b, int c, int d ) { int x = a, y = b, z = c; if ( d > 3 ) { x = b; y = c; z = a; } return x * 100 + y * 10 + z; }
	)", program, report ) ) {

		int32_t ( *read ) ( const int32_t* ) = reinterpret_cast < int32_t ( * ) ( const int32_t* ) > ( back_function ( program, "read" ) );
		int32_t ( *divided ) ( int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t ) > ( back_function ( program, "divided" ) );
		int32_t ( *same ) ( float, float ) = reinterpret_cast < int32_t ( * ) ( float, float ) > ( back_function ( program, "same" ) );
		int32_t ( *three ) ( int32_t, int32_t, int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t, int32_t, int32_t ) > ( back_function ( program, "three" ) );
		const int32_t value = 8;

		report.same ( read ( &value ) + read ( nullptr ), 7, "nothing is read through an empty pointer" );
		report.same ( divided ( 9, 2 ) + divided ( 9, 0 ), 4, "nor divided by 0" );
		report.same ( same ( 1.0f, 1.0f ) * 100 + same ( 1.0f, 2.0f ) * 10 + same ( __builtin_nanf ( "" ), __builtin_nanf ( "" ) ), 566, "a value that is no number is not even the same as itself" );
		report.same ( three ( 1, 2, 3, 4 ) * 1000 + three ( 1, 2, 3, 3 ), 231123, "three values are left to the branch" );

		const char* names [ ] = { "read", "divided", "same", "three" };

		for ( const char* name : names ) {

			code::ir_function kept = repeats_function ( program, name );

			report.expect ( !code::deciding_run ( kept ), name );

		}

	}

	back_release ( program );

}

void tests::the_smaller_and_larger_float_need_no_branch ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" float less_first ( float a, float b ) { return a < b ? a : b; }
		extern "C" float less_second ( float a, float b ) { return a < b ? b : a; }
		extern "C" float more_first ( float a, float b ) { return a > b ? a : b; }
		extern "C" float more_second ( float a, float b ) { return a > b ? b : a; }
		extern "C" double raised ( double a ) { if ( a < 0.0 ) a = 0.0; return a; }
		extern "C" float clamped ( float a, float low, float high ) { return a < low ? low : a > high ? high : a; }
		extern "C" float at_most ( float a, float b ) { return a <= b ? a : b; }
		extern "C" float other ( float a, float b, float c ) { return a < b ? a : c; }
	)", program, report ) ) {

		float ( *functions [ 4 ] ) ( float, float );
		const char* names [ ] = { "less_first", "less_second", "more_first", "more_second", "raised", "clamped" };

		for ( int32_t i = 0; i < 4; i++ )
			functions [ i ] = reinterpret_cast < float ( * ) ( float, float ) > ( back_function ( program, names [ i ] ) );

		const float none = __builtin_nanf ( "" );
		const float pairs [ 6 ] [ 2 ] = { { 1.0f, 2.0f }, { 2.0f, 1.0f }, { 0.0f, -0.0f }, { -0.0f, 0.0f }, { none, 3.0f }, { 3.0f, none } };
		const int8_t takes_second [ 4 ] [ 6 ] = { { 0, 1, 1, 1, 1, 1 }, { 1, 0, 0, 0, 0, 0 }, { 1, 0, 1, 1, 1, 1 }, { 0, 1, 0, 0, 0, 0 } };

		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t k = 0; k < 6; k++ ) {

				float made = functions [ i ] ( pairs [ k ] [ 0 ], pairs [ k ] [ 1 ] );

				report.expect ( stock::bytes_equal ( &made, &pairs [ k ] [ takes_second [ i ] [ k ] ], sizeof ( float ) ), names [ i ] );

			}

		double ( *raised ) ( double ) = reinterpret_cast < double ( * ) ( double ) > ( back_function ( program, "raised" ) );
		float ( *clamped ) ( float, float, float ) = reinterpret_cast < float ( * ) ( float, float, float ) > ( back_function ( program, "clamped" ) );

		report.expect ( raised ( -4.5 ) == 0.0 && raised ( 4.5 ) == 4.5 && 1.0 / raised ( -0.0 ) < 0.0, "nothing under 0, and -0 stays as it is" );
		report.expect ( clamped ( 1.0f, 2.0f, 5.0f ) == 2.0f && clamped ( 4.0f, 2.0f, 5.0f ) == 4.0f && clamped ( 9.0f, 2.0f, 5.0f ) == 5.0f, "held between 2 and 5" );

		for ( const char* name : names ) {

			code::ir_function chosen = repeats_function ( program, name );

			while ( code::deciding_run ( chosen ) ) {

			}

			report.same ( deciding_branches ( chosen ), name == names [ 5 ] ? 1 : 0, name );

		}

		const char* others [ ] = { "at_most", "other" };

		for ( const char* name : others ) {

			code::ir_function kept = repeats_function ( program, name );

			report.expect ( !code::deciding_run ( kept ), name );

		}

	}

	back_release ( program );

}

void tests::chosen_places_are_not_read_again ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct place { float x, y; int count; };
		extern "C" void lowest ( place* a, const place* b ) { a->x = a->x < b->x ? a->x : b->x; a->y = b->y < a->y ? b->y : a->y; a->count = a->count < b->count ? a->count : b->count; }
		extern "C" float written ( float* a, float* b, float* c ) { const float& least = *a < *b ? *a : *b; *c = 9.0f; return least; }
		extern "C" int watched ( volatile int* a, volatile int* b ) { return *a < *b ? *a : *b; }
	)", program, report ) ) {

		void ( *lowest ) ( deciding_place*, const deciding_place* ) = reinterpret_cast < void ( * ) ( deciding_place*, const deciding_place* ) > ( back_function ( program, "lowest" ) );
		float ( *written ) ( float*, float*, float* ) = reinterpret_cast < float ( * ) ( float*, float*, float* ) > ( back_function ( program, "written" ) );
		deciding_place held { 4.0f, -2.0f, 7 };
		const deciding_place other { 3.0f, 5.0f, 6 };
		float values [ 2 ] = { 1.0f, 2.0f };

		lowest ( &held, &other );
		report.expect ( held.x == 3.0f && held.y == -2.0f && held.count == 6, "3, -2 and 6 are the lowest" );
		report.expect ( written ( &values [ 0 ], &values [ 1 ], &values [ 0 ] ) == 9.0f, "a place written in between is read again" );

		const char* names [ ] = { "lowest", "written", "watched" };
		const int32_t reads [ ] = { 6, 3, 3 };

		for ( int32_t i = 0; i < 3; i++ ) {

			code::ir_function chosen = repeats_function ( program, names [ i ] );
			int32_t count = 0;

			while ( code::deciding_run ( chosen ) ) {

				code::optimize_function ( chosen );
				code::inlining_join ( chosen );

			}

			report.same ( code::deciding_reads ( chosen ), i == 0, names [ i ] );
			code::optimize_function ( chosen );

			for ( const code::ir_block& block : chosen.blocks )
				for ( int32_t at : block.code )
					count += chosen.values [ at ].op == code::ir_op::LOAD ? 1 : 0;

			report.same ( count, reads [ i ], names [ i ] );

		}

	}

	back_release ( program );

}

void tests::deciding_tests ( suite& into ) {

	into.add ( "values_are_chosen_without_a_branch", values_are_chosen_without_a_branch );
	into.add ( "only_finished_values_are_chosen", only_finished_values_are_chosen );
	into.add ( "the_smaller_and_larger_float_need_no_branch", the_smaller_and_larger_float_need_no_branch );
	into.add ( "chosen_places_are_not_read_again", chosen_places_are_not_read_again );

}
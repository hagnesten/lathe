#include "tests/block_order_tests/block_order_tests.h"
#include "code/compile/back/arranging/arranging.h"
#include "tests/registers_tests/registers_tests.h"

int32_t tests::block_order_jumps ( const back_program& program, const char* name, bool in_loops ) {

	code::arranging_state s;
	code::machine_function made;
	int32_t count = 0;

	if ( !registers_settled ( program, name, false, made ) )
		return -1;

	code::arranging_run ( made );
	s.into = &made;
	code::arranging_study ( s );
	code::graph_loops ( s.graph, s.loops );

	for ( int32_t b = 0; b < made.blocks.count ( ); b++ )
		for ( const code::machine_instruction& one : made.blocks [ b ].code )
			if ( !in_loops || code::graph_depth ( s.loops, b ) > 0 )
				count += one.op == code::machine_op::JMP && one.target != b + 1 ? 1 : 0;

	return count;

}

void tests::loops_ask_at_their_end ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int summed ( const int* a, int count ) { int sum = 0; for ( int i = 0; i < count; i++ ) sum += a [ i ]; return sum; }
		extern "C" int grid ( int wide, int high ) { int sum = 0; for ( int y = 0; y < high; y++ ) for ( int x = 0; x < wide; x++ ) sum += x * y; return sum; }
		extern "C" int found ( const int* a, int count, int wanted ) { for ( int i = 0; i < count; i++ ) if ( a [ i ] == wanted ) return i; return -1; }
		extern "C" int lowered ( int n ) { int steps = 0; do { n -= 2; steps++; } while ( n > 0 ); return steps; }
	)", program, report ) ) {

		int32_t ( *summed ) ( const int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t ) > ( back_function ( program, "summed" ) );
		int32_t ( *grid ) ( int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t ) > ( back_function ( program, "grid" ) );
		int32_t ( *found ) ( const int32_t*, int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t, int32_t ) > ( back_function ( program, "found" ) );
		int32_t ( *lowered ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "lowered" ) );
		const int32_t numbers [ 4 ] = { 5, 7, 11, 13 };

		report.same ( summed ( numbers, 4 ), 36, "5 + 7 + 11 + 13" );
		report.same ( summed ( numbers, 0 ), 0, "a loop that never runs" );
		report.same ( grid ( 4, 3 ), 18, "6 * 3" );
		report.same ( found ( numbers, 4, 11 ) * 10 + found ( numbers, 4, 12 ), 19, "the third, and none" );
		report.same ( lowered ( 9 ), 5, "7, 5, 3, 1, -1" );

		const char* names [ ] = { "summed", "grid", "found", "lowered" };

		for ( const char* name : names )
			report.same ( block_order_jumps ( program, name, true ), 0, name );

	}

	back_release ( program );

}

void tests::blocks_run_into_the_next ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int sorted ( int n ) { if ( n < 0 ) return -1; if ( n < 10 ) return 1; if ( n < 100 ) return 2; return 3; }
		extern "C" int limited ( int* a, int most ) { if ( *a > most ) *a = most; return *a * 2; }
		extern "C" int woven ( int n ) {
			int sum = 0;
			if ( n & 1 ) goto middle;
			top: sum += 100; if ( sum > 1000 ) return sum;
			middle: sum += n; if ( sum < 50 ) goto middle; if ( sum < 300 ) goto top;
			return -sum;
		}
		extern "C" int left ( int n ) { int sum = 0; for ( int i = 0; ; i++ ) { if ( i == n ) break; if ( i % 3 == 0 ) continue; for ( int k = i; k > 0; k-- ) { if ( k == 2 ) break; sum += k; } } return sum; }
	)", program, report ) ) {

		int32_t ( *sorted ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "sorted" ) );
		int32_t ( *limited ) ( int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t*, int32_t ) > ( back_function ( program, "limited" ) );
		int32_t ( *woven ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "woven" ) );
		int32_t ( *left ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "left" ) );
		int32_t value = 9;

		report.same ( sorted ( -5 ) * 1000 + sorted ( 5 ) * 100 + sorted ( 50 ) * 10 + sorted ( 500 ), -877, "-1000 + 100 + 20 + 3" );
		report.same ( limited ( &value, 12 ) * 100 + limited ( &value, 7 ), 1814, "9 twice, then 7 twice" );
		report.same ( woven ( 7 ), -377, "56, then 163, 270 and 377" );
		report.same ( woven ( 30 ), -390, "130, 260 and 390" );
		report.same ( left ( 6 ), 20, "1 for 1, nothing for 2, 4 + 3 for 4 and 5 + 4 + 3 for 5" );
		report.same ( block_order_jumps ( program, "limited", false ), 0, "one branch and no jump" );

	}

	back_release ( program );

}

void tests::block_order_tests ( suite& into ) {

	into.add ( "loops_ask_at_their_end", loops_ask_at_their_end );
	into.add ( "blocks_run_into_the_next", blocks_run_into_the_next );

}
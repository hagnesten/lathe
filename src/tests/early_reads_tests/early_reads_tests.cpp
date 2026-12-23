#include "tests/early_reads_tests/early_reads_tests.h"
#include "tests/repeats_tests/repeats_tests.h"

void tests::chosen_references_need_no_memory ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		template < typename type > const type& larger ( const type& a, const type& b ) { return a < b ? b : a; }
		extern "C" int most ( int a, int b, int c ) { return larger ( larger ( a + 1, b ), c ); }
		extern "C" float floor ( const float* a, float by ) { return larger ( a [ 0 ] * by, 0.0f ) + larger ( by, 1.0f ); }
		extern "C" int either ( const int* a, int by ) { return larger ( a [ 0 ], by ); }
	)", program, report ) ) {

		int32_t ( *most ) ( int32_t, int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t, int32_t ) > ( back_function ( program, "most" ) );
		float ( *floor ) ( const float*, float ) = reinterpret_cast < float ( * ) ( const float*, float ) > ( back_function ( program, "floor" ) );
		int32_t ( *either ) ( const int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t ) > ( back_function ( program, "either" ) );
		const float real = -3.0f;
		const int32_t number = 7;

		report.same ( most ( 5, 2, 3 ) * 100 + most ( 1, 4, 3 ) * 10 + most ( 1, 1, 9 ), 649, "6, 4 and 9" );
		report.expect ( floor ( &real, 2.0f ) == 2.0f && floor ( &real, -2.0f ) == 7.0f, "0 + 2, and 6 + 1" );
		report.same ( either ( &number, 5 ) * 10 + either ( &number, 9 ), 79, "7 and 9" );
		report.same ( repeats_count ( program, "most", code::ir_op::LOAD ) + repeats_count ( program, "most", code::ir_op::STORE ), 0, "the arguments and the sum stay in registers" );
		report.same ( repeats_count ( program, "floor", code::ir_op::STORE ), 0, "so do the product and the constants" );
		report.same ( repeats_count ( program, "either", code::ir_op::STORE ), 0, "one side may be outside memory" );

	}

	back_release ( program );

}

void tests::chosen_reads_stay_behind_writes ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int changed ( int k, int* other ) { int a = 1; int* at = k ? &a : other; a = 5; *other = 6; return *at; }
		extern "C" int counted ( int k, int* other ) { int a = 1; int* at = k ? &a : other; int one = *at; *at = one + 1; return one * 100 + a * 10 + *other; }
		extern "C" int guarded ( int k, int* other ) { int a = 3; int* at = k ? &a : other; if ( k < 2 ) return *at; return 9; }
		extern "C" int later ( int k, int* other ) { int a = 3; int* at = k ? &a : other; if ( k < 2 ) *other = 8; return *at; }
		extern "C" int again ( int k, int* other ) { int a = 0; int* at = k ? &a : other; int sum = 0; do { sum = sum * 10 + *at; *other += 1; a += 2; } while ( sum < 100 ); return sum; }
	)", program, report ) ) {

		int32_t ( *changed ) ( int32_t, int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t* ) > ( back_function ( program, "changed" ) );
		int32_t ( *counted ) ( int32_t, int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t* ) > ( back_function ( program, "counted" ) );
		int32_t ( *guarded ) ( int32_t, int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t* ) > ( back_function ( program, "guarded" ) );
		int32_t ( *later ) ( int32_t, int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t* ) > ( back_function ( program, "later" ) );
		int32_t ( *again ) ( int32_t, int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t* ) > ( back_function ( program, "again" ) );
		int32_t other = 4;

		report.same ( changed ( 1, &other ) * 10 + changed ( 0, &other ), 56, "both writes come before the read" );
		other = 4;
		report.same ( counted ( 1, &other ), 124, "1, then 2 beside the 4" );
		report.same ( counted ( 0, &other ), 415, "4, then the 1 beside 5" );
		report.same ( guarded ( 1, nullptr ) * 10 + guarded ( 2, nullptr ), 39, "a null pointer that is not chosen is not read" );
		report.same ( guarded ( 0, &other ), 5, "and a good one is" );
		report.same ( later ( 0, &other ) * 10 + later ( 1, &other ), 83, "a write on one of the ways to the read is seen" );
		other = 4;
		report.same ( again ( 0, &other ), 456, "a loop reads anew each time" );
		report.same ( again ( 1, &other ), 246, "0, 2, 4 and 6" );

	}

	back_release ( program );

}

void tests::early_reads_tests ( suite& into ) {

	into.add ( "chosen_references_need_no_memory", chosen_references_need_no_memory );
	into.add ( "chosen_reads_stay_behind_writes", chosen_reads_stay_behind_writes );

}
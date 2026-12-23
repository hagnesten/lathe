#include "tests/registers_tests/registers_tests.h"
#include "code/compile/back/registers/copies/copies.h"
#include "code/compile/back/registers/pieces/pieces.h"
#include "code/compile/back/registers/rounds/rounds.h"
#include "code/compile/back/select/select.h"
#include "tests/repeats_tests/repeats_tests.h"

bool tests::registers_settled ( const back_program& program, const char* name, bool brief, code::machine_function& out ) {

	code::ir_module& module = program.unit->module;
	stock::writer why;

	return code::select_function ( module, static_cast < int32_t > ( &repeats_function ( program, name ) - module.functions.data ( ) ), out, why ) && code::rounds_run ( out, brief, why );

}

int32_t tests::registers_slots_used ( code::machine_function& made, bool in_loops ) {

	code::register_state s;
	int32_t count = 0;

	s.into = &made;
	code::ranges_graph ( s );

	for ( int32_t b = 0; b < made.blocks.count ( ); b++ )
		for ( const code::machine_instruction& one : made.blocks [ b ].code )
			if ( ( code::graph_depth ( s.loops, b ) > 0 ) == in_loops )
				count += one.a.slot >= 0 || one.b.slot >= 0 ? 1 : 0;

	return count;

}

void tests::values_outside_a_loop_leave_it_alone ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		#define AROUND( name, number ) extern "C" number name ( const number* a, int count ) { \
			number v0 = a [ 0 ], v1 = a [ 1 ], v2 = a [ 2 ], v3 = a [ 3 ], v4 = a [ 4 ], v5 = a [ 5 ], v6 = a [ 6 ], v7 = a [ 7 ], v8 = a [ 8 ]; \
			number v9 = a [ 9 ], v10 = a [ 10 ], v11 = a [ 11 ], v12 = a [ 12 ], v13 = a [ 13 ], v14 = a [ 14 ], v15 = a [ 15 ], v16 = a [ 16 ], v17 = a [ 17 ]; \
			number sum = 0; \
			for ( int i = 0; i < count; i++ ) \
				sum += a [ i ] * a [ i ]; \
			return sum + v0 + v1 * 2 + v2 * 3 + v3 * 4 + v4 * 5 + v5 * 6 + v6 * 7 + v7 * 8 + v8 * 9 + v9 * 10 + v10 * 11 + v11 * 12 + v12 * 13 + v13 * 14 + v14 * 15 + v15 * 16 + v16 * 17 + v17 * 18; \
		}
		AROUND ( whole, int )
		AROUND ( real, float )
	)", program, report ) ) {

		int32_t ( *whole ) ( const int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t ) > ( back_function ( program, "whole" ) );
		float ( *real ) ( const float*, int32_t ) = reinterpret_cast < float ( * ) ( const float*, int32_t ) > ( back_function ( program, "real" ) );
		int32_t numbers [ 18 ];
		float reals [ 18 ];

		for ( int32_t i = 0; i < 18; i++ )
			reals [ i ] = static_cast < float > ( numbers [ i ] = i + 1 );

		report.same ( whole ( numbers, 18 ), 4218, "18 * 19 * 37 / 6 = 2109 from the loop and 2109 after it" );
		report.expect ( real ( reals, 18 ) == 4218.0f, "and the same in floats" );

		const char* names [ 2 ] = { "whole", "real" };

		for ( const char* name : names ) {

			code::machine_function made;

			report.expect ( registers_settled ( program, name, false, made ), name );
			report.expect ( registers_slots_used ( made, false ) > 0, "18 values and the loop's own do not fit" );
			report.same ( registers_slots_used ( made, true ), 0, "the loop reads and writes no slot" );

		}

	}

	back_release ( program );

}

void tests::results_of_a_loop_are_stored_behind_it ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" float twice ( const float* a, int count ) {
			float v0 = a [ 0 ], v1 = a [ 1 ], v2 = a [ 2 ], v3 = a [ 3 ], v4 = a [ 4 ], v5 = a [ 5 ], v6 = a [ 6 ], v7 = a [ 7 ], v8 = a [ 8 ], v9 = a [ 9 ], v10 = a [ 10 ], v11 = a [ 11 ], v12 = a [ 12 ];
			float sum = 0, total = 0;
			for ( int i = 0; i < count; i++ )
				sum += a [ i ];
			for ( int j = 0; j < count; j++ ) for ( int i = 0; i < count; i++ ) {
				float by = a [ i ];
				total += v0 * by; total += v1 * by; total += v2 * by; total += v3 * by; total += v4 * by; total += v5 * by; total += v6 * by; total += v7 * by; total += v8 * by; total += v9 * by; total += v10 * by; total += v11 * by; total += v12 * by;
			}
			return sum * 1000 + total;
		}
	)", program, report ) ) {

		float ( *twice ) ( const float*, int32_t ) = reinterpret_cast < float ( * ) ( const float*, int32_t ) > ( back_function ( program, "twice" ) );
		float reals [ 13 ];
		code::machine_function made;

		for ( int32_t i = 0; i < 13; i++ )
			reals [ i ] = static_cast < float > ( i + 1 );

		report.expect ( twice ( reals, 2 ) == 3546.0f, "1 and 2 from the first loop, and two times three times the 91 of 1 to 13 from the others" );
		report.expect ( registers_settled ( program, "twice", false, made ), "every value finds a place" );
		report.expect ( registers_slots_used ( made, false ) > 0, "the sum waits in memory" );
		report.same ( registers_slots_used ( made, true ), 0, "but no loop writes it there" );

	}

	back_release ( program );

}

void tests::crowded_loops_keep_every_value ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		template < typename number > number turning ( const number* a, int count ) {
			number v0 = a [ 0 ], v1 = a [ 1 ], v2 = a [ 2 ], v3 = a [ 3 ], v4 = a [ 4 ], v5 = a [ 5 ], v6 = a [ 6 ], v7 = a [ 7 ], v8 = a [ 8 ], v9 = a [ 9 ];
			number v10 = a [ 10 ], v11 = a [ 11 ], v12 = a [ 12 ], v13 = a [ 13 ], v14 = a [ 14 ], v15 = a [ 15 ], v16 = a [ 16 ], v17 = a [ 17 ], v18 = a [ 18 ], v19 = a [ 19 ];
			for ( int i = 0; i < count; i++ ) {
				v0 += v1; v1 += v2; v2 += v3; v3 += v4; v4 += v5; v5 += v6; v6 += v7; v7 += v8; v8 += v9; v9 += v10;
				v10 += v11; v11 += v12; v12 += v13; v13 += v14; v14 += v15; v15 += v16; v16 += v17; v17 += v18; v18 += v19; v19 += v0;
			}
			return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15 + v16 + v17 + v18 * 100 + v19 * 1000;
		}
		extern "C" int whole ( const int* a, int count ) { return turning ( a, count ); }
		extern "C" double real ( const double* a, int count ) { return turning ( a, count ); }
	)", program, report ) ) {

		int32_t ( *whole ) ( const int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t ) > ( back_function ( program, "whole" ) );
		double ( *real ) ( const double*, int32_t ) = reinterpret_cast < double ( * ) ( const double*, int32_t ) > ( back_function ( program, "real" ) );
		int32_t numbers [ 20 ];
		double reals [ 20 ];

		for ( int32_t i = 0; i < 20; i++ )
			reals [ i ] = numbers [ i ] = 1;

		report.same ( whole ( numbers, 0 ), 1118, "18 ones, 100 and 1000" );
		report.same ( whole ( numbers, 1 ), 3236, "18 twos, 200 and 3000" );
		report.same ( whole ( numbers, 2 ), 7572, "18 fours, 500 and 7000" );
		report.expect ( real ( reals, 2 ) == 7572.0, "and the same in doubles" );

	}

	back_release ( program );

}

void tests::brief_settling_leaves_no_value_behind ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		int other ( int );
		extern "C" int spread ( const int* a ) {
			int v0 = a [ 0 ], v1 = a [ 1 ], v2 = a [ 2 ], v3 = a [ 3 ], v4 = a [ 4 ], v5 = a [ 5 ], v6 = a [ 6 ], v7 = a [ 7 ], v8 = a [ 8 ], v9 = a [ 9 ], v10 = a [ 10 ], v11 = a [ 11 ];
			int sum = other ( v0 );
			return sum + v0 * v1 + v2 * v3 + v4 * v5 + v6 * v7 + v8 * v9 + v10 * v11;
		}
		int other ( int value ) { return value < 2 ? value : other ( value - 1 ) + other ( value - 2 ); }
	)", program, report ) ) {

		int32_t ( *spread ) ( const int32_t* ) = reinterpret_cast < int32_t ( * ) ( const int32_t* ) > ( back_function ( program, "spread" ) );
		const int32_t numbers [ 12 ] = { 10, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
		code::machine_function made;
		int32_t left = 0;

		report.same ( spread ( numbers ), 55 + 20 + 12 + 30 + 56 + 90 + 132, "the tenth of the row 1, 1, 2, 3, 5 and six products" );
		report.expect ( registers_settled ( program, "spread", true, made ), "twelve values around a call" );

		for ( const code::machine_block& block : made.blocks )
			for ( const code::machine_instruction& one : block.code )
				left += code::machine_is_virtual ( one.a.reg ) || code::machine_is_virtual ( one.b.reg ) || code::machine_is_virtual ( one.a.index ) || code::machine_is_virtual ( one.b.index ) ? 1 : 0;

		report.same ( left, 0, "every value has a register" );
		report.expect ( registers_slots_used ( made, false ) > 0, "and some waited in a slot" );

	}

	back_release ( program );

}

void tests::copies_give_way_to_their_source ( check& report ) {

	code::machine_function made;
	const int32_t source = code::machine_new_register ( made, MACHINE_GENERAL );
	const int32_t sum = code::machine_new_register ( made, MACHINE_GENERAL );
	const int32_t early = code::machine_new_register ( made, MACHINE_GENERAL );
	const int32_t late = code::machine_new_register ( made, MACHINE_GENERAL );

	auto add = [ & ] ( code::machine_op op, int32_t to, int32_t from ) { code::machine_add ( made, 0, op, 4, code::machine_register ( to, 4 ), code::machine_register ( from, 4 ) ); };

	made.blocks.emplace ( );
	add ( code::machine_op::COPY, early, source );
	add ( code::machine_op::COPY, late, source );
	add ( code::machine_op::ADD, sum, early );
	add ( code::machine_op::ADD, source, sum );
	add ( code::machine_op::ADD, sum, late );
	code::copies_run ( made );

	const stock::list < code::machine_instruction >& code = made.blocks [ 0 ].code;

	if ( !report.same ( code.count ( ), 4, "one of the two copies is gone" ) )
		return;

	report.expect ( code [ 0 ].op == code::machine_op::COPY && code [ 0 ].a.reg == late, "the one read after its source changed is kept" );
	report.same ( code [ 1 ].b.reg, source, "the other one's reader reads the source" );
	report.same ( code [ 3 ].b.reg, late, "and the late reader still reads the copy" );

}

void tests::addresses_made_again_in_a_loop_have_a_register ( check& report ) {

	code::machine_function made;
	code::register_state s;
	stock::list < int32_t > written;
	const int32_t address = code::machine_new_register ( made, MACHINE_GENERAL );
	const int32_t sum = code::machine_new_register ( made, MACHINE_GENERAL );

	auto place = [ & ] ( int32_t block ) { code::machine_add ( made, block, code::machine_op::LEA, 8, code::machine_register ( address, 8 ), code::machine_slot_memory ( 0, 16, 8 ) ); };
	auto add = [ & ] ( int32_t block ) { code::machine_add ( made, block, code::machine_op::ADD, 8, code::machine_register ( sum, 8 ), code::machine_register ( address, 8 ) ); };
	auto jump = [ & ] ( int32_t block, code::machine_op op, int32_t to ) { code::machine_add ( made, block, op, 8, code::machine_operand ( ), code::machine_operand ( ) ).target = to; };

	made.slots.emplace ( ).size = 32;
	made.blocks.resize ( 4 );
	code::machine_add ( made, 0, code::machine_op::MOV, 8, code::machine_register ( sum, 8 ), code::machine_immediate ( 0, 8 ) );
	place ( 0 );
	add ( 0 );
	jump ( 0, code::machine_op::JMP, 1 );
	place ( 1 );
	jump ( 1, code::machine_op::JMP, 2 );
	add ( 2 );
	jump ( 2, code::machine_op::JCC, 1 );
	jump ( 2, code::machine_op::JMP, 3 );
	code::machine_add ( made, 3, code::machine_op::RET, 8, code::machine_operand ( ), code::machine_operand ( ) );

	s.into = &made;
	s.traits.resize ( made.classes.count ( ) );
	code::ranges_graph ( s );
	code::ranges_crossing ( s );
	s.failed.push ( address - MACHINE_FIRST_VIRTUAL );
	code::pieces_run ( s, false );

	for ( const code::machine_block& block : made.blocks )
		for ( const code::machine_instruction& one : block.code )
			if ( one.op == code::machine_op::LEA )
				written.push ( one.a.reg );

	for ( const code::machine_block& block : made.blocks )
		for ( const code::machine_instruction& one : block.code )
			if ( one.op == code::machine_op::ADD )
				report.expect ( written.has ( one.b.reg ), "an address that is added was worked out" );

	report.same ( written.count ( ), 2, "once before the loop for each of the two uses" );

}

void tests::registers_tests ( suite& into ) {

	into.add ( "values_outside_a_loop_leave_it_alone", values_outside_a_loop_leave_it_alone );
	into.add ( "results_of_a_loop_are_stored_behind_it", results_of_a_loop_are_stored_behind_it );
	into.add ( "crowded_loops_keep_every_value", crowded_loops_keep_every_value );
	into.add ( "brief_settling_leaves_no_value_behind", brief_settling_leaves_no_value_behind );
	into.add ( "copies_give_way_to_their_source", copies_give_way_to_their_source );
	into.add ( "addresses_made_again_in_a_loop_have_a_register", addresses_made_again_in_a_loop_have_a_register );

}
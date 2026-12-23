#include "tests/pairing_tests/pairing_tests.h"
#include "tests/repeats_tests/repeats_tests.h"
#include "code/compile/middle/pairing/pairing.h"

int32_t tests::pairing_count ( const back_program& program, const char* name, int32_t form ) {

	code::ir_function paired = repeats_function ( program, name );
	int32_t count = 0;

	code::pairing_run ( paired );

	for ( const code::ir_block& block : paired.blocks )
		for ( int32_t at : block.code )
			count += paired.values [ at ].op == code::ir_op::LANES && ( paired.values [ at ].number & IR_LANES_OPCODE ) == form ? 1 : 0;

	return count;

}

void tests::neighbors_are_worked_out_together ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct vector { float x, y, z; };
		extern "C" void moved ( vector* a, const vector* b, float by ) { vector c { b->x * by, b->y * by, b->z * by }; a->x += c.x; a->y += c.y; a->z += c.z; }
		extern "C" void summed ( vector* a, const vector* b, int count ) {
			vector sum = *a;
			for ( int i = 0; i < count; i++ ) { sum.x = sum.x - b [ i ].x / 2; sum.y = sum.y - b [ i ].y / 4; sum.z = sum.z - b [ i ].z; }
			*a = sum;
		}
		extern "C" float shown ( vector* a, const vector* b ) { float x = a->x * b->x; float y = a->y * b->y; a->x = x; a->y = y; return x * 100 + y; }
		extern "C" void turned ( vector* a ) { a->x = __builtin_sqrtf ( -a->x ); a->y = __builtin_sqrtf ( -a->y ); }
	)", program, report ) ) {

		void ( *moved ) ( float*, const float*, float ) = reinterpret_cast < void ( * ) ( float*, const float*, float ) > ( back_function ( program, "moved" ) );
		void ( *summed ) ( float*, const float*, int32_t ) = reinterpret_cast < void ( * ) ( float*, const float*, int32_t ) > ( back_function ( program, "summed" ) );
		float ( *shown ) ( float*, const float* ) = reinterpret_cast < float ( * ) ( float*, const float* ) > ( back_function ( program, "shown" ) );
		void ( *turned ) ( float* ) = reinterpret_cast < void ( * ) ( float* ) > ( back_function ( program, "turned" ) );
		float one [ 4 ] = { 1, 2, 3, 77 };
		const float two [ 6 ] = { 4, 8, 6, 2, 4, 9 };

		moved ( one, two, 0.5f );
		report.expect ( one [ 0 ] == 3 && one [ 1 ] == 6 && one [ 2 ] == 6 && one [ 3 ] == 77, "1 + 2, 2 + 4, 3 + 3, and nothing after them" );
		summed ( one, two, 2 );
		report.expect ( one [ 0 ] == 0 && one [ 1 ] == 3 && one [ 2 ] == -9 && one [ 3 ] == 77, "3 - 2 - 1, 6 - 2 - 1, 6 - 6 - 9" );
		one [ 0 ] = 3;
		report.expect ( shown ( one, two ) == 1224 && one [ 0 ] == 12 && one [ 1 ] == 24, "12 and 24 are stored and read again" );
		one [ 0 ] = -9;
		one [ 1 ] = -16;
		turned ( one );
		report.expect ( one [ 0 ] == 3 && one [ 1 ] == 4, "the roots of 9 and 16" );
		report.same ( pairing_count ( program, "moved", 0x58 ), 1, "x and y are added at once" );
		report.same ( pairing_count ( program, "moved", 0x59 ), 1, "after one multiplication" );
		report.same ( pairing_count ( program, "summed", 0x5C ), 1, "a loop carries both in one register" );
		report.same ( pairing_count ( program, "turned", 0x51 ), 1, "two roots are taken at once" );

	}

	back_release ( program );

}

void tests::neighbors_keep_their_order ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" void crossed ( float* a, float* b ) { a [ 0 ] = b [ 0 ] * 2 + 1; a [ 1 ] = b [ 1 ] * 2 + 1; }
		extern "C" void chained ( float* a ) { a [ 0 ] = a [ 0 ] * 2 + 1; a [ 1 ] = a [ 0 ] * 2 + 1; }
		extern "C" void unlike ( float* a ) { a [ 0 ] = a [ 0 ] + a [ 1 ]; a [ 1 ] = a [ 2 ] - a [ 3 ]; }
		extern "C" void swapped ( float* a ) { float x = a [ 1 ] * 2, y = a [ 0 ] * 2; a [ 0 ] = x; a [ 1 ] = y; }
		extern "C" void watched ( volatile float* a ) { a [ 0 ] = a [ 0 ] * 2; a [ 1 ] = a [ 1 ] * 2; }
	)", program, report ) ) {

		using two_places = void ( * ) ( float*, float* );
		using one_place = void ( * ) ( float* );

		float values [ 4 ] = { 1, 2, 3, 4 };

		reinterpret_cast < two_places > ( back_function ( program, "crossed" ) ) ( values + 1, values );
		report.expect ( values [ 1 ] == 3 && values [ 2 ] == 7, "the second read sees the first write: 1 * 2 + 1, then 3 * 2 + 1" );
		reinterpret_cast < one_place > ( back_function ( program, "chained" ) ) ( values );
		report.expect ( values [ 0 ] == 3 && values [ 1 ] == 7, "3, then 3 * 2 + 1" );
		reinterpret_cast < one_place > ( back_function ( program, "unlike" ) ) ( values );
		report.expect ( values [ 0 ] == 10 && values [ 1 ] == 3, "3 + 7 and 7 - 4" );
		reinterpret_cast < one_place > ( back_function ( program, "swapped" ) ) ( values );
		report.expect ( values [ 0 ] == 6 && values [ 1 ] == 20, "twice the other one" );

		const char* names [ ] = { "crossed", "chained", "watched" };

		for ( const char* name : names )
			report.same ( pairing_count ( program, name, 0x59 ), 0, name );

	}

	back_release ( program );

}

void tests::halves_are_taken_out_where_they_are_used ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" float carried ( float* a, const float* by, int count ) {
			float x = a [ 0 ], y = a [ 1 ], sum = 0;
			for ( int i = 0; i < count; i++ ) {
				if ( by [ i ] >= 0 )
					sum += x * 10 + y;
				x = ( x + by [ i ] ) * 2;
				y = ( y + by [ i ] ) * 2;
			}
			a [ 0 ] = x;
			a [ 1 ] = y;
			return sum;
		}
	)", program, report ) ) {

		float ( *carried ) ( float*, const float*, int32_t ) = reinterpret_cast < float ( * ) ( float*, const float*, int32_t ) > ( back_function ( program, "carried" ) );
		float values [ 2 ] = { 1, 2 };
		const float by [ 3 ] = { 1, 3, -1 };

		report.expect ( carried ( values, by, 3 ) == 58.0f && values [ 0 ] == 26 && values [ 1 ] == 34, "12 + 46, and 1, 4, 14, 26 beside 2, 6, 18, 34" );

		code::ir_function paired = repeats_function ( program, "carried" );
		int32_t taken = 0;

		code::pairing_run ( paired );

		for ( const code::ir_block& block : paired.blocks ) {

			bool joins = !block.code.empty ( ) && paired.values [ block.code [ 0 ] ].op == code::ir_op::PHI;

			for ( int32_t at : block.code ) {

				const code::ir_instruction& one = paired.values [ at ];

				if ( one.op != code::ir_op::LANES || one.number != ( PAIRING_SECOND | static_cast < int64_t > ( PAIRING_SECOND_LANES ) << IR_LANES_BYTE_AT ) )
					continue;

				report.expect ( !joins, "not where the loop starts" );
				taken++;

			}

		}

		report.same ( taken, 1, "but where the sum reads it" );

	}

	back_release ( program );

}

void tests::pairing_tests ( suite& into ) {

	into.add ( "neighbors_are_worked_out_together", neighbors_are_worked_out_together );
	into.add ( "neighbors_keep_their_order", neighbors_keep_their_order );
	into.add ( "halves_are_taken_out_where_they_are_used", halves_are_taken_out_where_they_are_used );

}
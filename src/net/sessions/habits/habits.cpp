#include "net/sessions/habits/habits.h"
#include "stock/math/scalar/scalar.h"

void net::habits_read ( habits& of, const lathe::input& given, uint32_t whole, int64_t start, int64_t length, stock::list < odd_timing >& out ) {

	for ( uint32_t e = 0; e < given.event_count; e++ ) {

		const lathe::input_event& one = given.events [ e ];
		int64_t time = input::pressing_time ( one, start, length );

		habits_move ( of, one.move, time, out );

		if ( one.action >= PRESSING_BITS || ( whole >> one.action & 1u ) != 0 )
			continue;

		int64_t& pressed = of.pressed [ one.action ];

		if ( pressed > 0 && one.fraction > 0.0f )
			habits_add ( one.down != 0 ? of.presses [ one.action ] : of.holds [ one.action ], time - pressed, HABITS_LONGEST, one.down != 0 ? lathe::ODD_PRESSES : lathe::ODD_HOLDS, one.action, out );

		if ( one.down != 0 )
			pressed = one.fraction > 0.0f ? time : 0;

	}

}

void net::habits_move ( habits& of, lathe::vector2 move, int64_t time, stock::list < odd_timing >& out ) {

	const float along [ HABITS_AXES ] = { move.x, move.y };

	for ( int32_t a = 0; a < HABITS_AXES; a++ ) {

		if ( along [ a ] == 0.0f ) {

			of.stopped [ a ] = of.stopped [ a ] > 0 ? of.stopped [ a ] : time;

			continue;

		}

		if ( along [ a ] * of.side [ a ] < 0.0f && of.stopped [ a ] > 0 )
			habits_add ( of.swaps [ a ], time - of.stopped [ a ], HABITS_SWAP_LONGEST, lathe::ODD_SWAPS, static_cast < uint32_t > ( a ), out );

		of.side [ a ] = along [ a ];
		of.stopped [ a ] = 0;

	}

}

void net::habits_add ( habit& of, int64_t length, int64_t longest, uint32_t kind, uint32_t action, stock::list < odd_timing >& out ) {

	if ( length > longest ) {

		of.count = 0;

		return;

	}

	of.lengths [ of.next ] = length;
	of.next = ( of.next + 1 ) % HABITS_IN_A_ROW;
	of.count++;

	if ( of.count < HABITS_IN_A_ROW )
		return;

	int64_t least = of.lengths [ 0 ];
	int64_t most = of.lengths [ 0 ];
	int64_t sum = 0;

	for ( int64_t one : of.lengths ) {

		least = stock::min ( least, one );
		most = stock::max ( most, one );
		sum += one;

	}

	if ( most - least >= HABITS_SPREAD )
		return;

	odd_timing made;

	made.kind = kind;
	made.action = action;
	made.length = sum / HABITS_IN_A_ROW;
	made.spread = most - least;
	out.push ( made );
	of.count = 0;

}

void net::habits_forget ( habits& of ) {

	for ( int64_t& one : of.pressed )
		one = 0;

	for ( int32_t a = 0; a < HABITS_AXES; a++ ) {

		of.side [ a ] = 0.0f;
		of.stopped [ a ] = 0;

	}

}

void net::habits_say ( const odd_timing& one, stock::writer& out ) {

	out.add ( "player " ).number ( one.slot + 1 ).add ( " at tick " ).number ( one.tick ).add ( ": " ).number ( HABITS_IN_A_ROW );

	if ( one.kind == lathe::ODD_SWAPS )
		out.add ( one.action == 0 ? " swaps between left and right, each after " : " swaps between forward and back, each after " );
	else
		out.add ( one.kind == lathe::ODD_PRESSES ? " presses of button " : " holds of button " ).number ( one.action ).add ( one.kind == lathe::ODD_PRESSES ? ", one every " : ", each for " );

	out.fixed ( static_cast < double > ( one.length ) / 1.0e6, 1 ).add ( " ms to within " ).fixed ( static_cast < double > ( one.spread ) / 1.0e6, 2 ).add ( " ms" );

}
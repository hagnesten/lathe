#include "input/pressing/pressing.h"

input::press_watch::press_watch ( ) {

	for ( int64_t& one : taken )
		one = PRESSING_NEVER;

}

void input::pressing_refuse ( const press_rules& rules, press_watch& watch, int64_t start, int64_t length, lathe::input& of ) {

	uint32_t taking [ LATHE_INPUT_EVENTS ] = { };
	uint32_t count = 0;

	watch.refused &= of.start_buttons;
	of.start_buttons &= ~watch.refused;
	of.pressed = 0;

	for ( uint32_t e = 0; e < of.event_count; e++ ) {

		const lathe::input_event& one = of.events [ e ];
		uint32_t bit = one.action < PRESSING_BITS ? 1u << one.action : 0;
		int64_t time = pressing_time ( one, start, length );

		taking [ e ] = 1;

		if ( bit == 0 )
			continue;

		if ( one.down == 0 ) {

			taking [ e ] = ( watch.refused & bit ) == 0;
			watch.refused &= ~bit;

		} else if ( pressing_taken ( rules, watch, of, e, time ) ) {

			watch.taken [ one.action ] = time;
			watch.refused &= ~bit;
			of.pressed |= bit;

		} else {

			taking [ e ] = 0;
			watch.refused |= bit;
			watch.left_out++;

		}

	}

	lathe::vector2 move = of.start_move;
	lathe::vector2 aim = of.start_aim;

	for ( uint32_t e = 0; e < of.event_count; e++ ) {

		lathe::input_event one = of.events [ e ];
		bool moved = one.move.x != move.x || one.move.y != move.y || one.aim.x != aim.x || one.aim.y != aim.y;

		if ( taking [ e ] == 0 && !moved )
			continue;

		if ( taking [ e ] == 0 ) {

			one.action = LATHE_INPUT_NO_ACTION;
			one.down = 0;

		}

		move = one.move;
		aim = one.aim;
		of.events [ count++ ] = one;

	}

	of.event_count = count;
	of.buttons &= ~watch.refused;

}

bool input::pressing_taken ( const press_rules& rules, const press_watch& watch, const lathe::input& of, uint32_t at, int64_t time ) {

	const lathe::input_event& one = of.events [ at ];

	if ( time - watch.taken [ one.action ] < rules.wait [ one.action ] * 1000000ll )
		return false;

	if ( ( rules.alone >> one.action & 1u ) == 0 || one.fraction == 0.0f )
		return true;

	for ( uint32_t e = 0; e < of.event_count; e++ ) {

		const lathe::input_event& other = of.events [ e ];

		if ( other.action != one.action && other.down != 0 && other.fraction == one.fraction && other.action < PRESSING_BITS && ( rules.alone >> other.action & 1u ) != 0 )
			return false;

	}

	return true;

}

int64_t input::pressing_time ( const lathe::input_event& one, int64_t start, int64_t length ) {

	return start + static_cast < int64_t > ( static_cast < double > ( one.fraction ) * static_cast < double > ( length ) );

}
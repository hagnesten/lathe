#include "net/prediction/carrying/carrying.h"
#include "input/moments/moments.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool net::carrying_first ( carried_presses& of, int64_t serial ) {

	if ( serial < 0 || serial <= of.newest - CARRYING_REMEMBERED )
		return false;

	if ( serial >= of.newest + CARRYING_REMEMBERED )
		stock::bytes_zero ( of.taken, sizeof ( of.taken ) );
	else
		for ( int64_t one = of.newest + 1; one <= serial; one++ )
			of.taken [ one / 64 % CARRYING_WORDS ] &= ~( 1ull << one % 64 );

	of.newest = stock::max ( of.newest, serial );

	uint64_t& word = of.taken [ serial / 64 % CARRYING_WORDS ];
	uint64_t bit = 1ull << serial % 64;
	bool first = ( word & bit ) == 0;

	word |= bit;

	return first;

}

void net::carrying_add ( carried_presses& of, const lathe::input& late, int64_t serial, double view ) {

	for ( uint32_t e = 0; e < late.event_count && of.waiting.count ( ) < CARRYING_MOST; e++ )
		if ( late.events [ e ].action < LATHE_INPUT_NO_ACTION )
			of.waiting.push ( { late.events [ e ], serial, view + static_cast < double > ( late.events [ e ].fraction ) } );

}

bool net::carrying_give ( carried_presses& of, bool stamped, int64_t serial, lathe::input& into ) {

	of.seen.clear ( );

	if ( serial > of.kept_from )
		of.kept = 0;

	stock::list < lathe::input_event > events;
	uint32_t before = into.start_buttons | of.kept;
	uint32_t held = before;
	uint32_t moved = 0;
	int32_t room = LATHE_INPUT_EVENTS - static_cast < int32_t > ( into.event_count );

	while ( !of.waiting.empty ( ) && events.count ( ) + 2 <= room ) {

		carried_change next = of.waiting [ 0 ];
		lathe::input_event& one = next.event;
		uint32_t bit = 1u << one.action;

		if ( ( moved & bit ) == 0 )
			before = one.down != 0 ? before & ~bit : before | bit;

		moved |= bit;
		held &= ~bit;
		of.kept &= ~bit;

		if ( one.down != 0 ) {

			held |= bit;
			into.pressed |= bit;

			if ( serial < next.serial ) {

				of.kept |= bit;
				of.kept_from = stock::max ( of.kept_from, next.serial );

			}

		}

		one.fraction = static_cast < float > ( events.count ( ) ) / CARRYING_PARTS;
		one.move = into.start_move;
		events.push ( one );
		of.seen.push ( next.seen );
		of.waiting.remove ( 0 );

	}

	float first = static_cast < float > ( events.count ( ) ) / CARRYING_PARTS;

	if ( serial < 0 && !events.empty ( ) )
		into.aim = events.back ( ).aim;
	else if ( !events.empty ( ) && ( events.back ( ).aim.x != into.start_aim.x || events.back ( ).aim.y != into.start_aim.y ) ) {

		lathe::input_event back;

		back.action = LATHE_INPUT_NO_ACTION;
		back.move = into.start_move;
		back.aim = into.start_aim;
		back.fraction = first;
		events.push ( back );

	}

	for ( uint32_t e = 0; e < into.event_count; e++ ) {

		lathe::input_event one = into.events [ e ];

		one.fraction = stock::max ( one.fraction, first );

		if ( one.action < LATHE_INPUT_NO_ACTION && one.down == 0 )
			of.kept &= ~( 1u << one.action );

		if ( moved != 0 )
			events.push ( one );

	}

	into.start_buttons = before;
	into.buttons = ( serial < 0 ? held : into.buttons ) | of.kept;

	if ( moved == 0 )
		return false;

	for ( int32_t e = 0; e < events.count ( ); e++ )
		into.events [ e ] = events [ e ];

	into.event_count = static_cast < uint32_t > ( events.count ( ) );

	if ( !stamped )
		input::moments_flatten ( into );

	return true;

}

double net::carrying_seen ( const carried_presses& of, double part, double view ) {

	int64_t at = static_cast < int64_t > ( part * CARRYING_PARTS );

	return at < of.seen.count ( ) ? of.seen [ static_cast < int32_t > ( at ) ] : view + part;

}

bool net::carrying_changes ( const lathe::input& given ) {

	for ( uint32_t e = 0; e < given.event_count; e++ )
		if ( given.events [ e ].action < LATHE_INPUT_NO_ACTION )
			return true;

	return false;

}
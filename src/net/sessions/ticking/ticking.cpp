#include "net/sessions/ticking/ticking.h"
#include "world/resources/resources.h"
#include "world/events/events.h"
#include "world/cells/cells.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

double net::ticking_step ( const world::world& in ) {

	const uint8_t* cell = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = 0.0;

	if ( cell )
		stock::bytes_copy ( &step, cell, 8 );

	return step > 0.0 ? step : 0.0;

}

int32_t net::ticking_behind ( double interval ) {

	return stock::max ( TICKING_BEHIND_LEAST, static_cast < int32_t > ( TICKING_BEHIND_SECONDS / interval ) );

}

void net::ticking_input ( world::world& in, const lathe::input& given ) {

	if ( uint8_t* cell = in.types.input >= 0 ? world::resource_add ( in, in.types.input ) : nullptr )
		stock::bytes_copy ( cell, &given, sizeof ( lathe::input ) );

}

void net::ticking_flow ( world::world& in, const lathe::flow& told ) {

	lathe::flow now;

	world::cells_resource ( in, in.types.flow, now );

	if ( stock::bytes_equal ( &now, &told, sizeof ( lathe::flow ) ) )
		return;

	if ( uint8_t* cell = world::resource_add ( in, in.types.flow ) )
		stock::bytes_copy ( cell, &told, sizeof ( lathe::flow ) );

}

bool net::ticking_run ( world::world& in, world::schedule& plan, jobs::pool* on, int64_t number, const net_catalog* catalog, const lathe::flow* told, stock::list < peer_command >* asked ) {

	uint8_t* cell = in.types.tick >= 0 ? world::resource_add ( in, in.types.tick ) : nullptr;

	if ( cell )
		stock::bytes_copy ( cell + 8, &number, 8 );

	stock::list < int32_t > carried;
	stock::list < stock::list < uint8_t > > held;

	if ( in.types.net_peer >= 0 )
		carried.push ( in.types.net_peer );

	if ( in.types.net_away >= 0 )
		carried.push ( in.types.net_away );

	if ( in.types.net_odd >= 0 )
		carried.push ( in.types.net_odd );

	if ( in.types.guess_answer >= 0 )
		carried.push ( in.types.guess_answer );

	for ( int32_t e = 0; catalog && e < catalog->events.count ( ); e++ )
		carried.push ( catalog->events [ e ].type );

	for ( int32_t type : carried ) {

		world::event_queue* queue = world::events_queue ( in, type );

		held.push ( queue ? stock::move ( queue->next ) : stock::list < uint8_t > ( ) );

		if ( queue )
			queue->next.clear ( );

	}

	if ( told )
		ticking_flow ( in, *told );

	const world::phase phases [ 4 ] = { world::phase::INPUT, world::phase::BEFORE_TICK, world::phase::TICK, world::phase::AFTER_TICK };

	for ( world::phase one : phases ) {

		if ( one == world::phase::TICK )
			ticking_deliver ( in, carried, held );

		bool ran = world::schedule_run_phase ( plan, in, one, on );

		if ( told && ( one == world::phase::INPUT || one == world::phase::AFTER_TICK ) )
			ticking_flow ( in, *told );

		if ( asked )
			frames_asked ( in, *catalog, false, *asked );

		if ( !ran )
			return false;

	}

	return true;

}

void net::ticking_deliver ( world::world& in, const stock::list < int32_t >& carried, const stock::list < stock::list < uint8_t > >& held ) {

	for ( int32_t i = 0; i < carried.count ( ); i++ ) {

		world::event_queue* queue = held [ i ].empty ( ) ? nullptr : world::events_queue ( in, carried [ i ] );

		if ( queue )
			queue->next.add ( held [ i ].data ( ), held [ i ].count ( ) );

	}

}

void net::ticking_network ( world::world& in, const network_facts& facts ) {

	uint8_t* cell = in.types.network >= 0 ? world::resource_add ( in, in.types.network ) : nullptr;

	if ( !cell )
		return;

	stock::bytes_copy ( cell, &facts.slot, 4 );
	stock::bytes_copy ( cell + 4, &facts.role, 4 );
	stock::bytes_copy ( cell + 8, &facts.server_tick, 8 );
	stock::bytes_copy ( cell + 16, &facts.rtt, 4 );
	stock::bytes_copy ( cell + 20, &facts.delay, 4 );
	stock::bytes_copy ( cell + 24, &facts.clients, 4 );
	stock::bytes_copy ( cell + 28, &facts.corrections, 4 );
	stock::bytes_copy ( cell + 32, &facts.guesses, 4 );
	stock::bytes_copy ( cell + 36, &facts.wrong_guesses, 4 );
	cell [ 40 ] = facts.joining ? 1 : 0;
	cell [ 41 ] = facts.watching ? 1 : 0;
	stock::bytes_copy ( cell + 44, &facts.ended, 4 );
	stock::bytes_copy ( cell + 48, &facts.level_files, 8 );
	stock::bytes_copy ( cell + 56, &facts.level_bytes, 8 );
	stock::bytes_copy ( cell + 64, &facts.level_got, 8 );
	stock::bytes_copy ( cell + 72, &facts.lobby, 4 );
	stock::bytes_copy ( cell + 76, &facts.waiting, 4 );

}

void net::ticking_tell ( world::world& in, int32_t type, int32_t slot, bool value ) {

	if ( type < 0 )
		return;

	uint32_t facts [ 2 ] = { static_cast < uint32_t > ( slot ), value ? 1u : 0u };

	world::events_post ( in, type, facts, 8 );

}

void net::ticking_odd ( world::world& in, const odd_timing& found ) {

	if ( in.types.net_odd < 0 )
		return;

	lathe::net_odd made;

	made.slot = found.slot;
	made.kind = found.kind;
	made.action = found.action;
	made.milliseconds = static_cast < float > ( static_cast < double > ( found.length ) / 1.0e6 );
	made.spread = static_cast < float > ( static_cast < double > ( found.spread ) / 1.0e6 );
	world::events_post ( in, in.types.net_odd, &made, sizeof ( made ) );

}
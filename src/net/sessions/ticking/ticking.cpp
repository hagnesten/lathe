#include "net/sessions/ticking/ticking.h"
#include "world/resources/resources.h"
#include "world/events/events.h"
#include "stock/memory/bytes/bytes.h"

double net::ticking_step ( const world::world& in ) {

	const uint8_t* cell = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = 0.0;

	if ( cell )
		stock::bytes_copy ( &step, cell, 8 );

	return step > 0.0 ? step : 0.0;

}

bool net::ticking_run ( world::world& in, world::schedule& plan, jobs::pool* on, int64_t number ) {

	uint8_t* cell = in.types.tick >= 0 ? world::resource_add ( in, in.types.tick ) : nullptr;

	if ( cell )
		stock::bytes_copy ( cell + 8, &number, 8 );

	return world::schedule_run_phase ( plan, in, world::phase::INPUT, on ) && world::schedule_tick ( plan, in, on );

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

}

void net::ticking_peer ( world::world& in, int32_t slot, bool joined ) {

	if ( in.types.net_peer < 0 )
		return;

	uint32_t facts [ 2 ] = { static_cast < uint32_t > ( slot ), joined ? 1u : 0u };

	world::events_post ( in, in.types.net_peer, facts, 8 );

}
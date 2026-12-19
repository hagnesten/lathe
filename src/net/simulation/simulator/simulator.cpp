#include "net/simulation/simulator/simulator.h"

void net::sim_start ( simulator& of, const sim_settings& settings ) {

	of = simulator ( );
	of.settings = settings;
	of.on = true;
	of.random = stock::random_seeded ( settings.seed, 0x6E6574u );

}

void net::sim_stop ( simulator& of ) {

	of.on = false;
	of.held.clear ( );

}

bool net::sim_is_quiet ( const sim_settings& settings ) {

	return settings.delay == 0 && settings.jitter == 0 && settings.loss <= 0.0f && settings.duplicate <= 0.0f && settings.reorder <= 0.0f && settings.rate <= 0;

}

void net::sim_send ( simulator& of, int64_t now, const os::net_address& to, const uint8_t* bytes, int32_t size ) {

	of.counts.sent++;

	float lose = stock::random_unit ( of.random );
	float twin = stock::random_unit ( of.random );
	float shuffle = stock::random_unit ( of.random );
	float wobble = stock::random_unit ( of.random );
	float wobble_twin = stock::random_unit ( of.random );
	float late = stock::random_unit ( of.random );

	if ( lose < of.settings.loss ) {

		of.counts.lost++;

		return;

	}

	int64_t base = now;

	if ( of.settings.rate > 0 ) {

		int64_t start = of.link_free > now ? of.link_free : now;

		if ( start - now > of.settings.queue_most ) {

			of.counts.capped++;

			return;

		}

		of.link_free = start + static_cast < int64_t > ( size + 28 ) * 1000000000ll / of.settings.rate;
		base = of.link_free;

	}

	int64_t due = base + of.settings.delay + static_cast < int64_t > ( ( static_cast < double > ( wobble ) * 2.0 - 1.0 ) * static_cast < double > ( of.settings.jitter ) );

	if ( shuffle < of.settings.reorder ) {

		due += of.settings.jitter + static_cast < int64_t > ( static_cast < double > ( late ) * static_cast < double > ( of.settings.delay + 20000000ll ) );
		of.counts.reordered++;

	}

	sim_hold ( of, due < now ? now : due, to, bytes, size );

	if ( twin < of.settings.duplicate ) {

		int64_t again = base + of.settings.delay + static_cast < int64_t > ( ( static_cast < double > ( wobble_twin ) * 2.0 - 1.0 ) * static_cast < double > ( of.settings.jitter ) );

		sim_hold ( of, again < now ? now : again, to, bytes, size );
		of.counts.duplicated++;

	}

}

void net::sim_hold ( simulator& of, int64_t due, const os::net_address& to, const uint8_t* bytes, int32_t size ) {

	sim_held made;

	made.due = due;
	made.order = of.next_order++;
	made.to = to;
	made.bytes.add ( bytes, size );

	int32_t at = of.held.count ( );

	while ( at > 0 && of.held [ at - 1 ].due > due )
		at--;

	of.held.insert ( at, stock::move ( made ) );

}

int32_t net::sim_flush ( simulator& of, int64_t now, net_wire& out ) {

	int32_t ready = 0;

	while ( ready < of.held.count ( ) && of.held [ ready ].due <= now )
		ready++;

	if ( ready == 0 )
		return 0;

	for ( int32_t i = 0; i < ready; i++ ) {

		wire_send ( out, of.held [ i ].to, of.held [ i ].bytes.data ( ), of.held [ i ].bytes.count ( ) );
		of.counts.delivered++;

	}

	stock::list < sim_held > rest;

	rest.reserve ( of.held.count ( ) - ready );

	for ( int32_t i = ready; i < of.held.count ( ); i++ )
		rest.push ( stock::move ( of.held [ i ] ) );

	of.held = stock::move ( rest );

	return ready;

}

int64_t net::sim_next_due ( const simulator& of ) {

	return of.held.empty ( ) ? -1 : of.held [ 0 ].due;

}
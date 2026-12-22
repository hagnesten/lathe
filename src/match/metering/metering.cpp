#include "match/metering/metering.h"
#include "stock/math/scalar/scalar.h"

void match::metering_frame ( meter& of, const net::client_side& session, int64_t now ) {

	const net::link* server = net::endpoint_link ( session.link, 0 );

	if ( !server || !session.welcomed )
		return;

	if ( of.previous > 0 ) {

		of.frames++;
		of.longest = stock::max ( of.longest, now - of.previous );

	} else {

		of.began = now;
		of.longest = 0;
		of.frames = 0;
		of.numbered = server->newest_number;
		of.counted = server->counters;

	}

	of.previous = now;

	if ( now - of.began < METERING_WINDOW )
		return;

	const net::link_counters& counted = server->counters;
	double due = static_cast < double > ( server->newest_number - of.numbered );
	double came = static_cast < double > ( counted.received_packets - of.counted.received_packets );
	double sent = static_cast < double > ( counted.sent_packets - of.counted.sent_packets );
	double lost = static_cast < double > ( counted.lost - of.counted.lost );

	of.facts.frames = of.frames * 1.0e9 / static_cast < double > ( now - of.began );
	of.facts.longest = static_cast < double > ( of.longest ) / 1.0e9;
	of.facts.load = session.replicas.server_load;
	of.facts.silent = static_cast < double > ( now - server->last_received ) / 1.0e9;
	of.facts.lost = stock::max ( due > 0.0 ? stock::max ( 1.0 - came / due, 0.0 ) : 0.0, sent > 0.0 ? stock::min ( lost / sent, 1.0 ) : 0.0 );
	of.facts.uneven = stock::max ( net::arrivals_cover ( session.arriving ) - session.snapshot_every, 0 ) * net::client_side_interval ( session );
	of.facts.trip = static_cast < double > ( net::rtt_value ( server->rtt ) ) / 1.0e9;
	of.facts.behind = session.behind * net::client_side_interval ( session );
	of.known = true;
	of.began = now;
	of.longest = 0;
	of.frames = 0;
	of.numbered = server->newest_number;
	of.counted = counted;

}

match::meter_cause match::metering_cause ( const meter_facts& facts ) {

	if ( facts.frames < METERING_FRAMES_LEAST || facts.longest > METERING_STOP )
		return meter_cause::COMPUTER;

	if ( facts.load > METERING_LOAD_MOST )
		return meter_cause::SERVER;

	if ( facts.silent > METERING_SILENT || facts.lost > METERING_LOST_MOST || facts.uneven > METERING_UNEVEN_MOST || facts.trip > METERING_TRIP_MOST )
		return meter_cause::CONNECTION;

	return meter_cause::NONE;

}

void match::metering_say ( const meter_facts& facts, stock::writer& out ) {

	switch ( metering_cause ( facts ) ) {

		case meter_cause::NONE:

			out.add ( "Good" );

			break;

		case meter_cause::COMPUTER:

			if ( facts.longest > METERING_STOP )
				out.add ( "This computer stopped for " ).number ( static_cast < int64_t > ( facts.longest * 1000.0 ) ).add ( " ms" );
			else
				out.add ( "This computer draws too slowly" );

			break;

		case meter_cause::SERVER:

			out.add ( "The server is overloaded" );

			break;

		case meter_cause::CONNECTION:

			if ( facts.silent > METERING_SILENT )
				out.add ( "The server is not heard" );
			else if ( facts.lost > METERING_LOST_MOST )
				out.add ( "The connection loses packets" );
			else if ( facts.uneven > METERING_UNEVEN_MOST )
				out.add ( "The connection is uneven" );
			else
				out.add ( "The server is far away" );

			break;

	}

}
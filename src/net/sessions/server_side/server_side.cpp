#include "net/sessions/server_side/server_side.h"
#include "net/sessions/ticking/ticking.h"
#include "net/replication/messages/messages.h"
#include "play/bodies/bodies.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

bool net::server_side_open ( server_side& of, world::world& in, world::schedule& plan, const server_settings& settings, const os::net_address* at, wire_hub* hub, stock::text& why ) {

	of.in = &in;
	of.plan = &plan;
	of.settings = settings;
	of.tick = 0;
	of.step = ticking_step ( in );
	of.open = false;

	if ( !( of.step > 0.0 ) ) {

		why = stock::text ( "the world has no tick step; the server runs at the rate in the tick resource" );

		return false;

	}

	if ( !hub && !at ) {

		why = stock::text ( "no address to listen on" );

		return false;

	}

	if ( !( hub ? endpoint_open_hub ( of.link, settings.link, *hub, why ) : endpoint_open_socket ( of.link, settings.link, *at, why ) ) )
		return false;

	if ( settings.simulate )
		endpoint_simulate ( of.link, settings.conditions );

	endpoint_serve ( of.link );
	publisher_start ( of.replicas, in, settings.link.links_most );
	of.replicas.relevance = settings.relevance;
	of.replicas.sight.hold = static_cast < uint32_t > ( SIGHT_HOLD / of.step / ( settings.snapshot_every > 0 ? settings.snapshot_every : 1 ) ) + 1;
	of.events = remote_box ( );
	of.events.catalog = &of.replicas.catalog;
	of.events.ids = &of.replicas.ids;
	of.events.flow = TYPES_FLOW_TO_CLIENTS;
	remote_add ( plan, &of.events );

	int64_t step_ns = static_cast < int64_t > ( of.step * 1.0e9 );
	int32_t ticks = step_ns > 0 ? static_cast < int32_t > ( ( settings.history + step_ns - 1 ) / step_ns ) + 2 : 2;

	rewind_start ( of.history, ticks + settings.snapshot_every, settings.snapshot_every );
	of.seats.clear ( );
	of.seats.resize ( settings.link.links_most > 0 ? settings.link.links_most : 1 );

	for ( seat& one : of.seats )
		inputs_start ( one.inputs );

	of.open = true;

	return true;

}

bool net::server_side_tick ( server_side& of, int64_t now ) {

	if ( !of.open || !of.in || !of.plan )
		return false;

	server_side_listen ( of, now );
	of.tick++;
	of.events.tick = of.tick;
	server_side_inputs ( of );

	network_facts facts;

	facts.role = TYPES_NET_SERVER;
	facts.server_tick = of.tick;
	facts.clients = server_side_clients ( of );
	ticking_network ( *of.in, facts );

	if ( !ticking_run ( *of.in, *of.plan, of.jobs, of.tick, &of.replicas.catalog ) ) {

		of.problem = of.plan->problem;

		return false;

	}

	rewind_record ( of.history, *of.in, of.tick );
	server_side_replicate ( of, now );
	endpoint_update ( of.link, now );

	return true;

}

void net::server_side_listen ( server_side& of, int64_t now ) {

	endpoint_update ( of.link, now );

	for ( const link_event& happened : of.link.events ) {

		if ( happened.link < 0 || happened.link >= of.seats.count ( ) )
			continue;

		seat& one = of.seats [ happened.link ];

		if ( happened.kind == link_event_kind::CONNECTED ) {

			one = seat ( );
			one.active = true;
			inputs_start ( one.inputs );
			publisher_join ( of.replicas, happened.link );
			server_side_welcome ( of, happened.link );
			ticking_peer ( *of.in, happened.link, true );

		} else if ( one.active ) {

			one.active = false;
			publisher_leave ( of.replicas, happened.link );
			ticking_peer ( *of.in, happened.link, false );

		}

	}

	of.link.events.clear ( );

	delivered got;

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ ) {

		if ( !of.seats [ slot ].active )
			continue;

		while ( endpoint_receive ( of.link, slot, got ) )
			server_side_message ( of, slot, got.bytes );

	}

}

void net::server_side_message ( server_side& of, int32_t slot, const stock::list < uint8_t >& bytes ) {

	if ( bytes.empty ( ) )
		return;

	seat& one = of.seats [ slot ];
	stock::pack_reader reader ( bytes.data ( ), bytes.count ( ) );

	if ( bytes [ 0 ] == MESSAGES_INPUT ) {

		input_message given;

		if ( !inputs_read ( reader, given ) )
			return;

		publisher_ack ( of.replicas, slot, given.snapshot, given.snapshot_bits );

		for ( const input_command& command : given.commands ) {

			if ( command.tick <= of.tick || command.tick > of.tick + INPUTS_RING / 2 )
				continue;

			if ( !inputs_at ( one.inputs, command.tick ) ) {

				input_command kept = command;

				input::moments_fit ( kept.given, of.settings.moments );
				inputs_put ( one.inputs, kept );

			}

			if ( command.tick > one.newest )
				one.newest = command.tick;

		}

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_ACK ) {

		reader.u8 ( );

		uint64_t newest = reader.varint ( );
		uint32_t bits = reader.u32 ( );

		if ( !reader.failed && newest <= 0xFFFFFFFFull )
			publisher_ack ( of.replicas, slot, static_cast < uint32_t > ( newest ), bits );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_EVENT )
		remote_read ( reader, *of.in, of.events, slot );

}

void net::server_side_inputs ( server_side& of ) {

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ ) {

		seat& one = of.seats [ slot ];

		if ( !one.active )
			continue;

		const input_command* given = inputs_at ( one.inputs, of.tick );

		if ( given ) {

			one.last = *given;
			one.applied = of.tick;

		} else {

			one.missing++;
			one.last.view_tick++;
			one.last.given.pressed = 0;
			input::moments_plain ( one.last.given );

		}

		server_side_view ( of, one );

		if ( of.in->types.net_input < 0 )
			continue;

		for ( const published& entity : of.replicas.entities ) {

			if ( !entity.alive || entity.owner != slot || !world::world_has ( *of.in, entity.local, of.in->types.net_input ) )
				continue;

			uint8_t* cell = world::world_write ( *of.in, entity.local, of.in->types.net_input );

			if ( cell )
				stock::bytes_copy ( cell, &one.last.given, sizeof ( lathe::input ) );

		}

	}

}

void net::server_side_view ( const server_side& of, seat& one ) {

	int64_t newest = of.tick - 1;

	one.viewing = one.last.used;
	one.view_tick = one.last.view_tick;
	one.view_fraction = inputs_fraction ( one.last.view_fraction );

	if ( one.view_tick < newest || ( one.view_tick == newest && one.view_fraction == 0.0 ) )
		return;

	one.view_tick = newest;
	one.view_fraction = 0.0;
	one.early_views++;

}

void net::server_side_replicate ( server_side& of, int64_t now ) {

	publisher_scan ( of.replicas, *of.in );
	publisher_capture ( of.replicas, *of.in );

	int32_t every = of.settings.snapshot_every > 0 ? of.settings.snapshot_every : 1;
	bool sending = of.tick % every == 0;

	for ( const remote_out& one : of.events.out )
		for ( int32_t slot = 0; slot < of.seats.count ( ) && one.tick >= 0; slot++ )
			if ( server_side_tells ( of, one, slot ) )
				of.replicas.viewers [ slot ].answers++;

	if ( sending ) {

		for ( viewer& one : of.replicas.viewers ) {

			const link* over = endpoint_link ( of.link, one.slot );
			double lead = over ? static_cast < double > ( rtt_value ( over->rtt ) ) * 2.0 / 1.0e9 + of.step * every + SIGHT_LEAD : 0.0;

			one.lead = static_cast < float > ( stock::min ( lead, SIGHT_LEAD_MOST ) );

		}

		publisher_look ( of.replicas, *of.in );

	}

	for ( int32_t slot = 0; slot < of.seats.count ( ) && sending; slot++ ) {
		if ( !of.seats [ slot ].active || !endpoint_connected ( of.link, slot ) )
			continue;

		publisher_views ( of.replicas, *of.in, slot );

		const link* one = endpoint_link ( of.link, slot );
		double share = static_cast < double > ( one->pace.rate ) * of.step * every;
		int32_t budget = stock::clamp ( static_cast < int32_t > ( share ), SERVER_SIDE_BUDGET_LEAST, LINKS_SINGLE_MOST );

		publisher_write ( of.replicas, slot, of.tick, static_cast < uint32_t > ( of.seats [ slot ].newest < 0 ? 0 : of.seats [ slot ].newest ), budget, of.scratch );
		endpoint_send ( of.link, slot, channel::UNRELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );
		of.snapshots++;
		of.snapshot_bytes += of.scratch.bytes.count ( );
		of.last_snapshot = of.scratch.bytes.count ( );

	}

	for ( const outgoing& one : of.replicas.reliable )
		endpoint_send ( of.link, one.slot, channel::RELIABLE, one.bytes.data ( ), one.bytes.count ( ) );

	of.replicas.reliable.clear ( );

	for ( const remote_out& one : of.events.out ) {

		of.scratch.clear ( );
		remote_write ( one, of.scratch );

		for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ )
			if ( server_side_tells ( of, one, slot ) )
				endpoint_send ( of.link, slot, one.unreliable ? channel::UNRELIABLE : channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

	}

	of.events.out.clear ( );

}

bool net::server_side_tells ( const server_side& of, const remote_out& one, int32_t slot ) {

	return of.seats [ slot ].active && ( one.target < 0 || one.target == slot );

}

void net::server_side_welcome ( server_side& of, int32_t slot ) {

	stock::pack_writer message;

	message.u8 ( MESSAGES_WELCOME );
	message.u64 ( of.replicas.catalog.hash );
	message.f64 ( of.step );
	message.varint ( static_cast < uint64_t > ( of.tick ) );
	message.varint ( static_cast < uint64_t > ( slot ) );
	message.varint ( static_cast < uint64_t > ( of.settings.snapshot_every > 0 ? of.settings.snapshot_every : 1 ) );
	message.flag ( of.settings.moments.on );
	message.varint ( static_cast < uint64_t > ( of.settings.moments.most ) );
	message.finish ( );
	endpoint_send ( of.link, slot, channel::RELIABLE, message.bytes.data ( ), message.bytes.count ( ) );

}

void net::server_side_close ( server_side& of, int64_t now ) {

	if ( !of.open )
		return;

	endpoint_close ( of.link, now );
	of.open = false;

}

bool net::server_side_ray ( server_side& of, world::entity seer, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, float moment, lathe::hit& out ) {

	int32_t owner = -1;
	const uint8_t* tag = of.in && of.in->types.net_entity >= 0 ? world::world_read ( *of.in, seer, of.in->types.net_entity ) : nullptr;

	if ( tag )
		stock::bytes_copy ( &owner, tag + 4, 4 );

	world::entity skip = ignore.valid ( ) ? ignore : seer;

	if ( owner < 0 || owner >= of.seats.count ( ) || !of.seats [ owner ].active || !of.seats [ owner ].viewing )
		return play::bodies_ray ( *of.in, false, from, direction, distance, layers, skip, out );

	const seat& one = of.seats [ owner ];
	double part = stock::clamp ( static_cast < double > ( moment ), 0.0, 1.0 );
	double when = static_cast < double > ( one.view_tick ) + one.view_fraction + part;
	double oldest = static_cast < double > ( of.tick - 1 ) + part - static_cast < double > ( of.settings.history ) / 1.0e9 / of.step;
	bool limited = when < oldest;

	if ( limited )
		of.history.clamped++;

	when = stock::max ( when, oldest );

	if ( !of.shots.on )
		return rewind_cast ( of.history, *of.in, when, skip, from, direction, distance, layers, out );

	shot fired = shots_start ( of.tick, owner, moment, from, direction, distance, layers );
	bool hit = rewind_cast ( of.history, *of.in, when, skip, from, direction, distance, layers, out, &fired );

	fired.limited = fired.limited || limited;
	shots_add ( of.shots, fired );

	return hit;

}

bool net::server_side_ray_given ( void* given, world::world& in, world::entity seer, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, float moment, lathe::hit& out ) {

	server_side* of = static_cast < server_side* > ( given );

	if ( !of || of->in != &in )
		return play::bodies_ray ( in, false, from, direction, distance, layers, ignore.valid ( ) ? ignore : seer, out );

	return server_side_ray ( *of, seer, from, direction, distance, layers, ignore, moment, out );

}

int32_t net::server_side_clients ( const server_side& of ) {

	int32_t count = 0;

	for ( const seat& one : of.seats )
		count += one.active ? 1 : 0;

	return count;

}
#include "net/sessions/client_side/client_side.h"
#include "net/sessions/ticking/ticking.h"
#include "net/replication/lending/lending.h"
#include "net/replication/messages/messages.h"
#include "play/animating/animating.h"
#include "play/probing/probing.h"
#include "play/timing/timing.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/ciphers/curve25519/curve25519.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "world/cells/cells.h"

bool net::client_side_open ( client_side& of, world::world& in, world::schedule& plan, const client_settings& settings, const os::net_address& server, wire_hub* hub, int64_t now, stock::text& why ) {

	of.in = &in;
	of.plan = &plan;
	of.settings = settings;
	of.open = false;
	of.welcomed = false;

	if ( !( hub ? endpoint_open_hub ( of.link, settings.link, *hub, why ) : endpoint_open_socket ( of.link, settings.link, os::address_toward ( server ), why ) ) )
		return false;

	if ( settings.simulate )
		endpoint_simulate ( of.link, settings.conditions );

	if ( !endpoint_connect ( of.link, server, now, why ) )
		return false;

	mirror_start ( of.replicas, in );
	of.events = remote_box ( );
	of.events.catalog = &of.replicas.catalog;
	of.events.ids = &of.replicas.ids;
	of.events.flow = TYPES_FLOW_TO_SERVER;
	remote_add ( plan, &of.events );
	inputs_start ( of.commands );
	of.history.clear ( );
	of.history.resize ( CLIENT_SIDE_PREDICTED );
	of.open = true;

	return true;

}

double net::client_side_interval ( const client_side& of ) {

	return of.step / play::timing_speed_now ( of.speed, of.in );

}

int64_t net::client_side_ticks ( const client_side& of, double seconds, int64_t least ) {

	return stock::max ( least, stock::ceil_to_int64 ( seconds / client_side_interval ( of ) ) );

}

int64_t net::client_side_lead ( const client_side& of ) {

	int64_t least = client_side_ticks ( of, CLIENT_SIDE_LEAD_SECONDS, of.settings.lead );
	int64_t most = client_side_ticks ( of, CLIENT_SIDE_LEAD_MOST, least );

	return stock::clamp ( static_cast < int64_t > ( arrivals_cover ( of.arriving ) - of.snapshot_every + 1 ), least, most );

}

int32_t net::client_side_update ( client_side& of, int64_t now, const lathe::input* local ) {

	steady_input kept;

	if ( local )
		kept.given = *local;

	return client_side_update ( of, now, { &kept, client_side_steady } );

}

void net::client_side_steady ( void* given, int64_t, int64_t, lathe::input& out ) {

	steady_input& kept = *static_cast < steady_input* > ( given );

	out = kept.given;

	if ( out.event_count == 0 )
		input::moments_plain ( out );

	kept.given.pressed = 0;
	kept.given.event_count = 0;

}

int32_t net::client_side_update ( client_side& of, int64_t now, const input_source& from ) {

	if ( !of.open )
		return 0;

	client_side_listen ( of, now );

	if ( !of.welcomed || !endpoint_connected ( of.link, 0 ) ) {

		endpoint_update ( of.link, now );

		return 0;

	}

	double interval = client_side_interval ( of );
	int64_t early = of.slack - client_side_lead ( of );
	int64_t off = of.slack_known ? stock::min ( early, 0ll ) + stock::max ( early - 2, 0ll ) : 0;
	double rate = 1.0 + stock::clamp ( static_cast < double > ( off ) * stock::min ( CLIENT_SIDE_STEER, CLIENT_SIDE_STEER_SECOND * interval ), -CLIENT_SIDE_STEER_MOST, CLIENT_SIDE_STEER_MOST );
	int64_t step_ns = static_cast < int64_t > ( interval * 1.0e9 * rate );
	int32_t most = ticking_behind ( interval );
	int32_t ran = 0;

	if ( step_ns < 1 )
		step_ns = 1;

	if ( of.next_at == 0 )
		of.next_at = now;

	while ( now >= of.next_at && ran < most ) {

		lathe::input given;
		int64_t start = of.sampled_to > 0 && of.sampled_to < of.next_at ? of.sampled_to : of.next_at - step_ns;

		from.sample ( from.given, start, of.next_at - start, given );
		of.sampled_to = of.next_at;

		if ( !client_side_tick ( of, given ) )
			break;

		of.next_at += step_ns;
		ran++;

	}

	if ( now - of.next_at > step_ns * most )
		of.next_at = now;

	for ( int32_t left = ran > 0 ? ran + of.settings.repeat - 1 : 0; left > 0; left -= INPUTS_REPEAT_MOST )
		client_side_inputs ( of, of.tick - stock::max ( left - INPUTS_REPEAT_MOST, 0 ), left, channel::UNRELIABLE );

	if ( ran > 0 )
		client_side_lent ( of );

	for ( const remote_out& one : of.events.out ) {

		of.scratch.clear ( );
		remote_write ( one, of.scratch );
		endpoint_send ( of.link, 0, one.unreliable ? channel::UNRELIABLE : channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

	}

	of.events.out.clear ( );
	following_send ( of );
	endpoint_update ( of.link, now );

	return ran;

}

void net::client_side_inputs ( client_side& of, int64_t newest, int32_t count, channel on ) {

	of.scratch.clear ( );
	inputs_write ( of.scratch, of.peers.on ? static_cast < uint32_t > ( of.peers.known ) : of.replicas.newest, of.replicas.bits, of.commands, newest, count );
	endpoint_send ( of.link, 0, on, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

}

void net::client_side_listen ( client_side& of, int64_t now ) {

	endpoint_update ( of.link, now );

	for ( const link_event& happened : of.link.events ) {

		if ( happened.kind == link_event_kind::CONNECTED ) {

			seating_proof ( of.settings.password, endpoint_link ( of.link, 0 )->script, of.settings.join.proof );
			of.scratch.clear ( );
			seating_write ( of.settings.join, of.scratch );
			endpoint_send ( of.link, 0, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

			continue;

		}

		if ( of.ended == link_end::NONE )
			of.ended = happened.why;

		if ( of.problem.empty ( ) )
			of.problem = stock::text ( link_end_name ( happened.why ) );

	}

	of.link.events.clear ( );

	delivered got;

	while ( endpoint_receive ( of.link, 0, got ) )
		client_side_message ( of, got.bytes, now );

	guessing_settle ( of.events.guesses, *of.in );

}

void net::client_side_message ( client_side& of, const stock::list < uint8_t >& bytes, int64_t now ) {

	if ( bytes.empty ( ) )
		return;

	stock::pack_reader reader ( bytes.data ( ), bytes.count ( ) );

	if ( bytes [ 0 ] == MESSAGES_WELCOME ) {

		reader.u8 ( );

		uint64_t hash = reader.u64 ( );
		double step = reader.f64 ( );
		double speed = reader.f64 ( );
		uint64_t seed = reader.u64 ( );
		uint64_t tick = reader.varint ( );
		uint64_t slot = reader.varint ( );
		uint64_t room = reader.varint ( );
		uint64_t every = reader.varint ( );
		bool stamped = reader.flag ( );
		uint64_t changes = reader.varint ( );
		bool watching = reader.flag ( );
		bool together = reader.flag ( );
		uint64_t delay = reader.varint ( );
		uint64_t guesses = reader.varint ( );
		uint8_t ticket [ SEATING_TICKET_BYTES ] = { };

		if ( !reader.raw ( ticket, SEATING_TICKET_BYTES ) || !( step > 0.0 ) || step > 10.0 || !( speed >= TIMING_SPEED_LEAST ) || speed > TIMING_SPEED_MOST || slot > 0xFFFF || room == 0 || room > 0xFFFF || every == 0 || every > 1000 || changes == 0 || changes > LATHE_INPUT_EVENTS || delay > FOLLOWING_TICKS_MOST || guesses > FOLLOWING_TICKS_MOST )
			return;

		if ( hash != of.replicas.catalog.hash ) {

			of.refused = true;
			of.problem = stock::text ( "the server runs other game code: its replicated types differ from this build's" );
			endpoint_disconnect ( of.link, 0, now );

			return;

		}

		of.step = step;
		of.speed = speed;
		of.slot = static_cast < int32_t > ( slot );
		of.room = static_cast < int32_t > ( room );
		of.watching = watching;
		stock::bytes_copy ( of.ticket, ticket, SEATING_TICKET_BYTES );
		of.snapshot_every = static_cast < int32_t > ( every );
		of.replicas.slot = of.slot;
		of.events.guesses.slot = of.slot;
		of.moments.on = stamped;
		of.moments.most = static_cast < int32_t > ( changes );

		const link* server = endpoint_link ( of.link, 0 );
		int64_t ahead = server ? static_cast < int64_t > ( static_cast < double > ( rtt_value ( server->rtt ) ) / ( client_side_interval ( of ) * 1.0e9 ) + 0.5 ) : 0;

		of.tick = static_cast < int64_t > ( tick ) + ahead + client_side_lead ( of );
		of.snapshot_tick = static_cast < int64_t > ( tick );
		of.behind = client_side_wanted ( of );
		of.view_time = static_cast < double > ( tick ) - of.behind;
		of.poses.kept = stock::max ( INTERPOLATOR_SAMPLES, static_cast < int32_t > ( of.settings.delay_most / client_side_interval ( of ) / every ) + INTERPOLATOR_SAMPLES / 2 );
		of.welcomed = true;
		of.next_at = now;

		int32_t kept = static_cast < int32_t > ( stock::clamp ( stock::round_to_int64 ( 1.0 / step ), static_cast < int64_t > ( CLIENT_SIDE_PREDICTED ), static_cast < int64_t > ( CLIENT_SIDE_PREDICTED_MOST ) ) );

		inputs_start ( of.commands, kept );
		of.history.clear ( );
		of.history.resize ( kept );
		of.sampled_to = 0;

		if ( together )
			following_start ( of.peers, static_cast < int32_t > ( delay ), static_cast < int32_t > ( guesses ) );

		of.events.muted = together;

		uint8_t* cell = of.in->types.tick >= 0 ? world::resource_add ( *of.in, of.in->types.tick ) : nullptr;

		if ( cell )
			stock::bytes_copy ( cell, &step, 8 );

		lathe::random_settings random;

		world::cells_resource ( *of.in, of.in->types.random_settings, random );

		if ( random.seed != seed ) {

			random.seed = seed;
			cell = world::resource_add ( *of.in, of.in->types.random_settings );

			if ( cell )
				stock::bytes_copy ( cell, &random, sizeof ( random ) );

		}

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_SPOKEN ) {

		spoken heard;

		if ( of.spoken_by.count ( ) < SPEAKING_WAITING_MOST && speaking_read ( reader, heard ) )
			of.spoken_by.push ( stock::move ( heard ) );

		return;

	}

	if ( of.peers.on && bytes [ 0 ] == MESSAGES_PEER_WORLD ) {

		following_world ( of, reader );

		return;

	}

	if ( of.peers.on && bytes [ 0 ] == MESSAGES_PEER_FRAMES ) {

		following_news ( of, reader );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_RIGHTS ) {

		rights_read ( reader, of.rights );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_HEIR ) {

		client_side_heir ( of, reader );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_NEXT_HOST ) {

		if ( heirs_next_read ( reader, of.next ) && of.next.beside )
			of.next.address = os::address_moved ( endpoint_link ( of.link, 0 )->peer, of.next.address.port );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_LEVEL && !of.welcomed ) {

		of.ended = levels_read ( reader, of.level ) ? link_end::OTHER_LEVEL : link_end::DISCONNECTED;
		of.problem = stock::text ( link_end_name ( of.ended ) );
		endpoint_disconnect ( of.link, 0, now );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_REFUSED ) {
		if ( seating_refuse_read ( reader, of.ended ) ) {

			of.problem = stock::text ( link_end_name ( of.ended ) );
			endpoint_disconnect ( of.link, 0, now );

		}

		return;

	}

	if ( of.peers.on )
		return;

	if ( bytes [ 0 ] == MESSAGES_EVENT ) {

		remote_read ( reader, *of.in, of.events, -1 );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_SPAWN ) {

		if ( !mirror_take ( of.replicas, *of.in, bytes.data ( ), bytes.count ( ) ) )
			return;

		uint64_t net = 0;

		reader.u8 ( );
		net = reader.varint ( );

		mirrored* known = reader.failed ? nullptr : mirror_find ( of.replicas, static_cast < uint32_t > ( net ), false );

		if ( known && known->owner != of.slot )
			client_side_give ( of, known->local, lathe::input ( ) );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_DESPAWN ) {

		reader.u8 ( );

		uint64_t net = reader.varint ( );

		if ( !reader.failed && net <= 0xFFFFFFFFull )
			interpolator_forget ( of.poses, static_cast < uint32_t > ( net ) );

		mirror_take ( of.replicas, *of.in, bytes.data ( ), bytes.count ( ) );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_TURNED ) {

		mirror_take ( of.replicas, *of.in, bytes.data ( ), bytes.count ( ) );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_SNAPSHOT ) {

		uint32_t before = of.replicas.newest;
		int64_t taken = of.replicas.snapshots;

		if ( mirror_take ( of.replicas, *of.in, bytes.data ( ), bytes.count ( ) ) && of.replicas.snapshots > taken && of.replicas.newest != before )
			client_side_snapshot ( of );

	}

}

void net::client_side_speak ( client_side& of, uint32_t number, const stock::list < uint8_t >& bytes ) {

	if ( !of.welcomed )
		return;

	of.scratch.clear ( );
	speaking_write ( { of.slot, number, 0, bytes }, of.scratch );
	endpoint_send ( of.link, 0, channel::UNRELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

}

void net::client_side_heir ( client_side& of, stock::pack_reader& in ) {

	heir_door made;

	if ( !of.settings.may_host || !heirs_copy_read ( in, of.heir.copy ) || os::udp_is_open ( of.heir.place ) )
		return;

	if ( !endpoint_draw ( of.link, of.heir.secret, PACKETS_KEY_BYTES ) || os::udp_open ( of.heir.place, os::address_toward ( endpoint_link ( of.link, 0 )->peer ) ) != os::socket_error::NONE || os::udp_local ( of.heir.place, of.heir.at ) != os::socket_error::NONE )
		return;

	made.port = of.heir.at.port;
	stock::curve25519_public ( of.heir.secret, made.key );
	of.scratch.clear ( );
	heirs_door_write ( made, of.scratch );
	endpoint_send ( of.link, 0, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

}

void net::client_side_snapshot ( client_side& of ) {

	int64_t tick = of.replicas.server_tick;
	int64_t before = of.snapshot_tick;

	arrivals_take ( of.arriving, of.snapshot_age, client_side_interval ( of ) );
	of.snapshot_age = 0;
	of.events.guesses.told_tick = tick;
	of.events.guesses.told = of.replicas.answers;

	bool turned = of.still != ( of.replicas.flow.paused != 0 );

	of.still = of.replicas.flow.paused != 0;
	ticking_flow ( *of.in, of.replicas.flow );

	world::entity owned = client_side_owned ( of );

	for ( const decoded& one : of.replicas.scratch ) {

		if ( owned.valid ( ) && one.net == of.owned_net )
			continue;

		pose_sample pose;

		if ( !interpolator_pose ( of.replicas.catalog, of.in->types, one.state, pose ) )
			continue;

		pose.tick = tick;

		const int32_t* row = of.poses.index.find ( one.net );

		if ( row && !of.poses.entities [ *row ].samples.empty ( ) ) {

			pose_sample hold = of.poses.entities [ *row ].samples.back ( );

			if ( hold.tick < before ) {

				hold.tick = before;
				interpolator_feed ( of.poses, one.net, hold );

			}

		}

		interpolator_feed ( of.poses, one.net, pose );

	}

	if ( of.in->types.net_ahead >= 0 ) {

		ahead_look ( of );
		ahead_choose ( of );

	}

	client_side_answer ( of, tick, turned );

	ahead_finish ( of );

	if ( !client_side_steer ( of, tick, static_cast < int64_t > ( of.replicas.input_ack ) ) )
		return;

	for ( predicted& one : of.history )
		one.tick = -1;

	for ( ahead_body& one : of.ahead.bodies )
		for ( ahead_state& kept : one.history )
			kept.tick = -1;

}

void net::client_side_keep ( client_side& of, world::entity owned, int64_t tick ) {

	ahead_keep ( of, tick );

	if ( !owned.valid ( ) || !world::entities_alive ( of.in->entities, owned ) )
		return;

	predicted& kept = of.history [ static_cast < int32_t > ( tick % of.history.count ( ) ) ];

	kept.tick = tick;
	ahead_tell_one ( *of.in, owned );
	state_read ( *of.in, of.replicas.catalog, owned, of.replicas.ids, kept.state );
	kept.acting = play::character_work ( );
	play::characters_work_read ( *of.in, owned, kept.acting );
	ahead_motion_read ( *of.in, owned, kept.motion );

}

void net::client_side_answer ( client_side& of, int64_t tick, bool turned ) {

	const mirrored* own = of.owned.valid ( ) ? mirror_find ( of.replicas, of.owned_net, false ) : nullptr;

	if ( !own )
		return;

	const predicted& kept = of.history [ static_cast < int32_t > ( tick % of.history.count ( ) ) ];
	const entity_state* told = !of.replicas.own_left || own->newest == of.replicas.newest ? mirror_state_of ( *own, own->newest ) : nullptr;

	if ( !told && ( of.ahead.bodies.empty ( ) || kept.tick != tick ) )
		return;

	entity_state truth = told ? *told : kept.state;

	client_side_reconcile ( of, tick, truth, turned );

}

bool net::client_side_steer ( client_side& of, int64_t tick, int64_t heard ) {

	const link* server = endpoint_link ( of.link, 0 );
	int64_t ahead = server ? static_cast < int64_t > ( static_cast < double > ( rtt_value ( server->rtt ) ) / ( client_side_interval ( of ) * 1.0e9 ) + 0.5 ) : 0;
	int64_t wanted = tick + ahead + client_side_lead ( of ) + 1;
	int64_t most = client_side_ticks ( of, CLIENT_SIDE_RESYNC_SECONDS, CLIENT_SIDE_RESYNC );

	of.snapshot_tick = tick;
	of.slack = heard - tick;
	of.slack_known = heard > 0;

	bool lost = of.slack_known ? of.slack < -most || of.slack > most * 2 : of.tick < wanted - 2 || of.tick > wanted + most * 2;

	if ( lost ) {

		of.jumped += wanted - of.tick;
		of.tick = wanted;
		of.resyncs++;

	}

	return lost;

}

bool net::client_side_ready ( const client_side& of ) {

	return of.welcomed && ( of.peers.on ? of.peers.loaded : of.replicas.snapshots > 0 );

}

bool net::client_side_tick ( client_side& of, const lathe::input& local ) {

	of.tick++;

	input_command command;

	command.tick = of.tick;
	command.jumped = of.jumped;
	command.given = local;
	input::moments_fit ( command.given, of.moments );
	inputs_settle ( command.given );

	double view = of.view_time < 0.0 ? 0.0 : of.view_time;

	command.view_tick = static_cast < int64_t > ( view );
	command.view_fraction = inputs_fraction_of ( view - static_cast < double > ( command.view_tick ) );
	inputs_put ( of.commands, command );

	if ( carrying_changes ( command.given ) )
		client_side_inputs ( of, of.tick, 1, channel::RELIABLE );

	if ( of.peers.on )
		return following_run ( of );

	of.seen_time = view;
	of.events.guesses.tick = of.tick;

	world::entity owned = client_side_owned ( of );

	client_side_give ( of, owned, command.given );

	network_facts facts;
	const link* server = endpoint_link ( of.link, 0 );

	facts.slot = of.watching ? -1 : of.slot;
	facts.watching = of.watching;
	facts.role = TYPES_NET_CLIENT;
	facts.server_tick = of.snapshot_tick;
	facts.rtt = server ? static_cast < float > ( static_cast < double > ( rtt_value ( server->rtt ) ) / 1.0e9 ) : 0.0f;
	facts.delay = static_cast < float > ( of.behind * client_side_interval ( of ) );
	facts.corrections = static_cast < uint32_t > ( of.corrections );
	facts.guesses = of.events.guesses.made;
	facts.wrong_guesses = of.events.guesses.wrong;
	ticking_network ( *of.in, facts );

	of.shots.tick = of.tick;

	bool ran = ticking_run ( *of.in, *of.plan, of.jobs, of.tick, &of.replicas.catalog, of.replicas.snapshots > 0 ? &of.replicas.flow : nullptr );

	of.shots.tick = -1;

	if ( !ran ) {

		of.problem = of.plan->problem;

		return false;

	}

	client_side_keep ( of, owned, of.tick );
	of.snapshot_age++;

	of.behind += stock::clamp ( client_side_wanted ( of ) - of.behind, -CLIENT_SIDE_EASE, CLIENT_SIDE_EASE );

	double target = static_cast < double > ( of.snapshot_tick + of.snapshot_age ) - of.behind;

	of.view_time += 1.0;

	if ( stock::abs ( of.view_time - target ) > 4.0 * of.snapshot_every )
		of.view_time = target;
	else
		of.view_time += ( target - of.view_time ) * ( 1.0 - stock::exp2 ( -client_side_interval ( of ) / CLIENT_SIDE_CATCH ) );

	double left = client_side_settled ( of, 1.0 );

	for ( int32_t i = 0; i < 3; i++ )
		of.offset [ i ] *= left;

	ahead_settle ( of );

	return true;

}

double net::client_side_wanted ( const client_side& of ) {

	double interval = client_side_interval ( of );
	double least = of.settings.delay * of.snapshot_every;
	double wanted = of.settings.delay_chosen > 0.0 ? of.settings.delay_chosen / interval : arrivals_cover ( of.arriving ) + 1.0;

	return stock::clamp ( wanted, least, stock::max ( least, of.settings.delay_most / interval ) );

}

void net::client_side_give ( client_side& of, world::entity who, const lathe::input& given ) {

	uint8_t* cell = who.valid ( ) && of.in->types.net_input >= 0 && world::world_has ( *of.in, who, of.in->types.net_input ) ? world::world_write ( *of.in, who, of.in->types.net_input ) : nullptr;

	if ( cell )
		stock::bytes_copy ( cell, &given, sizeof ( lathe::input ) );

	ticking_input ( *of.in, given );

}

void net::client_side_reconcile ( client_side& of, int64_t tick, const entity_state& truth, bool turned ) {

	world::entity owned = of.owned;

	if ( !owned.valid ( ) || !world::entities_alive ( of.in->entities, owned ) || tick <= 0 )
		return;

	predicted& kept = of.history [ static_cast < int32_t > ( tick % of.history.count ( ) ) ];

	mirrored* known = mirror_find ( of.replicas, of.owned_net, false );
	play::character_work acting;
	double ran = halting_ran ( of.replicas.still, static_cast < double > ( tick ) );
	bool acts = known && truth.acting.tick >= 0 && static_cast < double > ( truth.acting.tick ) <= ran && figures_at ( *of.in, owned, truth.acting, ran, of.step, known->acting, acting );

	bool alike = !acts || figures_close ( acting, kept.acting );

	tracing_add ( of.traced, of.replicas.catalog, tick, kept.tick == tick ? &kept.state : nullptr, truth, alike, of.settings.close );

	bool right = kept.tick == tick && alike && state_close ( of.replicas.catalog, kept.state, truth, of.settings.close );

	if ( !turned && right && ahead_right ( of, tick ) )
		return;

	if ( tick >= of.tick ) {

		ahead_put ( of, tick );
		state_write ( *of.in, of.replicas.catalog, owned, truth, of.replicas.ids );
		ahead_hear ( *of.in, owned );

		if ( acts )
			play::characters_work_state ( *of.in, acting );

		kept.tick = tick;
		kept.state = truth;
		kept.acting = acting;
		ahead_motion_read ( *of.in, owned, kept.motion );

		return;

	}

	double before [ 3 ] = { };
	double after [ 3 ] = { };

	client_side_place ( *of.in, owned, before );

	for ( int32_t i = 0; i < 3; i++ )
		before [ i ] += of.offset [ i ];

	world::snapshot saved;

	world::snapshot_take ( *of.in, saved );
	ahead_put ( of, tick );
	state_write ( *of.in, of.replicas.catalog, owned, truth, of.replicas.ids );

	if ( kept.tick == tick )
		ahead_motion_write ( *of.in, owned, kept.motion );

	ahead_hear ( *of.in, owned );

	if ( acts )
		play::characters_work_state ( *of.in, acting );

	kept.tick = tick;
	kept.state = truth;
	kept.acting = acting;
	of.events.muted = true;

	if ( of.rerunning )
		*of.rerunning = true;

	for ( int64_t t = tick + 1; t <= of.tick; t++ ) {

		const input_command* command = inputs_at ( of.commands, t );

		client_side_give ( of, owned, command ? command->given : lathe::input ( ) );

		if ( command )
			of.seen_time = static_cast < double > ( command->view_tick ) + inputs_fraction ( command->view_fraction );

		if ( !ticking_run ( *of.in, *of.plan, of.jobs, t, &of.replicas.catalog, &of.replicas.flow ) )
			break;

		client_side_keep ( of, owned, t );

	}

	of.events.muted = false;

	if ( of.rerunning )
		*of.rerunning = false;

	entity_state result;
	ahead_motion motion;

	state_read ( *of.in, of.replicas.catalog, owned, of.replicas.ids, result );
	acts = play::characters_work_read ( *of.in, owned, acting );
	ahead_motion_read ( *of.in, owned, motion );
	world::snapshot_restore ( *of.in, saved );
	ahead_take ( of );
	state_write ( *of.in, of.replicas.catalog, owned, result, of.replicas.ids );
	ahead_motion_write ( *of.in, owned, motion );

	if ( acts )
		play::characters_work_state ( *of.in, acting );

	client_side_place ( *of.in, owned, after );

	double size = 0.0;

	for ( int32_t i = 0; i < 3; i++ ) {

		of.offset [ i ] = before [ i ] - after [ i ];
		size += of.offset [ i ] * of.offset [ i ];

	}

	size = stock::sqrt ( size );

	if ( right )
		of.ahead.corrections++;
	else
		of.corrections++;

	of.correction_last = size;

	if ( of.traced.on ) {

		of.traced.kept.back ( ).moved = size;
		of.traced.kept.back ( ).again = static_cast < int32_t > ( of.tick - tick );

	}

	if ( size > of.correction_most )
		of.correction_most = size;

	if ( size > static_cast < double > ( of.settings.snap ) ) {

		for ( int32_t i = 0; i < 3; i++ )
			of.offset [ i ] = 0.0;

		of.snaps++;

	}

}

world::entity net::client_side_owned ( client_side& of ) {

	if ( of.slot < 0 )
		return world::entity ( );

	if ( of.owned.valid ( ) && world::entities_alive ( of.in->entities, of.owned ) && net::ids_net ( of.replicas.ids, of.owned ) == of.owned_net )
		return of.owned;

	of.owned = world::entity ( );
	of.owned_net = 0;

	for ( const mirrored& one : of.replicas.entities ) {

		if ( one.net != 0 && one.spawned && one.owner == of.slot ) {

			of.owned = one.local;
			of.owned_net = one.net;

			break;

		}

	}

	return of.owned;

}

double net::client_side_settled ( const client_side& of, double ticks ) {

	return of.settings.settle > 0.0 ? stock::exp2 ( -ticks * client_side_interval ( of ) / of.settings.settle ) : 0.0;

}

void net::client_side_lent ( client_side& of ) {

	if ( of.peers.on || of.watching )
		return;

	for ( const mirrored& one : of.replicas.entities ) {

		if ( one.net == 0 || !one.spawned || lending_slot ( *of.in, one.local ) != of.slot )
			continue;

		lent_state now;

		now.net = one.net;
		now.tick = of.tick;
		lending_get ( *of.in, one.local, now );
		of.scratch.clear ( );
		lending_write ( of.scratch, now );
		endpoint_send ( of.link, 0, channel::UNRELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

	}

}

void net::client_side_seen ( const client_side& of, double time, stock::list < world::moved_transform >& out ) {

	const world::world& in = *of.in;

	if ( !of.welcomed || in.types.position < 0 )
		return;

	for ( const mirrored& one : of.replicas.entities ) {

		pose_sample pose;

		if ( one.net == 0 || !one.spawned || one.ahead || one.owner == of.slot || lending_slot ( in, one.local ) == of.slot || !world::entities_alive ( in.entities, one.local ) || !interpolator_sample ( of.poses, one.net, time, pose ) )
			continue;

		world::moved_transform made;

		if ( !client_side_place ( in, one.local, &made.position.x ) )
			continue;

		made.one = one.local;
		made.turned = pose.has_turn && world::world_has ( in, one.local, in.types.rotation );

		if ( pose.has_place )
			stock::bytes_copy ( &made.position, pose.place, 24 );

		if ( made.turned )
			stock::bytes_copy ( &made.rotation, pose.turn, 16 );

		out.push ( made );

	}

}

void net::client_side_others ( client_side& of, double time ) {

	stock::list < world::moved_transform > seen;

	of.drawn.clear ( );
	of.drawn_time = time;
	client_side_seen ( of, time, seen );

	for ( const world::moved_transform& one : seen ) {

		uint8_t* cell = world::world_write ( *of.in, one.one, of.in->types.position );
		rewind_saved kept;

		kept.who = one.one;
		kept.has_turn = one.turned;
		stock::bytes_copy ( kept.place, cell, 24 );
		stock::bytes_copy ( cell, &one.position, 24 );

		if ( one.turned ) {

			uint8_t* spin = world::world_write ( *of.in, one.one, of.in->types.rotation );

			stock::bytes_copy ( kept.turn, spin, 16 );
			stock::bytes_copy ( spin, &one.rotation, 16 );

		}

		of.drawn.push ( kept );

	}

}

void net::client_side_figures ( client_side& of ) {

	bool posed = false;

	for ( mirrored& one : of.replicas.entities ) {

		play::character_work then;

		if ( one.net == 0 || !one.spawned || one.owner == of.slot || !world::entities_alive ( of.in->entities, one.local ) || !client_side_figure ( of, one, of.drawn_time, one.acting, then ) )
			continue;

		play::characters_work_state ( *of.in, then );
		posed = true;

	}

	if ( posed )
		play::animating_repose ( *of.in );

}

bool net::client_side_figure ( const client_side& of, const mirrored& one, double time, figure_run& run, play::character_work& out ) {

	const figure* seen = nullptr;
	const figure* first = nullptr;
	double ran = halting_ran ( of.replicas.still, time );

	for ( const published_state& kept : one.received ) {

		const figure& each = kept.state.acting;

		if ( each.tick < 0 )
			continue;

		if ( !first || each.tick < first->tick )
			first = &each;

		if ( static_cast < double > ( each.tick ) <= ran && ( !seen || each.tick > seen->tick ) )
			seen = &each;

	}

	if ( !first )
		return false;

	return figures_at ( *of.in, one.local, seen ? *seen : *first, stock::max ( ran, static_cast < double > ( first->tick ) ), of.step, run, out );

}

void net::client_side_pose_put ( void* given, world::world& in, world::entity one ) {

	client_posing& posing = *static_cast < client_posing* > ( given );
	const mirrored* known = mirror_find ( posing.of->replicas, ids_net ( posing.of->replicas.ids, one ), false );
	play::character_work then;
	figure_run run;

	if ( known && client_side_figure ( *posing.of, *known, posing.time, run, then ) )
		play::animating_pose ( in, then, &posing.sight );

}

void net::client_side_noted ( client_side& of, float moment, const float* from, const float* direction, float distance, uint32_t layers, bool hit, const lathe::hit& found, const stock::list < world::moved_transform >& others ) {

	if ( !of.shots.on || of.shots.tick < 0 )
		return;

	shot fired = shots_start ( of.shots.tick, of.slot, moment, from, direction, distance, layers );

	fired.seen = of.seen_time + static_cast < double > ( fired.moment );
	shots_land ( fired, *of.in, hit, found );

	for ( const world::moved_transform& one : others )
		shots_near ( fired, *of.in, one.one, &one.position.x );

	shots_add ( of.shots, fired );

}

bool net::client_side_parts_given ( void* given, world::world& in, const lathe::part_ray& ray, lathe::part_hit& out ) {

	client_side* of = static_cast < client_side* > ( given );
	client_posing posing;
	play::hitting_poser poser = { client_side_pose_put, &posing, &posing.sight };
	world::entity seer;

	stock::bytes_copy ( &seer, &ray.seer, 8 );

	if ( !of || of->in != &in || !( seer == of->owned ) )
		return play::hitting_parts ( in, ray, out );

	posing.of = of;
	posing.time = of->seen_time + stock::clamp ( static_cast < double > ( ray.moment ), 0.0, 1.0 );
	client_side_seen ( *of, posing.time, posing.sight.moved );

	bool hit = play::hitting_parts_posed ( in, ray, &poser, out );

	client_side_noted ( *of, ray.moment, &ray.from.x, &ray.direction.x, ray.distance, SHOTS_PARTS, hit, { out.what, out.point, out.normal, out.distance }, posing.sight.moved );

	return hit;

}

int32_t net::client_side_probe ( void* given, world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	client_side* of = static_cast < client_side* > ( given );
	world::entity seer;

	stock::bytes_copy ( &seer, &what.seer, 8 );

	if ( !of || of->in != &in || !( seer == of->owned ) )
		return play::probing_run ( in, what, hits, passages, most );

	stock::list < world::moved_transform > others;

	client_side_seen ( *of, of->seen_time + stock::clamp ( static_cast < double > ( what.moment ), 0.0, 1.0 ), others );

	int32_t found = play::probing_seen ( in, what, hits, passages, most, &others );

	if ( shots_wants ( of->shots, what ) )
		client_side_noted ( *of, what.moment, &what.from.x, &what.direction.x, what.distance, what.layers, found > 0, play::probing_first ( found, hits, passages ), others );

	return found;

}

bool net::client_side_seat_ask ( void* given, const lathe::seat_request& one ) {

	const client_side& of = *static_cast < const client_side* > ( given );

	return one.act == lathe::seat_act::ALLOWED && !of.peers.running && one.slot == of.slot && rights_has ( of.rights, one.right );

}

void net::client_side_ask ( client_side& of, const shot& ruled ) {

	const input_command* command = inputs_at ( of.commands, ruled.tick );
	double kept = of.seen_time;

	if ( !command || ruled.slot != of.slot || !of.owned.valid ( ) || shots_match ( of.shots, ruled ) )
		return;

	of.seen_time = static_cast < double > ( command->view_tick ) + inputs_fraction ( command->view_fraction );
	of.shots.tick = ruled.tick;

	if ( ruled.layers == SHOTS_PARTS ) {

		lathe::part_ray ray;
		lathe::part_hit found;

		stock::bytes_copy ( &ray.seer, &of.owned, 8 );
		ray.ignore = ray.seer;
		stock::bytes_copy ( &ray.from, ruled.from, 12 );
		stock::bytes_copy ( &ray.direction, ruled.direction, 12 );
		ray.distance = ruled.distance;
		ray.moment = ruled.moment;
		client_side_parts_given ( &of, *of.in, ray, found );

	} else {

		lathe::probe what = play::probing_line ( ruled.from, ruled.direction, ruled.distance, ruled.layers, world::entity ( ) );
		lathe::hit ignored;

		what.moment = ruled.moment;
		stock::bytes_copy ( &what.seer, &of.owned, 8 );
		client_side_probe ( &of, *of.in, what, &ignored, nullptr, 1 );

	}

	of.shots.tick = -1;
	of.seen_time = kept;
	of.shots.kept.back ( ).asked = true;

}

void net::client_side_view_begin ( client_side& of, double part ) {

	if ( of.peers.on ) {

		if ( of.peers.drawn )
			of.peers.drawn->blend = static_cast < float > ( part );

		return;

	}

	client_side_others ( of, of.view_time + part );
	client_side_figures ( of );

	double left = client_side_settled ( of, part );
	double place [ 3 ] = { };

	ahead_draw ( of, part );

	world::entity owned = client_side_owned ( of );
	rewind_saved kept;

	if ( !owned.valid ( ) || !client_side_place ( *of.in, owned, place ) )
		return;

	kept.who = owned;
	stock::bytes_copy ( kept.place, place, 24 );
	of.drawn.push ( kept );

	for ( int32_t i = 0; i < 3; i++ )
		place [ i ] += of.offset [ i ] * left;

	stock::bytes_copy ( world::world_write ( *of.in, owned, of.in->types.position ), place, 24 );

}

void net::client_side_view_end ( client_side& of ) {

	ahead_draw_end ( of );
	rewind_restore ( *of.in, of.drawn );
	of.drawn.clear ( );

	if ( of.peers.on )
		following_collect ( of );

}

void net::client_side_close ( client_side& of, int64_t now ) {

	if ( !of.open )
		return;

	endpoint_close ( of.link, now );
	of.open = false;

}

bool net::client_side_place ( const world::world& in, world::entity which, double* out ) {

	const uint8_t* cell = in.types.position >= 0 ? world::world_read ( in, which, in.types.position ) : nullptr;

	if ( !cell )
		return false;

	stock::bytes_copy ( out, cell, 24 );

	return true;

}
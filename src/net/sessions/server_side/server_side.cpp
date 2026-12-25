#include "net/sessions/server_side/server_side.h"
#include "net/prediction/ahead/ahead.h"
#include "net/sessions/ticking/ticking.h"
#include "net/replication/messages/messages.h"
#include "play/probing/probing.h"
#include "play/timing/timing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/strings/paths/paths.h"
#include "os/files/files/files.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/passage/passage.h"

bool net::server_side_open ( server_side& of, world::world& in, world::schedule& plan, const server_settings& settings, const os::net_address* at, wire_hub* hub, stock::text& why ) {

	of.in = &in;
	of.plan = &plan;
	of.settings = settings;
	of.tick = 0;
	of.clock = 0;
	of.length = 0;
	of.step = ticking_step ( in );
	of.random = lathe::random_settings ( );
	world::cells_resource ( in, in.types.random_settings, of.random );
	of.open = false;

	if ( !( of.step > 0.0 ) ) {

		why = stock::text ( "the world has no tick step; the server runs at the rate in the tick resource" );

		return false;

	}

	if ( !hub && !at ) {

		why = stock::text ( "no address to listen on" );

		return false;

	}

	int32_t places = stock::max ( settings.players, 1 ) + stock::max ( settings.watchers, 0 );

	if ( settings.together && ( settings.players > FRAMES_PLAYERS_MOST || settings.watch_delay > 0.0 || settings.hand_over ) ) {

		why = stock::text ( SERVER_SIDE_TOGETHER );

		return false;

	}

	link_settings linking = settings.link;

	linking.links_most = places + SEATING_LINKS_SPARE + ( settings.level.files.empty ( ) ? 0 : LEVELS_FETCHERS_MOST );

	if ( !( hub ? endpoint_open_hub ( of.link, linking, *hub, why ) : endpoint_open_socket ( of.link, linking, *at, why ) ) )
		return false;

	if ( settings.simulate )
		endpoint_simulate ( of.link, settings.conditions );

	endpoint_serve ( of.link );
	publisher_start ( of.replicas, in, places );
	of.volumes = volume_book ( );
	of.folds = fold_book ( );
	of.replicas.relevance = settings.relevance;

	int32_t every = stock::max ( settings.snapshot_every, 1 );
	int64_t late = settings.watchers > 0 ? stock::round_to_int64 ( settings.watch_delay / of.step ) : 0;

	delaying_start ( of.delayed, in, ( late + every - 1 ) / every * every, places );
	of.replicas.sight.hold = static_cast < uint32_t > ( SIGHT_HOLD / of.step / ( settings.snapshot_every > 0 ? settings.snapshot_every : 1 ) ) + 1;
	of.events = remote_box ( );
	of.events.catalog = &of.replicas.catalog;
	of.events.ids = &of.replicas.ids;
	of.events.flow = TYPES_FLOW_TO_CLIENTS;

	if ( !settings.together )
		remote_add ( plan, &of.events );

	int64_t step_ns = static_cast < int64_t > ( of.step * 1.0e9 );
	int32_t ticks = step_ns > 0 ? static_cast < int32_t > ( ( settings.history + step_ns - 1 ) / step_ns ) + 2 : 2;

	rewind_start ( of.history, ticks + settings.snapshot_every, settings.snapshot_every );
	of.seats.clear ( );
	of.seats.resize ( places );
	ordering_start ( of.order, places );
	of.doors.clear ( );
	of.doors.resize ( linking.links_most );

	for ( seat& one : of.seats )
		inputs_start ( one.inputs );

	of.open = true;

	return true;

}

double net::server_side_interval ( const server_side& of ) {

	return of.step / play::timing_speed_now ( of.settings.speed, of.in );

}

bool net::server_side_tick ( server_side& of, int64_t now ) {

	if ( !of.open || !of.in || !of.plan )
		return false;

	server_side_listen ( of, now );
	of.tick++;
	of.clock += of.length;
	of.length = static_cast < int64_t > ( server_side_interval ( of ) * 1.0e9 );
	causes_end ( of.causes, of.tick );

	if ( of.settings.together )
		return ordering_tick ( of, now );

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

	halting_note ( of.replicas.still, of.tick, of.plan->held );
	rewind_record ( of.history, *of.in, of.tick );
	server_side_lend ( of );
	ahead_tell ( *of.in );
	server_side_replicate ( of, now );
	server_side_heir ( of, now );
	endpoint_update ( of.link, now );

	return true;

}

void net::server_side_listen ( server_side& of, int64_t now ) {

	endpoint_update ( of.link, now );

	for ( const link_event& happened : of.link.events ) {

		door& one = of.doors [ happened.link ];

		if ( happened.kind == link_event_kind::CONNECTED ) {

			one = door ( );
			one.state = door_state::WAITING;
			one.due = now + SEATING_PATIENCE;

			continue;

		}

		if ( one.state == door_state::SEATED ) {

			seat& left = of.seats [ one.seat ];

			left.link = ENDPOINT_NONE;

			if ( happened.why == link_end::TIMED_OUT && left.ticketed && of.settings.held > 0 ) {

				server_side_lose ( of, one.seat, now );

			} else {

				server_side_empty ( of, one.seat );

			}

		}

		one = door ( );

	}

	of.link.events.clear ( );
	server_side_doors ( of, now );

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ ) {

		const seat& one = of.seats [ slot ];

		if ( one.removed || ( one.state == seat_state::AWAY && now >= one.until ) )
			server_side_remove ( of, slot, now );

	}

}

void net::server_side_doors ( server_side& of, int64_t now ) {

	delivered got;

	for ( int32_t at = 0; at < of.doors.count ( ); at++ ) {

		while ( of.doors [ at ].state != door_state::SHUT && endpoint_receive ( of.link, at, got ) ) {

			if ( of.doors [ at ].state == door_state::SEATED )
				server_side_message ( of, of.doors [ at ].seat, got.bytes, now );
			else if ( of.doors [ at ].state == door_state::WAITING )
				server_side_ask ( of, at, got.bytes, now );
			else if ( of.doors [ at ].state == door_state::FETCHING )
				server_side_piece ( of, at, got.bytes, now );

		}

		door& one = of.doors [ at ];

		if ( one.state == door_state::SHUT || one.state == door_state::SEATED || now < one.due )
			continue;

		if ( one.state != door_state::REFUSED ) {

			one = door ( );
			endpoint_disconnect ( of.link, at, now );

			continue;

		}

		of.scratch.clear ( );
		seating_refuse_write ( one.why, of.scratch );
		endpoint_send ( of.link, at, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );
		one.state = door_state::TOLD;
		one.due = now + SEATING_GOODBYE;

	}

}

void net::server_side_ask ( server_side& of, int32_t at, const stock::list < uint8_t >& bytes, int64_t now ) {

	door& one = of.doors [ at ];
	stock::pack_reader reader ( bytes.data ( ), bytes.count ( ) );
	join_message given;

	if ( !seating_read ( reader, given ) ) {

		one = door ( );
		endpoint_disconnect ( of.link, at, now );

		return;

	}

	uint8_t proof [ SHA256_SIZE ] = { };
	uint8_t host_proof [ SHA256_SIZE ] = { };
	const handshake_script& said = endpoint_link ( of.link, at )->script;

	seating_proof ( of.settings.password, said, proof );
	seating_proof ( of.settings.host_password, said, host_proof );
	one.state = door_state::REFUSED;

	int32_t known = -1;

	for ( int32_t slot = 0; slot < of.seats.count ( ) && given.returning && known < 0; slot++ )
		if ( of.seats [ slot ].ticketed && stock::sealing_same ( of.seats [ slot ].ticket, given.ticket, SEATING_TICKET_BYTES ) )
			known = slot;

	bool ticketed = of.host_expected && given.returning && stock::sealing_same ( of.host_ticket, given.ticket, SEATING_TICKET_BYTES );
	bool host = ticketed || ( !of.settings.host_password.empty ( ) && stock::sealing_same ( host_proof, given.proof, SHA256_SIZE ) );

	if ( !host && known < 0 && !of.settings.password.empty ( ) && !stock::sealing_same ( proof, given.proof, SHA256_SIZE ) ) {

		one.why = link_end::WRONG_PASSWORD;
		one.due = now + SEATING_PASSWORD_WAIT;

		return;

	}

	if ( given.fetching || !stock::bytes_equal ( given.level, of.settings.level.hash, SHA256_SIZE ) ) {

		server_side_offer ( of, at, given.fetching, now );

		return;

	}

	int32_t slot = known >= 0 ? known : server_side_seat ( of, given.watching );

	if ( slot >= 0 ) {

		server_side_sit ( of, slot, at, host, now );
		of.host_slot = ticketed ? slot : of.host_slot;

		return;

	}

	one.why = link_end::DENIED_FULL;
	one.due = now;

}

void net::server_side_offer ( server_side& of, int32_t at, bool fetching, int64_t now ) {

	door& one = of.doors [ at ];
	int32_t fetchers = 0;

	for ( const door& other : of.doors )
		fetchers += other.state == door_state::FETCHING ? 1 : 0;

	if ( fetching && ( fetchers >= LEVELS_FETCHERS_MOST || of.settings.level.files.empty ( ) ) ) {

		one.why = link_end::DENIED_FULL;
		one.due = now;

		return;

	}

	of.scratch.clear ( );
	levels_write ( of.settings.level, of.scratch );
	endpoint_send ( of.link, at, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );
	one.state = fetching ? door_state::FETCHING : door_state::TOLD;
	one.due = now + SEATING_PATIENCE;

	if ( fetching )
		endpoint_rate ( of.link, at, of.settings.level_rate );

}

void net::server_side_piece ( server_side& of, int32_t at, const stock::list < uint8_t >& bytes, int64_t now ) {

	door& one = of.doors [ at ];
	const reliable_sender& waiting = endpoint_link ( of.link, at )->reliable_out;
	stock::pack_reader reader ( bytes.data ( ), bytes.count ( ) );
	uint8_t piece [ LEVELS_PIECE ];
	level_place where;
	os::file from;
	int64_t got = 0;

	if ( !levels_ask_read ( reader, of.settings.level, where ) || waiting.backlog.count ( ) - waiting.backlog_read > CHANNELS_WINDOW ) {

		one = door ( );
		endpoint_disconnect ( of.link, at, now );

		return;

	}

	int32_t size = levels_piece_size ( of.settings.level, where );

	if ( from.open ( stock::path_join ( of.settings.root, of.settings.level.files [ where.file ].path ), os::file_mode::READ ) != os::file_error::NONE || from.read_at ( where.at, piece, size, got ) != os::file_error::NONE || got != size )
		return;

	of.scratch.clear ( );
	levels_piece_write ( where, piece, size, of.scratch );
	endpoint_send ( of.link, at, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );
	of.level_sent += size;
	one.due = now + SEATING_PATIENCE;

}

int32_t net::server_side_seat ( const server_side& of, bool watching ) {

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ )
		if ( of.seats [ slot ].state == seat_state::FREE && server_side_watching ( of, slot ) == watching && !( watching && of.delayed.broken ) )
			return slot;

	return -1;

}

void net::server_side_sit ( server_side& of, int32_t slot, int32_t at, bool host, int64_t now ) {

	seat& one = of.seats [ slot ];
	seat_state before = one.state;
	rights_held rights = before == seat_state::FREE ? rights_held ( ) : one.rights;

	rights.every = rights.every || host;

	if ( before == seat_state::TAKEN ) {

		if ( one.link != ENDPOINT_NONE )
			of.doors [ one.link ] = door ( );

		endpoint_disconnect ( of.link, one.link, now );

	}

	if ( cause* made = causes_add ( of.causes, cause_kind::SAT, slot ) )
		made->host = host;

	one = seat ( );
	one.state = seat_state::TAKEN;
	one.link = at;
	one.rights = rights;
	one.ticketed = endpoint_draw ( of.link, one.ticket, SEATING_TICKET_BYTES );
	inputs_start ( one.inputs );
	of.order.places [ slot ] = peer_place ( );

	if ( at != ENDPOINT_NONE )
		of.doors [ at ] = { door_state::SEATED, slot };

	publisher_join ( server_side_replicas ( of, slot ), slot );

	if ( !server_side_late ( of, slot ) )
		server_side_welcome ( of, slot );

	if ( before == seat_state::AWAY )
		server_side_tell ( of, slot, seat_news::BACK );
	else if ( before == seat_state::FREE && !server_side_watching ( of, slot ) )
		server_side_tell ( of, slot, seat_news::JOINED );

}

bool net::server_side_host ( server_side& of, join_message& out ) {

	of.host_expected = endpoint_draw ( of.link, of.host_ticket, SEATING_TICKET_BYTES );
	out.returning = of.host_expected;
	stock::bytes_copy ( out.ticket, of.host_ticket, SEATING_TICKET_BYTES );

	return of.host_expected;

}

void net::server_side_resume ( server_side& of, const heir_copy& from, int32_t host, bool left, int64_t now ) {

	of.tick = from.tick;
	of.host_slot = host;
	of.settings.held = of.settings.held > HEIRS_HELD_LEAST ? of.settings.held : HEIRS_HELD_LEAST;

	for ( int32_t slot = 0; slot < of.seats.count ( ) && slot < from.seats.count ( ); slot++ ) {

		const heir_seat& was = from.seats [ slot ];
		seat& one = of.seats [ slot ];

		if ( !was.taken )
			continue;

		one.state = seat_state::AWAY;
		one.until = left && slot == from.host ? now : now + of.settings.held;
		one.ticketed = was.ticketed;
		one.rights = was.rights;
		one.rights.every = one.rights.every || slot == host;
		stock::bytes_copy ( one.ticket, was.ticket, SEATING_TICKET_BYTES );

		if ( !was.away && !server_side_watching ( of, slot ) )
			ticking_tell ( *of.in, of.in->types.net_away, slot, true );

	}

}

void net::server_side_heir ( server_side& of, int64_t now ) {

	heir_sending& to = of.heir;

	if ( !of.settings.hand_over || of.host_slot < 0 )
		return;

	if ( to.slot < 0 || of.seats [ to.slot ].state != seat_state::TAKEN ) {

		bool told = to.next.known;

		to = heir_sending ( );

		for ( int32_t slot = 0; slot < of.seats.count ( ) && to.slot < 0; slot++ )
			if ( slot != of.host_slot && of.seats [ slot ].state == seat_state::TAKEN && !server_side_watching ( of, slot ) )
				to.slot = slot;

		for ( seat& one : of.seats )
			one.next_told = one.next_told && !told;

	}

	server_side_next ( of );

	if ( to.slot < 0 || now < to.due || ( !of.settings.together && server_side_replicas ( of, to.slot ).viewers [ to.slot ].acked == 0 ) )
		return;

	const link* over = endpoint_link ( of.link, of.seats [ to.slot ].link );

	if ( !over || reliable_waiting ( over->reliable_out ) > HEIRS_WAITING_MOST )
		return;

	heir_copy made;
	stock::pack_writer message;

	made.tick = of.tick;
	made.host = of.host_slot;
	world::binary_write_types ( *of.in, made.types );
	world::binary_write_state ( *of.in, made.state.bytes, &made.state.parts );

	for ( const seat& one : of.seats ) {

		heir_seat kept;

		kept.taken = one.state != seat_state::FREE;
		kept.away = one.state == seat_state::AWAY;
		kept.ticketed = one.ticketed;
		kept.rights = one.rights;
		stock::bytes_copy ( kept.ticket, one.ticket, SEATING_TICKET_BYTES );
		made.seats.push ( kept );

	}

	to.due = now + HEIRS_EVERY;

	if ( heirs_copy_write ( to.last, made, message ) && endpoint_send ( of.link, of.seats [ to.slot ].link, channel::RELIABLE, message.bytes.data ( ), message.bytes.count ( ) ) )
		to.last = stock::move ( made );

}

void net::server_side_heir_door ( server_side& of, stock::pack_reader& in ) {

	const link* over = endpoint_link ( of.link, of.seats [ of.heir.slot ].link );
	next_host& next = of.heir.next;
	heir_door given;

	if ( !over || next.known || !heirs_door_read ( in, given ) )
		return;

	next.known = true;
	next.beside = os::address_is_loopback ( over->peer );
	next.address = os::address_moved ( over->peer, given.port );
	stock::bytes_copy ( next.key, given.key, PACKETS_KEY_BYTES );

	for ( seat& one : of.seats )
		one.next_told = false;

}

void net::server_side_next ( server_side& of ) {

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ ) {

		seat& one = of.seats [ slot ];

		if ( one.next_told || !one.welcomed || one.state != seat_state::TAKEN || slot == of.host_slot || slot == of.heir.slot )
			continue;

		of.scratch.clear ( );
		heirs_next_write ( of.heir.next, of.scratch );
		one.next_told = endpoint_send ( of.link, one.link, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

	}

}

bool net::server_side_seat_ask ( void* given, const lathe::seat_request& one ) {

	server_side& of = *static_cast < server_side* > ( given );

	if ( one.slot < 0 || one.slot >= of.seats.count ( ) || of.seats [ one.slot ].state == seat_state::FREE )
		return false;

	seat& who = of.seats [ one.slot ];

	switch ( one.act ) {

		case lathe::seat_act::ALLOWED:
			return !of.settings.together && rights_has ( who.rights, one.right );

		case lathe::seat_act::ALLOW:
		case lathe::seat_act::FORBID:

			if ( rights_set ( who.rights, one.right, one.act == lathe::seat_act::ALLOW ) )
				who.rights_told = false;

			break;

		case lathe::seat_act::VOICE:

			who.voice.talks = one.talks;
			who.voice.hears = one.hears;

			break;

		case lathe::seat_act::REMOVE:

			who.removed = true;

			break;

	}

	return true;

}

void net::server_side_remove ( server_side& of, int32_t slot, int64_t now ) {

	int32_t at = of.seats [ slot ].link;

	if ( at != ENDPOINT_NONE )
		of.doors [ at ] = { door_state::REFUSED, -1, now, link_end::REMOVED };

	server_side_empty ( of, slot );

}

void net::server_side_empty ( server_side& of, int32_t slot ) {

	causes_add ( of.causes, cause_kind::LEFT, slot );
	of.seats [ slot ] = seat ( );
	publisher_leave ( server_side_replicas ( of, slot ), slot );

	if ( !server_side_watching ( of, slot ) )
		server_side_tell ( of, slot, seat_news::LEFT );

}

void net::server_side_tell ( server_side& of, int32_t slot, seat_news what ) {

	if ( of.settings.together )
		return frames_tell ( of.order.next, slot, what );

	bool away = what == seat_news::LOST || what == seat_news::BACK;

	ticking_tell ( *of.in, away ? of.in->types.net_away : of.in->types.net_peer, slot, what == seat_news::LOST || what == seat_news::JOINED );

}

bool net::server_side_watching ( const server_side& of, int32_t slot ) {

	return slot >= of.seats.count ( ) - stock::max ( of.settings.watchers, 0 );

}

void net::server_side_message ( server_side& of, int32_t slot, const stock::list < uint8_t >& bytes, int64_t now ) {

	if ( bytes.empty ( ) )
		return;

	seat& one = of.seats [ slot ];
	stock::pack_reader reader ( bytes.data ( ), bytes.count ( ) );

	if ( bytes [ 0 ] == MESSAGES_INPUT ) {

		input_message given;

		if ( !inputs_read ( reader, given ) )
			return;

		if ( !of.settings.together )
			publisher_ack ( server_side_replicas ( of, slot ), slot, given.snapshot, given.snapshot_bits );
		else if ( given.snapshot <= of.tick )
			of.order.places [ slot ].acked = stock::max ( of.order.places [ slot ].acked, static_cast < int64_t > ( given.snapshot ) );

		for ( const input_command& command : given.commands ) {

			bool timely = command.tick > of.tick && command.tick <= of.tick + INPUTS_RING / 2;

			if ( timely )
				one.newest = stock::max ( one.newest, command.tick );

			if ( !carrying_first ( one.carried, command.tick - command.jumped ) )
				continue;

			if ( timely && !inputs_at ( one.inputs, command.tick ) )
				server_side_given ( of, slot, command );
			else if ( carrying_changes ( command.given ) )
				server_side_overdue ( of, slot, command );

		}

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_SPOKEN )
		return server_side_spoken ( of, slot, reader, now );

	if ( of.settings.together ) {

		ordering_hear ( of, slot, reader, bytes [ 0 ], now );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_ACK ) {

		reader.u8 ( );

		uint64_t newest = reader.varint ( );
		uint32_t bits = reader.u32 ( );

		if ( !reader.failed && newest <= 0xFFFFFFFFull )
			publisher_ack ( server_side_replicas ( of, slot ), slot, static_cast < uint32_t > ( newest ), bits );

		return;

	}

	if ( bytes [ 0 ] == MESSAGES_HEIR_DOOR && slot == of.heir.slot )
		server_side_heir_door ( of, reader );
	else if ( bytes [ 0 ] == MESSAGES_EVENT )
		server_side_request ( of, slot, bytes );
	else if ( bytes [ 0 ] == MESSAGES_LENT )
		server_side_lent ( of, slot, bytes );

}

void net::server_side_lose ( server_side& of, int32_t slot, int64_t now ) {

	seat& left = of.seats [ slot ];

	causes_add ( of.causes, cause_kind::LOST, slot );
	left.state = seat_state::AWAY;
	left.until = now + of.settings.held;
	left.last = input_command ( );
	left.carried.waiting.clear ( );
	left.carried.kept = 0;
	publisher_leave ( server_side_replicas ( of, slot ), slot );
	server_side_tell ( of, slot, seat_news::LOST );

}

void net::server_side_repeat ( server_side& of, const cause& one, int64_t now ) {

	if ( one.slot >= of.seats.count ( ) )
		return;

	switch ( one.kind ) {

		case cause_kind::SAT:
			return server_side_sit ( of, one.slot, ENDPOINT_NONE, one.host, now );

		case cause_kind::LEFT:
			return server_side_empty ( of, one.slot );

		case cause_kind::LOST:
			return server_side_lose ( of, one.slot, now );

		case cause_kind::INPUT:
			return server_side_given ( of, one.slot, one.command );

		case cause_kind::REQUEST:
			return server_side_request ( of, one.slot, one.bytes );

		case cause_kind::LENT:
			return server_side_lent ( of, one.slot, one.bytes );

		case cause_kind::LATE:
			server_side_overdue ( of, one.slot, one.command );

	}

}

void net::server_side_given ( server_side& of, int32_t slot, const input_command& command ) {

	input_command kept = command;

	if ( cause* made = causes_add ( of.causes, cause_kind::INPUT, slot ) )
		made->command = command;

	input::moments_fit ( kept.given, of.settings.moments );
	inputs_put ( of.seats [ slot ].inputs, kept );

}

void net::server_side_overdue ( server_side& of, int32_t slot, const input_command& command ) {

	lathe::input kept = command.given;

	if ( cause* made = causes_add ( of.causes, cause_kind::LATE, slot ) )
		made->command = command;

	input::moments_fit ( kept, of.settings.moments );
	carrying_add ( of.seats [ slot ].carried, kept, command.tick - command.jumped, static_cast < double > ( command.view_tick ) + inputs_fraction ( command.view_fraction ) );

}

void net::server_side_lent ( server_side& of, int32_t slot, const stock::list < uint8_t >& bytes ) {

	stock::pack_reader reader ( bytes.data ( ), bytes.count ( ) );
	lent_state given;

	if ( !lending_read ( reader, given ) || given.tick > of.tick + INPUTS_RING / 2 )
		return;

	world::entity who = ids_local ( of.replicas.ids, given.net );

	for ( lent_entity& one : of.lent ) {

		if ( !( one.who == who ) || one.slot != slot || lending_slot ( *of.in, who ) != slot || given.tick <= one.tick )
			continue;

		if ( cause* made = causes_add ( of.causes, cause_kind::LENT, slot ) )
			made->bytes = bytes;

		if ( !lending_near ( *of.in, who, given, static_cast < double > ( given.tick - one.tick ) * of.step ) || !lending_put ( *of.in, who, given ) )
			lending_end ( *of.in, who );

		one.tick = given.tick;

	}

}

void net::server_side_lend ( server_side& of ) {

	lending_look ( of.lent, *of.in, of.tick );

	for ( const lent_entity& one : of.lent )
		if ( one.slot >= of.seats.count ( ) || of.seats [ one.slot ].state != seat_state::TAKEN )
			lending_end ( *of.in, one.who );

}

void net::server_side_request ( server_side& of, int32_t slot, const stock::list < uint8_t >& bytes ) {

	stock::pack_reader reader ( bytes.data ( ), bytes.count ( ) );

	if ( !remote_read ( reader, *of.in, of.events, slot, &of.seats [ slot ].rights ) )
		return;

	if ( cause* made = causes_add ( of.causes, cause_kind::REQUEST, slot ) )
		made->bytes = bytes;

}

void net::server_side_spoken ( server_side& of, int32_t slot, stock::pack_reader& in, int64_t now ) {

	spoken heard;

	if ( server_side_watching ( of, slot ) || !speaking_takes ( of.seats [ slot ].voice, now ) || !speaking_read ( in, heard ) || heard.bytes.count ( ) > of.settings.voice.bytes )
		return;

	heard.slot = slot;

	for ( int32_t to = 0; to < of.seats.count ( ); to++ ) {

		if ( !server_side_hears ( of, to, slot, heard.away ) )
			continue;

		of.scratch.clear ( );
		speaking_write ( heard, of.scratch );
		endpoint_send ( of.link, of.seats [ to ].link, channel::UNRELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

	}

}

bool net::server_side_hears ( const server_side& of, int32_t listener, int32_t speaker, uint8_t& away ) {

	const seat& to = of.seats [ listener ];

	if ( listener == speaker || to.state != seat_state::TAKEN || !to.welcomed || server_side_late ( of, listener ) || ( to.voice.hears & of.seats [ speaker ].voice.talks ) == 0 )
		return false;

	away = 0;

	if ( of.settings.voice.range <= 0.0f || server_side_watching ( of, listener ) || of.settings.together )
		return true;

	const viewer& ear = of.replicas.viewers [ listener ];
	const viewer& mouth = of.replicas.viewers [ speaker ];
	double x = ear.eye [ 0 ] - mouth.eye [ 0 ];
	double y = ear.eye [ 1 ] - mouth.eye [ 1 ];
	double z = ear.eye [ 2 ] - mouth.eye [ 2 ];
	double share = stock::sqrt ( x * x + y * y + z * z ) / of.settings.voice.range;

	if ( !ear.has_eye || !mouth.has_eye || !( share <= 1.0 ) )
		return false;

	away = static_cast < uint8_t > ( share * 255.0 );

	return true;

}

void net::server_side_inputs ( server_side& of ) {

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ ) {

		seat& one = of.seats [ slot ];

		if ( one.state == seat_state::FREE || server_side_watching ( of, slot ) )
			continue;

		const input_command* given = one.state == seat_state::TAKEN ? inputs_at ( one.inputs, of.tick ) : nullptr;

		if ( given ) {

			one.last = *given;
			one.applied = of.tick;

		} else {

			one.missing++;
			one.last.view_tick++;
			one.last.given.pressed = 0;
			input::moments_plain ( one.last.given );
			habits_forget ( one.hands );

		}

		server_side_presses ( of, slot, given != nullptr );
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

void net::server_side_presses ( server_side& of, int32_t slot, bool heard ) {

	seat& one = of.seats [ slot ];
	stock::list < odd_timing > found;

	if ( heard && of.settings.moments.on )
		habits_read ( one.hands, one.last.given, of.settings.moments.presses.whole, of.clock, of.length, found );

	if ( carrying_give ( one.carried, of.settings.moments.on, heard ? one.last.tick - one.last.jumped : -1, one.last.given ) || heard )
		input::pressing_refuse ( of.settings.moments.presses, one.watch, of.clock, of.length, one.last.given );

	one.odd += found.count ( );

	for ( odd_timing& each : found ) {

		each.tick = of.tick;
		each.slot = slot;
		ticking_odd ( *of.in, each );

		if ( of.odd.count ( ) == HABITS_KEPT )
			of.odd.remove ( 0 );

		of.odd.push ( each );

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
	publisher_capture ( of.replicas, *of.in, of.tick, of.step );
	rewind_figures_take ( of.history, of.replicas );

	int32_t every = of.settings.snapshot_every > 0 ? of.settings.snapshot_every : 1;
	bool sending = of.tick % every == 0;
	double pace = of.step / server_side_interval ( of );

	for ( const remote_out& one : of.events.out )
		for ( int32_t slot = 0; slot < of.seats.count ( ) && one.tick >= 0; slot++ )
			if ( server_side_tells ( of, one, slot ) )
				of.replicas.viewers [ slot ].answers++;

	if ( sending ) {

		for ( viewer& one : of.replicas.viewers ) {

			const link* over = endpoint_link ( of.link, of.seats [ one.slot ].link );
			double lead = over ? static_cast < double > ( rtt_value ( over->rtt ) ) * 2.0 / 1.0e9 * pace + of.step * every + SIGHT_LEAD : 0.0;

			one.lead = static_cast < float > ( stock::min ( lead, SIGHT_LEAD_MOST ) );

		}

		publisher_look ( of.replicas, *of.in );

	}

	for ( int32_t slot = 0; slot < of.seats.count ( ) && sending; slot++ ) {

		if ( !endpoint_connected ( of.link, of.seats [ slot ].link ) || server_side_late ( of, slot ) )
			continue;

		publisher_views ( of.replicas, *of.in, slot );
		server_side_snapshot ( of, slot );

	}

	for ( seat& one : of.seats ) {

		if ( one.state != seat_state::TAKEN || !one.welcomed || one.rights_told )
			continue;

		of.scratch.clear ( );
		rights_write ( one.rights, of.scratch );
		one.rights_told = endpoint_send ( of.link, one.link, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

	}

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ )
		if ( !server_side_late ( of, slot ) )
			server_side_scene ( of, slot, *of.in );

	for ( const outgoing& one : of.replicas.reliable )
		endpoint_send ( of.link, of.seats [ one.slot ].link, channel::RELIABLE, one.bytes.data ( ), one.bytes.count ( ) );

	of.replicas.reliable.clear ( );

	if ( sending )
		server_side_volumes ( of, false );

	for ( const remote_out& one : of.events.out ) {

		delaying_event ( of.delayed, one );
		of.scratch.clear ( );
		remote_write ( one, of.scratch );

		for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ )
			if ( server_side_tells ( of, one, slot ) )
				endpoint_send ( of.link, of.seats [ slot ].link, one.unreliable ? channel::UNRELIABLE : channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );

	}

	of.events.out.clear ( );

	if ( !sending || of.delayed.ticks <= 0 )
		return;

	delaying_keep ( of.delayed, *of.in, of.tick );
	server_side_delayed ( of );

}

void net::server_side_scene ( server_side& of, int32_t slot, const world::world& shown ) {

	seat& to = of.seats [ slot ];
	uint64_t name = 0;
	uint32_t changes = world::passage_changes ( shown, name );

	if ( to.state != seat_state::TAKEN || !to.welcomed )
		return;

	if ( to.scene != changes ) {

		of.scratch.clear ( );
		of.scratch.u8 ( MESSAGES_SCENE );
		of.scratch.u64 ( name );
		of.scratch.u32 ( changes );
		of.scratch.finish ( );

		if ( !endpoint_send ( of.link, to.link, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) ) )
			return;

		to.scene = changes;

	}

	server_side_beside ( of, slot, shown );

}

void net::server_side_beside ( server_side& of, int32_t slot, const world::world& shown ) {

	seat& to = of.seats [ slot ];
	world::own_beside all;
	uint32_t open = 0;

	if ( !world::cells_resource ( shown, shown.types.beside, all ) || to.beside == all.changes )
		return;

	for ( int32_t i = 0; i < BESIDE_MOST; i++ )
		if ( all.names [ i ] != 0 )
			open |= 1u << i;

	of.scratch.clear ( );
	of.scratch.u8 ( MESSAGES_BESIDE );
	of.scratch.u32 ( all.changes );
	of.scratch.u32 ( open );

	for ( int32_t i = 0; i < BESIDE_MOST; i++ ) {

		if ( all.names [ i ] == 0 )
			continue;

		of.scratch.u64 ( all.names [ i ] );
		of.scratch.u32 ( static_cast < uint32_t > ( all.pace [ i ] ) );
		of.scratch.u32 ( all.opened [ i ] );

	}

	of.scratch.finish ( );

	if ( endpoint_send ( of.link, to.link, channel::RELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) ) )
		to.beside = all.changes;

}

void net::server_side_snapshot ( server_side& of, int32_t slot ) {

	const seat& to = of.seats [ slot ];
	publisher& from = server_side_replicas ( of, slot );
	double share = static_cast < double > ( endpoint_link ( of.link, to.link )->pace.rate ) * server_side_interval ( of ) * stock::max ( of.settings.snapshot_every, 1 );
	int32_t budget = stock::clamp ( static_cast < int32_t > ( share ), SERVER_SIDE_BUDGET_LEAST, LINKS_SINGLE_MOST );

	publisher_write ( from, slot, server_side_late ( of, slot ) ? of.delayed.tick : of.tick, static_cast < uint32_t > ( to.newest < 0 ? 0 : to.newest ), budget, of.scratch );
	endpoint_send ( of.link, to.link, channel::UNRELIABLE, of.scratch.bytes.data ( ), of.scratch.bytes.count ( ) );
	of.snapshots++;
	of.snapshot_bytes += of.scratch.bytes.count ( );
	of.last_snapshot = of.scratch.bytes.count ( );

}

void net::server_side_volumes ( server_side& of, bool late ) {

	publisher& from = late ? of.delayed.replicas : of.replicas;
	const world::world& in = late ? of.delayed.in : *of.in;
	volume_book& book = late ? of.delayed.volumes : of.volumes;
	fold_book& folds = late ? of.delayed.folds : of.folds;
	int64_t tick = late ? of.delayed.tick : of.tick;
	stock::list < stock::pack_writer > messages;

	volumes_look ( book, from, in );
	folds_look ( folds, from, in );

	for ( int32_t slot = 0; slot < of.seats.count ( ) && !( book.rows.empty ( ) && folds.rows.empty ( ) ); slot++ ) {

		const link* over = endpoint_link ( of.link, of.seats [ slot ].link );

		if ( server_side_late ( of, slot ) != late || !endpoint_connected ( of.link, of.seats [ slot ].link ) || !over )
			continue;

		bool behind = over->reliable_out.backlog.count ( ) - over->reliable_out.backlog_read > 0;

		volumes_tell ( book, from, in, slot, behind ? 0 : VOLUMES_BYTES, messages );

		for ( const stock::pack_writer& one : messages )
			endpoint_send ( of.link, of.seats [ slot ].link, channel::RELIABLE, one.bytes.data ( ), one.bytes.count ( ) );

		if ( behind )
			continue;

		folds_tell ( folds, from, in, slot, tick, of.step, messages );

		for ( const stock::pack_writer& one : messages )
			endpoint_send ( of.link, of.seats [ slot ].link, channel::RELIABLE, one.bytes.data ( ), one.bytes.count ( ) );

	}

}

void net::server_side_delayed ( server_side& of ) {

	stock::list < int32_t > to;

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ ) {

		seat& one = of.seats [ slot ];

		if ( one.state != seat_state::FREE && server_side_late ( of, slot ) && of.delayed.broken )
			one.removed = true;
		else if ( server_side_late ( of, slot ) && endpoint_connected ( of.link, one.link ) )
			to.push ( slot );

	}

	if ( to.empty ( ) || !delaying_show ( of.delayed, of.tick, of.replicas.still ) )
		return;

	publisher& from = of.delayed.replicas;
	stock::list < uint8_t > events;
	stock::list < uint8_t > message;
	bool unreliable = false;

	from.load = of.replicas.load;
	world::reel_beside ( of.delayed.view, events );

	for ( int32_t slot : to ) {

		if ( !of.seats [ slot ].welcomed )
			server_side_welcome ( of, slot );

		server_side_scene ( of, slot, of.delayed.in );
		publisher_views ( from, of.delayed.in, slot );
		server_side_snapshot ( of, slot );

	}

	for ( const outgoing& one : from.reliable )
		endpoint_send ( of.link, of.seats [ one.slot ].link, channel::RELIABLE, one.bytes.data ( ), one.bytes.count ( ) );

	from.reliable.clear ( );
	server_side_volumes ( of, true );

	for ( stock::pack_reader reader ( events.data ( ), events.count ( ) ); delaying_told ( reader, unreliable, message ); )
		for ( int32_t slot : to )
			endpoint_send ( of.link, of.seats [ slot ].link, unreliable ? channel::UNRELIABLE : channel::RELIABLE, message.data ( ), message.count ( ) );

}

bool net::server_side_late ( const server_side& of, int32_t slot ) {

	return of.delayed.ticks > 0 && server_side_watching ( of, slot );

}

net::publisher& net::server_side_replicas ( server_side& of, int32_t slot ) {

	return server_side_late ( of, slot ) ? of.delayed.replicas : of.replicas;

}

bool net::server_side_tells ( const server_side& of, const remote_out& one, int32_t slot ) {

	return of.seats [ slot ].state == seat_state::TAKEN && !server_side_late ( of, slot ) && ( one.target < 0 || one.target == slot );

}

void net::server_side_welcome ( server_side& of, int32_t slot ) {

	stock::pack_writer message;

	message.u8 ( MESSAGES_WELCOME );
	message.u64 ( of.replicas.catalog.hash );
	message.f64 ( of.step );
	message.f64 ( of.settings.speed );
	message.u64 ( of.random.seed );
	message.varint ( static_cast < uint64_t > ( server_side_late ( of, slot ) ? of.delayed.tick : of.tick ) );
	message.varint ( static_cast < uint64_t > ( slot ) );
	message.varint ( static_cast < uint64_t > ( stock::max ( of.settings.players, 1 ) ) );
	message.varint ( static_cast < uint64_t > ( of.settings.snapshot_every > 0 ? of.settings.snapshot_every : 1 ) );
	message.flag ( of.settings.moments.on );
	message.varint ( static_cast < uint64_t > ( of.settings.moments.most ) );
	message.flag ( server_side_watching ( of, slot ) );
	message.flag ( of.settings.together );
	message.varint ( static_cast < uint64_t > ( of.settings.input_delay ) );
	message.varint ( static_cast < uint64_t > ( of.settings.guesses ) );
	message.raw ( of.seats [ slot ].ticket, SEATING_TICKET_BYTES );
	message.finish ( );
	of.seats [ slot ].welcomed = endpoint_send ( of.link, of.seats [ slot ].link, channel::RELIABLE, message.bytes.data ( ), message.bytes.count ( ) );

}

void net::server_side_close ( server_side& of, int64_t now ) {

	if ( !of.open )
		return;

	endpoint_close ( of.link, now );
	of.open = false;

}

bool net::server_side_seen ( server_side& of, world::entity seer, float moment, int32_t& owner, double& when, bool& limited ) {

	const uint8_t* tag = of.in && of.in->types.net_entity >= 0 ? world::world_read ( *of.in, seer, of.in->types.net_entity ) : nullptr;

	owner = -1;

	if ( tag )
		stock::bytes_copy ( &owner, tag + 4, 4 );

	if ( owner < 0 || owner >= of.seats.count ( ) || !of.seats [ owner ].viewing )
		return false;

	const seat& one = of.seats [ owner ];
	double part = stock::clamp ( static_cast < double > ( moment ), 0.0, 1.0 );
	double oldest = static_cast < double > ( of.tick - 1 ) + part - static_cast < double > ( of.settings.history ) / 1.0e9 / server_side_interval ( of );

	when = stock::min ( carrying_seen ( one.carried, part, static_cast < double > ( one.view_tick ) + one.view_fraction ), static_cast < double > ( of.tick - 1 ) + part );
	limited = when < oldest;

	if ( limited )
		of.history.clamped.add ( 1 );

	when = stock::max ( when, oldest );

	return true;

}

bool net::server_side_ray ( server_side& of, world::entity seer, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, float moment, lathe::hit& out ) {

	lathe::probe what = play::probing_line ( from, direction, distance, layers, ignore );

	what.moment = moment;
	stock::bytes_copy ( &what.seer, &seer, 8 );
	out = lathe::hit ( );

	return server_side_probe ( &of, *of.in, what, &out, nullptr, 1 ) > 0;

}

bool net::server_side_parts ( server_side& of, const lathe::part_ray& ray, lathe::part_hit& out ) {

	world::entity seer;
	int32_t owner = -1;
	double when = 0.0;
	bool limited = false;

	stock::bytes_copy ( &seer, &ray.seer, 8 );

	if ( !server_side_seen ( of, seer, ray.moment, owner, when, limited ) )
		return play::hitting_parts ( *of.in, ray, out );

	shot fired = shots_start ( of.tick, owner, ray.moment, &ray.from.x, &ray.direction.x, ray.distance, SHOTS_PARTS );
	bool hit = rewind_parts ( of.history, *of.in, when, of.step, of.replicas.still, ray, out, of.shots.on ? &fired : nullptr );

	server_side_fired ( of, fired, limited );

	return hit;

}

void net::server_side_fired ( server_side& of, shot& fired, bool limited ) {

	if ( !of.shots.on )
		return;

	fired.limited = fired.limited || limited;
	shots_add ( of.shots, fired );

}

bool net::server_side_parts_given ( void* given, world::world& in, const lathe::part_ray& ray, lathe::part_hit& out ) {

	server_side* of = static_cast < server_side* > ( given );

	return of && of->in == &in ? server_side_parts ( *of, ray, out ) : play::hitting_parts ( in, ray, out );

}

int32_t net::server_side_probe ( void* given, world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	server_side* of = static_cast < server_side* > ( given );
	world::entity seer;
	int32_t owner = -1;
	double when = 0.0;
	bool limited = false;

	stock::bytes_copy ( &seer, &what.seer, 8 );

	if ( !of || of->in != &in || !server_side_seen ( *of, seer, what.moment, owner, when, limited ) )
		return play::probing_run ( in, what, hits, passages, most );

	if ( !shots_wants ( of->shots, what ) )
		return rewind_probe ( of->history, in, when, play::probing_ignored ( what ), what, hits, passages, most, nullptr );

	shot fired = shots_start ( of->tick, owner, what.moment, &what.from.x, &what.direction.x, what.distance, what.layers );
	int32_t found = rewind_probe ( of->history, in, when, play::probing_ignored ( what ), what, hits, passages, most, &fired );

	server_side_fired ( *of, fired, limited );

	return found;

}

int32_t net::server_side_clients ( const server_side& of ) {

	int32_t count = 0;

	for ( int32_t slot = 0; slot < of.seats.count ( ); slot++ )
		count += of.seats [ slot ].state == seat_state::TAKEN && !server_side_watching ( of, slot ) ? 1 : 0;

	return count;

}
#include "tests/sessions_tests/sessions_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "program/dedicated/dedicated.h"
#include "workshop/networking/networking.h"
#include "net/sessions/rules/rules.h"
#include "workshop/views/profiler/profiler.h"
#include "tools/profiler/saving/saving.h"
#include "world/resources/resources.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::sessions_prepare ( sessions_world& made, bool server ) {

	world::world_start ( made.in );
	prediction_types ( made.in );

	if ( server ) {

		double step = 1.0 / PREDICTION_RATE;

		stock::bytes_copy ( world::resource_add ( made.in, made.in.types.tick ), &step, 8 );

	}

	world::system_record move;

	move.name = stock::text ( "test_move" );
	move.run = prediction_move;
	move.module = -1;
	world::schedule_add ( made.plan, move );

}

world::entity tests::sessions_avatar ( world::world& in, int32_t slot ) {

	const int32_t types [ 5 ] = { in.types.position, in.types.rotation, in.types.net_entity, in.types.net_input, world::types_find ( in.types, "test::runner" ) };
	world::entity made = world::world_create_with ( in, types, 5 );

	stock::bytes_copy ( world::world_write ( in, made, in.types.net_entity ) + 4, &slot, 4 );

	return made;

}

void tests::serve_reads_its_address_options ( check& report ) {

	stock::list < stock::text > given;
	os::net_address at;
	stock::text why;

	given.push ( stock::text ( "lathe" ) );
	given.push ( stock::text ( "serve" ) );
	report.expect ( program::dedicated_address ( given, at, why ) && os::address_print ( at ) == "127.0.0.1:27015", "a server listens on loopback port 27015 unless told otherwise" );
	given.push ( stock::text ( "--port" ) );
	given.push ( stock::text ( "28000" ) );
	report.expect ( program::dedicated_address ( given, at, why ) && at.port == 28000 && os::address_is_loopback ( at ), "--port picks the port" );
	given.push ( stock::text ( "--public" ) );
	report.expect ( program::dedicated_address ( given, at, why ) && os::address_is_every ( at ) && at.port == 28000, "--public listens on every interface" );
	given [ 3 ] = stock::text ( "70000" );
	report.expect ( !program::dedicated_address ( given, at, why ) && why.find ( "65535" ) >= 0, "a port out of range is refused with the range" );

}

void tests::a_server_keeps_its_key_in_a_file ( check& report ) {

	stock::text folder;
	stock::text why;
	uint8_t first [ PACKETS_KEY_BYTES ] = { };
	uint8_t again [ PACKETS_KEY_BYTES ] = { };

	if ( !report.expect ( os::folder_temp_make ( "lathe-identity", folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( folder, "server.key" );

	report.expect ( program::dedicated_identity ( path, first, why ) && net::handshake_key_given ( first ), "a server without a key draws one" );
	report.expect ( program::dedicated_identity ( path, again, why ) && stock::bytes_equal ( first, again, PACKETS_KEY_BYTES ), "and has the same the next time" );
	os::file_save ( path, "not a key", 9 );
	report.expect ( !program::dedicated_identity ( path, again, why ) && why.ends ( "holds something other than a key" ), why.get ( ) );
	os::folder_remove_tree ( folder );

}

void tests::editor_plays_a_server_and_clients_in_process ( check& report ) {

	world::world authored;
	workshop::network_play playing;
	stock::list < code::module_entry > modules;
	workshop::network_setup setup;
	stock::text why;

	world::world_start ( authored );

	const int32_t types [ 3 ] = { authored.types.position, authored.types.rotation, authored.types.net_entity };

	for ( int32_t i = 0; i < 3; i++ )
		world::world_create_with ( authored, types, 3 );

	setup.conditions.delay = 50000000ll;
	setup.conditions.jitter = 5000000ll;
	setup.conditions.loss = 0.02f;
	setup.conditions.seed = 9;
	setup.time.rate = 128;
	setup.time.moments.most = 12;

	if ( !report.expect ( workshop::networking_begin ( playing, authored, modules, setup, why ), why.empty ( ) ? "the editor starts a server and two clients" : why.get ( ) ) )
		return;

	for ( int32_t t = 0; t < setup.time.rate * 2; t++ )
		workshop::networking_tick ( playing, nullptr );

	stock::text said = workshop::networking_report ( playing );
	int32_t mirrored = 0;

	for ( match::joined* guest : playing.guests )
		mirrored += guest->session.welcomed && guest->session.replicas.spawns == 3 ? 1 : 0;

	report.same ( net::server_side_clients ( playing.served->server ), 2, "both clients join over the in-process network" );
	report.expect ( playing.served->server.step == 1.0 / 128.0 && playing.guests [ 1 ]->session.step == 1.0 / 128.0 && playing.guests [ 1 ]->session.moments.most == 12, "server and clients run at the project's 128 ticks a second and keep its 12 changes a tick" );
	report.same ( mirrored, 2, "and each holds the three replicated entities of the scene, from the server and not from its own copy" );
	report.expect ( said.find ( "player 2 rtt" ) >= 0 && said.find ( "corrections" ) >= 0, stock::text ( stock::writer ( ).add ( "the status tells each connection's round trip, loss, rates, snapshot and corrections: " ).add ( said ).get ( ) ).get ( ) );

	workshop::networking_end ( playing );
	report.expect ( !playing.running && playing.guests.empty ( ) && !playing.served, "and stopping throws it all away" );

}

void tests::the_game_view_shows_every_player ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::list < gui::node > pictures;
	stock::writer said;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	fonts::pixel_font_open ( bytes, font );
	game.players = 2;
	at.doc = &bench.doc;
	at.game = &game;
	workshop::journal_add ( bench.doc, workshop::journal_create ( bench.doc ), "net_entity" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	const char* controls = "lathe actions 1\naction move stick move\nbind move keys \"A\" \"D\" \"W\" \"S\"\n";
	stock::text why;

	if ( !report.expect ( play::play_controls ( made.play, controls, stock::text ( controls ).size ( ), why ), why.get ( ) ) )
		return;

	if ( !report.expect ( workshop::actions_command ( registry, at, "play_start" ).fine && made.network.running, "two players play" ) )
		return;

	workshop::shell_play_ticks ( made, 60 );
	report.expect ( workshop::actions_command ( registry, at, "view_show view=game" ).fine, "the Game view opens" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.given >= made.tiles && one.given < made.tiles + PROJECT_PLAYERS_MOST )
			pictures.push ( one );

	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Player 1" ) && shell_node ( made, gui::node_kind::TEXT, "Player 2" ), "each player is named" );

	if ( !report.expect ( pictures.count ( ) == 2, "and has a picture" ) )
		return;

	report.expect ( pictures [ 0 ].width > 40.0f && stock::abs ( pictures [ 0 ].width - pictures [ 1 ].width ) <= 1.0f && pictures [ 0 ].height == pictures [ 1 ].height && pictures [ 0 ].x + pictures [ 0 ].width <= pictures [ 1 ].x, "the pictures are as large as each other and side by side" );
	workshop::networking_describe ( *made.network.guests [ 1 ], said );
	report.expect ( stock::text ( said.get ( ) ).starts ( "rtt " ) && shell_node ( made, gui::node_kind::TEXT, said.get ( ) ), "with the numbers of its own connection above it" );
	report.same ( made.network.steered, 0, "the first player is steered to begin with" );
	shell_frame_at ( made, &pictures [ 1 ], true );
	shell_frame_at ( made, &pictures [ 1 ], false );
	report.expect ( made.network.steered == 1 && made.captured, "a click on the second picture steers the second player" );
	report.expect ( &workshop::shell_steered ( made ) == made.network.guests [ 1 ]->play, "whose game now takes the keys and the mouse" );
	report.expect ( workshop::actions_command ( registry, at, "play_stop" ).fine, "play stops" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( !shell_node ( made, gui::node_kind::TEXT, "Player 2" ), "and one picture is left" );

}

void tests::network_settings_are_kept_checked_and_used ( check& report ) {

	net::session_rules rules;
	net::session_rules read;
	net::server_settings serving;
	net::client_settings joining;
	stock::lines_writer plain;
	stock::lines_writer written;
	stock::lines_document document;
	stock::text why;

	net::rules_write ( rules, plain );
	report.same ( plain.out.size ( ), 0, "a project with the settings it started with has no network line" );
	report.expect ( net::rules_set ( rules, "rewind_most", "120", why ) && net::rules_set ( rules, "drawn_behind", "1.5", why ) && net::rules_set ( rules, "drawn_behind_most", "90", why ) && net::rules_set ( rules, "server_players", "64", why ) && net::rules_set ( rules, "client_rate", "20", why ) && net::rules_set ( rules, "snapshot_every", "2", why ) && net::rules_set ( rules, "send_distance", "80", why ), "each is set by name" );
	net::rules_write ( rules, written );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && net::rules_read ( document, 0, read, why ) && read.rewind == 120.0 && read.behind == 1.5 && read.players == 64.0 && read.rate == 20.0 && read.every == 2.0 && read.distance == 80.0, "and read back from the project's line" );
	net::rules_serve ( read, serving );
	net::rules_join ( read, joining );
	report.expect ( serving.players == 64 && serving.history == 120000000ll && serving.snapshot_every == 2 && serving.relevance == 80.0f && joining.delay == 1.5 && joining.delay_most == 0.09, "a server and its clients run by them" );
	report.expect ( serving.link.rate_most == 20000 && serving.link.rate_start == 20000, "and a client never starts above its most bytes a second" );

	const char* refused [ 5 ] [ 2 ] = { { "rewind_most", "-1" }, { "rewind_most", "10.5" }, { "server_players", "0" }, { "drawn_behind", "two" }, { "client_rate", "1" } };

	for ( const auto& one : refused )
		report.expect ( !net::rules_set ( rules, one [ 0 ], one [ 1 ], why ) && why.find ( " from " ) > 0, why.get ( ) );

	const char* broken [ 3 ] = { "network rewind_most", "network rewind_far 3", "network snapshot_every 65" };

	for ( const char* line : broken )
		report.expect ( stock::lines_read ( line, stock::length ( line ), document ) && !net::rules_read ( document, 0, read, why ), line );

	report.expect ( rules.rewind == 120.0 && read.every == 2.0, "and a refused value changes nothing" );

}

void tests::hosted_play_takes_every_press_once ( check& report ) {

	world::world authored;
	play::play_state first;
	workshop::network_play playing;
	stock::list < code::module_entry > modules;
	workshop::network_setup setup;
	input::device_frame held;
	input::device_change key;
	const char* text = "lathe actions 1\naction fire button 0\nbind fire key \"J\"\n";
	stock::text why;

	world::world_start ( authored );
	setup.conditions.delay = 40000000ll;
	setup.conditions.jitter = 15000000ll;
	setup.conditions.seed = 31;
	setup.time.rate = 64;
	setup.first = &first;

	if ( !report.expect ( play::play_controls ( first, text, stock::length ( text ), why ) && workshop::networking_begin ( playing, authored, modules, setup, why ), why.get ( ) ) )
		return;

	key.kind = input::change_kind::KEY;
	key.code = static_cast < int32_t > ( input::devices_key_named ( "J" ) );

	const int64_t step = 15625000ll;
	const int64_t apart = 21000000ll;
	const net::client_side& session = playing.guests [ 0 ]->session;
	int64_t clock = 5000000000000ll;
	int64_t next = clock + step * 64;
	int64_t seen = 0;
	int32_t made = 0;
	int32_t downs = 0;
	int32_t ups = 0;

	for ( int32_t t = 0; t < 64 * 5; t++ ) {

		for ( ; next < clock + step && made < 300; next += apart / 2 ) {

			key.down = made % 2 == 0;
			key.time = next;
			input::stamps_add ( held.changes, key );
			held.keys [ key.code ] = key.down;
			made++;

		}

		input::stamps_window ( held.changes, clock, step );
		workshop::networking_tick ( playing, &held );
		clock += step;
		input::stamps_prune ( held.changes, workshop::networking_unread ( playing, clock ) );

		for ( ; seen < session.tick; seen++ ) {

			const net::input_command* command = net::inputs_at ( session.commands, seen + 1 );

			for ( uint32_t e = 0; command && e < command->given.event_count; e++ ) {

				downs += command->given.events [ e ].down != 0 ? 1 : 0;
				ups += command->given.events [ e ].down == 0 ? 1 : 0;

			}

		}

	}

	report.expect ( session.welcomed && playing.guests [ 1 ]->play->controlled, "both players join and have the game's keys" );
	report.expect ( made == 300 && downs == 150 && ups == 150, stock::text ( stock::writer ( ).add ( "150 presses, one every 21 ms while the client's clock speeds up and slows down, reach its commands once each: " ).number ( downs ).add ( " down and " ).number ( ups ).add ( " up" ).get ( ) ).get ( ) );
	report.same ( static_cast < int32_t > ( first.lost_changes ), 0, "and none is reported lost" );

}

void tests::sessions_speed ( world::world& in, float speed ) {

	lathe::flow told;

	told.speed = speed;
	stock::bytes_copy ( world::resource_add ( in, in.types.flow ), &told, sizeof ( told ) );

}

void tests::sessions_short_presses ( check& report, int32_t rate, bool together ) {

	world::world authored;
	play::play_state first;
	workshop::network_play playing;
	stock::list < code::module_entry > modules;
	workshop::network_setup setup;
	input::device_frame held;
	input::device_change key;
	stock::random_state dice = stock::random_seeded ( static_cast < uint64_t > ( rate ) );
	const char* text = "lathe actions 1\naction fire button 0\nbind fire key \"J\"\n";
	stock::text why;

	world::world_start ( authored );
	setup.rules.together = together ? 1.0 : 0.0;
	setup.conditions.delay = 40000000ll;
	setup.conditions.jitter = 15000000ll;
	setup.conditions.loss = 0.05f;
	setup.conditions.seed = 31;
	setup.time.rate = rate;
	setup.first = &first;

	if ( !report.expect ( play::play_controls ( first, text, stock::length ( text ), why ) && workshop::networking_begin ( playing, authored, modules, setup, why ), why.get ( ) ) )
		return;

	key.kind = input::change_kind::KEY;
	key.code = static_cast < int32_t > ( input::devices_key_named ( "J" ) );

	net::server_side& server = playing.served->server;
	net::client_side& session = playing.guests [ 0 ]->session;
	const int64_t began = 5000000000000ll;
	const int64_t second = 1000000000ll;
	int64_t clock = began;
	int64_t next = began + second * 2;
	int32_t made = 0;
	int32_t downs = 0;
	int32_t ups = 0;
	int64_t before = 0;

	while ( clock < began + second * 12 ) {

		int64_t step = static_cast < int64_t > ( net::server_side_interval ( server ) * 1.0e9 );
		int64_t reached = ( clock - began ) / second;

		for ( ; next < clock + step && next < began + second * 10; next += 30000000ll + stock::random_below ( dice, 30000000 ) ) {

			key.time = next;
			key.down = true;
			input::stamps_add ( held.changes, key );
			key.time = next + 3000000ll;
			key.down = false;
			input::stamps_add ( held.changes, key );
			made++;

		}

		if ( reached != before && ( reached == 3 || reached == 5 || reached == 6 ) )
			sessions_speed ( *playing.served->play.in, reached == 3 ? 0.5f : reached == 5 ? 2.0f : 1.0f );

		if ( reached != before && ( reached == 7 || reached == 8 ) ) {

			setup.conditions.delay = reached == 7 ? 400000000ll : 40000000ll;
			net::endpoint_simulate ( session.link, setup.conditions );

		}

		before = reached;
		input::stamps_window ( held.changes, clock, step );
		workshop::networking_tick ( playing, &held );
		clock += step;
		input::stamps_prune ( held.changes, workshop::networking_unread ( playing, clock ) );

		const lathe::input& taken = server.seats [ session.slot < 0 ? 0 : session.slot ].last.given;

		for ( uint32_t e = 0; e < taken.event_count; e++ ) {

			downs += taken.events [ e ].action == 0 && taken.events [ e ].down != 0 ? 1 : 0;
			ups += taken.events [ e ].action == 0 && taken.events [ e ].down == 0 ? 1 : 0;

		}

	}

	const net::seat& seat = server.seats [ session.slot ];

	report.expect ( seat.missing > 0 && session.resyncs > 0, stock::writer ( ).add ( "at " ).number ( rate ).add ( together ? " ticks a second, run together, " : " ticks a second " ).number ( seat.missing ).add ( " commands come too late and the player's game jumps " ).number ( session.resyncs ).add ( " times" ).get ( ) );
	report.expect ( made > 150 && downs == made && ups == made, stock::writer ( ).add ( "and the server still sees each of " ).number ( made ).add ( " presses of 3 ms once: " ).number ( downs ).add ( " down and " ).number ( ups ).add ( " up" ).get ( ) );
	report.same ( static_cast < int32_t > ( first.lost_changes ), 0, "none is reported lost" );
	report.expect ( workshop::networking_again ( playing, authored, modules, why ) && workshop::networking_now ( playing ) == playing.now, "and a game started again starts its clock again" );

}

void tests::presses_shorter_than_a_tick_reach_the_server_once ( check& report ) {

	const int32_t rates [ 3 ] = { 20, 64, 128 };

	for ( int32_t rate : rates )
		for ( int32_t together = 0; together < 2; together++ )
			sessions_short_presses ( report, rate, together != 0 );

}

void tests::frames_slower_than_ticks_take_every_press_once ( check& report ) {

	world::world authored;
	play::play_state first;
	workshop::network_play playing;
	stock::list < code::module_entry > modules;
	workshop::network_setup setup;
	input::device_frame held;
	input::device_change key;
	const char* text = "lathe actions 1\naction fire button 0\nbind fire key \"J\"\n";
	stock::text why;

	world::world_start ( authored );
	setup.conditions.delay = 40000000ll;
	setup.conditions.jitter = 5000000ll;
	setup.conditions.seed = 31;
	setup.time.rate = 128;
	setup.first = &first;

	if ( !report.expect ( play::play_controls ( first, text, stock::length ( text ), why ) && workshop::networking_begin ( playing, authored, modules, setup, why ), why.get ( ) ) )
		return;

	const int64_t frame = 25000000ll;
	const int64_t tick = 7812500ll;
	const int64_t second = 1000000000ll;
	match::joined& guest = *playing.guests [ 0 ];
	int64_t began = playing.now;
	int64_t due = began;
	int64_t next = began + second * 2;
	int32_t made = 0;
	int32_t downs = 0;
	int32_t ups = 0;
	int32_t most = 0;

	key.kind = input::change_kind::KEY;
	key.code = static_cast < int32_t > ( input::devices_key_named ( "J" ) );

	for ( int64_t now = began; now < began + second * 8; now += frame ) {

		for ( ; due <= now; due += tick ) {

			match::hosted_tick ( *playing.served, due );

			const lathe::input& taken = playing.served->server.seats [ stock::max ( guest.session.slot, 0 ) ].last.given;

			for ( uint32_t e = 0; e < taken.event_count; e++ ) {

				downs += taken.events [ e ].action == 0 && taken.events [ e ].down != 0 ? 1 : 0;
				ups += taken.events [ e ].action == 0 && taken.events [ e ].down == 0 ? 1 : 0;

			}

		}

		for ( ; next < now && next < began + second * 7; next += 37000000ll ) {

			key.time = next;
			key.down = true;
			input::stamps_add ( held.changes, key );
			key.time = next + 3000000ll;
			key.down = false;
			input::stamps_add ( held.changes, key );
			made++;

		}

		int64_t before = guest.session.tick;

		match::joined_update ( guest, now, &held, 0 );
		most = now > began + second ? stock::max ( most, static_cast < int32_t > ( guest.session.tick - before ) ) : 0;
		input::stamps_prune ( held.changes, guest.session.sampled_to );

	}

	report.expect ( most >= 3, "at 128 ticks and 40 frames a second a frame runs three or four ticks" );
	report.expect ( made == 136 && downs == made && ups == made, stock::writer ( ).add ( "and each of " ).number ( made ).add ( " presses of 3 ms reaches the server once: " ).number ( downs ).add ( " down and " ).number ( ups ).add ( " up" ).get ( ) );

}

void tests::play_hosts_the_players_of_the_project ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	fonts::pixel_font_open ( bytes, font );
	game.players = 2;
	at.doc = &bench.doc;
	at.game = &game;
	workshop::journal_add ( bench.doc, workshop::journal_create ( bench.doc ), "net_entity" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_at ( made, nullptr, false );

	gui::node play = *shell_node ( made, gui::node_kind::BUTTON, "Play" );

	shell_frame_at ( made, &play, true );
	shell_frame_at ( made, &play, false );
	report.expect ( made.play.playing && made.network.running && made.network.guests.count ( ) == 2, made.status.get ( ) );

	if ( !made.network.running )
		return;

	report.expect ( made.network.guests [ 0 ]->play == &made.play, "one press of Play starts a server and two players, and the first player's game is the one the other views show" );
	report.expect ( &workshop::shell_steered ( made ) == made.network.guests [ 0 ]->play, "which the keys go to first" );
	workshop::shell_play_ticks ( made, 60 );
	shell_frame_at ( made, nullptr, false );
	report.same ( net::server_side_clients ( made.network.served->server ), 2, "both join" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Player 1" ) && shell_node ( made, gui::node_kind::TEXT, "Player 2" ), "the Game view shows a picture for each" );
	report.expect ( !workshop::actions_command ( registry, at, "play_rewind tick=1" ).fine, "going back is refused" );
	report.expect ( workshop::actions_command ( registry, at, "play_status" ).message.find ( "player 2 rtt" ) > 0, "the status tells each player's connection" );
	report.expect ( workshop::actions_command ( registry, at, "play_stop" ).fine && !made.play.playing && !made.network.running && !at.playing, "and Stop ends them all" );

}

void tests::profiler_counts_the_networked_game ( check& report ) {

	world::world authored;
	workshop::network_play playing;
	stock::list < code::module_entry > modules;
	workshop::network_setup setup;
	stock::text why;

	world::world_start ( authored );

	const int32_t types [ 3 ] = { authored.types.position, authored.types.rotation, authored.types.net_entity };

	for ( int32_t i = 0; i < 20; i++ )
		world::world_create_with ( authored, types, 3 );

	setup.conditions.delay = 40000000ll;
	setup.conditions.loss = 0.05f;
	setup.conditions.seed = 12;

	if ( !report.expect ( workshop::networking_begin ( playing, authored, modules, setup, why ), why.get ( ) ) )
		return;

	tools::profile_counts first;
	tools::profile_counts second;

	for ( int32_t t = 0; t < 120; t++ )
		workshop::networking_tick ( playing, nullptr );

	workshop::networking_counts ( playing, first );

	for ( int32_t t = 0; t < 60; t++ )
		workshop::networking_tick ( playing, nullptr );

	workshop::networking_counts ( playing, second );

	stock::text line = workshop::views_profiler_network ( second );

	for ( int32_t i = 0; i < FRAMES_PRESS_STAGES; i++ )
		second.press [ i ] = 1000 * ( i + 1 );

	report.expect ( second.links == 2 && second.sent > 0 && second.received > 0 && second.sent < first.sent, stock::text ( stock::writer ( ).add ( "a frame counts the bytes sent and received since the frame before: " ).add ( line ).get ( ) ).get ( ) );
	report.expect ( second.rtt > 60000 && second.rtt < 200000 && second.snapshot > 0, stock::text ( stock::writer ( ).add ( "with the clients' round trip about twice the 40 ms delay, in microseconds, and the last snapshot's size: " ).number ( second.rtt ).add ( " us, " ).number ( second.snapshot ).add ( " bytes" ).get ( ) ).get ( ) );
	report.expect ( line.starts ( "2 clients, round trip " ) && line.find ( "snapshot" ) > 0, "and the network lane says so" );

	tools::profile_capture capture;
	tools::profile_capture read;
	stock::list < uint8_t > bytes;

	if ( report.expect ( tools::capture_start ( capture, 4 ), "a profile capture starts" ) ) {

		tools::capture_frame ( capture, second );
		tools::capture_frame ( capture, second );
		tools::saving_write ( capture, bytes );
		tools::capture_stop ( capture );

		const tools::profile_frame* back = tools::saving_read ( bytes.data ( ), bytes.count ( ), read, why ) && tools::capture_count ( read ) > 0 ? tools::capture_at ( read, 0 ) : nullptr;

		report.expect ( back && back->counts.links == 2 && back->counts.rtt == second.rtt && back->counts.loss == second.loss && back->counts.snapshot == second.snapshot && back->counts.corrections == second.corrections && back->counts.press [ 0 ] == 1000 && back->counts.press [ FRAMES_PRESS_STAGES - 1 ] == 7000, why.empty ( ) ? "and a saved profile keeps them" : why.get ( ) );

	}

	workshop::networking_end ( playing );

}

void tests::sessions_tests ( suite& into ) {

	into.add ( "network_settings_are_kept_checked_and_used", network_settings_are_kept_checked_and_used );
	into.add ( "hosted_play_takes_every_press_once", hosted_play_takes_every_press_once );
	into.add ( "presses_shorter_than_a_tick_reach_the_server_once", presses_shorter_than_a_tick_reach_the_server_once );
	into.add ( "frames_slower_than_ticks_take_every_press_once", frames_slower_than_ticks_take_every_press_once );
	into.add ( "play_hosts_the_players_of_the_project", play_hosts_the_players_of_the_project );
	into.add ( "profiler_counts_the_networked_game", profiler_counts_the_networked_game );

	into.add ( "serve_reads_its_address_options", serve_reads_its_address_options );
	into.add ( "a_server_keeps_its_key_in_a_file", a_server_keeps_its_key_in_a_file );
	into.add ( "editor_plays_a_server_and_clients_in_process", editor_plays_a_server_and_clients_in_process );
	into.add ( "the_game_view_shows_every_player", the_game_view_shows_every_player );

}
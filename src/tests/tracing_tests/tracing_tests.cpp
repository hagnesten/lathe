#include "tests/tracing_tests/tracing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/early/early.h"
#include "workshop/guessing/guessing.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/codecs/hex/hex.h"
#include "stock/strings/writer/writer.h"

void tests::a_wrong_guess_names_the_field_the_server_had_otherwise ( check& report ) {

	prediction_bench bench;

	if ( !report.expect ( prediction_open ( bench, nullptr, 2.0 ), "a client connects" ) )
		return;

	const net::guess_trace& traced = bench.player.traced;
	lathe::input ahead;
	int32_t wrong = 0;

	ahead.move.y = 1.0f;

	for ( int32_t i = 0; i < 20; i++ )
		prediction_step ( bench, ahead );

	report.expect ( traced.kept.empty ( ), "nothing is kept until it is asked for" );
	bench.player.traced.on = true;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, ahead );

	for ( const net::traced_tick& one : traced.kept )
		wrong += one.ruling != net::trace_ruling::RIGHT ? 1 : 0;

	report.expect ( traced.kept.count ( ) == PREDICTION_RATE && wrong == 0, "then the server's answer to every tick is, and a player walking alone guesses each right" );

	double place [ 3 ] = { };
	int64_t pushed = bench.authority.tick + 1;

	prediction_place ( bench.server, bench.avatar, place );
	place [ 0 ] += 0.5;
	stock::bytes_copy ( world::world_write ( bench.server, bench.avatar, bench.server.types.position ), place, 24 );

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, ahead );

	const net::traced_tick* found = net::tracing_at ( traced, pushed );

	wrong = 0;

	for ( const net::traced_tick& one : traced.kept )
		wrong += one.ruling != net::trace_ruling::RIGHT ? 1 : 0;

	if ( !report.expect ( wrong == 1 && found && found->ruling == net::trace_ruling::WRONG && found->fields.count ( ) == 1, "when the server alone moves the player, that one tick was guessed wrong, in one field, since the ticks after it are guessed again" ) )
		return;

	const net::net_catalog& catalog = bench.player.replicas.catalog;
	const net::traced_field& field = *net::tracing_worst ( catalog, *found );
	stock::writer name;

	net::tracing_name ( bench.client.types, catalog.types [ field.type ], field.field, name );
	report.expect ( stock::equal ( name.get ( ), "position.value.x" ), name.get ( ) );
	report.expect ( stock::abs ( net::tracing_apart ( catalog.types [ field.type ].fields [ field.field ], field.guessed, field.told ) + 0.5 ) < 0.01 && stock::abs ( found->moved - 0.5 ) < 0.01, "by the half meter the server moved it, and so far the player is moved back" );
	report.expect ( found->again > 0 && found->again < 16, "after the ticks since have been run again" );

}

void tests::a_value_is_as_far_off_as_its_field_says ( check& report ) {

	net::net_field field;
	const float level [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const float quarter [ 4 ] = { 0.0f, 0.70710678f, 0.0f, 0.70710678f };
	stock::writer said;

	field.codec = net::net_codec::QUANTIZED;
	field.step = 0.25;
	report.expect ( net::tracing_apart ( field, 6, 2 ) == 1.0 && net::state_value_close ( field, 6, 4, 0.002 ) && !net::state_value_close ( field, 6, 3, 0.002 ), "four steps of a quarter are 1, and up to two steps are let pass" );
	net::tracing_value ( field, 6, said );
	report.expect ( stock::equal ( said.get ( ), "1.500" ), said.get ( ) );
	field.codec = net::net_codec::ROTATION;
	report.expect ( stock::abs ( net::tracing_apart ( field, net::state_rotation_pack ( level ), net::state_rotation_pack ( quarter ) ) - 90.0 ) < 0.02, "a quarter turn is 90 degrees" );
	field.codec = net::net_codec::INTEGER;
	report.expect ( net::tracing_apart ( field, 100, 73 ) == 27.0 && !net::state_value_close ( field, 100, 99, 0.002 ), "a whole number may not be off at all" );

}

void tests::the_network_view_lists_and_picks_guesses ( check& report ) {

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
	report.expect ( !workshop::actions_command ( registry, at, "network_guesses" ).fine, "there are no guesses before a networked game" );

	if ( !report.expect ( workshop::actions_command ( registry, at, "play_start" ).fine && made.network.running, "two players play" ) )
		return;

	workshop::shell_play_ticks ( made, 60 );

	net::client_side& second = made.network.guests [ 1 ]->session;
	const net::net_catalog& catalog = second.replicas.catalog;
	int32_t type = net::catalog_of ( catalog, second.in->types.position );
	net::entity_state guessed;
	net::entity_state told;

	if ( !report.expect ( second.traced.on && type >= 0, "both players' guesses are kept" ) )
		return;

	guessed.types.push ( static_cast < uint16_t > ( type ) );
	guessed.values.fill ( catalog.types [ type ].fields.count ( ), 0 );
	told = guessed;
	second.traced.kept.clear ( );
	net::tracing_add ( second.traced, catalog, 30, &guessed, told, true, 0.002 );
	told.values [ 1 ] = net::state_quantize ( 2.0, catalog.types [ type ].fields [ 1 ].step );
	net::tracing_add ( second.traced, catalog, 31, &guessed, told, true, 0.002 );
	second.traced.kept.back ( ).moved = 2.0;
	second.traced.kept.back ( ).again = 5;

	workshop::action_result listed = workshop::actions_command ( registry, at, "network_guesses" );

	report.expect ( listed.fine && listed.value == "tick 31, player 2: position.value.y guessed 0.000, server 2.000; Moved 2.000 m, 5 ticks run again", listed.value.get ( ) );
	listed = workshop::actions_command ( registry, at, "network_guesses all=true" );
	report.expect ( listed.fine && listed.value == "tick 31, player 2: position.value.y guessed 0.000, server 2.000; Moved 2.000 m, 5 ticks run again\ntick 30, player 2: Right", listed.value.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "view_show view=network" ).fine, "the Network view opens" );
	shell_frame_at ( made, nullptr, false );

	const gui::node* page = shell_node ( made, gui::node_kind::TAB, "Guesses" );

	if ( !report.expect ( page != nullptr, "with a page for guesses beside the shots" ) )
		return;

	gui::node place = *page;

	shell_frame_at ( made, &place, true );
	shell_frame_at ( made, &place, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Moved 2.000 m" ) && shell_node ( made, gui::node_kind::TEXT, "-2.000" ), "which lists the wrong tick and how far each field of it was off" );
	report.expect ( workshop::actions_command ( registry, at, "network_guess tick=30 player=2" ).fine && made.network.guesses_all && made.network.guess_tick == 30, "a tick guessed right can be picked, and is listed then" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No field differs" ), "with no field to show" );
	report.expect ( !workshop::actions_command ( registry, at, "network_guess tick=29 player=2" ).fine && !workshop::actions_command ( registry, at, "network_guess tick=31 player=9" ).fine, "one that is not kept cannot be" );
	page = shell_node ( made, gui::node_kind::TAB, "Connections" );

	if ( !report.expect ( page != nullptr, "another page is for the connections" ) )
		return;

	place = *page;
	shell_frame_at ( made, &place, true );
	shell_frame_at ( made, &place, false );
	shell_frame_at ( made, nullptr, false );

	stock::text sealed = stock::writer ( ).add ( "ChaCha20-Poly1305, server key " ).add ( stock::hex_write ( made.network.served->server.link.open_key, 8 ) ).take ( );

	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Round trip" ) && shell_node ( made, gui::node_kind::TEXT, "0.0%" ) && shell_node ( made, gui::node_kind::TEXT, "every" ) && shell_node ( made, gui::node_kind::TEXT, "none" ) && shell_node ( made, gui::node_kind::TEXT, sealed.get ( ) ), "with each player's numbers and the key its server proved" );

	const char* pages [ 5 ] = { "shots", "guesses", "events", "hidden", "connections" };
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 700.0f } };
	stock::list < uint8_t > plain_bytes;
	fonts::face plain;
	stock::writer cut;
	int32_t notes = 0;

	if ( fonts::system_text ( plain_bytes, plain ) )
		made.font = &plain;

	for ( int32_t i = 0; i < 10; i++ ) {

		workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "network_page page=" ).add ( pages [ i / 2 ] ).get ( ) ).get ( ) );
		notes += shell_audit_notes ( made, sizes [ i % 2 ] [ 0 ], sizes [ i % 2 ] [ 1 ], cut );

	}

	report.expect ( notes == 0, notes == 0 ? "no page is cut off at 1920 or at 1100" : cut.get ( ) );

}

void tests::the_network_view_shows_who_is_hidden_and_by_what ( check& report ) {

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

	for ( int32_t i = 0; i < 2; i++ ) {

		uint64_t player = workshop::journal_create ( bench.doc );

		workshop::journal_add ( bench.doc, player, "net_entity" );
		workshop::journal_add ( bench.doc, player, "net_sight" );
		workshop::journal_add ( bench.doc, player, "position" );
		workshop::journal_set ( bench.doc, player, "net_entity.owner", i == 0 ? "0" : "1" );
		workshop::journal_set ( bench.doc, player, "position.value", i == 0 ? "0 0 -5" : "0 0 5" );

	}

	uint64_t wall = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, wall, "position" );
	workshop::journal_add ( bench.doc, wall, "net_wall" );
	workshop::journal_add ( bench.doc, wall, "name" );
	workshop::journal_set ( bench.doc, wall, "name.value", "\"Long wall\"" );
	workshop::journal_set ( bench.doc, wall, "net_wall.size", "40 10 0.4" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	if ( !report.expect ( workshop::actions_command ( registry, at, "play_start" ).fine && made.network.running, "two players play on either side of a wall 40 m wide" ) )
		return;

	workshop::shell_play_ticks ( made, 60 );

	workshop::action_result listed = workshop::actions_command ( registry, at, "network_hidden" );

	report.expect ( listed.fine && listed.value == "player 1 is not sent Player 2, behind Long wall\nplayer 2 is not sent Player 1, behind Long wall", listed.value.empty ( ) ? listed.message.get ( ) : listed.value.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "network_page page=hidden" ).fine, "an action brings the page forward" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Player 2" ) && shell_node ( made, gui::node_kind::TEXT, "Long wall" ), "the view names both and the wall between them" );

}

void tests::the_network_view_lists_guessed_events ( check& report ) {

	workshop::network_play none;
	match::joined guest;
	net::net_event hit;
	stock::list < workshop::early_row > rows;
	stock::writer said;

	hit.name = stock::text ( "hit_marker" );
	guest.session.replicas.catalog.events.push ( hit );
	guest.session.events.guesses.noting = true;
	net::guessing_write ( guest.session.events.guesses, { 40, 52, 0, 1, net::guess_ruling::CONFIRMED } );
	net::guessing_write ( guest.session.events.guesses, { 41, 41, 0, 2, net::guess_ruling::WAITING } );
	none.guests.push ( &guest );
	workshop::early_rows ( none, rows );
	none.guests.clear ( );

	if ( !report.expect ( rows.count ( ) == 2 && rows [ 0 ].note->tick == 41 && rows [ 1 ].note->tick == 40, "the newest comes first" ) )
		return;

	workshop::early_result ( rows [ 0 ], said );
	said.add ( ", " );
	workshop::early_result ( rows [ 1 ], said );
	report.expect ( said.take ( ) == "Waiting for the server, Confirmed", "each with its answer" );

}

void tests::tracing_tests ( suite& into ) {

	into.add ( "a_wrong_guess_names_the_field_the_server_had_otherwise", a_wrong_guess_names_the_field_the_server_had_otherwise );
	into.add ( "a_value_is_as_far_off_as_its_field_says", a_value_is_as_far_off_as_its_field_says );
	into.add ( "the_network_view_lists_and_picks_guesses", the_network_view_lists_and_picks_guesses );
	into.add ( "the_network_view_shows_who_is_hidden_and_by_what", the_network_view_shows_who_is_hidden_and_by_what );
	into.add ( "the_network_view_lists_guessed_events", the_network_view_lists_guessed_events );

}
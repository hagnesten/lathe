#include "tests/shots_tests/shots_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/shooting/shooting.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::a_shot_is_kept_by_the_player_and_the_server ( check& report ) {

	guessing_bench bench;

	if ( !bench.open ( report ) )
		return;

	net::shot_log& ruled = bench.match.authority.shots;
	net::shot_log& seen = bench.match.player.shots;

	bench.shoot ( );
	bench.idle ( PREDICTION_RATE );
	report.expect ( ruled.kept.empty ( ) && seen.kept.empty ( ), "nothing is kept until it is asked for" );
	ruled.on = true;
	seen.on = true;

	for ( int32_t round = 0; round < 10; round++ ) {

		bench.shoot ( );
		bench.idle ( 20 );

	}

	bench.idle ( PREDICTION_RATE );

	if ( !report.expect ( ruled.kept.count ( ) == 10 && seen.kept.count ( ) == 10, "ten shots are kept once on each side, though the client ran some ticks again" ) )
		return;

	uint32_t runner = net::ids_net ( bench.match.authority.replicas.ids, bench.runner );

	for ( const net::shot& one : seen.kept ) {

		const net::shot* other = net::shots_match ( ruled, one );
		const net::shot_body* here = net::shots_body ( one, runner );
		const net::shot_body* there = other ? net::shots_body ( *other, runner ) : nullptr;

		if ( !report.expect ( here && there, "each shot of the player's has the server's, and both place the runner" ) )
			return;

		report.expect ( one.net == runner && net::shots_judge ( one, other, bench.match.authority.tick ).ruling == net::shot_ruling::AGREED, "both hit the runner" );
		report.expect ( stock::abs ( one.seen - other->seen ) < 1.0e-4 && stock::abs ( here->place [ 0 ] - there->place [ 0 ] ) < 0.02, stock::writer ( ).add ( "at the moment and the place the player saw it: " ).fixed ( one.seen - other->seen, 6 ).add ( " ticks and " ).fixed ( here->place [ 0 ] - there->place [ 0 ], 4 ).add ( " m apart" ).get ( ) );
		report.expect ( net::shots_rewound ( *other ) / PREDICTION_RATE > 0.2, "more than the 200 ms round trip back" );

	}

}

void tests::a_shot_too_old_to_rewind_says_so ( check& report ) {

	guessing_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.match.authority.settings.history = 62500000ll;
	bench.match.authority.shots.on = true;
	bench.match.player.shots.on = true;
	bench.shoot ( );
	bench.idle ( PREDICTION_RATE );

	if ( !report.expect ( bench.match.authority.shots.kept.count ( ) == 1 && bench.match.player.shots.kept.count ( ) == 1, "one shot is kept on each side" ) )
		return;

	const net::shot& ruled = bench.match.authority.shots.kept [ 0 ];
	net::shot_verdict verdict = net::shots_judge ( bench.match.player.shots.kept [ 0 ], &ruled, bench.match.authority.tick );

	report.expect ( ruled.limited && net::shots_rewound ( ruled ) == 4.0, "a server set to go back at most 62.5 ms goes back four of its 15.6 ms ticks" );
	report.expect ( verdict.ruling == net::shot_ruling::TOO_OLD && verdict.apart > 8.0, "and the shot, 200 ms old, is ruled too old by more than 8 of them" );

}

void tests::a_shot_that_differs_names_the_cause ( check& report ) {

	const float from [ 3 ] = { 0.0f, 1.0f, 0.0f };
	const float toward [ 3 ] = { 0.0f, 0.0f, 2.0f };
	net::shot seen = net::shots_start ( 40, 0, 0.25f, from, toward, 50.0f, 1u );
	net::shot ruled = net::shots_start ( 40, 0, 0.25f, from, toward, 50.0f, 1u );
	const double beside [ 3 ] = { 3.0, 1.0, 10.0 };
	const double behind [ 3 ] = { 3.0, 1.0, -4.0 };

	seen.hit = true;
	seen.net = 7;
	seen.bodies = 1;
	seen.near [ 0 ].net = 7;
	ruled.bodies = 1;
	ruled.near [ 0 ].net = 7;
	ruled.seen = 35.25;
	report.expect ( net::shots_from_line ( seen, beside ) == 3.0 && net::shots_from_line ( seen, behind ) == 5.0, "a body is as far from a shot as from the nearest point of its line, whatever length the direction had" );
	report.expect ( net::shots_rewound ( ruled ) == 4.0, "a shot a quarter into tick 40 that saw tick 35 and a quarter goes back four ticks" );
	report.expect ( net::shots_judge ( seen, nullptr, 39 ).ruling == net::shot_ruling::WAITING, "a shot the server has not reached is waiting" );
	report.expect ( net::shots_judge ( seen, nullptr, 40 ).ruling == net::shot_ruling::UNMATCHED, "one it passed without firing is unmatched" );
	report.expect ( net::shots_judge ( seen, &ruled, 40 ).ruling == net::shot_ruling::OTHER, "with everything in the same place, something else decided" );
	ruled.near [ 0 ].place [ 0 ] = 0.4;
	ruled.near [ 0 ].place [ 2 ] = 0.3;

	net::shot_verdict verdict = net::shots_judge ( seen, &ruled, 40 );

	report.expect ( verdict.ruling == net::shot_ruling::TARGET_APART && stock::abs ( verdict.apart - 0.5 ) < 1.0e-9, "a target 0.4 m across and 0.3 m along is 0.5 m away" );
	ruled.from [ 1 ] = 2.5f;
	verdict = net::shots_judge ( seen, &ruled, 40 );
	report.expect ( verdict.ruling == net::shot_ruling::SHOOTER_APART && verdict.apart == 1.5, "the larger of the two is named" );

}

void tests::a_shot_the_player_did_not_predict_is_asked_for ( check& report ) {

	guessing_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.client.silent = true;
	bench.match.authority.shots.on = true;
	bench.match.player.shots.on = true;
	bench.shoot ( );

	for ( int32_t t = 0; t < PREDICTION_RATE && bench.match.authority.shots.kept.empty ( ); t++ )
		bench.idle ( 1 );

	if ( !report.expect ( bench.match.authority.shots.kept.count ( ) == 1 && bench.match.player.shots.kept.empty ( ), "only the server ran the shot" ) )
		return;

	double before = bench.match.player.seen_time;
	const net::shot& ruled = bench.match.authority.shots.kept [ 0 ];

	net::client_side_ask ( bench.match.player, ruled );
	net::client_side_ask ( bench.match.player, ruled );

	if ( !report.expect ( bench.match.player.shots.kept.count ( ) == 1, "asking the client twice gives one answer" ) )
		return;

	const net::shot& seen = bench.match.player.shots.kept [ 0 ];

	report.expect ( seen.asked && seen.net != 0 && seen.net == ruled.net && stock::abs ( seen.seen - ruled.seen ) < 1.0e-4, "what the player saw then: the runner, where the server hit it" );
	report.expect ( bench.match.player.seen_time == before && bench.match.player.shots.tick == -1, "and the client goes on as it was" );

}

void tests::the_network_view_lists_and_picks_shots ( check& report ) {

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
	report.expect ( !workshop::actions_command ( registry, at, "network_shots" ).fine, "there are no shots before a networked game" );

	if ( !report.expect ( workshop::actions_command ( registry, at, "play_start" ).fine && made.network.running, "two players play" ) )
		return;

	workshop::shell_play_ticks ( made, 60 );

	const float from [ 3 ] = { 0.0f, 1.0f, 0.0f };
	const float toward [ 3 ] = { 0.0f, 0.0f, 1.0f };
	int32_t slot = made.network.guests [ 1 ]->session.slot;
	net::shot old = net::shots_start ( 10, slot, 0.5f, from, toward, 50.0f, 1u );
	net::shot late = net::shots_start ( 30, slot, 0.0f, from, toward, 50.0f, 1u );

	old.hit = true;
	old.net = 7;
	old.owner = made.network.guests [ 0 ]->session.slot;
	old.seen = 6.5;
	net::shots_add ( made.network.served->server.shots, old );
	net::shots_add ( made.network.guests [ 1 ]->session.shots, old );
	net::shots_add ( made.network.guests [ 1 ]->session.shots, late );

	workshop::action_result listed = workshop::actions_command ( registry, at, "network_shots" );

	report.expect ( listed.fine && listed.value == "tick 30.00, player 2, shot 1: saw Nothing, server hit -, rewound -; The server fired no such shot\ntick 10.50, player 2, shot 1: saw Player 1, server hit Player 1, rewound 50 ms; Agreed", listed.value.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "view_show view=network" ).fine, "the Network view opens" );
	shell_frame_at ( made, nullptr, false );

	const gui::node* shown = shell_node ( made, gui::node_kind::TEXT, "10.50" );

	if ( !report.expect ( shown && shell_node ( made, gui::node_kind::TEXT, "30.00" ) && shell_node ( made, gui::node_kind::TEXT, "Agreed" ), "with both shots in it" ) )
		return;

	gui::node row = *shown;

	shell_frame_at ( made, &row, true );
	shell_frame_at ( made, &row, false );
	report.expect ( made.network.picked.tick == 10 && made.network.picked.slot == slot, "and a click picks one" );
	report.expect ( !workshop::actions_command ( registry, at, "network_shot tick=11 player=2" ).fine && !workshop::actions_command ( registry, at, "network_shot tick=10 player=9" ).fine, "a shot that was not fired cannot be picked" );
	report.expect ( workshop::actions_command ( registry, at, "play_stop" ).fine, "play stops" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Pick two or more players beside Play" ), "and the shots go with it" );

}

void tests::shots_tests ( suite& into ) {

	into.add ( "a_shot_is_kept_by_the_player_and_the_server", a_shot_is_kept_by_the_player_and_the_server );
	into.add ( "a_shot_too_old_to_rewind_says_so", a_shot_too_old_to_rewind_says_so );
	into.add ( "a_shot_that_differs_names_the_cause", a_shot_that_differs_names_the_cause );
	into.add ( "a_shot_the_player_did_not_predict_is_asked_for", a_shot_the_player_did_not_predict_is_asked_for );
	into.add ( "the_network_view_lists_and_picks_shots", the_network_view_lists_and_picks_shots );

}
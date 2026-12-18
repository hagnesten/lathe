#include "tests/ember_tests/ember_tests.h"
#include "stock/memory/allocator/allocator.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "samples/ember/pilot/pilot.h"
#include "samples/ember/replay/replay.h"
#include "samples/ember/sounds/sounds.h"
#include "samples/ember/game/game.h"
#include "graphics/offscreen/offscreen.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

uint64_t tests::ember_run_pilot ( uint64_t seed, int32_t ticks ) {

	ember::arena* state = stock::create < ember::arena > ( );

	ember::arena_start ( *state, seed );

	for ( int32_t i = 0; i < ticks; i++ )
		ember::arena_step ( *state, ember::pilot_choose ( *state ) );

	uint64_t hash = ember::arena_hash ( *state );

	stock::destroy ( state );

	return hash;

}

void tests::ember_arena_is_deterministic ( check& report ) {

	uint64_t first = ember_run_pilot ( 11, 3000 );

	report.expect ( first == ember_run_pilot ( 11, 3000 ), "the same seed and inputs give the same state" );
	report.expect ( first != ember_run_pilot ( 12, 3000 ), "another seed gives another state" );

	ember::arena* a = stock::create < ember::arena > ( );
	ember::arena* b = stock::create < ember::arena > ( );

	ember::arena_start ( *a, 21 );

	for ( int32_t i = 0; i < 900; i++ )
		ember::arena_step ( *a, ember::pilot_choose ( *a ) );

	*b = *a;

	for ( int32_t i = 0; i < 900; i++ ) {

		ember::arena_step ( *a, ember::pilot_choose ( *a ) );
		ember::arena_step ( *b, ember::pilot_choose ( *b ) );

	}

	report.expect ( ember::arena_hash ( *a ) == ember::arena_hash ( *b ), "a copied state goes on exactly like the original" );
	stock::destroy ( a );
	stock::destroy ( b );

}

void tests::ember_rules_hold ( check& report ) {

	ember::arena* state = stock::create < ember::arena > ( );
	ember::arena& a = *state;
	ember::arena_input still;
	float drain = ember::arena_drain ( a );

	auto clear_drifters = [ & ] ( ) {

		for ( ember::arena_drifter& drifter : a.drifters )
			drifter.live = false;

	};

	auto spark_beside = [ & ] ( ) {

		for ( ember::arena_spark& spark : a.sparks )
			spark.live = false;

		a.sparks [ 0 ].live = true;
		a.sparks [ 0 ].at.x = a.player.x + 10.0f;
		a.sparks [ 0 ].at.y = a.player.y;

	};

	ember::arena_start ( a, 1 );
	report.same ( a.level, 1, "a run starts at level 1" );
	report.expect ( a.heat == ARENA_HEAT_MOST, "with full heat" );

	int32_t sparks = 0;
	int32_t drifters = 0;

	for ( const ember::arena_spark& spark : a.sparks )
		sparks += spark.live ? 1 : 0;

	for ( const ember::arena_drifter& drifter : a.drifters )
		drifters += drifter.live ? 1 : 0;

	report.same ( sparks, 3, "three sparks wait at the start" );
	report.same ( drifters, 2, "and two drifters" );

	clear_drifters ( );
	a.heat = 50.0f;
	spark_beside ( );
	ember::arena_step ( a, still );
	report.expect ( ( a.events & ARENA_EVENT_SPARK ) != 0 && a.taken == 1 && a.score == 10 && a.combo == 1, "touching a spark takes it for 10 points" );
	report.expect ( stock::abs ( a.heat - ( 50.0f - drain + ARENA_SPARK_HEAT ) ) < 0.001f, "and gives back heat" );
	clear_drifters ( );
	spark_beside ( );
	ember::arena_step ( a, still );
	report.expect ( a.combo == 2 && a.score == 30, "a spark soon after doubles its points" );

	for ( int32_t i = 0; i < ARENA_COMBO_TICKS; i++ )
		ember::arena_step ( a, still );

	report.same ( a.combo, 0, "the combo runs out when no spark is taken" );

	a.taken = ARENA_SPARKS_PER_LEVEL - 1;
	spark_beside ( );
	ember::arena_step ( a, still );
	drifters = 0;

	for ( const ember::arena_drifter& drifter : a.drifters )
		drifters += drifter.live ? 1 : 0;

	report.expect ( ( a.events & ARENA_EVENT_LEVEL ) != 0 && a.level == 2, "every eighth spark raises the level" );
	report.same ( drifters, ember::arena_drifters_wanted ( a ), "and brings more drifters" );

	ember::arena_start ( a, 2 );
	clear_drifters ( );
	a.drifters [ 0 ].live = true;
	a.drifters [ 0 ].radius = 16.0f;
	a.drifters [ 0 ].at.x = a.player.x + 10.0f;
	a.drifters [ 0 ].at.y = a.player.y;
	a.drifters [ 0 ].age = 0;
	ember::arena_step ( a, still );
	report.expect ( ( a.events & ARENA_EVENT_HIT ) == 0, "a drifter still waking is harmless" );
	a.drifters [ 0 ].age = ARENA_WAKE_TICKS;
	a.drifters [ 0 ].at.vx = 0.0f;
	a.drifters [ 0 ].at.vy = 0.0f;
	a.drifters [ 0 ].at.x = a.player.x + 10.0f;
	a.drifters [ 0 ].at.y = a.player.y;
	a.heat = 80.0f;
	ember::arena_step ( a, still );
	report.expect ( ( a.events & ARENA_EVENT_HIT ) != 0 && stock::abs ( a.heat - ( 80.0f - drain - ARENA_HIT_HEAT ) ) < 0.001f, "an awake drifter costs heat" );
	report.expect ( a.guard == ARENA_GUARD_TICKS && a.player.vx < 0.0f, "and knocks the ember away with a moment of safety" );
	a.drifters [ 0 ].at.x = a.player.x;
	a.drifters [ 0 ].at.y = a.player.y;
	ember::arena_step ( a, still );
	report.expect ( ( a.events & ARENA_EVENT_HIT ) == 0, "a second touch during the safety does nothing" );

	ember::arena_start ( a, 3 );

	ember::arena_input dash;

	dash.move_x = 127;
	dash.buttons = ARENA_BUTTON_DASH;
	ember::arena_step ( a, dash );
	report.expect ( ( a.events & ARENA_EVENT_DASH ) != 0 && stock::abs ( a.heat - ( ARENA_HEAT_MOST - ARENA_DASH_COST - drain ) ) < 0.001f, "a dash costs a little heat" );
	report.expect ( a.dash_left == ARENA_DASH_TICKS - 1 && a.dash_wait == ARENA_DASH_WAIT - 1 && a.player.vx > 800.0f, "and throws the ember forward" );
	clear_drifters ( );
	a.drifters [ 0 ].live = true;
	a.drifters [ 0 ].radius = 16.0f;
	a.drifters [ 0 ].age = ARENA_WAKE_TICKS;
	a.drifters [ 0 ].at.x = a.player.x + 30.0f;
	a.drifters [ 0 ].at.y = a.player.y;
	ember::arena_step ( a, dash );
	report.expect ( ( a.events & ( ARENA_EVENT_DASH | ARENA_EVENT_HIT ) ) == 0, "holding the button does not dash again, and a dash passes through drifters" );

	ember::arena_start ( a, 4 );
	a.player.x = 5.0f;
	a.player.vx = -500.0f;
	ember::arena_step ( a, still );
	report.expect ( a.player.x == ARENA_PLAYER_RADIUS && a.player.vx >= 0.0f, "walls stop the ember and turn it back" );

	ember::arena_start ( a, 5 );
	a.heat = drain * 2.5f;

	int32_t steps = 0;

	while ( !a.over && steps < 10 ) {

		clear_drifters ( );
		ember::arena_step ( a, still );
		steps++;

	}

	report.expect ( a.over && steps == 3 && ( a.events & ARENA_EVENT_OVER ) != 0 && a.heat == 0.0f && a.over_tick == a.tick, "the ember goes out when its heat runs out" );

	float x = a.player.x;
	int32_t score = a.score;

	dash.buttons = 0;
	ember::arena_step ( a, dash );
	report.expect ( a.player.x == x && a.score == score, "and nothing moves it after that" );
	stock::destroy ( state );

}

void tests::ember_random_input_keeps_the_arena_sane ( check& report ) {

	ember::arena* state = stock::create < ember::arena > ( );
	bool sane = true;
	int32_t ended = 0;

	for ( uint64_t seed = 1; seed <= 4; seed++ ) {

		stock::random_state keys = stock::random_seeded ( seed * 977 );

		ember::arena_start ( *state, seed );

		for ( int32_t i = 0; i < 6000 && sane; i++ ) {

			ember::arena_input given;

			given.move_x = static_cast < int8_t > ( stock::random_range ( keys, -128, 127 ) );
			given.move_y = static_cast < int8_t > ( stock::random_range ( keys, -128, 127 ) );
			given.buttons = static_cast < uint8_t > ( stock::random_below ( keys, 2 ) );
			ember::arena_step ( *state, given );
			sane = ember::arena_sane ( *state );

		}

		ended += state->over ? 1 : 0;

	}

	report.expect ( sane, "random input never breaks the rules of the arena" );
	report.expect ( ended > 0, "and random play loses" );
	stock::destroy ( state );

}

void tests::ember_replay_round_trips ( check& report ) {

	ember::replay tape;
	bool finished = ember::replay_record_pilot ( EMBER_TEST_SEED, EMBER_TEST_TICKS_MOST, tape );
	stock::writer line;

	line.add ( "the autopilot plays a whole run, " ).number ( tape.inputs.count ( ) ).add ( " ticks" );
	report.expect ( finished && tape.inputs.count ( ) > 1800, line.get ( ) );

	stock::list < uint8_t > bytes;
	ember::replay back;

	ember::replay_write ( tape, bytes );
	report.same ( bytes.count ( ), REPLAY_HEAD + tape.inputs.count ( ) * 3, "a replay is a head and three bytes a tick" );
	report.expect ( ember::replay_read ( bytes.data ( ), bytes.count ( ), back ), "the replay reads back" );

	bool same = back.seed == tape.seed && back.hash == tape.hash && back.inputs.count ( ) == tape.inputs.count ( );

	for ( int32_t i = 0; same && i < tape.inputs.count ( ); i++ )
		same = back.inputs [ i ].move_x == tape.inputs [ i ].move_x && back.inputs [ i ].move_y == tape.inputs [ i ].move_y && back.inputs [ i ].buttons == tape.inputs [ i ].buttons;

	report.expect ( same, "with every input as it was" );

	ember::arena* state = stock::create < ember::arena > ( );

	report.expect ( ember::replay_run ( back, *state ) == tape.hash, "playing the replay ends in the recorded state" );
	report.expect ( state->over, "which is a finished run" );
	stock::destroy ( state );

	stock::writer fixed;

	fixed.add ( "the run ends in the same state in every build: " ).hex ( tape.hash, 16 );
	report.expect ( tape.hash == EMBER_TEST_HASH, fixed.get ( ) );

}

void tests::ember_replay_refuses_damaged_files ( check& report ) {

	ember::replay tape;
	ember::replay back;
	stock::list < uint8_t > bytes;

	tape.seed = 9;

	for ( int32_t i = 0; i < 10; i++ ) {

		ember::arena_input one;

		one.move_x = static_cast < int8_t > ( i * 10 - 50 );
		one.buttons = static_cast < uint8_t > ( i & 1 );
		tape.inputs.push ( one );

	}

	ember::replay_write ( tape, bytes );
	report.expect ( ember::replay_read ( bytes.data ( ), bytes.count ( ), back ) && back.inputs.count ( ) == 10, "a good replay reads" );
	report.expect ( !ember::replay_read ( bytes.data ( ), bytes.count ( ) - 1, back ) && back.inputs.empty ( ), "a cut replay does not" );
	report.expect ( !ember::replay_read ( bytes.data ( ), REPLAY_HEAD - 1, back ), "nor one without its whole head" );
	report.expect ( !ember::replay_read ( nullptr, 0, back ), "nor nothing" );
	bytes [ 0 ] ^= 1;
	report.expect ( !ember::replay_read ( bytes.data ( ), bytes.count ( ), back ), "nor one with the wrong mark" );
	bytes [ 0 ] ^= 1;
	bytes [ 4 ] = 2;
	report.expect ( !ember::replay_read ( bytes.data ( ), bytes.count ( ), back ), "nor a later version" );
	bytes [ 4 ] = 1;
	bytes [ 24 ] = 11;
	report.expect ( !ember::replay_read ( bytes.data ( ), bytes.count ( ), back ), "nor one counting more ticks than it holds" );
	bytes [ 24 ] = 10;
	bytes [ REPLAY_HEAD + 2 ] = 0xFF;
	report.expect ( ember::replay_read ( bytes.data ( ), bytes.count ( ), back ) && back.inputs [ 0 ].buttons == ARENA_BUTTON_DASH, "unknown buttons are dropped" );

}

void tests::ember_sounds_are_made_by_code ( check& report ) {

	ember::sound_bank* bank = stock::create < ember::sound_bank > ( );

	if ( !report.expect ( ember::sounds_make ( *bank ), "every sound is made" ) ) {

		stock::destroy ( bank );

		return;

	}

	const sound::clip* every [ 6 ] = { &bank->spark, &bank->hit, &bank->dash, &bank->level, &bank->over, &bank->hum };
	bool loud = true;
	bool clean = true;

	for ( const sound::clip* one : every ) {

		const float* samples = one->plane ( 0 );
		float most = 0.0f;

		for ( int32_t i = 0; i < one->frames; i++ )
			most = stock::max ( most, stock::abs ( samples [ i ] ) );

		loud = loud && stock::abs ( most - SOUNDS_PEAK ) < 0.0001f;

		if ( one != &bank->hum )
			clean = clean && stock::abs ( samples [ 0 ] ) < 0.05f && stock::abs ( samples [ one->frames - 1 ] ) < 0.01f;

	}

	report.expect ( loud, "every sound peaks at the same level" );
	report.expect ( clean, "and starts and ends without a click" );

	const float* hum = bank->hum.plane ( 0 );
	int32_t last = bank->hum.frames - 1;
	float next = 2.0f * hum [ last ] - hum [ last - 1 ];

	report.expect ( bank->hum.has_loop ( ) && bank->hum.seconds ( ) == SOUNDS_HUM_SECONDS, "the hum is a loop" );
	report.expect ( stock::abs ( next - hum [ 0 ] ) < 0.002f, "that joins without a seam" );
	stock::destroy ( bank );

}

void tests::ember_events_play_through_the_mixer ( check& report ) {

	ember::sound_bank* bank = stock::create < ember::sound_bank > ( );
	ember::speaker* voice = stock::create < ember::speaker > ( );
	ember::arena* state = stock::create < ember::arena > ( );
	sound::mixer_settings settings;

	voice->open = ember::sounds_make ( *bank ) && voice->mixer.start ( settings );

	if ( report.expect ( voice->open, "the sounds are made and the mixer starts" ) ) {

		stock::list < float > frames;
		double energy = 0.0;

		ember::arena_start ( *state, 3 );
		state->events = ARENA_EVENT_SPARK | ARENA_EVENT_HIT | ARENA_EVENT_DASH | ARENA_EVENT_LEVEL | ARENA_EVENT_OVER;
		state->combo = 3;
		ember::speaker_events ( *voice, *bank, *state );
		ember::speaker_hum ( *voice, *bank, 0.2f );
		frames.fill ( 4800 * 2, 0.0f );
		voice->mixer.mix ( frames.data ( ), 4800 );

		for ( float sample : frames )
			energy += static_cast < double > ( sample ) * sample;

		report.expect ( energy > 1.0, "the game's events are heard" );
		report.same ( voice->mixer.counts ( ).playing, 6, "five sounds and the hum play at once" );
		state->events = 0;
		ember::speaker_events ( *voice, *bank, *state );
		ember::speaker_hum ( *voice, *bank, 0.1f );
		voice->mixer.mix ( frames.data ( ), 480 );
		report.same ( voice->mixer.counts ( ).playing, 6, "a quiet tick starts nothing and the hum is not doubled" );

	}

	ember::speaker_close ( *voice );
	stock::destroy ( state );
	stock::destroy ( voice );
	stock::destroy ( bank );

}

void tests::ember_pads_steer_dash_and_pick ( check& report ) {

	ember::game* state = stock::create < ember::game > ( );
	os::pad_seat& seat = state->pads.seats [ 0 ];

	state->play = stock::create < ember::arena > ( );
	state->pads_on = true;
	seat.connected = true;
	os::pad_move ( seat.now, os::pad_axis::LEFT_X, 0.15f );

	ember::arena_input given = ember::game_input ( *state, nullptr );

	report.expect ( given.move_x == 0 && given.move_y == 0 && given.buttons == 0, "a stick resting in the dead zone does not move the ember" );
	os::pad_move ( seat.now, os::pad_axis::LEFT_X, 1.0f );
	os::pad_move ( seat.now, os::pad_axis::LEFT_Y, 1.0f );
	given = ember::game_input ( *state, nullptr );
	report.expect ( given.move_x == 90 && given.move_y == -90, "a stick pushed into a corner moves at full speed, up the screen" );
	os::pad_move ( seat.now, os::pad_axis::LEFT_X, 0.0f );
	os::pad_move ( seat.now, os::pad_axis::LEFT_Y, 0.0f );
	os::pad_press ( seat.now, os::pad_button::DPAD_LEFT, true );
	os::pad_press ( seat.now, os::pad_button::SOUTH, true );
	given = ember::game_input ( *state, nullptr );
	report.expect ( given.move_x == -127 && given.move_y == 0 && given.buttons == ARENA_BUTTON_DASH, "the d-pad moves and the south button dashes" );
	state->pads_on = false;
	given = ember::game_input ( *state, nullptr );
	report.expect ( given.move_x == 0 && given.buttons == 0, "pads are not read when the hub is off" );

	ember::game_button ( *state, os::pad_button::EAST );
	report.expect ( state->screen == ember::game_screen::TITLE, "back does nothing on the title" );
	ember::game_button ( *state, os::pad_button::SOUTH );
	report.expect ( state->screen == ember::game_screen::PLAYING, "the south button starts a run" );
	ember::game_button ( *state, os::pad_button::SOUTH );
	report.expect ( state->screen == ember::game_screen::PLAYING, "and does not pause it" );
	ember::game_button ( *state, os::pad_button::START );
	report.expect ( state->screen == ember::game_screen::PAUSED, "start pauses" );
	ember::game_button ( *state, os::pad_button::START );
	report.expect ( state->screen == ember::game_screen::PLAYING, "and goes on" );
	ember::game_button ( *state, os::pad_button::START );
	ember::game_button ( *state, os::pad_button::EAST );
	report.expect ( state->screen == ember::game_screen::TITLE, "back leaves a paused run" );
	stock::destroy ( state->play );
	state->play = nullptr;
	stock::destroy ( state );

}

void tests::ember_draws_on_the_reference ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > font_bytes;
	fonts::face font;
	ember::arena* state = stock::create < ember::arena > ( );

	report.expect ( fonts::pixel_font_open ( font_bytes, font ), "the pixel font opens" );
	ember::arena_start ( *state, 7 );

	for ( int32_t i = 0; i < 600; i++ )
		ember::arena_step ( *state, ember::pilot_choose ( *state ) );

	ember::game_picture picture;
	stock::list < uint8_t > pixels;
	stock::text why;
	const float clear [ 4 ] = { 0.03f, 0.032f, 0.04f, 1.0f };

	picture.state = state;
	picture.font = &font;
	picture.width = EMBER_TEST_WIDTH;
	picture.height = EMBER_TEST_HEIGHT;

	bool drawn = graphics::offscreen_draw ( on, EMBER_TEST_WIDTH, EMBER_TEST_HEIGHT, clear, ember::game_picture_fill, &picture, pixels, why );

	gpu::device_close ( on );

	if ( report.expect ( drawn, drawn ? "a frame of play is drawn on the reference" : why.get ( ) ) ) {

		int32_t warm = 0;
		int32_t cold = 0;
		int32_t text = 0;

		for ( int32_t i = 0; i < EMBER_TEST_WIDTH * EMBER_TEST_HEIGHT; i++ ) {

			int32_t r = pixels [ i * 4 ];
			int32_t g = pixels [ i * 4 + 1 ];
			int32_t b = pixels [ i * 4 + 2 ];

			warm += r > 150 && r > b + 60 ? 1 : 0;
			cold += b > 120 && b > r + 40 ? 1 : 0;
			text += r > 180 && g > 180 && b > 180 && i < EMBER_TEST_WIDTH * 24 ? 1 : 0;

		}

		report.expect ( warm > 20, "the ember and the sparks glow warm" );
		report.expect ( cold > 10, "the drifters are cold" );
		report.expect ( text > 10, "and the score is written at the top" );

	}

	stock::destroy ( state );

}

void tests::ember_tests ( suite& into ) {

	into.add ( "ember_arena_is_deterministic", ember_arena_is_deterministic );
	into.add ( "ember_rules_hold", ember_rules_hold );
	into.add ( "ember_random_input_keeps_the_arena_sane", ember_random_input_keeps_the_arena_sane );
	into.add ( "ember_replay_round_trips", ember_replay_round_trips );
	into.add ( "ember_replay_refuses_damaged_files", ember_replay_refuses_damaged_files );
	into.add ( "ember_sounds_are_made_by_code", ember_sounds_are_made_by_code );
	into.add ( "ember_events_play_through_the_mixer", ember_events_play_through_the_mixer );
	into.add ( "ember_pads_steer_dash_and_pick", ember_pads_steer_dash_and_pick );
	into.add ( "ember_draws_on_the_reference", ember_draws_on_the_reference );

}
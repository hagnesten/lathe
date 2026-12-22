#include "tests/latency_tests/latency_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "play/hearing/hearing.h"
#include "play/latency/latency.h"
#include "play/timing/timing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"
#include "world/world/world.h"

void tests::latency_follows_an_uneven_device ( check& report ) {

	play::latency_state state;
	stock::random_state chance = stock::random_seeded ( 7 );
	const double fast = 1.0002;
	const int64_t begins = 5000000000ll;
	int64_t frame = 0;
	double worst = 0.0;
	double before = -1.0;
	double least = 10.0;
	double most = 0.0;

	state.system = 0.02;

	for ( int64_t at = 0; at < 20000000000ll; at += 4000000 ) {

		while ( static_cast < double > ( frame ) / LATENCY_TESTS_RATE / fast * 1e9 <= static_cast < double > ( at ) ) {

			int64_t due = static_cast < int64_t > ( static_cast < double > ( frame ) / LATENCY_TESTS_RATE / fast * 1e9 );

			play::latency_filled ( state, begins + due + static_cast < int64_t > ( stock::random_between ( chance, 0.0f, 3.0f ) * 1e6f ), frame, LATENCY_TESTS_RATE );
			frame += 480;

		}

		play::latency_follow ( state, begins + at, play::latency_reach ( state, begins + at, static_cast < double > ( frame ) / LATENCY_TESTS_RATE ) );

		double wanted = static_cast < double > ( at ) / 1e9 * fast - 0.02;

		if ( at > 2000000000ll ) {

			worst = stock::max ( worst, stock::abs ( state.heard - wanted + 0.0015 ) );
			least = stock::min ( least, ( state.heard - before ) / 0.004 );
			most = stock::max ( most, ( state.heard - before ) / 0.004 );

		}

		before = state.heard;

	}

	report.expect ( worst < 0.001, stock::writer ( ).add ( "with fills up to 3 ms late and a device 0.02% fast, the frame that is heard is known within " ).real ( worst * 1000.0 ).add ( " ms" ).take ( ).get ( ) );
	report.expect ( least > 0.97 && most < 1.03, stock::writer ( ).add ( "and time runs evenly, from " ).real ( least ).add ( " to " ).real ( most ).add ( " of the clock's pace" ).take ( ).get ( ) );

}

void tests::latency_ticks_go_by_the_sound ( check& report ) {

	play::latency_state state;
	const int64_t begins = 5000000000ll;
	const double jumps [ 2 ] = { 0.0, 30.0 };
	int64_t spent = 0;
	int64_t now = begins;

	for ( double jump : jumps ) {

		for ( int32_t i = 0; i < 2000; i++ ) {

			now += 5000000;
			play::latency_follow ( state, now, static_cast < double > ( now - begins ) / 1e9 * 1.01 + jump );
			spent += play::latency_spend ( state );

		}

	}

	report.close ( static_cast < double > ( spent ) / 1e9, 20.2, 0.02, "in 20 seconds of a device 1% fast the ticks get 20.2 seconds, and none for a jump of 30 seconds when the device changes" );

	play::timing with;
	stock::text why;

	report.expect ( play::timing_default ( with ) && play::timing_set ( with, "by_sound", "on", why ) && with.by_sound && !play::timing_default ( with ), "ticking by the sound is a setting of the project" );

	stock::lines_writer out;

	play::timing_write ( with, out );

	stock::lines_document document;
	play::timing read;

	report.expect ( stock::lines_read ( out.out.get ( ), out.out.size ( ), document ) && play::timing_read ( document, 0, read, why ) && read.by_sound, "kept in its file" );

}

void tests::latency_clicks_on_the_frame ( check& report ) {

	play::latency_state state;
	sound::mixer mix;
	sound_take out ( 1, 480 );
	bool exact = true;
	int32_t clicks = 0;
	float before = 0.0f;

	mix.start ( sound_plain_settings ( 1, LATENCY_TESTS_RATE ) );
	report.expect ( !play::latency_begin ( state, mix, false, 5.0f ) && !play::latency_begin ( state, mix, false, 500.0f ), "a pace nobody could tap to is refused" );
	report.expect ( play::latency_begin ( state, mix, false, 90.0f ), "90 clicks a minute are fine" );

	for ( int32_t block = 0; block < 500; block++ ) {

		int64_t from = mix.now ( );

		play::latency_clicks ( state, mix );
		mix.mix_planes ( out.planes, 480 );

		for ( int32_t i = 0; i < 480; i++ ) {

			float now = stock::abs ( out.planes [ 0 ] [ i ] );

			if ( now > 0.4f && before == 0.0f ) {

				exact = exact && from + i == 32000 * ( clicks + 1 );
				clicks++;

			}

			before = now > 1e-6f ? now : i > 0 && stock::abs ( out.planes [ 0 ] [ i - 1 ] ) > 1e-6f ? before : 0.0f;

		}

	}

	report.expect ( clicks == 7 && exact, stock::writer ( ).add ( "in five seconds it clicks " ).number ( clicks ).add ( " times, each on the frame, 32000 apart" ).take ( ).get ( ) );
	mix.finish ( );

}

void tests::latency_finds_how_late_a_player_taps ( check& report ) {

	play::hearing_state state;
	world::world game;
	lathe::sound_request ask;
	const float late [ 5 ] = { 0.118f, 0.125f, 0.12f, 0.114f, 0.122f };
	int32_t click = -1;

	world::world_start ( game );
	play::hearing_start ( state, false );
	ask.act = lathe::sound_act::LATENCY_TAP;
	report.expect ( !play::hearing_ask ( state, ask ), "a tap means nothing outside a test" );
	ask.act = lathe::sound_act::LATENCY_TEST;
	ask.setting = "silent";
	ask.value = 90.0f;
	report.expect ( play::hearing_ask ( state, ask ), "a test starts" );
	ask.act = lathe::sound_act::LATENCY_TAP;

	for ( int32_t i = 0; i < 800; i++ ) {

		play::hearing_tick ( state, game, 1.0 / 60.0 );

		lathe::latency_facts facts = play::hearing_look ( state ).latency;

		if ( facts.click == click )
			continue;

		click = facts.click;

		float wanted = click == 9 ? 0.3f : late [ click % 5 ];

		while ( facts.since < wanted ) {

			play::hearing_tick ( state, game, 1.0 / 60.0 );
			facts = play::hearing_look ( state ).latency;

		}

		ask.seconds = facts.since - wanted;
		play::hearing_ask ( state, ask );

	}

	lathe::latency_facts facts = play::hearing_look ( state ).latency;

	report.expect ( facts.testing && facts.taps >= 15, stock::writer ( ).add ( "after " ).number ( facts.taps ).add ( " taps" ).take ( ).get ( ) );
	report.close ( facts.offset, 0.12, 0.0011, "the player is known to be 120 ms late, whatever one bad tap says" );
	report.close ( facts.spread, 0.002, 0.0011, "give or take 2 ms" );
	ask.act = lathe::sound_act::LATENCY_END;
	play::hearing_ask ( state, ask );
	report.expect ( !play::hearing_look ( state ).latency.testing && play::hearing_look ( state ).latency.taps == facts.taps, "what was found stays when the test ends" );
	play::hearing_stop ( state );

}

void tests::latency_moves_what_is_heard ( check& report ) {

	play::hearing_state state;
	world::world game;
	lathe::sound_request ask;

	world::world_start ( game );
	play::hearing_start ( state, false );

	for ( int32_t i = 0; i < 100; i++ )
		play::hearing_tick ( state, game, 0.02 );

	lathe::sound_facts facts = play::hearing_look ( state );

	report.expect ( facts.heard == facts.frame && facts.frame == 2 * LATENCY_TESTS_RATE, "a silent run hears each frame as it is mixed" );
	ask.act = lathe::sound_act::LATENCY_SET;
	ask.value = 0.15f;
	ask.seconds = 0.03f;
	report.expect ( play::hearing_ask ( state, ask ), "the delays of this player are set" );
	facts = play::hearing_look ( state );
	report.expect ( facts.frame - facts.heard == 7200, stock::writer ( ).add ( "what is heard is 7200 frames back: " ).number ( facts.frame - facts.heard ).take ( ).get ( ) );
	facts.tempo = 120.0f;
	facts.beat_heard = 8.0;
	report.close ( facts.beat_pressed ( 0.02 ), 7.9, 1e-6, "and a press 20 ms ago on a slow controller belongs a tenth of a beat back" );
	ask.value = 5.0f;
	report.expect ( !play::hearing_ask ( state, ask ), "a delay of seconds is refused" );
	play::hearing_stop ( state );

}

void tests::latency_tests ( suite& into ) {

	into.add ( "latency_follows_an_uneven_device", latency_follows_an_uneven_device );
	into.add ( "latency_ticks_go_by_the_sound", latency_ticks_go_by_the_sound );
	into.add ( "latency_clicks_on_the_frame", latency_clicks_on_the_frame );
	into.add ( "latency_finds_how_late_a_player_taps", latency_finds_how_late_a_player_taps );
	into.add ( "latency_moves_what_is_heard", latency_moves_what_is_heard );

}
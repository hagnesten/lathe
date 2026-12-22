#include "tests/sets_tests/sets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/mixing_tests/mixing_tests.h"
#include "play/hearing/hearing.h"
#include "ship/bundle/bundle.h"
#include "sound/formats/wav/wav.h"
#include "sound/mixing/desk/desk.h"
#include "world/store/store.h"
#include "world/types/types.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::sets_start ( const char* letters, sound::sound_set& out ) {

	stock::text why;

	sound::sets_read ( letters, stock::length ( letters ), out, why );

}

void tests::sets_picks ( const sound::sound_set& from, int32_t count, stock::list < int32_t >& out ) {

	sound::set_memory memory;
	stock::random_state chance = stock::random_seeded ( 7 );
	stock::list < sound::set_choice > choices;

	for ( int32_t i = 0; i < count; i++ ) {

		stock::list < sound::set_pick > picked;

		sound::sets_pick ( from, memory, chance, choices, picked );

		for ( const sound::set_pick& one : picked )
			out.push ( one.path [ 0 ] - 'a' );

	}

}

void tests::sets_click_file ( const stock::text& path, float level ) {

	sound::clip click;
	stock::list < uint8_t > bytes;

	click.make ( 1, HEARING_RATE, HEARING_RATE / 100 );

	for ( int32_t i = 0; i < click.frames; i++ )
		click.plane ( 0 ) [ i ] = level;

	sound::wav_write ( click, sound::wav_kind::FLOAT_32, bytes );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );

}

void tests::sets_files_come_back_as_written ( check& report ) {

	const char* written = "lathe sounds 1\norder shuffle\navoid 2\ngain -3.0 to 1.0\npitch 0.9 to 1.1\nwait 0.5 to 2.0\nsound \"a.wav\" weight 3.0 gain -6.0 pitch 2.0\nsound \"wet/b.ogg\" when ground water\n";
	const char* wrong [ 6 ] = { "lathe mixer 1\n", "lathe sounds 1\nsound a.wav\n", "lathe sounds 1\npitch 2 to 1\n", "lathe sounds 1\norder backwards\n", "lathe sounds 1\nsound \"a.wav\" loud\n", "lathe sounds 1\navoid 1 2\n" };
	sound::sound_set read;
	stock::text why;

	report.expect ( sound::sets_read ( written, stock::length ( written ), read, why ), why.get ( ) );
	report.expect ( read.order == sound::set_order::SHUFFLE && read.avoid == 2 && read.entries.count ( ) == 2 && read.entries [ 1 ].when == "ground" && read.entries [ 1 ].is == "water", "every line is read" );
	report.expect ( sound::sets_text ( read ) == written, "and written back as it was" );

	for ( const char* each : wrong )
		report.expect ( !sound::sets_read ( each, stock::length ( each ), read, why ) && why.starts ( "line " ) && read.entries.empty ( ), why.get ( ) );

	report.expect ( sound::sets_known ( stock::text ( "steps.SOUNDS" ) ) && !sound::sets_known ( stock::text ( ".sounds" ) ) && !sound::sets_known ( stock::text ( "steps.wav" ) ), "a set is known by its ending" );

}

void tests::sets_random_follows_the_weights ( check& report ) {

	sound::sound_set made;
	stock::list < int32_t > picks;
	int32_t heavy = 0;

	sets_start ( "lathe sounds 1\navoid 0\nsound \"a\" weight 3\nsound \"b\"\nsound \"c\" weight 0\n", made );
	sets_picks ( made, SETS_TESTS_PICKS, picks );

	bool never = true;

	for ( int32_t each : picks ) {

		heavy += each == 0 ? 1 : 0;
		never = never && each != 2;

	}

	report.close ( static_cast < double > ( heavy ) / SETS_TESTS_PICKS, 0.75, 0.02, "a weight of 3 against 1 is picked three times in four" );
	report.expect ( never, "and a weight of 0 never" );

}

void tests::sets_random_avoids_the_last_ones ( check& report ) {

	sound::sound_set made;
	stock::list < int32_t > picks;
	bool apart = true;
	int32_t counts [ 4 ] = { };

	sets_start ( "lathe sounds 1\navoid 2\nsound \"a\"\nsound \"b\"\nsound \"c\"\nsound \"d\"\n", made );
	sets_picks ( made, SETS_TESTS_PICKS, picks );

	for ( int32_t i = 0; i < picks.count ( ); i++ ) {

		apart = apart && ( i < 1 || picks [ i ] != picks [ i - 1 ] ) && ( i < 2 || picks [ i ] != picks [ i - 2 ] );
		counts [ picks [ i ] ]++;

	}

	report.expect ( apart, "none comes again within two of itself" );

	for ( int32_t each : counts )
		report.close ( static_cast < double > ( each ) / SETS_TESTS_PICKS, 0.25, 0.02, "and all four are heard as often" );

	picks.clear ( );
	sets_start ( "lathe sounds 1\navoid 9\nsound \"a\"\n", made );
	sets_picks ( made, 3, picks );
	report.expect ( picks.count ( ) == 3, "a set of one repeats it, whatever it is told to avoid" );

}

void tests::sets_shuffle_plays_each_once_a_round ( check& report ) {

	sound::sound_set made;
	stock::list < int32_t > picks;
	bool whole = true;
	bool seams = true;

	sets_start ( "lathe sounds 1\norder shuffle\nsound \"a\"\nsound \"b\"\nsound \"c\"\n", made );
	sets_picks ( made, 3000, picks );

	for ( int32_t i = 0; i < picks.count ( ); i += 3 ) {

		whole = whole && picks [ i ] != picks [ i + 1 ] && picks [ i ] != picks [ i + 2 ] && picks [ i + 1 ] != picks [ i + 2 ];
		seams = seams && ( i == 0 || picks [ i ] != picks [ i - 1 ] );

	}

	report.expect ( whole, "each round of three plays all three" );
	report.expect ( seams, "and no round starts with the sound the last one ended on" );

}

void tests::sets_sequence_and_together_keep_their_order ( check& report ) {

	sound::sound_set made;
	stock::list < int32_t > picks;

	sets_start ( "lathe sounds 1\norder sequence\nsound \"a\"\nsound \"b\"\nsound \"c\"\n", made );
	sets_picks ( made, 4, picks );
	report.expect ( picks.count ( ) == 4 && picks [ 0 ] == 0 && picks [ 1 ] == 1 && picks [ 2 ] == 2 && picks [ 3 ] == 0, "a sequence goes through its sounds and starts over" );
	picks.clear ( );
	made.order = sound::set_order::TOGETHER;
	sets_picks ( made, 1, picks );
	report.expect ( picks.count ( ) == 3 && picks [ 0 ] == 0 && picks [ 2 ] == 2, "together plays them all at once" );

	sound::set_memory memory;
	stock::random_state chance = stock::random_seeded ( 3 );
	stock::list < sound::set_choice > choices;
	bool inside = true;

	sets_start ( "lathe sounds 1\ngain -6 to -2\npitch 0.8 to 1.2\nsound \"a\" gain 2 pitch 2\n", made );

	for ( int32_t i = 0; i < 1000; i++ ) {

		stock::list < sound::set_pick > one;

		sound::sets_pick ( made, memory, chance, choices, one );
		inside = inside && one [ 0 ].gain >= 0.6309f && one [ 0 ].gain <= 1.0001f && one [ 0 ].pitch >= 1.5999f && one [ 0 ].pitch <= 2.4001f;

	}

	report.expect ( inside, "gains of -6 to -2 dB on a sound 2 dB up are 0.631 to 1, and pitches of 0.8 to 1.2 on one an octave up 1.6 to 2.4" );

}

void tests::sets_choices_pick_the_surface ( check& report ) {

	sound::sound_set made;
	stock::list < sound::set_choice > choices;
	stock::list < int32_t > fitting;

	sets_start ( "lathe sounds 1\nsound \"a\"\nsound \"b\" when ground snow\nsound \"c\" when ground snow\nsound \"d\" when ground wood\n", made );
	sound::sets_fitting ( made, choices, fitting );
	report.expect ( fitting.count ( ) == 1 && fitting [ 0 ] == 0, "with nothing chosen, the sounds that ask for nothing are picked from" );
	sound::sets_choose ( choices, "ground", "wood" );
	sound::sets_choose ( choices, "ground", "snow" );
	sound::sets_fitting ( made, choices, fitting );
	report.expect ( choices.count ( ) == 1 && fitting.count ( ) == 2 && fitting [ 0 ] == 1 && fitting [ 1 ] == 2, "on snow only the two snow sounds" );
	sound::sets_choose ( choices, "ground", "lava" );
	sound::sets_fitting ( made, choices, fitting );
	report.expect ( fitting.count ( ) == 1 && fitting [ 0 ] == 0, "and on ground the set does not know, the plain one again" );
	made.order = sound::set_order::TOGETHER;
	sound::sets_choose ( choices, "ground", "wood" );
	sound::sets_fitting ( made, choices, fitting );
	report.expect ( fitting.count ( ) == 2 && fitting [ 0 ] == 0 && fitting [ 1 ] == 3, "together, the chosen layer joins the ones that ask for nothing" );

}

void tests::sets_play_from_an_emitter_with_waits ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-sets", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	sets_click_file ( stock::path_join ( root, "low.wav" ), 0.25f );
	sets_click_file ( stock::path_join ( root, "high.wav" ), 0.5f );
	hearing_write ( stock::path_join ( root, "taps.sounds" ), "lathe sounds 1\norder sequence\nwait 0.4\nsound \"low.wav\"\nsound \"high.wav\"\n" );
	hearing_write ( stock::path_join ( root, "self.sounds" ), "lathe sounds 1\nsound \"self.sounds\"\n" );

	world::world game;
	play::hearing_state state;
	lathe::sound_3d emitter;
	world::store_handle clip;

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	world::store_text_set ( game.data, clip, "taps.sounds" );
	stock::bytes_copy ( &emitter.clip, &clip, 8 );

	world::entity made = world::world_create ( game );

	world::world_add ( game, made, game.types.position );
	stock::bytes_copy ( world::world_add ( game, made, game.types.sound_3d ), &emitter, sizeof ( emitter ) );

	stock::list < float > starts;
	stock::list < float > loud;
	float before = 0.0f;

	for ( int32_t i = 0; i < 128; i++ ) {

		float left = 0.0f;
		float right = 0.0f;

		play::hearing_update ( state, game, 0.1 );
		hearing_energy ( state, left, right );

		if ( left > 0.0f && before == 0.0f ) {

			starts.push ( static_cast < float > ( i ) * 0.1f );
			loud.push ( left );

		}

		before = left;

	}

	report.expect ( starts.count ( ) > 10, "a looping emitter plays its set again and again" );

	for ( int32_t i = 1; i < starts.count ( ); i++ ) {

		report.close ( starts [ i ] - starts [ i - 1 ], starts [ 1 ] - starts [ 0 ], 0.101, "with the same wait each time" );
		report.close ( loud [ i ] / loud [ i - 1 ], i % 2 ? 4.0 : 0.25, 0.1, "and the next sound of the sequence each time" );

	}

	report.expect ( starts [ 1 ] - starts [ 0 ] >= 0.4f && starts [ 1 ] - starts [ 0 ] < 0.75f, "the wait of 0.4 seconds runs from when a sound ends" );
	state.problem = stock::text ( );
	report.expect ( !play::hearing_play ( state, "self.sounds", nullptr, 1.0f, 1.0f ) && state.problem.find ( "holds itself" ) >= 0, state.problem.get ( ) );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::sets_play_at_a_place ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-place", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, "sounds" ) );
	hearing_tone_file ( stock::path_join ( root, "sounds/hum.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::sound_request ask;
	float left = 0.0f;
	float right = 0.0f;

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	ask.act = lathe::sound_act::PLAY_AT;
	ask.name = "hum";
	ask.place = { 4.0, 0.0, 0.0 };
	report.expect ( play::hearing_ask ( state, ask ), "game code plays a sound at a place" );
	play::hearing_update ( state, game, 0.1 );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.close ( right, 300.0 * 2.0 / 16.0, 0.5, "4 meters to the right it is heard at a quarter, in the right ear" );
	report.expect ( left < right * 0.01f, "and not in the left" );

	for ( int32_t i = 0; i < 12; i++ ) {

		play::hearing_update ( state, game, 0.1 );
		hearing_energy ( state, left, right );

	}

	play::hearing_update ( state, game, 0.1 );
	report.expect ( state.loose.empty ( ) && state.voices.empty ( ) && right == 0.0f, "once it has played it is gone" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

bool tests::sets_packed ( const ship::ship_result& result, const char* path ) {

	for ( const content::billet_source& one : result.packed )
		if ( one.path == path )
			return true;

	return false;

}

void tests::sets_are_made_and_shipped_with_their_sounds ( check& report ) {

	const char* sounds [ 4 ] = { "step_1.wav", "step_2.wav", "splash.wav", "coin.wav" };
	mixing_bench made;

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return;

	for ( const char* each : sounds )
		sets_click_file ( stock::path_join ( made.root, each ), 0.5f );

	workshop::action_result none = workshop::actions_command ( made.registry, made.at, "sound_set_make path=steps sounds=stomp*" );

	report.expect ( !none.fine && none.message == "no sound fits stomp*", none.message.get ( ) );

	workshop::action_result fine = workshop::actions_command ( made.registry, made.at, "sound_set_make path=steps sounds=step_*,splash.wav order=shuffle" );
	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( made.root, "steps.sounds" ), bytes );
	report.expect ( fine.fine && fine.value == "steps.sounds" && stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) == "lathe sounds 1\norder shuffle\nsound \"step_1.wav\"\nsound \"step_2.wav\"\nsound \"splash.wav\"\n", fine.message.get ( ) );
	report.expect ( !workshop::actions_command ( made.registry, made.at, "sound_set_make path=steps.sounds sounds=splash.wav" ).fine, "a file that is there is never written over" );

	ship::ship_request asked;
	ship::ship_result result;

	asked.content = made.root;
	asked.out = stock::path_join ( made.root, "out" );
	hearing_write ( stock::path_join ( made.root, "game.score" ), "lathe score 1\n" );
	os::folder_create ( asked.out );
	report.expect ( ship::ship_files ( asked, stock::text ( "sound_3d clip \"steps.sounds\"\n" ), result ), result.problem.get ( ) );
	report.expect ( sets_packed ( result, "steps.sounds" ) && sets_packed ( result, "step_2.wav" ) && sets_packed ( result, "splash.wav" ), "a scene that names the set ships its sounds with it" );
	report.expect ( sets_packed ( result, "coin.wav" ) && sets_packed ( result, "game.score" ), "and sounds that only game code plays ship too" );
	result = ship::ship_result ( );
	ship::ship_files ( asked, stock::text ( ), result );
	report.same ( result.packed.count ( ), 6, "shipping into a folder inside the game does not ship what was shipped before" );
	mixing_bench_close ( made );

}

void tests::sets_tests ( suite& into ) {

	into.add ( "sets_files_come_back_as_written", sets_files_come_back_as_written );
	into.add ( "sets_random_follows_the_weights", sets_random_follows_the_weights );
	into.add ( "sets_random_avoids_the_last_ones", sets_random_avoids_the_last_ones );
	into.add ( "sets_shuffle_plays_each_once_a_round", sets_shuffle_plays_each_once_a_round );
	into.add ( "sets_sequence_and_together_keep_their_order", sets_sequence_and_together_keep_their_order );
	into.add ( "sets_choices_pick_the_surface", sets_choices_pick_the_surface );
	into.add ( "sets_play_from_an_emitter_with_waits", sets_play_from_an_emitter_with_waits );
	into.add ( "sets_play_at_a_place", sets_play_at_a_place );
	into.add ( "sets_are_made_and_shipped_with_their_sounds", sets_are_made_and_shipped_with_their_sounds );

}
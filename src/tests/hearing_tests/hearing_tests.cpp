#include "tests/hearing_tests/hearing_tests.h"
#include "play/drawing/drawing.h"
#include "play/spatial/falloff/falloff.h"
#include "play/spatial/motion/motion.h"
#include "sound/formats/wav/wav.h"
#include "world/store/store.h"
#include "world/types/types.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/writing/writing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/packing/packing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::hearing_tone_file ( const stock::text& path ) {

	sound::clip tone;
	stock::list < uint8_t > bytes;

	tone.make ( 1, HEARING_RATE, HEARING_RATE );

	for ( int32_t i = 0; i < tone.frames; i++ )
		tone.plane ( 0 ) [ i ] = 0.5f * stock::sin ( static_cast < float > ( i ) * 2.0f * stock::pi_float * 440.0f / static_cast < float > ( HEARING_RATE ) );

	sound::wav_write ( tone, sound::wav_kind::FLOAT_32, bytes );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );

}

void tests::hearing_energy ( play::hearing_state& state, float& left, float& right ) {

	stock::list < float > frames;

	frames.resize ( HEARING_TESTS_FRAMES * state.mixer.settings.channels );
	state.mixer.mix ( frames.data ( ), HEARING_TESTS_FRAMES );
	left = 0.0f;
	right = 0.0f;

	for ( int32_t i = 0; i < HEARING_TESTS_FRAMES; i++ ) {

		left += frames [ i * 2 ] * frames [ i * 2 ];
		right += frames [ i * 2 + 1 ] * frames [ i * 2 + 1 ];

	}

}

void tests::hearing_shapes_by_distance_and_side ( check& report ) {

	play::listener ear;
	play::motion still;
	lathe::sound_3d one;
	stock::quaternion ahead;

	one.far = 20.0f;

	play::hearing_way way = play::hearing_shape ( ear, play::air ( ), one, { 0.5, 0.0, 0.0 }, ahead, still );

	report.expect ( way.gain == 1.0f && way.toward.x == 1.0f, "inside its near distance a sound is at full volume, and one to the right is all in the right ear" );
	way = play::hearing_shape ( ear, play::air ( ), one, { -4.0, 0.0, 0.0 }, ahead, still );
	report.close ( way.gain, 0.25, 0.0001, "four meters out it is a quarter as loud, falling as one over distance" );
	report.expect ( way.toward.x == -1.0f, "and one to the left is in the left ear" );
	way = play::hearing_shape ( ear, play::air ( ), one, { 0.0, 0.0, -10.0 }, ahead, still );
	report.close ( way.gain, 0.1, 0.0001, "ten meters out it is a tenth as loud" );
	report.expect ( way.toward.x == 0.0f, "and one straight ahead is in both ears alike" );
	way = play::hearing_shape ( ear, play::air ( ), one, { 0.0, 0.0, -18.0 }, ahead, still );
	report.close ( way.gain, 1.0 / 36.0, 0.0001, "past four fifths of its far distance it fades to nothing" );
	way = play::hearing_shape ( ear, play::air ( ), one, { 0.0, 25.0, 0.0 }, ahead, still );
	report.expect ( way.gain == 0.0f, "and beyond it, it is silent" );

	stock::quaternion west = { 0.0f, 0.70710678f, 0.0f, 0.70710678f };

	ear.turn = west;
	way = play::hearing_shape ( ear, play::air ( ), one, { 0.0, 0.0, -1.0 }, ahead, still );
	report.close ( way.toward.x, 1.0, 0.0001, "turned to the west, a listener hears the north on the right" );

}

void tests::hearing_falls_off_by_the_chosen_curve ( check& report ) {

	lathe::sound_3d one;

	one.near = 2.0f;
	one.far = 10.0f;
	one.falloff = lathe::SOUND_LINEAR;
	report.close ( play::falloff_level ( one, 1.0f ), 1.0, 0.0, "linear is full inside near" );
	report.close ( play::falloff_level ( one, 4.0f ), 0.75, 1e-6, "three quarters a quarter of the way out" );
	report.close ( play::falloff_level ( one, 10.0f ), 0.0, 0.0, "and nothing at far" );
	one.falloff = lathe::SOUND_SQUARE;
	report.close ( play::falloff_level ( one, 4.0f ), 0.25, 1e-6, "square loses 12 dB each time the distance doubles" );
	one.falloff = lathe::SOUND_CURVE;
	report.close ( play::falloff_level ( one, 9.0f ), 1.0, 0.0, "a curve with no keys holds the sound level up to far" );
	one.levels.keys = 3;
	one.levels.at [ 0 ] = 0.0f;
	one.levels.at [ 1 ] = 1.0f;
	one.levels.at [ 2 ] = 0.5f;
	one.levels.level [ 0 ] = 1.0f;
	one.levels.level [ 1 ] = 0.0f;
	one.levels.level [ 2 ] = 0.2f;
	report.close ( play::falloff_level ( one, 5.0f ), 0.2, 1e-6, "a curve passes through its keys, in order of where they stand" );

	float last = 2.0f;
	bool falls = true;

	for ( int32_t i = 0; i < 100; i++ ) {

		float next = play::falloff_level ( one, static_cast < float > ( i ) * 0.1f );

		falls = falls && next < last && next >= 0.0f;
		last = next;

	}

	report.expect ( falls, "and falls all the way between keys that fall, never past them" );

	const stock::vector3 facing = { 0.0f, 0.0f, -1.0f };
	const stock::vector3 side = { 1.0f, 0.0f, 0.0f };

	report.close ( play::falloff_cone ( one, facing, side ), 1.0, 0.0, "a sound without a cone is as loud on every side" );
	one.cone_inner = 60.0f;
	one.cone_outer = 300.0f;
	one.cone_level = 0.2f;
	report.close ( play::falloff_cone ( one, facing, facing ), 1.0, 0.0, "in front of its cone it is full" );
	report.close ( play::falloff_cone ( one, facing, side ), 0.6, 1e-5, "at its side, 180 of a cone from 60 to 300 degrees, it is halfway to 0.2" );
	report.close ( play::falloff_cone ( one, facing, -facing ), 0.2, 1e-6, "and behind it, at the outer level" );

}

void tests::hearing_bends_pitch_by_motion ( check& report ) {

	const stock::vector3 none;
	const stock::vector3 north = { 0.0f, 0.0f, -1.0f };

	report.close ( play::motion_doppler ( none, north * -34.32f, north, 1.0f, 343.2f ), 1.0 / 0.9, 1e-5, "a source coming at a tenth of the speed of sound is heard 1/0.9 as high" );
	report.close ( play::motion_doppler ( none, north * 34.32f, north, 1.0f, 343.2f ), 1.0 / 1.1, 1e-5, "and going away, 1/1.1" );
	report.close ( play::motion_doppler ( north * 34.32f, none, north, 1.0f, 343.2f ), 1.1, 1e-5, "a listener driving at it hears 1.1" );
	report.close ( play::motion_doppler ( none, north * -34.32f, north, 0.0f, 343.2f ), 1.0, 0.0, "an amount of 0 leaves the pitch" );
	report.close ( play::motion_doppler ( none, north * -900.0f, north, 1.0f, 343.2f ), 4.0, 1e-5, "and past the speed of sound it stops at four" );

	play::motion moving;

	for ( int32_t i = 0; i < 100; i++ )
		play::motion_follow ( moving, { 0.1 * i, 0.0, 0.0 }, 1.0 / 128.0, 343.2f );

	report.close ( moving.velocity.x, 12.8, 0.01, "a tenth of a meter each 128th of a second is 12.8 m/s" );
	play::motion_follow ( moving, { 5000.0, 0.0, 0.0 }, 1.0 / 128.0, 343.2f );
	report.close ( moving.velocity.x, 0.0, 0.0, "and a jump across the level is not a speed" );

}

void tests::hearing_hears_with_every_listener ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-ears", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "hum.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::sound_3d emitter;
	lathe::listener_3d ears;
	world::store_handle clip;
	const double places [ 3 ] [ 3 ] = { { 0.0, 0.0, 0.0 }, { 100.0, 0.0, 0.0 }, { 96.0, 0.0, 0.0 } };
	world::entity made [ 3 ];
	float left = 0.0f;
	float right = 0.0f;

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	world::store_text_set ( game.data, clip, "hum.wav" );
	stock::bytes_copy ( &emitter.clip, &clip, 8 );

	for ( int32_t i = 0; i < 3; i++ ) {

		made [ i ] = world::world_create ( game );
		stock::bytes_copy ( world::world_add ( game, made [ i ], game.types.position ), places [ i ], 24 );

	}

	stock::bytes_copy ( world::world_add ( game, made [ 0 ], game.types.listener_3d ), &ears, sizeof ( ears ) );
	stock::bytes_copy ( world::world_add ( game, made [ 2 ], game.types.sound_3d ), &emitter, sizeof ( emitter ) );
	play::hearing_update ( state, game );
	hearing_energy ( state, left, right );
	report.expect ( state.listeners.count ( ) == 1 && left + right == 0.0f, "one listener 96 meters from a sound that reaches 40 does not hear it" );
	stock::bytes_copy ( world::world_add ( game, made [ 1 ], game.types.listener_3d ), &ears, sizeof ( ears ) );
	play::hearing_update ( state, game );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.close ( left, 300.0 * 2.0 / 16.0, 0.5, "with a second view 4 meters to its right it is heard at a quarter, in that view's left ear" );
	report.expect ( state.listeners.count ( ) == 2 && right < left * 0.01f, "and the first view does not turn it down" );
	ears.active = false;
	stock::bytes_copy ( world::world_write ( game, made [ 1 ], game.types.listener_3d ), &ears, sizeof ( ears ) );
	play::hearing_update ( state, game );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.expect ( state.listeners.count ( ) == 1 && left + right == 0.0f, "a listener that is switched off hears nothing" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_plays_emitters_where_they_are ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-hearing", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "hum.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::camera_3d lens;
	lathe::sound_3d emitter;
	world::store_handle clip;
	const double eye [ 3 ] = { 0.0, 0.0, 0.0 };
	const double east [ 3 ] = { 5.0, 0.0, 0.0 };
	const double west [ 3 ] = { -5.0, 0.0, 0.0 };
	float left = 0.0f;
	float right = 0.0f;

	world::world_start ( game );
	state.root = root;

	bool started = play::hearing_start ( state, false );

	report.expect ( started && state.stream == nullptr, "the mixer runs without a sound device, so tests stay silent" );

	world::entity camera = world::world_create ( game );
	world::entity hum = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), eye, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lathe::camera_3d ) );
	stock::bytes_copy ( world::world_add ( game, hum, game.types.position ), east, 24 );
	world::store_text_set ( game.data, clip, "hum.wav" );

	uint8_t* cell = world::world_add ( game, hum, game.types.sound_3d );

	stock::bytes_copy ( cell, &clip, 8 );
	stock::bytes_copy ( cell + 8, &emitter.volume, 16 );
	cell [ 24 ] = 1;
	cell [ 25 ] = 1;
	play::hearing_update ( state, game );
	hearing_energy ( state, left, right );

	stock::writer said;

	said.add ( "an emitter five meters to the camera's right is heard in the right ear: " ).number ( static_cast < int32_t > ( right * 1000.0f ) ).add ( " against " ).number ( static_cast < int32_t > ( left * 1000.0f ) );
	report.expect ( state.voices.count ( ) == 1 && right > 0.0f && right > left * 20.0f, said.get ( ) );

	stock::bytes_copy ( world::world_write ( game, hum, game.types.position ), west, 24 );
	play::hearing_update ( state, game );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	said = stock::writer ( );
	said.add ( "moved to its left, it follows to the left ear: " ).number ( static_cast < int32_t > ( left * 1000.0f ) ).add ( " against " ).number ( static_cast < int32_t > ( right * 1000.0f ) );
	report.expect ( left > right * 20.0f, said.get ( ) );

	world::world_remove ( game, hum, game.types.sound_3d );
	play::hearing_update ( state, game );
	report.expect ( state.voices.empty ( ), "taking its sound_3d away stops its voice" );

	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_plays_sounds_from_game_code ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-sounds", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, stock::text ( "sounds" ) ) );
	hearing_tone_file ( stock::path_join ( root, stock::text ( "sounds/coin.wav" ) ) );

	play::hearing_state state;
	float left = 0.0f;
	float right = 0.0f;

	state.root = root;
	play::hearing_start ( state, false );
	play::hearing_output_play ( &state, "coin", 1.0f, 1.0f );
	hearing_energy ( state, left, right );
	report.expect ( state.played == 1 && left > 1.0f && stock::abs ( left - right ) < left * 0.05f, "a sound named coin plays sounds/coin.wav from the game's folder, centered" );
	report.expect ( !play::hearing_play ( state, "missing", nullptr, 1.0f, 1.0f ) && state.played == 1, "a name with no file plays nothing" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_takes_up_a_changed_file ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-changed", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "sounds/coin.wav" );
	play::hearing_state state;
	sound::clip quiet;
	stock::list < uint8_t > bytes;
	float left = 0.0f;
	float right = 0.0f;

	os::folder_create ( stock::path_join ( root, "sounds" ) );
	hearing_tone_file ( file );
	state.root = root;
	play::hearing_start ( state, false );
	play::hearing_output_play ( &state, "coin", 1.0f, 1.0f );
	hearing_energy ( state, left, right );
	report.expect ( left > 1.0f && !play::hearing_reload ( state, stock::path_join ( root, "sounds/other.wav" ) ), "a file no sound came from changes nothing" );
	quiet.make ( 1, HEARING_RATE, HEARING_RATE );
	sound::wav_write ( quiet, sound::wav_kind::FLOAT_32, bytes );
	os::file_save ( file, bytes );
	report.expect ( play::hearing_reload ( state, file ) && state.retired.count ( ) == 1, "the old sound is kept while it still plays" );
	hearing_energy ( state, left, right );
	report.expect ( left > 1.0f, "and is heard to its end" );

	for ( int32_t i = 0; i < 12; i++ )
		hearing_energy ( state, left, right );

	play::hearing_output_play ( &state, "coin", 1.0f, 1.0f );
	hearing_energy ( state, left, right );
	play::hearing_retire ( state );
	report.expect ( left == 0.0f && state.retired.empty ( ), "the next one plays the new file and the old sound is let go" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_write ( const stock::text& path, const char* letters ) {

	os::file_replace ( path, letters, stock::length ( letters ) );

}

void tests::hearing_reads_the_mixer_file_and_reloads_it ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-mixer", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, stock::text ( "sounds" ) ) );
	hearing_tone_file ( stock::path_join ( root, stock::text ( "sounds/coin.wav" ) ) );

	play::hearing_state state;
	lathe::sound_request ask;
	stock::text file = stock::path_join ( root, stock::text ( "game.mixer" ) );
	float left = 0.0f;
	float right = 0.0f;

	hearing_write ( file, "lathe mixer 1\nbus ui gain -96\nbus music\n" );
	state.root = root;
	state.mixer_file = file;
	play::hearing_start ( state, false );
	report.expect ( state.mixer_problem.empty ( ) && sound::rig_bus_id ( state.rig, "ui" ) > 0 && sound::rig_bus_id ( state.rig, "music" ) > 0, "the game's mixer file sets up its buses when sound starts" );
	ask.name = "coin";
	ask.bus = "ui";
	report.expect ( play::hearing_ask ( state, ask ), "game code plays a sound on a bus by name" );
	hearing_energy ( state, left, right );
	report.close ( left + right, 0.0, 1e-9, "a sound on a silent bus is not heard" );
	hearing_write ( file, "lathe mixer 1\nbus ui\nbus music\n" );
	report.expect ( play::hearing_mixer_check ( state ) && state.reloads == 1, "a changed file is read again while the game plays" );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.expect ( left > 1.0f, "and the sound is heard once its bus is turned up" );
	report.expect ( !play::hearing_mixer_check ( state ) && state.reloads == 1, "an unchanged file is not read again" );
	ask.act = lathe::sound_act::BUS_GAIN;
	ask.value = -96.0f;
	ask.seconds = 0.0f;
	report.expect ( play::hearing_ask ( state, ask ), "game code sets a bus's gain in decibels" );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.close ( left + right, 0.0, 1e-9, "and the bus goes quiet" );
	ask.bus = "nothing";
	report.expect ( !play::hearing_ask ( state, ask ), "a bus the file does not have cannot be set" );
	hearing_write ( file, "lathe mixer 1\nbus ui gain loudly\n" );
	report.expect ( !play::hearing_mixer_check ( state ), "a broken file is not taken" );
	report.expect ( state.mixer_problem == "the mixer file game.mixer line 2: a gain is in decibels, from -96 to 24", state.mixer_problem.get ( ) );
	report.expect ( sound::rig_bus_id ( state.rig, "music" ) > 0, "and the buses of the last good file stay" );
	play::hearing_stop ( state );
	hearing_write ( file, "lathe mixer 1\nbus music\nbus\n" );
	play::hearing_start ( state, false );
	report.expect ( state.mixer_problem.starts ( "the mixer file game.mixer line 3: " ) && state.rig.buses.count ( ) == 1, "a game whose mixer file is broken starts with the master bus alone and says why" );
	ask.act = lathe::sound_act::PLAY;
	ask.bus = "ui";
	report.expect ( play::hearing_ask ( state, ask ) && state.problem.starts ( "there is no bus named ui" ), "a sound on a bus that is not there plays on the master" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_routes_emitters_by_their_bus ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-routes", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "hum.wav" ) );
	hearing_write ( stock::path_join ( root, "game.mixer" ), "lathe mixer 1\nbus distant gain -96\n" );

	world::world game;
	play::hearing_state state;
	lathe::camera_3d lens;
	lathe::sound_3d emitter;
	world::store_handle clip;
	world::store_handle bus;
	const double eye [ 3 ] = { 0.0, 0.0, 0.0 };
	const double ahead [ 3 ] = { 0.0, 0.0, -1.0 };
	float left = 0.0f;
	float right = 0.0f;

	world::world_start ( game );
	state.root = root;
	state.mixer_file = stock::path_join ( root, "game.mixer" );
	play::hearing_start ( state, false );

	world::entity camera = world::world_create ( game );
	world::entity hum = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), eye, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lathe::camera_3d ) );
	stock::bytes_copy ( world::world_add ( game, hum, game.types.position ), ahead, 24 );
	world::store_text_set ( game.data, clip, "hum.wav" );
	world::store_text_set ( game.data, bus, "distant" );

	uint8_t* cell = world::world_add ( game, hum, game.types.sound_3d );

	stock::bytes_copy ( cell, &clip, 8 );
	stock::bytes_copy ( cell + 8, &emitter.volume, 16 );
	cell [ 24 ] = 1;
	cell [ 25 ] = 1;
	stock::bytes_copy ( cell + TYPES_SOUND_3D_BUS, &bus, 8 );
	play::hearing_update ( state, game );
	hearing_energy ( state, left, right );
	report.expect ( state.voices.count ( ) == 1 && left + right == 0.0f, "an emitter on a silent bus plays but is not heard" );

	world::store_handle none;

	stock::bytes_copy ( world::world_write ( game, hum, game.types.sound_3d ) + TYPES_SOUND_3D_BUS, &none, 8 );
	play::hearing_update ( state, game );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.expect ( left > 1.0f && right > 1.0f, "cleared, its bus is the master and it is heard, without starting over" );
	report.expect ( state.voices.count ( ) == 1 && state.voices [ 0 ].route == MIXER_MASTER, "the same voice moved to the master" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_wait_for_music ( const play::hearing_state& state, int32_t frames ) {

	int64_t deadline = os::clock_now ( ) + 10000000000ll;
	bool filled = false;

	while ( !filled && os::clock_now ( ) < deadline ) {

		filled = true;

		for ( const play::music_track* one : state.music.tracks )
			filled = filled && one->source.written.load ( ) - one->source.taken.load ( ) > frames + RESAMPLER_TAPS;

		if ( !filled )
			os::thread_yield ( );

	}

}

void tests::hearing_music_loops_and_crossfades ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-music", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "calm.wav" ) );
	hearing_tone_file ( stock::path_join ( root, "fight.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::sound_request ask;
	float left = 0.0f;
	float right = 0.0f;
	float first = 0.0f;
	bool even = true;

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	ask.act = lathe::sound_act::MUSIC;
	ask.name = "calm.wav";
	report.expect ( play::hearing_ask ( state, ask ) && state.clips.empty ( ), "game code starts music, which is not read whole" );
	hearing_energy ( state, left, right );
	hearing_wait_for_music ( state, HEARING_TESTS_FRAMES );
	hearing_energy ( state, first, right );

	for ( int32_t block = 0; block < 30; block++ ) {

		hearing_wait_for_music ( state, HEARING_TESTS_FRAMES );
		hearing_energy ( state, left, right );
		even = even && stock::abs ( left - first ) < first * 0.01f;

	}

	stock::writer said;

	said.add ( "a one second file loops for three seconds without a gap, each tenth of a second at energy " ).real ( first );
	report.expect ( stock::abs ( first - 300.0f ) < 3.0f && even, said.get ( ) );
	report.expect ( play::hearing_ask ( state, ask ) && state.music.tracks.count ( ) == 1, "asking for the music that is playing does not start it over" );
	ask.name = "fight.wav";
	ask.seconds = 0.5f;
	report.expect ( play::hearing_ask ( state, ask ) && state.music.tracks.count ( ) == 2, "other music fades in while the first fades out" );

	for ( int32_t block = 0; block < 6; block++ ) {

		hearing_wait_for_music ( state, HEARING_TESTS_FRAMES );
		hearing_energy ( state, left, right );

	}

	play::hearing_update ( state, game );

	const play::music_track* now = play::music_now ( state.music );

	report.expect ( state.music.tracks.count ( ) == 1 && now && now->path.ends ( "fight.wav" ), "after the fade only the new music is left and the first one's file is closed" );
	report.expect ( stock::abs ( left - first ) < first * 0.01f, "at full level" );
	ask.name = "gone.ogg";
	report.expect ( !play::hearing_ask ( state, ask ) && state.problem == "the music gone.ogg cannot play: the file cannot be read" && play::music_now ( state.music ) == now, "music that cannot be read says so and leaves the playing one alone" );
	ask.name = nullptr;
	ask.seconds = 0.0f;
	play::hearing_ask ( state, ask );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	play::hearing_update ( state, game );
	report.expect ( left == 0.0f && state.music.tracks.empty ( ), "asking for no music ends it" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_music_plays_out_of_a_pack ( check& report ) {

	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-packed-music", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text tone = stock::path_join ( root, "calm.wav" );
	stock::text pack = stock::path_join ( root, "game.billet" );
	stock::list < content::billet_source > files;
	content::billet_source one;
	content::billet_report made;
	play::hearing_state state;
	lathe::sound_request ask;
	float left = 0.0f;
	float right = 0.0f;
	bool even = true;

	hearing_tone_file ( tone );
	one.path = stock::text ( "calm.wav" );
	one.file = tone;
	files.push ( one );
	report.expect ( content::billet_write ( pack, files, nullptr, made, why ) && content::mounting_add ( root, pack, why ), why.empty ( ) ? "the music goes into a pack" : why.get ( ) );
	os::file_remove ( tone );
	state.root = root;
	play::hearing_start ( state, false );
	ask.act = lathe::sound_act::MUSIC;
	ask.name = "calm.wav";
	report.expect ( play::hearing_ask ( state, ask ), state.problem.empty ( ) ? "music with no file on disk starts from the pack" : state.problem.get ( ) );
	hearing_energy ( state, left, right );

	for ( int32_t block = 0; block < 30; block++ ) {

		hearing_wait_for_music ( state, HEARING_TESTS_FRAMES );
		hearing_energy ( state, left, right );
		even = even && stock::abs ( left - 300.0f ) < 3.0f;

	}

	report.expect ( even, "and loops for three seconds without a gap" );
	play::hearing_stop ( state );
	content::mounting_drop ( root );
	os::folder_remove_tree ( root );

}

void tests::hearing_blends_into_a_mood_and_back ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-moods", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "game.mixer" );

	hearing_tone_file ( stock::path_join ( root, "tone.wav" ) );
	hearing_write ( file, "lathe mixer 1\nbus world\neffect world high_shelf\nmood far over 0.1\nmood far gain world -6.0206\nmood far effect world high_shelf gain -9\n" );

	play::hearing_state state;
	lathe::sound_request ask;
	float left = 0.0f;
	float right = 0.0f;
	stock::writer said;

	state.root = root;
	state.mixer_file = file;
	play::hearing_start ( state, false );
	ask.name = "tone.wav";
	ask.bus = "world";
	play::hearing_ask ( state, ask );
	hearing_energy ( state, left, right );
	ask.act = lathe::sound_act::MOOD;
	ask.name = "far";
	ask.seconds = -1.0f;
	report.expect ( play::hearing_ask ( state, ask ), "game code moves the mix into a mood by name" );
	hearing_energy ( state, left, right );
	said.add ( "over the mood's tenth of a second the level glides from one to a half, so the energy is 7/12 of 300: " ).real ( left );
	report.expect ( stock::abs ( left - 175.0f ) < 10.0f, said.get ( ) );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.expect ( stock::abs ( left - 75.0f ) < 1.5f, "then holds at half, a quarter of the energy" );
	report.expect ( state.rig.buses [ 1 ].effects [ 0 ].values [ 2 ] == -9.0f, "with the effect at the mood's setting" );
	ask.name = "near";
	report.expect ( !play::hearing_ask ( state, ask ) && state.problem == "there is no mood named near in the mixer" && state.mood == "far", "a mood the file does not have is refused and the mix stays" );
	hearing_write ( file, "lathe mixer 1\nbus world\neffect world high_shelf\nmood far over 0.1\nmood far gain world -12.0412\n" );
	play::hearing_mixer_check ( state );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.expect ( stock::abs ( left - 18.75f ) < 0.4f && state.rig.buses [ 1 ].effects [ 0 ].values [ 2 ] == 0.0f, "a mood changed in the file is heard while it is on" );
	ask.name = nullptr;
	ask.seconds = 0.0f;
	report.expect ( play::hearing_ask ( state, ask ) && state.mood.empty ( ) && state.rig.buses [ 1 ].decibels == 0.0f, "no mood brings back the file's own mix" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_sound_3d_has_the_sdk_layout ( check& report ) {

	world::world game;

	world::world_start ( game );

	const world::type_record* sound = world::types_at ( game.types, game.types.sound_3d );
	lathe::sound_3d one;
	const uint8_t* start = reinterpret_cast < const uint8_t* > ( &one );
	int64_t bus = reinterpret_cast < const uint8_t* > ( &one.bus ) - start;
	int64_t levels = reinterpret_cast < const uint8_t* > ( &one.levels ) - start;

	stock::writer said;

	said.add ( "sound_3d has the SDK's layout, with its bus after playing: " ).number ( sound ? sound->size : -1 ).add ( " bytes here, " ).number ( static_cast < int64_t > ( sizeof ( lathe::sound_3d ) ) ).add ( " in the SDK, the bus at " ).number ( bus );
	report.expect ( sound && sound->size == static_cast < int32_t > ( sizeof ( lathe::sound_3d ) ) && bus == TYPES_SOUND_3D_BUS && levels == TYPES_SOUND_3D_LEVELS, said.get ( ) );
	report.expect ( sound && stock::bytes_equal ( sound->defaults.data ( ), start, reinterpret_cast < const uint8_t* > ( &one.speed ) + 4 - start ), "and starts out as the SDK's does" );

}

void tests::hearing_goes_on_without_a_sound_device ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-unheard", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	play::hearing_state state;

	hearing_tone_file ( stock::path_join ( root, "tone.wav" ) );
	state.root = root;
	play::hearing_start ( state, false );
	play::hearing_play ( state, "tone.wav", nullptr, 1.0f, 1.0f );

	for ( int32_t i = 0; i < 63; i++ )
		play::hearing_pass ( state, 1.0 / 64.0 );

	report.same ( state.mixer.counts ( ).playing, 1, "a second of sound still plays after 63 ticks of 64 a second" );

	for ( int32_t i = 0; i < 4; i++ )
		play::hearing_pass ( state, 1.0 / 64.0 );

	report.same ( state.mixer.counts ( ).playing, 0, "and has ended soon after the last, so its voice is free again" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_notes_keep_place_pace_and_moment ( check& report ) {

	play::hearing_state first;
	play::hearing_state again;
	lathe::sound_request one;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-notes", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "tone.wav" ) );

	play::hearing_state* both [ 2 ] = { &first, &again };

	for ( play::hearing_state* each : both ) {

		each->root = root;
		play::hearing_start ( *each, false );
		each->noting = true;
		play::hearing_begin ( *each, 1, play::hearing_moment::TICK );

	}

	one.act = lathe::sound_act::PLAY_AT;
	one.name = "tone.wav";
	one.speed = 1.5f;
	one.place = { 100000.25, -3.5, 7.0 };
	one.near = 2.0f;
	one.far = 90.0f;
	one.walls = 0.75f;
	one.when = first.mixer.now ( ) + 24000;
	play::hearing_output_ask ( &first, one );

	int32_t size = first.noted.count ( );

	one.act = lathe::sound_act::LATENCY_TAP;
	play::hearing_output_ask ( &first, one );
	report.same ( first.noted.count ( ), size, "what belongs to a player's device is not kept" );
	play::hearing_play_noted ( again, first.noted );

	bool same = size > 0 && again.noted.count ( ) == 0;

	report.expect ( same, "playing back notes nothing by itself" );

	stock::pack_reader in ( first.noted.data ( ) + size - 44, 44 );

	report.expect ( in.f32 ( ) == 1.5f && stock::abs ( in.f32 ( ) - 0.5f ) < 1.0e-6f, "the speed and the half second to wait are kept" );
	report.expect ( in.f64 ( ) == 100000.25 && in.f64 ( ) == -3.5 && in.f64 ( ) == 7.0, "and the place, exactly" );
	report.expect ( in.f32 ( ) == 2.0f && in.f32 ( ) == 90.0f && in.f32 ( ) == 0.75f, "with its reach and walls" );
	report.same ( again.played, first.played, "and the other world plays it" );

	stock::list < uint8_t > cut = first.noted;

	cut.resize ( size - 3 );
	play::hearing_play_noted ( again, cut );
	report.same ( again.played, first.played, "a note cut short plays nothing" );
	play::hearing_stop ( first );
	play::hearing_stop ( again );
	os::folder_remove_tree ( root );

}

void tests::hearing_tests ( suite& into ) {

	into.add ( "hearing_goes_on_without_a_sound_device", hearing_goes_on_without_a_sound_device );
	into.add ( "hearing_notes_keep_place_pace_and_moment", hearing_notes_keep_place_pace_and_moment );
	into.add ( "hearing_shapes_by_distance_and_side", hearing_shapes_by_distance_and_side );
	into.add ( "hearing_falls_off_by_the_chosen_curve", hearing_falls_off_by_the_chosen_curve );
	into.add ( "hearing_bends_pitch_by_motion", hearing_bends_pitch_by_motion );
	into.add ( "hearing_hears_with_every_listener", hearing_hears_with_every_listener );
	into.add ( "hearing_plays_emitters_where_they_are", hearing_plays_emitters_where_they_are );
	into.add ( "hearing_plays_sounds_from_game_code", hearing_plays_sounds_from_game_code );
	into.add ( "hearing_takes_up_a_changed_file", hearing_takes_up_a_changed_file );
	into.add ( "hearing_reads_the_mixer_file_and_reloads_it", hearing_reads_the_mixer_file_and_reloads_it );
	into.add ( "hearing_routes_emitters_by_their_bus", hearing_routes_emitters_by_their_bus );
	into.add ( "hearing_music_loops_and_crossfades", hearing_music_loops_and_crossfades );
	into.add ( "hearing_music_plays_out_of_a_pack", hearing_music_plays_out_of_a_pack );
	into.add ( "hearing_blends_into_a_mood_and_back", hearing_blends_into_a_mood_and_back );
	into.add ( "hearing_sound_3d_has_the_sdk_layout", hearing_sound_3d_has_the_sdk_layout );

}
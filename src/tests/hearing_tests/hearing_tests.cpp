#include "tests/hearing_tests/hearing_tests.h"
#include "play/drawing/drawing.h"
#include "sound/formats/wav/wav.h"
#include "world/store/store.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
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

	const double listener [ 3 ] = { 0.0, 0.0, 0.0 };
	const float right [ 3 ] = { 1.0f, 0.0f, 0.0f };
	const double near_right [ 3 ] = { 0.5, 0.0, 0.0 };
	const double far_left [ 3 ] = { -4.0, 0.0, 0.0 };
	const double ahead [ 3 ] = { 0.0, 0.0, -10.0 };
	const double fading [ 3 ] = { 0.0, 0.0, -18.0 };
	const double gone [ 3 ] = { 0.0, 25.0, 0.0 };
	float gain = 0.0f;
	float pan = 0.0f;

	play::hearing_shape ( listener, right, near_right, 1.0f, 20.0f, gain, pan );
	report.expect ( gain == 1.0f && pan == 1.0f, "inside its near distance a sound is at full volume, and one to the right is all in the right ear" );
	play::hearing_shape ( listener, right, far_left, 1.0f, 20.0f, gain, pan );
	report.expect ( stock::abs ( gain - 0.25f ) < 0.0001f && pan == -1.0f, "four meters out it is a quarter as loud, falling as one over distance, and one to the left is in the left ear" );
	play::hearing_shape ( listener, right, ahead, 1.0f, 20.0f, gain, pan );
	report.expect ( stock::abs ( gain - 0.1f ) < 0.0001f && pan == 0.0f, "one straight ahead is in both ears alike" );
	play::hearing_shape ( listener, right, fading, 1.0f, 20.0f, gain, pan );
	report.expect ( stock::abs ( gain - 1.0f / 36.0f ) < 0.0001f, "past four fifths of its far distance it fades to nothing" );
	play::hearing_shape ( listener, right, gone, 1.0f, 20.0f, gain, pan );
	report.expect ( gain == 0.0f, "and beyond it, it is silent" );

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

void tests::hearing_plays_cues_from_game_code ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-cues", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, stock::text ( "sounds" ) ) );
	hearing_tone_file ( stock::path_join ( root, stock::text ( "sounds/coin.wav" ) ) );

	play::hearing_state state;
	float left = 0.0f;
	float right = 0.0f;

	state.root = root;
	play::hearing_start ( state, false );
	play::hearing_output_cue ( &state, "coin", 1.0f, 1.0f );
	hearing_energy ( state, left, right );
	report.expect ( state.cues == 1 && left > 1.0f && stock::abs ( left - right ) < left * 0.05f, "a cue named coin plays sounds/coin.wav from the game's folder, centered" );
	report.expect ( !play::hearing_cue ( state, "missing", 1.0f, 1.0f ) && state.cues == 1, "a cue with no file plays nothing" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::hearing_tests ( suite& into ) {

	into.add ( "hearing_shapes_by_distance_and_side", hearing_shapes_by_distance_and_side );
	into.add ( "hearing_plays_emitters_where_they_are", hearing_plays_emitters_where_they_are );
	into.add ( "hearing_plays_cues_from_game_code", hearing_plays_cues_from_game_code );

}
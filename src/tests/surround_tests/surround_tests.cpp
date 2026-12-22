#include "tests/surround_tests/surround_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "play/hearing/hearing.h"
#include "sound/formats/wav/wav.h"
#include "sound/mixing/fields/fields.h"
#include "sound/mixing/heads/heads.h"
#include "sound/mixing/mixer/mixer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/store/store.h"

stock::vector3 tests::surround_toward ( float angle, float height ) {

	float turned = stock::radians ( angle );
	float over = stock::radians ( height );

	return { stock::sin ( turned ) * stock::cos ( over ), stock::sin ( over ), -stock::cos ( turned ) * stock::cos ( over ) };

}

void tests::surround_points_add_up ( check& report ) {

	double worst = 0.0;
	float ahead [ FIELDS_CHANNELS_MOST ];

	for ( int32_t a = 0; a < FIELDS_CHANNELS_MOST; a++ ) {

		for ( int32_t b = 0; b < FIELDS_CHANNELS_MOST; b++ ) {

			double sum = 0.0;

			for ( int32_t p = 0; p < FIELDS_POINTS; p++ ) {

				float spread [ FIELDS_CHANNELS_MOST ];

				sound::fields_spread ( sound::fields_point ( p ), spread );
				sum += static_cast < double > ( spread [ a ] ) * spread [ b ] / FIELDS_POINTS;

			}

			worst = stock::max ( worst, stock::abs ( sum * ( 2 * sound::fields_degree ( a ) + 1 ) - ( a == b ? 1.0 : 0.0 ) ) );

		}

	}

	report.expect ( worst < 2e-6, stock::writer ( ).add ( "over the 24 points the 16 channels are independent and as strong as they should be, all 256 pairs within " ).real ( worst ).take ( ).get ( ) );
	sound::fields_spread ( { 0.0f, 0.0f, -1.0f }, ahead );
	report.expect ( ahead [ 0 ] == 1.0f && ahead [ 3 ] == 1.0f && ahead [ 1 ] == 0.0f && ahead [ 2 ] == 0.0f, "a sound ahead is in the fourth channel" );
	sound::fields_spread ( { -1.0f, 0.0f, 0.0f }, ahead );
	report.expect ( ahead [ 1 ] == 1.0f && ahead [ 3 ] == 0.0f, "one on the left in the second" );
	sound::fields_spread ( { 0.0f, 1.0f, 0.0f }, ahead );
	report.expect ( ahead [ 2 ] == 1.0f && ahead [ 6 ] == 1.0f && ahead [ 12 ] == 1.0f, "and one above in the third, seventh and thirteenth" );

}

void tests::surround_turns_with_the_listener ( check& report ) {

	const int32_t counts [ 3 ] = { 4, 9, 16 };
	double worst = 0.0;

	for ( int32_t channels : counts ) {

		for ( int32_t i = 0; i < 24; i++ ) {

			float turn [ FIELDS_CHANNELS_MOST * FIELDS_CHANNELS_MOST ];
			float held [ FIELDS_CHANNELS_MOST ];
			float wanted [ FIELDS_CHANNELS_MOST ];
			stock::vector3 toward = surround_toward ( static_cast < float > ( i ) * 37.0f, static_cast < float > ( i % 7 ) * 25.0f - 75.0f );
			stock::quaternion facing = stock::normalize ( stock::quaternion { 0.3f, static_cast < float > ( i ) * 0.2f - 2.0f, 0.1f * static_cast < float > ( i % 5 ), 1.0f } );

			sound::fields_turn ( channels, facing, turn );
			sound::fields_spread ( toward, held );
			sound::fields_spread ( stock::rotate ( stock::conjugate ( facing ), toward ), wanted );

			for ( int32_t c = 0; c < channels; c++ ) {

				double sum = 0.0;

				for ( int32_t k = 0; k < channels; k++ )
					sum += static_cast < double > ( turn [ c * channels + k ] ) * held [ k ];

				worst = stock::max ( worst, stock::abs ( sum - wanted [ c ] ) );

			}

		}

	}

	report.expect ( worst < 5e-6, stock::writer ( ).add ( "a turned field is the same as one recorded with everything turned, within " ).real ( worst ).take ( ).get ( ) );

}

void tests::surround_reaches_the_right_speakers ( check& report ) {

	const int32_t channels [ 3 ] = { 4, 9, 16 };
	const int32_t outs [ 4 ] = { 2, 6, 8, 12 };
	const float around [ 7 ] = { -30.0f, 30.0f, 0.0f, -150.0f, 150.0f, -90.0f, 90.0f };
	const int32_t at [ 7 ] = { 0, 1, 2, 4, 5, 6, 7 };
	double worst = 0.0;
	float gains [ FIELDS_CHANNELS_MOST * SPEAKERS_MOST ];
	sound::field_pool pool;
	float spread [ FIELDS_CHANNELS_MOST ];

	auto heard = [ & ] ( int32_t count, int32_t speakers, int32_t speaker ) {

		float sum = 0.0f;

		for ( int32_t c = 0; c < count; c++ )
			sum += gains [ c * speakers + speaker ] * spread [ c ];

		return sum;

	};

	for ( int32_t count : channels ) {

		for ( int32_t speakers : outs ) {

			double power = 0.0;

			pool.make ( speakers, 64, SURROUND_TESTS_RATE );
			pool.lay ( count, stock::quaternion ( ), gains );

			for ( int32_t p = 0; p < FIELDS_POINTS; p++ ) {

				sound::fields_spread ( sound::fields_point ( p ), spread );

				for ( int32_t o = 0; o < speakers; o++ )
					power += static_cast < double > ( heard ( count, speakers, o ) ) * heard ( count, speakers, o ) / FIELDS_POINTS;

			}

			worst = stock::max ( worst, stock::abs ( power - 1.0 ) );

		}

	}

	report.expect ( worst < 1e-5, stock::writer ( ).add ( "a field is as loud as a placed sound for every order and speaker layout, within " ).real ( worst ).take ( ).get ( ) );
	pool.make ( 8, 64, SURROUND_TESTS_RATE );
	pool.lay ( 16, stock::quaternion ( ), gains );

	for ( int32_t i = 0; i < 7; i++ ) {

		int32_t loudest = 0;

		sound::fields_spread ( surround_toward ( around [ i ], 0.0f ), spread );

		for ( int32_t o = 1; o < 8; o++ )
			if ( heard ( 16, 8, o ) > heard ( 16, 8, loudest ) )
				loudest = o;

		bool sides = stock::abs ( around [ i ] ) == 30.0f && loudest == 2;

		report.expect ( loudest == at [ i ] || sides, stock::writer ( ).add ( "a sound " ).number ( static_cast < int32_t > ( around [ i ] ) ).add ( " degrees around is loudest in speaker " ).number ( at [ i ] ).add ( ", heard in " ).number ( loudest ).take ( ).get ( ) );

	}

	pool.make ( 2, 64, SURROUND_TESTS_RATE );
	pool.lay ( 16, { 0.0f, stock::sin ( stock::radians ( -45.0f ) ), 0.0f, stock::cos ( stock::radians ( -45.0f ) ) }, gains );
	sound::fields_spread ( { 0.0f, 0.0f, -1.0f }, spread );
	report.expect ( heard ( 16, 2, 0 ) > 0.9f && stock::abs ( heard ( 16, 2, 1 ) ) < 0.35f, "to someone who turns a quarter to the right, what was ahead is on the left" );

}

void tests::surround_reaches_each_ear ( check& report ) {

	const int32_t taps = 256;
	sound::field_pool pool;
	float planes [ FIELDS_CHANNELS_MOST ] [ 64 ];
	const float* from [ FIELDS_CHANNELS_MOST ];
	double power = 0.0;
	double asked = 0.0;
	double sides [ 2 ] = { };
	int32_t arrives [ 2 ] = { };

	pool.make ( 2, 64, SURROUND_TESTS_RATE );

	for ( int32_t c = 0; c < FIELDS_CHANNELS_MOST; c++ )
		from [ c ] = planes [ c ];

	auto hear = [ & ] ( const stock::vector3& toward, float* left, float* right ) {

		float spread [ FIELDS_CHANNELS_MOST ];

		sound::fields_spread ( toward, spread );
		stock::bytes_zero ( left, taps * 4 );
		stock::bytes_zero ( right, taps * 4 );
		pool.start ( 0, true, FIELDS_CHANNELS_MOST, stock::quaternion ( ) );

		for ( int32_t done = 0; done < taps; done += 64 ) {

			stock::bytes_zero ( planes, sizeof ( planes ) );

			for ( int32_t c = 0; c < FIELDS_CHANNELS_MOST; c++ )
				planes [ c ] [ 0 ] = done == 0 ? spread [ c ] : 0.0f;

			pool.run ( 0, from, FIELDS_CHANNELS_MOST, 1.0f, left + done, right + done, 64 );

		}

		pool.leave ( 0 );

	};

	for ( int32_t p = 0; p < FIELDS_POINTS; p++ ) {

		float left [ taps ];
		float right [ taps ];
		float one [ taps ] = { };
		float two [ taps ] = { };
		float click [ taps ] = { 1.0f };
		const float* alone [ 1 ] = { click };
		sound::head_pool head;

		hear ( sound::fields_point ( p ), left, right );
		head.make ( 1, SURROUND_TESTS_RATE );
		head.start ( 0, false, sound::fields_point ( p ) );
		head.start ( 0, true, sound::fields_point ( p ) );
		head.run ( 0, alone, 1, 1.0f, one, two, taps );

		for ( int32_t i = 0; i < taps; i++ ) {

			power += static_cast < double > ( left [ i ] ) * left [ i ] + static_cast < double > ( right [ i ] ) * right [ i ];
			asked += static_cast < double > ( one [ i ] ) * one [ i ] + static_cast < double > ( two [ i ] ) * two [ i ];

		}

	}

	report.expect ( stock::abs ( power / asked - 1.0 ) < 0.03, stock::writer ( ).add ( "all around, a field reaches the ears as loud as placed sounds do: " ).real ( power / asked ).take ( ).get ( ) );

	float left [ taps ];
	float right [ taps ];

	hear ( { 1.0f, 0.0f, 0.0f }, left, right );

	for ( int32_t i = 0; i < taps; i++ ) {

		sides [ 0 ] += static_cast < double > ( left [ i ] ) * left [ i ];
		sides [ 1 ] += static_cast < double > ( right [ i ] ) * right [ i ];
		arrives [ 0 ] = stock::abs ( left [ i ] ) > stock::abs ( left [ arrives [ 0 ] ] ) ? i : arrives [ 0 ];
		arrives [ 1 ] = stock::abs ( right [ i ] ) > stock::abs ( right [ arrives [ 1 ] ] ) ? i : arrives [ 1 ];

	}

	report.expect ( arrives [ 0 ] - arrives [ 1 ] >= 20 && arrives [ 0 ] - arrives [ 1 ] <= 40, stock::writer ( ).add ( "a click on the right reaches the right ear first, the left " ).number ( arrives [ 0 ] - arrives [ 1 ] ).add ( " samples later" ).take ( ).get ( ) );
	report.expect ( sides [ 1 ] > sides [ 0 ] * 4.0, stock::writer ( ).add ( "and with " ).real ( sides [ 1 ] / sides [ 0 ] ).add ( " times the power" ).take ( ).get ( ) );

	float mirrored [ taps ];
	float other [ taps ];
	double strayed = 0.0;

	hear ( { -1.0f, 0.0f, 0.0f }, mirrored, other );

	for ( int32_t i = 0; i < taps; i++ )
		strayed = stock::max ( strayed, static_cast < double > ( stock::max ( stock::abs ( mirrored [ i ] - right [ i ] ), stock::abs ( other [ i ] - left [ i ] ) ) ) );

	report.expect ( strayed < 1e-5, "one on the left is the same with the ears swapped" );

}

void tests::surround_turns_without_a_step ( check& report ) {

	const int32_t outs [ 2 ] = { 2, 8 };
	float spread [ FIELDS_CHANNELS_MOST ];
	sound::clip tone;
	sound::clip field;

	sound_fill_tone ( tone, SURROUND_TESTS_RATE, SURROUND_TESTS_RATE, 200.0, 0.5f );
	field.make ( FIELDS_CHANNELS_MOST, SURROUND_TESTS_RATE, SURROUND_TESTS_RATE );
	sound::fields_spread ( { 0.6f, 0.0f, -0.8f }, spread );

	for ( int32_t c = 0; c < FIELDS_CHANNELS_MOST; c++ )
		for ( int32_t i = 0; i < SURROUND_TESTS_RATE; i++ )
			field.plane ( c ) [ i ] = tone.plane ( 0 ) [ i ] * spread [ c ];

	for ( int32_t speakers : outs ) {

		sound::mixer mix;
		sound::voice_settings how;
		sound_take out ( speakers, 480 );
		float last [ 8 ] = { };
		float step = 0.0f;
		float peak = 0.0f;

		mix.start ( sound_plain_settings ( speakers, SURROUND_TESTS_RATE ) );
		how.field = speakers > 2;

		sound::voice_id voice = mix.play ( field, how );

		for ( int32_t i = 0; i < 60; i++ ) {

			float half = static_cast < float > ( i ) * 0.075f;

			if ( i % 10 == 5 )
				mix.set_headphones ( i % 20 == 5 );

			mix.set_facing ( voice, { 0.0f, stock::sin ( half ), 0.0f, stock::cos ( half ) } );
			mix.mix_planes ( out.planes, 480 );

			for ( int32_t o = 0; o < speakers; o++ ) {

				for ( int32_t f = 0; f < 480; f++ ) {

					step = stock::max ( step, stock::abs ( out.planes [ o ] [ f ] - last [ o ] ) );
					peak = stock::max ( peak, stock::abs ( out.planes [ o ] [ f ] ) );
					last [ o ] = out.planes [ o ] [ f ];

				}

			}

		}

		report.expect ( peak > 0.3f && step < 0.045f, stock::writer ( ).add ( "in " ).number ( speakers ).add ( " speakers a field that turns, with headphones going on and off, peaks at " ).real ( peak ).add ( " and moves " ).real ( step ).add ( " at most between samples" ).take ( ).get ( ) );
		mix.finish ( );

	}

}

void tests::surround_fills_a_place ( check& report ) {

	stock::text root;
	sound::clip tone;
	sound::clip field;
	stock::list < uint8_t > bytes;
	float spread [ 4 * FIELDS_CHANNELS_MOST ];

	if ( !report.expect ( os::folder_temp_make ( "lathe-fields", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	sound_fill_tone ( tone, SURROUND_TESTS_RATE, SURROUND_TESTS_RATE, 200.0, 0.5f );
	field.make ( 4, SURROUND_TESTS_RATE, SURROUND_TESTS_RATE );
	sound::fields_spread ( { 0.0f, 0.0f, -1.0f }, spread );

	for ( int32_t c = 0; c < 4; c++ )
		for ( int32_t i = 0; i < SURROUND_TESTS_RATE; i++ )
			field.plane ( c ) [ i ] = tone.plane ( 0 ) [ i ] * spread [ c ];

	sound::wav_write ( field, sound::wav_kind::FLOAT_32, bytes );
	os::file_save ( stock::path_join ( root, "shore.wav" ), bytes );
	hearing_tone_file ( stock::path_join ( root, "plain.wav" ) );

	world::world game;
	play::hearing_state state;
	lathe::ambience_3d place;
	lathe::ambience_layer_3d layer;
	lathe::listener_3d ears;
	world::store_handle clip;
	stock::vector3d here;
	stock::quaternion ahead;
	stock::quaternion right = { 0.0f, stock::sin ( stock::radians ( -45.0f ) ), 0.0f, stock::cos ( stock::radians ( -45.0f ) ) };

	world::world_start ( game );
	state.root = root;
	play::hearing_start ( state, false );
	world::store_text_set ( game.data, clip, "shore.wav" );
	stock::bytes_copy ( &layer.clip, &clip, 8 );
	layer.kind = lathe::AMBIENCE_FIELD;
	place.shape = lathe::AMBIENCE_EVERYWHERE;

	world::entity ear = world::world_create ( game );
	world::entity shore = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, ear, game.types.position ), &here, 24 );
	stock::bytes_copy ( world::world_add ( game, ear, game.types.rotation ), &ahead, 16 );
	stock::bytes_copy ( world::world_add ( game, ear, game.types.listener_3d ), &ears, sizeof ( ears ) );
	stock::bytes_copy ( world::world_add ( game, shore, game.types.position ), &here, 24 );
	stock::bytes_copy ( world::world_add ( game, shore, game.types.rotation ), &ahead, 16 );
	stock::bytes_copy ( world::world_add ( game, shore, game.types.ambience_3d ), &place, sizeof ( place ) );
	stock::bytes_copy ( world::world_add ( game, shore, game.types.ambience_layer_3d ), &layer, sizeof ( layer ) );

	float left = 0.0f;
	float other = 0.0f;

	auto hear = [ & ] {

		for ( int32_t i = 0; i < 150; i++ )
			play::hearing_tick ( state, game, 0.02 );

		for ( int32_t i = 0; i < 1000; i++ ) {

			hearing_energy ( state, left, other );

			if ( left + other > 0.0f )
				break;

			os::clock_rest ( 2000000 );

		}

	};

	hear ( );
	report.expect ( left > 0.0f && stock::abs ( left / other - 1.0f ) < 0.02f, stock::writer ( ).add ( "a shore ahead is as loud on both sides: " ).real ( left ).add ( " and " ).real ( other ).take ( ).get ( ) );
	stock::bytes_copy ( world::world_write ( game, ear, game.types.rotation ), &right, 16 );
	hear ( );
	report.expect ( left > other * 4.0f, stock::writer ( ).add ( "turned to the right it is heard on the left: " ).real ( left ).add ( " and " ).real ( other ).take ( ).get ( ) );
	stock::bytes_copy ( world::world_write ( game, shore, game.types.rotation ), &right, 16 );
	hear ( );
	report.expect ( left > 0.0f && stock::abs ( left / other - 1.0f ) < 0.02f, "and when the place is turned as far, ahead again" );
	clip = world::store_handle ( );
	world::store_text_set ( game.data, clip, "plain.wav" );
	stock::bytes_copy ( &layer.clip, &clip, 8 );
	stock::bytes_copy ( world::world_write ( game, shore, game.types.ambience_layer_3d ), &layer, sizeof ( layer ) );
	play::hearing_tick ( state, game, 0.02 );
	play::hearing_tick ( state, game, 0.02 );
	report.expect ( state.problem.find ( "4, 9 or 16 channels" ) >= 0, "a plain file played as a field is said to be wrong" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::surround_tests ( suite& into ) {

	into.add ( "surround_points_add_up", surround_points_add_up );
	into.add ( "surround_turns_with_the_listener", surround_turns_with_the_listener );
	into.add ( "surround_reaches_the_right_speakers", surround_reaches_the_right_speakers );
	into.add ( "surround_reaches_each_ear", surround_reaches_each_ear );
	into.add ( "surround_turns_without_a_step", surround_turns_without_a_step );
	into.add ( "surround_fills_a_place", surround_fills_a_place );

}
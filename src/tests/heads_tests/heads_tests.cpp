#include "tests/heads_tests/heads_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "sound/mixing/heads/heads.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

void tests::heads_delay_and_shade_the_far_ear ( check& report ) {

	sound::head_shape right = sound::heads_shape ( { 1.0f, 0.0f, 0.0f }, HEADS_TESTS_RATE );
	sound::head_shape ahead = sound::heads_shape ( { 0.0f, 0.0f, -2.0f }, HEADS_TESTS_RATE );
	const sound::head_ear& near = right.ears [ 1 ];
	const sound::head_ear& far = right.ears [ 0 ];

	report.close ( far.delay - near.delay, 31.461, 0.01, "a sound from the right reaches the left ear 0.655 ms later: a radius straight and a quarter of the way around a head 17.5 cm across" );
	report.expect ( ahead.ears [ 0 ].delay == ahead.ears [ 1 ].delay && ahead.ears [ 0 ].direct == ahead.ears [ 1 ].direct, "one from ahead reaches both alike" );
	report.close ( ( far.direct + far.before ) / ( 1.0 - far.back ), 1.0, 1e-4, "the lowest tones bend around the head and lose nothing" );
	report.close ( ( far.direct - far.before ) / ( 1.0 + far.back ), 0.28143, 1e-4, "the highest are 11 dB down in the ear turned away" );
	report.close ( ( near.direct - near.before ) / ( 1.0 + near.back ), 2.0, 1e-4, "and 6 dB up in the one turned to the sound" );

}

void tests::heads_tell_front_from_back_and_up ( check& report ) {

	const double scale = HEADS_TESTS_RATE / HEADS_ECHO_RATE;
	sound::head_shape ahead = sound::heads_shape ( { 0.0f, 0.0f, -1.0f }, HEADS_TESTS_RATE );
	sound::head_shape up = sound::heads_shape ( { 0.0f, 1.0f, 0.0f }, HEADS_TESTS_RATE );
	sound::head_shape behind = sound::heads_shape ( { 0.0f, 0.0f, 1.0f }, HEADS_TESTS_RATE );
	sound::head_shape under = sound::heads_shape ( { 0.0f, -0.001f, 1.0f }, HEADS_TESTS_RATE );

	report.close ( ahead.echoes [ 1 ], 7.53553 * scale, 1e-3, "the outer ear's second echo comes 7.5 samples of 44.1 kHz after a sound from ahead" );
	report.close ( up.echoes [ 1 ], 4.0 * scale, 1e-3, "4 after one from above" );
	report.close ( behind.echoes [ 1 ], 0.46447 * scale, 1e-3, "and half a one after one from behind" );
	report.close ( under.echoes [ 1 ], behind.echoes [ 1 ], 0.01, "with no jump as a sound passes straight behind" );

}

void tests::heads_play_a_voice_from_its_side ( check& report ) {

	sound::mixer mix;
	sound::mixer_settings wanted = sound_plain_settings ( 2, HEADS_TESTS_RATE );
	sound::clip click;
	sound::clip tone;
	sound::voice_settings how;
	sound_take out ( 2, 4800 );
	int32_t arrives [ 2 ] = { -1, -1 };

	wanted.headphones = true;
	mix.start ( wanted );
	click.make ( 1, HEADS_TESTS_RATE, 480 );
	click.plane ( 0 ) [ 100 ] = 0.25f;
	how.placed = true;
	how.toward = { 1.0f, 0.0f, 0.0f };
	mix.play ( click, how );
	mix.mix_planes ( out.planes, 480 );

	for ( int32_t e = 0; e < 2; e++ )
		for ( int32_t i = 479; i >= 0; i-- )
			if ( stock::abs ( out.planes [ e ] [ i ] ) > 0.0125f )
				arrives [ e ] = i;

	stock::writer said;

	said.add ( "a click at frame 100 on the right is heard at " ).number ( arrives [ 1 ] ).add ( " in the right ear and at " ).number ( arrives [ 0 ] ).add ( " in the left" );
	report.expect ( arrives [ 1 ] == 101 && arrives [ 0 ] - arrives [ 1 ] >= 31 && arrives [ 0 ] - arrives [ 1 ] <= 32, said.get ( ) );
	sound_fill_tone ( tone, HEADS_TESTS_RATE, HEADS_TESTS_RATE, 100.0, 0.5f );
	how.toward = { 0.0f, 0.0f, -1.0f };

	sound::voice_id voice = mix.play ( tone, how );

	mix.mix_planes ( out.planes, 4800 );

	float left = 0.0f;
	float right = 0.0f;

	for ( int32_t i = 2400; i < 4800; i++ ) {

		left = stock::max ( left, stock::abs ( out.planes [ 0 ] [ i ] ) );
		right = stock::max ( right, stock::abs ( out.planes [ 1 ] [ i ] ) );

	}

	report.expect ( left == right && stock::abs ( left - 0.35355f ) < 0.004f, stock::writer ( ).add ( "a low tone from ahead is as loud as without headphones, 0.354 in each ear: " ).real ( left ).take ( ).get ( ) );
	mix.stop ( voice );
	how.placed = false;
	how.pan = 0.0f;
	mix.play ( tone, how );
	mix.mix_planes ( out.planes, 4800 );
	report.close ( out.planes [ 0 ] [ 120 ], 0.35355, 1e-4, "and a sound with no place is left as it is" );
	mix.finish ( );

}

void tests::heads_go_on_and_off_without_a_step ( check& report ) {

	sound::mixer mix;
	sound::clip tone;
	sound::voice_settings how;
	sound_take out ( 2, 4800 );

	mix.start ( sound_plain_settings ( 2, HEADS_TESTS_RATE ) );
	sound_fill_tone ( tone, HEADS_TESTS_RATE, HEADS_TESTS_RATE, 200.0, 0.5f );
	how.placed = true;
	how.toward = { 0.6f, 0.0f, -0.8f };

	sound::voice_id voice = mix.play ( tone, how );
	float step = 0.0f;
	float apart = 0.0f;
	float last [ 2 ] = { };

	for ( int32_t i = 0; i < 40; i++ ) {

		if ( i % 10 == 5 )
			mix.set_headphones ( i % 20 == 5 );

		float angle = static_cast < float > ( i ) * 0.15f;

		mix.set_place ( voice, { stock::sin ( angle ), 0.0f, -stock::cos ( angle ) } );
		mix.mix_planes ( out.planes, 480 );

		for ( int32_t f = 0; f < 480; f++ ) {

			for ( int32_t e = 0; e < 2; e++ ) {

				step = stock::max ( step, stock::abs ( out.planes [ e ] [ f ] - last [ e ] ) );
				last [ e ] = out.planes [ e ] [ f ];

			}

		}

		if ( i == 10 )
			for ( int32_t f = 0; f < 480; f++ )
				apart = stock::max ( apart, stock::abs ( out.planes [ 0 ] [ f ] - out.planes [ 1 ] [ f ] ) );

	}

	report.expect ( step < 0.02f, stock::writer ( ).add ( "a sound that circles the listener while headphones go on and off moves by " ).real ( step ).add ( " at most from one sample to the next; the tone alone moves by 0.013" ).take ( ).get ( ) );
	report.expect ( apart > 0.05f, "with the ears hearing it at different times" );
	mix.finish ( );

}

void tests::heads_tests ( suite& into ) {

	into.add ( "heads_delay_and_shade_the_far_ear", heads_delay_and_shade_the_far_ear );
	into.add ( "heads_tell_front_from_back_and_up", heads_tell_front_from_back_and_up );
	into.add ( "heads_play_a_voice_from_its_side", heads_play_a_voice_from_its_side );
	into.add ( "heads_go_on_and_off_without_a_step", heads_go_on_and_off_without_a_step );

}
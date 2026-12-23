#include "tests/heavens_tests/heavens_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "play/heavens/heavens.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

lathe::day_3d tests::heavens_date ( int32_t year, int32_t month, int32_t day, float hour, float latitude ) {

	lathe::day_3d made;

	made.year = year;
	made.month = month;
	made.day = day;
	made.hour = hour;
	made.latitude = latitude;

	return made;

}

float tests::heavens_up ( float rise ) {

	return stock::asin ( stock::clamp ( rise, -1.0f, 1.0f ) ) * 180.0f / stock::pi_float;

}

tests::airs_case tests::heavens_case ( const lathe::day_3d& day ) {

	airs_case made;
	graphics::mesh_light& light = made.light;

	light.sky = true;

	for ( int32_t i = 0; i < 3; i++ ) {

		light.sky_top [ i ] = light.sky_horizon [ i ] = light.sky_ground [ i ] = 0.0f;
		light.sun_color [ i ] = 1.0f;

	}

	play::heavens_apply ( day, 0.0, light );

	return made;

}

void tests::heavens_know_the_sun ( check& report ) {

	float spring = heavens_up ( play::heavens_seen ( heavens_date ( 2026, 3, 20, 14.767f, 90.0f ), 0.0 ).sun.y );
	float summer = heavens_up ( play::heavens_seen ( heavens_date ( 2026, 6, 21, 8.4f, 90.0f ), 0.0 ).sun.y );
	play::heavens_view noon = play::heavens_seen ( heavens_date ( 2026, 6, 21, 12.033f, 51.48f ), 0.0 );
	play::heavens_view morning = play::heavens_seen ( heavens_date ( 2026, 6, 21, 6.0f, 51.48f ), 0.0 );
	lathe::day_3d turned = heavens_date ( 2026, 6, 21, 12.033f, 51.48f );
	lathe::day_3d zoned = heavens_date ( 2026, 6, 21, 14.033f, 51.48f );

	turned.north = 90.0f;
	zoned.zone = 2.0f;

	play::heavens_view other = play::heavens_seen ( turned, 0.0 );
	play::heavens_view later = play::heavens_seen ( zoned, 0.0 );

	report.expect ( stock::abs ( spring ) < 0.02f, stock::writer ( ).add ( "at the equinox of 2026, March 20 at 14:46 UTC, the sun is level with the pole's horizon: " ).fixed ( spring, 3 ).get ( ) );
	report.expect ( stock::abs ( summer - 23.44f ) < 0.02f, stock::writer ( ).add ( "and at the solstice, June 21 at 8:24, 23.44 degrees above it: " ).fixed ( summer, 3 ).get ( ) );
	report.expect ( stock::abs ( heavens_up ( noon.sun.y ) - 61.96f ) < 0.03f && stock::abs ( noon.sun.x ) < 0.005f && noon.sun.z > 0.0f, stock::writer ( ).add ( "at Greenwich it then stands 61.96 degrees high in the south at 12:02: " ).fixed ( heavens_up ( noon.sun.y ), 3 ).get ( ) );
	report.expect ( morning.sun.x > 0.8f && morning.sun.y > 0.0f, "in the morning it is in the east, +X" );
	report.expect ( stock::abs ( other.sun.x + noon.sun.z ) < 0.0001f && stock::abs ( later.sun.y - noon.sun.y ) < 0.0001f && stock::abs ( later.sun.x - noon.sun.x ) < 0.0001f, "north turned toward +X turns the south toward -X, and a clock two hours ahead shows the same sky two hours later" );

}

void tests::heavens_know_the_moon ( check& report ) {

	play::heavens_view full = play::heavens_seen ( heavens_date ( 2026, 3, 3, 11.55f, 0.0f ), 0.0 );
	play::heavens_view fresh = play::heavens_seen ( heavens_date ( 2026, 8, 12, 17.77f, 0.0f ), 0.0 );
	float across = stock::acos ( stock::clamp ( -stock::dot ( full.sun, full.moon ), -1.0f, 1.0f ) ) * 180.0f / stock::pi_float;
	float beside = stock::acos ( stock::clamp ( stock::dot ( fresh.sun, fresh.moon ), -1.0f, 1.0f ) ) * 180.0f / stock::pi_float;

	report.expect ( across < 0.8f, stock::writer ( ).add ( "in the middle of the total lunar eclipse of March 3, 2026 the moon is opposite the sun, off by degrees: " ).fixed ( across, 3 ).get ( ) );
	report.expect ( beside < 1.3f, stock::writer ( ).add ( "and in that of the solar eclipse of August 12 beside it: " ).fixed ( beside, 3 ).get ( ) );

}

void tests::heavens_turn_about_the_pole ( check& report ) {

	lathe::day_3d night = heavens_date ( 2026, 1, 10, 22.0f, 35.0f );

	night.pace = 1.0f;

	play::heavens_view now = play::heavens_seen ( night, 0.0 );
	play::heavens_view hour = play::heavens_seen ( night, 3600.0 );
	play::heavens_view round = play::heavens_seen ( night, 86164.1 );
	float turned = stock::acos ( stock::clamp ( stock::dot ( stock::normalize ( stock::cross ( now.pole, now.spring ) ), stock::normalize ( stock::cross ( hour.pole, hour.spring ) ) ), -1.0f, 1.0f ) ) * 180.0f / stock::pi_float;

	report.expect ( stock::abs ( heavens_up ( now.pole.y ) - 35.0f ) < 0.001f && now.pole.z < 0.0f && stock::abs ( now.pole.x ) < 0.0001f, "the sky's pole stands as high in the north as the place is" );
	report.expect ( stock::abs ( turned - 15.041f ) < 0.01f, stock::writer ( ).add ( "in an hour the stars turn 15.04 degrees about it: " ).fixed ( turned, 3 ).get ( ) );
	report.expect ( stock::length ( round.spring - now.spring ) < 0.0001f && stock::length ( round.pole - now.pole ) < 0.0001f, "and are back after 23 hours, 56 minutes and 4 seconds" );

}

void tests::heavens_pass_as_play_goes_on ( check& report ) {

	lathe::day_3d still = heavens_date ( 2026, 6, 21, 9.0f, 40.0f );
	lathe::day_3d moving = still;
	lathe::day_3d noon = still;

	moving.pace = 60.0f;
	noon.hour = 12.0f;

	report.expect ( stock::length ( play::heavens_seen ( still, 180.0 ).sun - play::heavens_seen ( still, 0.0 ).sun ) == 0.0f, "without a pace the hour stands" );
	report.expect ( stock::length ( play::heavens_seen ( moving, 180.0 ).sun - play::heavens_seen ( noon, 0.0 ).sun ) < 0.00001f, "at 60 three minutes of play are three hours" );

}

void tests::heavens_hand_over_to_the_moon ( check& report ) {

	lathe::day_3d dusk = heavens_date ( 2026, 3, 3, 12.0f, 40.0f );
	graphics::air_tables tables;
	graphics::air_settings earth;
	float step = 0.0f;
	bool moonlit = false;
	stock::vector3 before;

	dusk.pace = 1.0f;
	graphics::air_tables_make ( earth, tables );

	for ( int32_t i = 0; i < 960; i++ ) {

		graphics::mesh_light light;

		light.sun_color [ 0 ] = light.sun_color [ 1 ] = light.sun_color [ 2 ] = 1.0f;
		play::heavens_apply ( dusk, static_cast < double > ( i ) * 30.0 + 18000.0, light );

		stock::vector3 now = graphics::air_light ( tables, 0.002f, { 0.0f, 1.0f, 0.0f }, { -light.sun [ 0 ], -light.sun [ 1 ], -light.sun [ 2 ] } ) * ( light.sun_color [ 0 ] * stock::pi_float );

		if ( i > 0 )
			step = stock::max ( step, stock::abs ( now.z - before.z ) );

		before = now;
		moonlit = light.sun_color [ 0 ] > 0.015f && light.sun_color [ 0 ] < 0.02f && light.sun_size == 0.0f && light.night.stars == 1.0f && -light.sun [ 1 ] > 0.3f;

	}

	report.expect ( moonlit, "well after dusk on a night of full moon the moon lights the scene, a fiftieth as strong as the sun, with every star out" );
	report.expect ( step < 0.002f, stock::writer ( ).add ( "from the afternoon until then the sky overhead never jumps: at most " ).fixed ( step, 5 ).add ( " in half a minute" ).get ( ) );

}

void tests::heavens_show_a_moon_and_stars ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	lathe::day_3d full = heavens_date ( 2026, 3, 3, 0.0f, 40.0f );
	lathe::day_3d half = heavens_date ( 2026, 2, 24, 22.0f, 40.0f );
	lathe::day_3d bare = heavens_date ( 2026, 1, 18, 22.0f, 40.0f );
	stock::list < uint8_t > pixels [ 3 ];
	stock::text why;

	full.moon_size = half.moon_size = 20.0f;
	full.stars = half.stars = 0.0f;
	bare.moon_size = 0.0f;
	bare.stars = 16.0f;

	airs_case cases [ 3 ] = { heavens_case ( full ), heavens_case ( half ), heavens_case ( bare ) };
	bool drawn = true;

	cases [ 0 ].target = { cases [ 0 ].light.night.moon [ 0 ], cases [ 0 ].light.night.moon [ 1 ], cases [ 0 ].light.night.moon [ 2 ] };
	cases [ 1 ].target = { cases [ 1 ].light.night.moon [ 0 ], cases [ 1 ].light.night.moon [ 1 ], cases [ 1 ].light.night.moon [ 2 ] };
	cases [ 2 ].target = { 0.1f, 1.0f, -1.0f };
	cases [ 0 ].size = cases [ 1 ].size = 96;
	cases [ 2 ].size = 192;

	for ( int32_t i = 0; drawn && i < 3; i++ )
		drawn = graphics::offscreen_draw ( on, cases [ i ].size, cases [ i ].size, nullptr, airs_fill, &cases [ i ], pixels [ i ], why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "the night sky is drawn" : why.get ( ) ) )
		return;

	int32_t lit [ 3 ] = { };
	int32_t faint = 0;

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t p = 0; p < cases [ i ].size * cases [ i ].size; p++ )
			lit [ i ] += pixels [ i ] [ p * 4 + 1 ] > 40 ? 1 : 0;

	for ( int32_t p = 0; p < cases [ 2 ].size * cases [ 2 ].size; p++ )
		faint += pixels [ 2 ] [ p * 4 + 1 ] < 8 ? 1 : 0;

	float round = stock::pi_float * 48.0f * 0.17633f / 0.57735f * 48.0f * 0.17633f / 0.57735f;

	report.expect ( stock::abs ( static_cast < float > ( lit [ 0 ] ) - round ) < round * 0.08f, stock::writer ( ).add ( "a full moon of 20 degrees is a whole disc of 675 pixels: " ).number ( lit [ 0 ] ).get ( ) );
	report.expect ( stock::abs ( static_cast < float > ( lit [ 1 ] ) - round * 0.546f ) < round * 0.05f, stock::writer ( ).add ( "nine and a half hours after the first quarter of February 24 the moon is 95.3 degrees from the sun and 0.546 of it is lit, 369: " ).number ( lit [ 1 ] ).get ( ) );
	report.expect ( lit [ 2 ] > 20 && faint > cases [ 2 ].size * cases [ 2 ].size / 2, stock::writer ( ).add ( "and at new moon there are stars, with dark between them: " ).number ( lit [ 2 ] ).add ( " bright pixels, " ).number ( faint ).add ( " dark" ).get ( ) );

	int32_t held [ 16 ] [ 16 ] = { };
	int32_t stars = 0;
	double apart = 0.0;

	for ( int32_t y = 1; y < 191; y++ ) {

		for ( int32_t x = 1; x < 191; x++ ) {

			int32_t here = pixels [ 2 ] [ ( y * 192 + x ) * 4 + 1 ];
			bool peak = here > 24;

			for ( int32_t i = 0; i < 9; i++ )
				peak = peak && ( i == 4 || here > pixels [ 2 ] [ ( ( y + i / 3 - 1 ) * 192 + x + i % 3 - 1 ) * 4 + 1 ] );

			held [ y / 12 ] [ x / 12 ] += peak ? 1 : 0;
			stars += peak ? 1 : 0;

		}

	}

	double mean = stars / 256.0;

	for ( int32_t i = 0; i < 256; i++ )
		apart += ( held [ i / 16 ] [ i % 16 ] - mean ) * ( held [ i / 16 ] [ i % 16 ] - mean ) / 256.0;

	report.expect ( stars > 300 && apart > mean * 0.7 && apart < mean * 1.5, stock::writer ( ).add ( "they are scattered by chance, where the spread of how many lie in each patch is as large as their mean: " ).fixed ( apart / stock::max ( mean, 0.001 ), 2 ).add ( " of it, for " ).number ( stars ).add ( " stars" ).get ( ) );

}

void tests::heavens_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	lathe::day_3d night = heavens_date ( 2026, 3, 3, 0.0f, 40.0f );
	stock::list < uint8_t > pixels [ 2 ];
	stock::text why;

	night.moon_size = 10.0f;
	night.stars = 4.0f;

	airs_case one = heavens_case ( night );

	one.target = { one.light.night.moon [ 0 ], one.light.night.moon [ 1 ] - 0.2f, one.light.night.moon [ 2 ] };

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &one, pixels [ 0 ], why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "the night is drawn on the processor" : why.get ( ) ) || !gpu_begin ( "heavens_match_on_the_graphics_card", report, session ) )
		return;

	int32_t off = 0;

	drawn = graphics::offscreen_draw ( session.device, AIRS_SIDE, AIRS_SIDE, nullptr, airs_fill, &one, pixels [ 1 ], why );

	for ( int32_t b = 0; drawn && b < pixels [ 0 ].count ( ); b++ )
		off += stock::abs ( pixels [ 0 ] [ b ] - pixels [ 1 ] [ b ] ) > 3 ? 1 : 0;

	report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "the card's moon and stars are within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 9216 values" ).get ( ) );
	gpu_end ( session );

}

void tests::heavens_tests ( suite& into ) {

	into.add ( "heavens_know_the_sun", heavens_know_the_sun );
	into.add ( "heavens_know_the_moon", heavens_know_the_moon );
	into.add ( "heavens_turn_about_the_pole", heavens_turn_about_the_pole );
	into.add ( "heavens_pass_as_play_goes_on", heavens_pass_as_play_goes_on );
	into.add ( "heavens_hand_over_to_the_moon", heavens_hand_over_to_the_moon );
	into.add ( "heavens_show_a_moon_and_stars", heavens_show_a_moon_and_stars );
	into.add ( "heavens_match_on_the_graphics_card", heavens_match_on_the_graphics_card );

}
#include "tests/clouds_tests/clouds_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/formats/formats.h"
#include "graphics/puffs/puffs.h"
#include "os/files/folders/folders.h"
#include "play/clouding/clouding.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::clouds_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sky = true;
	one.light.sky_light = 1.0f;
	one.clouds.on = true;
	one.clouds.uneven = 0.0f;
	one.clouds.ragged = 0.0f;
	one.clouds.over = false;

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun_color [ c ] = 0.0f;
		one.light.sky_top [ c ] = 1.0f;
		one.light.sky_horizon [ c ] = 1.0f;
		one.light.sky_ground [ c ] = 1.0f;
		one.clouds.color [ c ] = 0.0f;

	}

	return true;

}

int32_t tests::clouds_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	return pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 ];

}

int32_t tests::clouds_covered ( const stock::list < uint8_t >& pixels ) {

	int32_t covered = 0;

	for ( int32_t i = 0; i < pixels.count ( ); i += 4 )
		covered += pixels [ i ] < 128 ? 1 : 0;

	return covered * 100 / ( MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE );

}

bool tests::clouds_even ( check& report, materials_case& one, float& shape ) {

	stock::list < uint8_t > puffs;

	graphics::puffs_fill ( puffs );

	for ( int32_t i = 0; i < PUFFS_SIZE * PUFFS_SIZE; i++ ) {

		int32_t x = i % PUFFS_SIZE;
		int32_t z = i / PUFFS_SIZE;
		int32_t slice = z * PUFFS_SIZE * PUFFS_SIZE;

		if ( puffs [ ( slice + x ) * 4 ] < 128 || puffs [ ( slice + ( PUFFS_SIZE - 1 ) * PUFFS_SIZE + x ) * 4 ] < 128 )
			continue;

		one.clouds.place [ 0 ] = ( static_cast < float > ( x ) + 0.5f ) / PUFFS_SIZE;
		one.clouds.place [ 1 ] = ( static_cast < float > ( z ) + 0.5f ) / PUFFS_SIZE;
		one.clouds.cover = 1.0f;
		one.clouds.size = 100000.0f;
		one.clouds.low = -100.0f;
		one.clouds.thick = 200.0f;
		one.clouds.sea = -10000.0f;
		shape = static_cast < float > ( puffs [ ( slice + x ) * 4 ] + puffs [ ( slice + ( PUFFS_SIZE - 1 ) * PUFFS_SIZE + x ) * 4 ] ) / 510.0f;

		return true;

	}

	return report.expect ( false, "no place in the shapes is thick at the bottom of a layer" );

}

void tests::clouds_shapes_are_even_and_repeat ( check& report ) {

	stock::list < uint8_t > puffs;
	const int32_t steps [ 3 ] = { 1, PUFFS_SIZE, PUFFS_SIZE * PUFFS_SIZE };

	graphics::puffs_fill ( puffs );

	for ( int32_t channel = 0; channel < 3; channel++ ) {

		int32_t below = 0;
		int32_t inside = 0;
		int32_t across = 0;

		for ( int32_t i = channel; i < puffs.count ( ); i += 4 )
			below += puffs [ i ] < 64 ? 1 : 0;

		for ( int32_t axis = 0; axis < 3; axis++ ) {

			for ( int32_t i = 0; i < PUFFS_SIZE * PUFFS_SIZE; i++ ) {

				int32_t from = axis == 0 ? i * PUFFS_SIZE : axis == 1 ? i / PUFFS_SIZE * PUFFS_SIZE * PUFFS_SIZE + i % PUFFS_SIZE : i;
				int32_t last = from + steps [ axis ] * ( PUFFS_SIZE - 1 );

				inside += stock::abs ( puffs [ from * 4 + channel ] - puffs [ ( from + steps [ axis ] ) * 4 + channel ] );
				across += stock::abs ( puffs [ from * 4 + channel ] - puffs [ last * 4 + channel ] );

			}

		}

		report.expect ( stock::abs ( below - puffs.count ( ) / 16 ) < puffs.count ( ) / 800, stock::writer ( ).add ( "a quarter of shape " ).number ( channel ).add ( " is in the lowest quarter: " ).number ( below ).get ( ) );
		report.expect ( across < inside * 5 / 4, stock::writer ( ).add ( "and its far edge meets its near one as smoothly, " ).number ( across ).add ( " against " ).number ( inside ).get ( ) );

	}

}

void tests::clouds_fill_the_share_of_the_sky_asked_for ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && clouds_begin ( report, one ) ) {

		const float shares [ 4 ] = { 0.1f, 0.3f, 0.6f, 1.0f };
		int32_t covered [ 4 ] = { };

		one.eye = { 0.0f, -2.0f, 1.5f };
		one.clouds.density = 5.0f;
		one.clouds.thick = 200.0f;
		one.clouds.size = 400.0f;

		for ( int32_t i = 0; i < 4; i++ ) {

			one.clouds.cover = shares [ i ];

			for ( int32_t k = 0; k < 16; k++ ) {

				one.clouds.place [ 0 ] = static_cast < float > ( k % 4 ) * 0.25f;
				one.clouds.place [ 1 ] = static_cast < float > ( k / 4 ) * 0.25f;

				if ( materials_draw ( report, on, one, pixels ) )
					covered [ i ] += clouds_covered ( pixels );

			}

			covered [ i ] /= 16;

		}

		report.expect ( stock::abs ( covered [ 0 ] - 10 ) <= 5 && stock::abs ( covered [ 1 ] - 30 ) <= 8 && stock::abs ( covered [ 2 ] - 60 ) <= 10 && covered [ 3 ] >= 99, stock::writer ( ).add ( "a tenth, three tenths, six tenths and all of a layer cover " ).number ( covered [ 0 ] ).letter ( ' ' ).number ( covered [ 1 ] ).letter ( ' ' ).number ( covered [ 2 ] ).letter ( ' ' ).number ( covered [ 3 ] ).add ( " percent of the view over the whole pattern" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::clouds_stand_where_the_layer_is ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && clouds_begin ( report, one ) ) {

		one.clouds.cover = 1.0f;
		one.clouds.density = 0.5f;
		one.clouds.low = 1000.0f;
		one.clouds.reach = 10000.0f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			report.expect ( clouds_at ( pixels, middle, 0 ) < 8, "a layer 1000 m up hides the sky 18 degrees over the horizon, 3.2 km away" );

			bool clear = true;

			for ( int32_t y = middle - 6; y < MATERIALS_TEST_SIZE; y++ )
				clear = clear && clouds_at ( pixels, middle, y ) == 255;

			report.expect ( clear, "it has faded where it is over 10 km away, 5.7 degrees up, give or take the 3 pixels its half size is smoothed over, and none shows below the horizon" );

		}

		one.clouds.low = -2000.0f;
		one.clouds.reach = 40000.0f;
		one.clouds.sea = -5000.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( clouds_at ( pixels, middle, MATERIALS_TEST_SIZE - 1 ) < 8 && clouds_at ( pixels, middle, 0 ) == 255, "seen from 1000 m over their tops they lie below" );

		one.clouds.sea = -500.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( clouds_at ( pixels, middle, MATERIALS_TEST_SIZE - 1 ) == 255, "and the sea hides those under it" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::clouds_hide_what_is_inside_them ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;
	float shape = 0.0f;

	if ( gpu::device_valid ( on ) && clouds_begin ( report, one ) && clouds_even ( report, one, shape ) && report.expect ( materials_write ( one, "white.material", "lathe material 1\ncolor 0 0 0 1\nglow 0.735357 0.735357 0.735357 1\nrough 1\n" ), "a material that glows at half of white is written" ) ) {

		one.clouds.over = true;
		one.light.sky_light = 0.0f;
		one.clouds.density = 0.2f;

		for ( float away = 0.0f; away > -8.0f; away -= 4.0f ) {

			one.items.clear ( );
			one.items.push ( materials_pane ( "white.material", 1.0f, away ) );

			one.clouds.on = false;

			if ( !materials_draw ( report, on, one, pixels ) )
				break;

			float clear = gpu::format_srgb_decode ( static_cast < float > ( clouds_at ( pixels, middle, middle ) ) / 255.0f );

			one.clouds.on = true;

			if ( !materials_draw ( report, on, one, pixels ) )
				break;

			double gap = static_cast < double > ( 2.995f - away );
			int32_t expected = static_cast < int32_t > ( gpu::format_srgb_encode ( clear * static_cast < float > ( stock::exp ( -0.2 * gap ) ) ) * 255.0f + 0.5f );
			int32_t seen = clouds_at ( pixels, middle, middle );

			report.expect ( stock::abs ( seen - expected ) <= 2, stock::writer ( ).add ( "a pane " ).fixed ( gap, 2 ).add ( " m into even cloud shows " ).number ( seen ).add ( ", expected " ).number ( expected ).get ( ) );
			report.expect ( clouds_at ( pixels, 2, middle ) < 3, "and the sky beside it is hidden" );

		}

		one.clouds.over = false;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( clouds_at ( pixels, middle, middle ) >= 187 && clouds_at ( pixels, 2, middle ) < 3, "clouds kept behind solid things hide only the sky" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::clouds_are_as_bright_as_the_sky_around ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && clouds_begin ( report, one ) ) {

		int32_t least = 255;
		int32_t most = 0;
		int32_t expected = static_cast < int32_t > ( gpu::format_srgb_encode ( 0.5f ) * 255.0f + 0.5f );

		one.eye = { 0.0f, -2.0f, 1.5f };
		one.clouds.uneven = 1.0f;
		one.clouds.ragged = 1.0f;

		for ( int32_t c = 0; c < 3; c++ ) {

			one.light.sky_top [ c ] = 0.5f;
			one.light.sky_horizon [ c ] = 0.5f;
			one.light.sky_ground [ c ] = 0.5f;
			one.clouds.color [ c ] = 1.0f;

		}

		if ( materials_draw ( report, on, one, pixels ) )
			for ( int32_t i = 0; i < pixels.count ( ); i += 4 ) {

				least = stock::min < int32_t > ( least, pixels [ i ] );
				most = stock::max < int32_t > ( most, pixels [ i ] );

			}

		report.expect ( least >= expected - 2 && most <= expected + 2, stock::writer ( ).add ( "white clouds in a sky of one even gray cannot be seen: " ).number ( least ).add ( " to " ).number ( most ).add ( ", the sky is " ).number ( expected ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::clouds_are_brighter_on_the_sunny_side ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && clouds_begin ( report, one ) ) {

		int32_t seen [ 2 ] = { };

		one.clouds.cover = 1.0f;
		one.clouds.density = 0.05f;
		one.clouds.sea = -10000.0f;
		one.light.sun [ 0 ] = 0.0f;
		one.light.sun [ 1 ] = -1.0f;
		one.light.sun [ 2 ] = 0.0f;

		for ( int32_t c = 0; c < 3; c++ ) {

			one.light.sun_color [ c ] = 1.0f;
			one.light.sky_top [ c ] = 0.0f;
			one.light.sky_horizon [ c ] = 0.0f;
			one.light.sky_ground [ c ] = 0.0f;
			one.clouds.color [ c ] = 1.0f;

		}

		for ( int32_t i = 0; i < 2; i++ ) {

			one.eye = { 0.0f, i == 0 ? 2.5f : -2.5f, 1.0f };
			one.clouds.low = i == 0 ? -2000.0f : 1000.0f;

			if ( materials_draw ( report, on, one, pixels ) )
				seen [ i ] = clouds_at ( pixels, middle, middle );

		}

		report.expect ( seen [ 0 ] > 150 && seen [ 1 ] > 20 && seen [ 1 ] < seen [ 0 ] - 60, stock::writer ( ).add ( "under a high sun clouds show " ).number ( seen [ 0 ] ).add ( " from above and " ).number ( seen [ 1 ] ).add ( " from below" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::clouds_shade_what_is_below ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;
	float shape = 0.0f;

	if ( gpu::device_valid ( on ) && clouds_begin ( report, one ) && clouds_even ( report, one, shape ) && report.expect ( materials_write ( one, "white.material", "lathe material 1\nrough 1\n" ), "a white material is written" ) ) {

		double seen [ 3 ] = { };
		double gone = 0.0;

		one.items.push ( materials_pane ( "white.material", 1.0f, 0.0f ) );
		one.clouds.low = 100.0f;
		one.clouds.density = 0.004f;
		one.light.sun [ 1 ] = -1.0f;
		one.light.sun [ 2 ] = -1.0f;

		for ( int32_t c = 0; c < 3; c++ ) {

			one.light.sun_color [ c ] = 1.0f;
			one.light.sky_top [ c ] = 0.0f;
			one.light.sky_horizon [ c ] = 0.0f;
			one.light.sky_ground [ c ] = 0.0f;

		}

		for ( int32_t i = 0; i < 1000; i++ ) {

			double share = ( i + 0.5 ) / 1000.0;
			double rise = stock::min ( share * 10.0, 1.0 );
			double top = stock::max ( share * 1.25 - 0.25, 0.0 );

			gone += stock::clamp ( ( static_cast < double > ( shape ) - 1.0 + rise * rise * ( 3.0 - 2.0 * rise ) * ( 1.0 - top * top ) ) * 5.0, 0.0, 1.0 ) * 0.004 * 200.0 * stock::sqrt ( 2.0 ) / 1000.0;

		}

		for ( int32_t i = 0; i < 3; i++ ) {

			one.clouds.shadow = i == 0 ? 0.0f : 1.0f;
			one.clouds.low = i == 2 ? -1000.0f : 100.0f;

			if ( materials_draw ( report, on, one, pixels ) )
				seen [ i ] = static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( clouds_at ( pixels, middle, middle ) ) / 255.0f ) );

		}

		report.expect ( seen [ 0 ] > 0.5 && stock::abs ( seen [ 1 ] / seen [ 0 ] - stock::exp ( -gone ) ) < 0.03, stock::writer ( ).add ( "under a layer that lets " ).fixed ( stock::exp ( -gone ), 3 ).add ( " of slanting sunlight through a wall keeps " ).fixed ( seen [ 1 ] / seen [ 0 ], 3 ).get ( ) );
		report.expect ( seen [ 2 ] == seen [ 0 ], "and above the clouds it is lit as without them" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::clouds_fade_into_fog ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && clouds_begin ( report, one ) ) {

		one.eye = { 0.0f, -2.5f, 1.0f };
		one.clouds.cover = 1.0f;
		one.clouds.density = 1.0f;
		one.clouds.low = 1000.0f;
		one.light.fog.density = static_cast < float > ( stock::ln_two ) / 1000.0f;

		for ( int32_t c = 0; c < 3; c++ )
			one.light.fog.color [ c ] = 1.0f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			double gap = 1000.0 * stock::sqrt ( 2.5 * 2.5 + 1.0 ) / 2.5;
			int32_t least = static_cast < int32_t > ( gpu::format_srgb_encode ( static_cast < float > ( 1.0 - stock::exp ( -stock::ln_two * gap / 1000.0 ) ) ) * 255.0f );
			int32_t most = static_cast < int32_t > ( gpu::format_srgb_encode ( static_cast < float > ( 1.0 - stock::exp ( -stock::ln_two * ( gap + 150.0 ) / 1000.0 ) ) ) * 255.0f + 1.0f );
			int32_t seen = clouds_at ( pixels, middle, middle );

			report.expect ( seen >= least && seen <= most, stock::writer ( ).add ( "black clouds 1.08 km away in white fog that halves in 1 km show " ).number ( seen ).add ( ", expected " ).number ( least ).add ( " to " ).number ( most ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::clouds_come_from_the_component ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	graphics::cloud_layer found [ 2 ];
	lathe::cloud_3d cloud;

	world::world_start ( game );
	eye.place = { 100.0, 50.0, -20.0 };
	play::clouding_gather ( game, eye, 0.0, found [ 0 ] );
	report.expect ( !found [ 0 ].on, "a scene without the component has no clouds" );

	world::entity one = world::world_create ( game );

	cloud.wind = { 8.0f, -4.0f };
	cloud.steps = 900;
	stock::bytes_copy ( world::world_add ( game, one, game.types.cloud_3d ), &cloud, sizeof ( cloud ) );
	play::clouding_gather ( game, eye, 10.0, found [ 0 ] );
	report.expect ( found [ 0 ].on && found [ 0 ].low == 1450.0f && found [ 0 ].sea == -50.0f && found [ 0 ].steps == CLOUDS_STEPS_MOST, "it is read, measured from the camera and held to what can be drawn" );
	eye.place = { 20.0, 50.0, 20.0 };
	play::clouding_gather ( game, eye, 0.0, found [ 1 ] );
	report.expect ( stock::abs ( found [ 0 ].place [ 0 ] - found [ 1 ].place [ 0 ] ) < 0.00001f && stock::abs ( found [ 0 ].place [ 1 ] - found [ 1 ].place [ 1 ] ) < 0.00001f, "in 10 s of wind the clouds over one place are those that were 80 m and 40 m up the wind" );
	report.expect ( found [ 0 ].place [ 0 ] >= 0.0f && found [ 0 ].place [ 1 ] >= 0.0f && found [ 1 ].place [ 0 ] < 8.0f, "and places stay small however far the wind blows" );
	cloud.cover = 0.0f;
	stock::bytes_copy ( world::world_write ( game, one, game.types.cloud_3d ), &cloud, sizeof ( cloud ) );
	play::clouding_gather ( game, eye, 0.0, found [ 0 ] );
	report.expect ( !found [ 0 ].on, "without cover there are none" );
	cloud.cover = 0.5f;
	stock::bytes_copy ( world::world_write ( game, one, game.types.cloud_3d ), &cloud, sizeof ( cloud ) );
	eye.flat = 5.0f;
	play::clouding_gather ( game, eye, 0.0, found [ 0 ] );
	report.expect ( !found [ 0 ].on, "and flat cameras show none" );

}

void tests::clouds_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && clouds_begin ( report, one ) && materials_write ( one, "gray.material", "lathe material 1\ncolor 0.5 0.5 0.5 1\nrough 1\n" );

	if ( drawn ) {

		one.eye = { 0.0f, -1.5f, 2.6f };
		one.items.push ( materials_pane ( "gray.material", 0.5f, 0.0f ) );
		one.clouds.over = true;
		one.clouds.uneven = 0.5f;
		one.clouds.ragged = 0.5f;
		one.light.sun [ 1 ] = -0.5f;
		one.light.sun_color [ 0 ] = 1.0f;
		one.light.sky_top [ 0 ] = 0.1f;
		one.light.sky_horizon [ 0 ] = 0.4f;

		for ( int32_t c = 0; c < 3; c++ )
			one.clouds.color [ c ] = 1.0f;

		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "clouds_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "sunlit clouds are within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::clouds_tests ( suite& into ) {

	into.add ( "clouds_shapes_are_even_and_repeat", clouds_shapes_are_even_and_repeat );
	into.add ( "clouds_fill_the_share_of_the_sky_asked_for", clouds_fill_the_share_of_the_sky_asked_for );
	into.add ( "clouds_stand_where_the_layer_is", clouds_stand_where_the_layer_is );
	into.add ( "clouds_hide_what_is_inside_them", clouds_hide_what_is_inside_them );
	into.add ( "clouds_are_as_bright_as_the_sky_around", clouds_are_as_bright_as_the_sky_around );
	into.add ( "clouds_are_brighter_on_the_sunny_side", clouds_are_brighter_on_the_sunny_side );
	into.add ( "clouds_shade_what_is_below", clouds_shade_what_is_below );
	into.add ( "clouds_fade_into_fog", clouds_fade_into_fog );
	into.add ( "clouds_come_from_the_component", clouds_come_from_the_component );
	into.add ( "clouds_match_on_the_graphics_card", clouds_match_on_the_graphics_card );

}
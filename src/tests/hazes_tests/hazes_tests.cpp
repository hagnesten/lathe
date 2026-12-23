#include "tests/hazes_tests/hazes_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/formats/formats.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/hazing/hazing.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::hazes_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	one.light.output = MESH_OUTPUT_LIT;
	one.light.fog.density = stock::ln_two_float / 3.0f;
	one.light.sun [ 2 ] = 1.0f;
	one.haze.on = true;
	one.haze.forward = 0.0f;
	one.items.push ( materials_pane ( "black.material", 3.0f, 0.0f ) );

	for ( int32_t c = 0; c < 3; c++ )
		one.light.fog.color [ c ] = 0.0f;

	return report.expect ( materials_write ( one, "black.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\n" ), "a black material is written" );

}

int32_t tests::hazes_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	return pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 ];

}

void tests::hazes_say ( check& report, const char* what, int32_t seen, double light, int32_t room ) {

	int32_t expected = static_cast < int32_t > ( gpu::format_srgb_encode ( static_cast < float > ( light ) ) * 255.0f + 0.5f );

	report.expect ( stock::abs ( seen - expected ) <= room, stock::writer ( ).add ( what ).add ( " shows " ).number ( seen ).add ( ", expected " ).number ( expected ).get ( ) );

}

graphics::mist_item tests::hazes_box ( float half, float density ) {

	graphics::mist_item made;

	for ( int32_t i = 0; i < 3; i++ ) {

		made.inward [ i * 5 ] = 1.0f / half;
		made.half [ i ] = half;

	}

	made.soft = 0.001f;
	made.density = density;

	return made;

}

void tests::hazes_fill_with_sunlight ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && hazes_begin ( report, one ) ) {

		if ( materials_draw ( report, on, one, pixels ) )
			hazes_say ( report, "3 m of fog that takes half the view, before black and under a white sun,", hazes_at ( pixels, middle, middle ), 0.125, 1 );

		one.haze.reach = 1.5f;

		if ( materials_draw ( report, on, one, pixels ) )
			hazes_say ( report, "the same looked through for half the way", hazes_at ( pixels, middle, middle ), 0.25 * ( 1.0 - stock::exp ( -0.5 * stock::ln_two ) ), 1 );

		one.haze.reach = 80.0f;
		one.haze.forward = 0.5f;

		if ( materials_draw ( report, on, one, pixels ) )
			hazes_say ( report, "fog that leans light forward, toward the sun,", hazes_at ( pixels, middle, middle ), 0.125 * 0.75 / 0.125, 1 );

		one.light.sun [ 2 ] = -1.0f;
		one.items.clear ( );

		if ( materials_draw ( report, on, one, pixels ) )
			hazes_say ( report, "endless fog with the sun behind the camera", hazes_at ( pixels, middle, middle ), 0.25 * 0.75 / 3.375, 1 );

		one.haze.on = false;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( hazes_at ( pixels, middle, middle ) == 0, "without the component light does not show" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::hazes_hold_shadows ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && hazes_begin ( report, one ) ) {

		graphics::mesh_item roof = materials_pane ( "black.material", 1.0f, 0.0f );
		stock::matrix4 place = stock::translation ( { -4.0f, 3.0f, 0.0f } ) * stock::scaling ( { 8.0f, 0.1f, 12.0f } );

		stock::bytes_copy ( roof.model, &place, 64 );
		one.items.push ( roof );
		one.light.sun [ 1 ] = -1.0f;
		one.light.sun [ 2 ] = 0.0f;
		one.light.sun_shadows = true;

		if ( materials_draw ( report, on, one, pixels ) ) {

			hazes_say ( report, "fog under a roof over the left half", hazes_at ( pixels, middle - 16, middle ), 0.0, 6 );
			hazes_say ( report, "fog beside the roof", hazes_at ( pixels, middle + 6, middle ), 0.125, 2 );

		}

		one.light.sun_shadows = false;

		for ( int32_t c = 0; c < 3; c++ )
			one.light.sun_color [ c ] = 0.0f;

		graphics::mesh_lamp lamp;

		lamp.position [ 1 ] = 6.0f;
		lamp.position [ 2 ] = 1.5f;
		lamp.range = 40.0f;
		lamp.color [ 0 ] = 4.0f;
		lamp.shadows = true;
		one.light.lamps.push ( lamp );

		for ( int32_t side = -1; side < 2; side += 2 ) {

			one.light.lamps [ 0 ].position [ 0 ] = static_cast < float > ( side ) * 2.0f;

			if ( !materials_draw ( report, on, one, pixels ) )
				break;

			int32_t shown = hazes_at ( pixels, middle, middle );

			report.expect ( side < 0 ? shown <= 2 : shown > 120, stock::writer ( ).add ( side < 0 ? "a lamp behind the roof lights no fog under it: " : "and one past its edge lights it: " ).number ( shown ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::hazes_glow_around_lamps ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && hazes_begin ( report, one ) ) {

		graphics::mesh_lamp lamp;
		double sums [ 2 ] = { };

		for ( int32_t c = 0; c < 3; c++ )
			one.light.sun_color [ c ] = 0.0f;

		lamp.position [ 0 ] = 0.5f;
		lamp.position [ 2 ] = 1.0f;
		lamp.range = 4.0f;
		lamp.layers = 2;
		one.light.lamps.push ( lamp );

		for ( int32_t i = 0; i < HAZES_TEST_STEPS; i++ ) {

			double away = ( i + 0.5 ) * 2.995 / HAZES_TEST_STEPS;
			double thick = static_cast < double > ( one.light.fog.density );

			for ( int32_t k = 0; k < 2; k++ ) {

				double beside = k == 0 ? 0.5 : 1.5;
				double gap = stock::sqrt ( beside * beside + ( away - 2.0 ) * ( away - 2.0 ) );
				double reach = gap / 4.0;
				double window = 1.0 - reach * reach * reach * reach;
				double rim = k == 0 ? 1.0 : stock::clamp ( ( beside / gap - 0.9659258 ) / ( 0.9848078 - 0.9659258 ), 0.0, 1.0 );

				sums [ k ] += 0.25 * window * window / ( 1.0 + 8.0 * reach * reach ) * rim * rim * ( 3.0 - 2.0 * rim ) * thick * stock::exp ( -thick * away ) * 2.995 / HAZES_TEST_STEPS;

			}

		}

		if ( materials_draw ( report, on, one, pixels ) )
			hazes_say ( report, "fog half a meter past a lamp", hazes_at ( pixels, middle, middle ), sums [ 0 ], 2 );

		one.light.lamps [ 0 ].kind = MESH_LAMP_SPOT;
		one.light.lamps [ 0 ].position [ 0 ] = 0.0f;
		one.light.lamps [ 0 ].position [ 1 ] = 1.5f;
		one.light.lamps [ 0 ].toward [ 1 ] = -1.0f;
		one.light.lamps [ 0 ].toward [ 2 ] = 0.0f;
		one.light.lamps [ 0 ].outer = 0.9659258f;
		one.light.lamps [ 0 ].inner = 0.9848078f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			hazes_say ( report, "the shaft of a spot light pointed down", hazes_at ( pixels, middle, middle ), sums [ 1 ], 2 );
			report.expect ( hazes_at ( pixels, 2, middle ) == 0 && hazes_at ( pixels, MATERIALS_TEST_SIZE - 3, middle ) == 0, "and the fog beside it is dark" );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::hazes_keep_edges ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && hazes_begin ( report, one ) ) {

		one.items [ 0 ] = materials_pane ( "black.material", 0.5f, 1.5f );

		if ( materials_draw ( report, on, one, pixels ) ) {

			for ( int32_t x = 18; x < 46; x += 27 )
				hazes_say ( report, "a near pane, up to its edge,", hazes_at ( pixels, x, middle ), 0.25 * ( 1.0 - stock::exp ( -0.5 * stock::ln_two ) ), 6 );

			for ( int32_t x = 13; x < 51; x += 37 )
				hazes_say ( report, "the open fog beside it", hazes_at ( pixels, x, middle ), 0.25, 4 );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::hazes_gather_in_mists ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && hazes_begin ( report, one ) && materials_write ( one, "glowing.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 1 1 1\nglow_strength 0.5\n" ) ) {

		one.light.fog.density = 0.0f;
		one.haze.on = false;
		one.haze.mists.push ( hazes_box ( 0.5f, stock::ln_two_float ) );
		one.items [ 0 ] = materials_pane ( "glowing.material", 4.0f, -1.0f );

		if ( materials_draw ( report, on, one, pixels [ 0 ] ) ) {

			hazes_say ( report, "a pane of half white behind a sunlit meter of mist that takes half", hazes_at ( pixels [ 0 ], middle, middle ), 0.25 + 0.125, 2 );
			hazes_say ( report, "the pane beside the mist", hazes_at ( pixels [ 0 ], 4, middle ), 0.5, 1 );
			hazes_say ( report, "the pane past a corner of the box", hazes_at ( pixels [ 0 ], 15, 15 ), 0.375, 24 );

		}

		one.haze.mists [ 0 ].ball = true;

		if ( materials_draw ( report, on, one, pixels [ 0 ] ) )
			hazes_say ( report, "the pane where a ball leaves that corner out", hazes_at ( pixels [ 0 ], 15, 15 ), 0.5, 1 );

		one.haze.mists [ 0 ].ball = false;
		one.haze.mists [ 0 ].density = 0.0f;

		for ( int32_t c = 0; c < 3; c++ ) {

			one.light.sun_color [ c ] = 0.0f;
			one.light.ambient [ c ] = 0.5f;

		}

		one.items [ 0 ] = materials_pane ( "black.material", 4.0f, -1.0f );

		if ( materials_draw ( report, on, one, pixels [ 0 ] ) ) {

			double under = static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( hazes_at ( pixels [ 0 ], middle, middle ) ) / 255.0f ) );

			one.haze.mists [ 0 ].density = stock::ln_two_float;

			if ( materials_draw ( report, on, one, pixels [ 0 ] ) )
				hazes_say ( report, "mist under an even sky", hazes_at ( pixels [ 0 ], middle, middle ), 0.2 + under * 0.5, 2 );

		}

		one.haze.mists [ 0 ].uneven = 1.0f;
		one.haze.mists [ 0 ].puffs = 0.4f;

		bool drawn = materials_draw ( report, on, one, pixels [ 0 ] );

		one.haze.mists [ 0 ].drifted = 0.3f;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ] );

		if ( drawn ) {

			int32_t least = 255;
			int32_t most = 0;
			int32_t moved = 0;

			for ( int32_t y = 20; y < 44; y++ ) {

				for ( int32_t x = 20; x < 44; x++ ) {

					least = stock::min ( least, hazes_at ( pixels [ 0 ], x, y ) );
					most = stock::max ( most, hazes_at ( pixels [ 0 ], x, y ) );
					moved = stock::max ( moved, stock::abs ( hazes_at ( pixels [ 0 ], x, y ) - hazes_at ( pixels [ 1 ], x, y ) ) );

				}

			}

			report.expect ( most - least > 24 && moved > 12, stock::writer ( ).add ( "uneven mist breaks into puffs, " ).number ( least ).add ( " to " ).number ( most ).add ( ", that move by up to " ).number ( moved ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::hazes_come_from_the_components ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	graphics::haze_scene found;
	lathe::beam_3d beam;
	lathe::mist_3d mist;
	const double place [ 3 ] = { 10.0, 0.0, 0.0 };
	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );

	world::world_start ( game );
	eye.place = { 8.0, 0.0, 0.0 };
	play::hazing_gather ( game, eye, 0.0, found );
	report.expect ( !found.on && found.mists.empty ( ), "a scene with neither has no light in its air" );

	world::entity one = world::world_create ( game );
	world::entity other = world::world_create ( game );

	beam.forward = 2.0f;
	beam.steps = 900;
	mist.shape = lathe::MIST_3D_BALL;
	mist.size = { 8.0f, 2.0f, 4.0f };
	mist.drift = 0.5f;
	stock::bytes_copy ( world::world_add ( game, one, game.types.beam_3d ), &beam, sizeof ( beam ) );
	stock::bytes_copy ( world::world_add ( game, other, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, other, game.types.rotation ), &turned, 16 );
	stock::bytes_copy ( world::world_add ( game, other, game.types.mist_3d ), &mist, sizeof ( mist ) );
	play::hazing_gather ( game, eye, 4.0, found );
	report.expect ( found.on && found.forward == 0.9f && found.steps == HAZES_STEPS_MOST, "a beam is read and held to what can be drawn" );

	if ( report.expect ( found.mists.count ( ) == 1, "and so is a mist" ) ) {

		const graphics::mist_item& made = found.mists [ 0 ];

		report.expect ( made.ball && made.drifted == 2.0f && made.half [ 0 ] == 4.0f, "a ball 8 m wide has drifted 2 m in 4 s" );
		report.expect ( stock::abs ( made.inward [ 0 ] * 2.0f + made.inward [ 3 ] ) < 0.0001f && stock::abs ( stock::abs ( made.inward [ 2 ] ) - 0.25f ) < 0.0001f, "its middle is 2 m right of the camera, and turned a quarter its width lies along the depth" );

	}

	mist.density = 0.0f;
	stock::bytes_copy ( world::world_write ( game, other, game.types.mist_3d ), &mist, sizeof ( mist ) );
	play::hazing_gather ( game, eye, 4.0, found );
	report.expect ( found.mists.empty ( ), "without density there is none" );
	eye.flat = 5.0f;
	play::hazing_gather ( game, eye, 4.0, found );
	report.expect ( !found.on, "and a flat camera sees no beams" );

}

void tests::hazes_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && hazes_begin ( report, one );

	if ( drawn ) {

		graphics::mesh_lamp lamp;
		graphics::mist_item mist = hazes_box ( 0.6f, 0.8f );

		mist.uneven = 0.8f;
		mist.puffs = 0.4f;
		mist.soft = 0.2f;
		one.haze.mists.push ( mist );
		one.haze.forward = 0.4f;
		one.items [ 0 ] = materials_pane ( "black.material", 0.5f, 1.0f );
		one.light.sun [ 0 ] = 1.0f;
		one.light.sun [ 1 ] = -1.0f;
		one.light.sun_shadows = true;
		lamp.position [ 0 ] = -0.6f;
		lamp.position [ 2 ] = 1.5f;
		lamp.range = 5.0f;
		lamp.color [ 1 ] = 0.4f;
		lamp.shadows = true;
		one.light.lamps.push ( lamp );
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "hazes_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "fog lit by a sun and a lamp, with mist in it, is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::hazes_tests ( suite& into ) {
	into.add ( "hazes_fill_with_sunlight", hazes_fill_with_sunlight );
	into.add ( "hazes_hold_shadows", hazes_hold_shadows );
	into.add ( "hazes_glow_around_lamps", hazes_glow_around_lamps );
	into.add ( "hazes_keep_edges", hazes_keep_edges );
	into.add ( "hazes_gather_in_mists", hazes_gather_in_mists );
	into.add ( "hazes_come_from_the_components", hazes_come_from_the_components );
	into.add ( "hazes_match_on_the_graphics_card", hazes_match_on_the_graphics_card );

}
#include "tests/softness_tests/softness_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/materials_tests/materials_tests.h"
#include "play/solids/solids.h"
#include "gpu/formats/formats.h"
#include "graphics/offscreen/offscreen.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::softness_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	softness_case& one = *static_cast < softness_case* > ( given );
	graphics::scene_view view;
	graphics::mesh_item floor;
	graphics::mesh_item slab;
	stock::matrix4 both = stock::perspective ( stock::pi_float / 2.0f, 1.0f, 0.02f, 100.0f ) * stock::look_at ( { 0.0f, 0.15f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 ground = stock::scaling ( { 40.0f, 1.0f, 40.0f } );
	stock::matrix4 above = stock::translation ( { -5.0f, one.edge + 0.01f, 0.0f } ) * stock::scaling ( { 10.0f, 0.02f, 20.0f } );

	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 1 ] = 0.15f;
	view.post.smoothing = 0.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		view.clear [ c ] = 0.0f;
		view.light.ambient [ c ] = 0.0f;
		view.light.sun_color [ c ] = one.sun ? 0.8f : 0.0f;
		view.light.sun [ c ] = c == 1 ? -1.0f : 0.0f;

	}

	view.light.sun_shadows = one.sun && one.shadows;
	view.light.sun_wide = one.wide * 0.5f;
	view.light.sun_traced = one.traced;
	view.light.shadow_reach = 4.0f;
	view.light.rings = 1;

	if ( !one.sun ) {

		graphics::mesh_lamp& lamp = view.light.lamps.push ( graphics::mesh_lamp ( ) );

		lamp.kind = one.kind;
		lamp.form = one.form;
		lamp.position [ 1 ] = 2.0f;
		lamp.range = 8.0f;
		lamp.toward [ 1 ] = -1.0f;
		lamp.toward [ 2 ] = 0.0f;
		lamp.half_wide = one.wide * 0.5f;
		lamp.half_high = one.form == MESH_LAMP_TUBE ? 0.05f : one.wide * 0.5f;
		lamp.wide = one.kind == MESH_LAMP_PANEL ? 0.0f : one.wide * 0.5f;
		lamp.shadows = one.shadows;

		for ( float& c : lamp.color )
			c = one.kind != MESH_LAMP_PANEL ? 0.8f : one.form == MESH_LAMP_TUBE ? 12.0f : 3.0f;

	}

	floor.shape = graphics::solid::PLANE;
	floor.rough = 1.0f;
	stock::bytes_copy ( floor.model, &ground, 64 );

	if ( one.stands ) {

		const double place [ 3 ] = { SOFTNESS_TEST_AWAY, 0.0, 0.0 };
		const float scale [ 3 ] = { 40.0f, 1.0f, 40.0f };
		const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		world::world game;

		world::world_start ( game );

		world::entity made = materials_kept ( game, "", 0.0f, white );
		lathe::mesh_3d& look = *reinterpret_cast < lathe::mesh_3d* > ( world::world_write ( game, made, game.types.mesh_3d ) );

		look.shape = lathe::MESH_3D_PLANE;
		look.rough = 1.0f;
		stock::bytes_copy ( world::world_write ( game, made, game.types.position ), place, sizeof ( place ) );
		stock::bytes_copy ( world::world_write ( game, made, game.types.scale ), scale, sizeof ( scale ) );
		play::solids_gather ( game, one.kept );
		view.light.origin [ 0 ] = SOFTNESS_TEST_AWAY;
		view.standing = &one.kept;

	} else {

		view.items.push ( floor );

	}

	slab.shape = graphics::solid::CUBE;
	stock::bytes_copy ( slab.model, &above, 64 );
	view.items.push ( slab );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, SOFTNESS_TEST_SIZE, SOFTNESS_TEST_SIZE );

}

bool tests::softness_draw ( check& report, gpu::device on, const softness_case& one, stock::list < uint8_t >& pixels ) {

	softness_case given = one;
	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, SOFTNESS_TEST_SIZE, SOFTNESS_TEST_SIZE, nullptr, softness_fill, &given, pixels, why, one.traced ? OFFSCREEN_TRACED : 1 );

	return report.expect ( drawn && pixels.count ( ) == SOFTNESS_TEST_SIZE * SOFTNESS_TEST_SIZE * 4, why.empty ( ) ? "a floor under the edge of a slab is drawn" : why.get ( ) );

}

float tests::softness_part ( bool round, float share ) {

	float at = stock::clamp ( share, -1.0f, 1.0f );

	return round ? 0.5f + ( stock::asin ( at ) + at * stock::sqrt ( 1.0f - at * at ) ) / stock::pi_float : 0.5f + 0.5f * at;

}

float tests::softness_shown ( const softness_case& one, float x ) {

	bool round = one.sun || one.kind != MESH_LAMP_PANEL || one.form == MESH_LAMP_DISC || one.form == MESH_LAMP_BALL;
	float spread = one.sun ? one.edge : one.edge / ( 2.0f - one.edge );

	return softness_part ( round, x / ( one.wide * 0.5f * spread ) );

}

void tests::softness_edges_fade_as_the_light_is_covered ( check& report ) {

	const softness_case cases [ 8 ] = { { .edge = 0.3f }, { .form = MESH_LAMP_DISC, .edge = 0.3f }, { .form = MESH_LAMP_TUBE, .edge = 0.3f }, { .form = MESH_LAMP_BALL, .edge = 0.3f }, { .kind = MESH_LAMP_POINT, .wide = 0.6f, .edge = 0.4f }, { .kind = MESH_LAMP_SPOT, .wide = 0.5f, .edge = 0.4f }, { .wide = 0.2f, .edge = 0.8f, .sun = true }, { .wide = 0.2f, .edge = 0.8f, .sun = true, .stands = true } };
	const char* names [ 8 ] = { "a rectangle", "a disc", "a tube", "a ball", "a wide point light", "a wide spot light", "a wide sun", "a wide sun on ground that stands still" };
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	for ( int32_t i = 0; i < 8; i++ ) {

		softness_case bare = cases [ i ];
		stock::list < uint8_t > shaded;
		stock::list < uint8_t > open;
		float worst = 0.0f;
		float total = 0.0f;
		int32_t partly = 0;

		bare.shadows = false;

		if ( !softness_draw ( report, on, cases [ i ], shaded ) || !softness_draw ( report, on, bare, open ) )
			break;

		for ( int32_t x = 0; x < SOFTNESS_TEST_SIZE; x++ ) {

			int32_t at = ( SOFTNESS_TEST_SIZE / 2 * SOFTNESS_TEST_SIZE + x ) * 4;
			float share = gpu::format_srgb_decode ( static_cast < float > ( shaded [ at ] ) / 255.0f ) / stock::max ( gpu::format_srgb_decode ( static_cast < float > ( open [ at ] ) / 255.0f ), 0.001f );
			float wanted = softness_shown ( cases [ i ], ( ( static_cast < float > ( x ) + 0.5f ) / ( SOFTNESS_TEST_SIZE / 2 ) - 1.0f ) * 0.15f );
			float off = stock::abs ( share - wanted );

			worst = stock::max ( worst, off );
			total += off;
			partly += wanted > 0.05f && wanted < 0.95f ? 1 : 0;

		}

		stock::writer said;

		said.add ( names [ i ] ).add ( " fades over " ).number ( partly ).add ( " pixels past the edge, off by " ).fixed ( total / SOFTNESS_TEST_SIZE, 3 ).add ( " and at worst " ).fixed ( worst, 3 ).add ( " of its light" );
		report.expect ( partly > 20 && total / SOFTNESS_TEST_SIZE < 0.04f && worst < 0.1f, said.get ( ) );

	}

	gpu::device_close ( on );

}

void tests::softness_stays_sharp_without_a_width ( check& report ) {

	const softness_case cases [ 2 ] = { { .kind = MESH_LAMP_POINT, .wide = 0.0f, .edge = 0.3f }, { .wide = 0.0f, .edge = 0.3f, .sun = true } };
	gpu::device on = reference_device_open ( report );

	for ( int32_t i = 0; gpu::device_valid ( on ) && i < 2; i++ ) {

		stock::list < uint8_t > pixels;
		int32_t partly = 0;

		if ( !softness_draw ( report, on, cases [ i ], pixels ) )
			break;

		int32_t most = pixels [ ( SOFTNESS_TEST_SIZE / 2 * SOFTNESS_TEST_SIZE + SOFTNESS_TEST_SIZE - 1 ) * 4 ];

		for ( int32_t x = 0; x < SOFTNESS_TEST_SIZE; x++ ) {

			int32_t shown = pixels [ ( SOFTNESS_TEST_SIZE / 2 * SOFTNESS_TEST_SIZE + x ) * 4 ];

			partly += shown > 12 && shown < most - 12 ? 1 : 0;

		}

		report.expect ( most > 100 && partly < 9, stock::writer ( ).add ( i == 0 ? "a point light" : "a sun" ).add ( " of no width keeps its edge within " ).number ( partly ).add ( " pixels, " ).fixed ( partly * 0.46875, 1 ).add ( " cm" ).get ( ) );

	}

	gpu::device_close ( on );

}

void tests::softness_leaves_open_ground_lit ( check& report ) {

	const softness_case cases [ 3 ] = { { .edge = -3.0f }, { .form = MESH_LAMP_BALL, .edge = -3.0f }, { .wide = 0.1f, .edge = -3.0f, .sun = true } };
	gpu::device on = reference_device_open ( report );

	for ( int32_t i = 0; gpu::device_valid ( on ) && i < 3; i++ ) {

		softness_case bare = cases [ i ];
		stock::list < uint8_t > shaded;
		stock::list < uint8_t > open;
		int32_t worst = 0;

		bare.shadows = false;

		if ( !softness_draw ( report, on, cases [ i ], shaded ) || !softness_draw ( report, on, bare, open ) )
			break;

		for ( int32_t at = 0; at < open.count ( ); at++ )
			worst = stock::max ( worst, stock::abs ( static_cast < int32_t > ( open [ at ] ) - static_cast < int32_t > ( shaded [ at ] ) ) );

		report.expect ( open [ 0 ] > 60 && worst <= 1, stock::writer ( ).add ( "ground with nothing over it does not shade itself, at worst by " ).number ( worst ).add ( " of 255" ).get ( ) );

	}

	gpu::device_close ( on );

}

void tests::softness_matches_on_the_graphics_card ( check& report ) {

	const softness_case cases [ 3 ] = { { .edge = 0.3f }, { .form = MESH_LAMP_BALL, .edge = 0.3f }, { .wide = 0.2f, .edge = 0.8f, .sun = true } };
	stock::list < uint8_t > plain [ 3 ];
	gpu_session session;
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on );

	for ( int32_t i = 0; drawn && i < 3; i++ )
		drawn = softness_draw ( report, on, cases [ i ], plain [ i ] );

	gpu::device_close ( on );

	if ( !drawn || !gpu_begin ( "softness_matches_on_the_graphics_card", report, session ) )
		return;

	for ( int32_t i = 0; drawn && i < 3; i++ ) {

		stock::list < uint8_t > pixels;
		int32_t near = 0;

		drawn = softness_draw ( report, session.device, cases [ i ], pixels );

		for ( int32_t at = 0; drawn && at < pixels.count ( ); at++ )
			near += stock::abs ( static_cast < int32_t > ( pixels [ at ] ) - static_cast < int32_t > ( plain [ i ] [ at ] ) ) <= 3 ? 1 : 0;

		report.expect ( near > pixels.count ( ) * 995 / 1000, stock::writer ( ).add ( "the graphics card draws the same soft shadow in " ).number ( near ).add ( " of " ).number ( pixels.count ( ) ).add ( " numbers" ).get ( ) );

	}

	gpu_end ( session );

}

void tests::softness_of_rays_follows_the_sun ( check& report ) {

	const softness_case cases [ 3 ] = { { .wide = 0.2f, .edge = 0.8f, .sun = true, .traced = true }, { .wide = 0.6f, .edge = 0.3f, .sun = true, .traced = true }, { .wide = 0.2f, .edge = 0.8f, .sun = true, .stands = true, .traced = true } };
	gpu::device on = reference_device_open ( report );

	for ( int32_t i = 0; gpu::device_valid ( on ) && i < 3; i++ ) {

		softness_case bare = cases [ i ];
		stock::list < uint8_t > shaded;
		stock::list < uint8_t > open;
		float worst = 0.0f;
		float total = 0.0f;

		bare.shadows = false;

		if ( !softness_draw ( report, on, cases [ i ], shaded ) || !softness_draw ( report, on, bare, open ) )
			break;

		for ( int32_t x = 0; x < SOFTNESS_TEST_SIZE; x++ ) {

			int32_t at = ( SOFTNESS_TEST_SIZE / 2 * SOFTNESS_TEST_SIZE + x ) * 4;
			float share = gpu::format_srgb_decode ( static_cast < float > ( shaded [ at ] ) / 255.0f ) / stock::max ( gpu::format_srgb_decode ( static_cast < float > ( open [ at ] ) / 255.0f ), 0.001f );
			float off = stock::abs ( share - softness_shown ( cases [ i ], ( ( static_cast < float > ( x ) + 0.5f ) / ( SOFTNESS_TEST_SIZE / 2 ) - 1.0f ) * 0.15f ) );

			worst = stock::max ( worst, off );
			total += off;

		}

		report.expect ( total / SOFTNESS_TEST_SIZE < 0.04f && worst < 0.1f, stock::writer ( ).add ( "rays shade a sun " ).fixed ( cases [ i ].wide, 1 ).add ( " wide past an edge " ).fixed ( cases [ i ].edge, 1 ).add ( " m up, off by " ).fixed ( total / SOFTNESS_TEST_SIZE, 3 ).add ( " and at worst " ).fixed ( worst, 3 ).add ( " of its light" ).get ( ) );

	}

	gpu::device_close ( on );

}

void tests::softness_of_rays_ends_without_a_width ( check& report ) {

	const softness_case cases [ 2 ] = { { .wide = 0.0f, .edge = 0.3f, .sun = true, .traced = true }, { .wide = 0.1f, .edge = -3.0f, .sun = true, .traced = true } };
	gpu::device on = reference_device_open ( report );
	stock::list < uint8_t > sharp;
	stock::list < uint8_t > bright;
	stock::list < uint8_t > open;
	softness_case bare = cases [ 1 ];
	int32_t partly = 0;
	int32_t worst = 0;

	bare.shadows = false;

	if ( gpu::device_valid ( on ) && softness_draw ( report, on, cases [ 0 ], sharp ) && softness_draw ( report, on, cases [ 1 ], bright ) && softness_draw ( report, on, bare, open ) ) {

		int32_t row = SOFTNESS_TEST_SIZE / 2 * SOFTNESS_TEST_SIZE * 4;
		int32_t most = sharp [ row + ( SOFTNESS_TEST_SIZE - 1 ) * 4 ];

		for ( int32_t x = 0; x < SOFTNESS_TEST_SIZE; x++ )
			partly += sharp [ row + x * 4 ] > 12 && sharp [ row + x * 4 ] < most - 12 ? 1 : 0;

		for ( int32_t at = 0; at < open.count ( ); at++ )
			worst = stock::max ( worst, stock::abs ( static_cast < int32_t > ( open [ at ] ) - static_cast < int32_t > ( bright [ at ] ) ) );

		report.expect ( most > 100 && sharp [ row ] < 12 && partly < 3, stock::writer ( ).add ( "rays keep the edge of a sun of no width within " ).number ( partly ).add ( " pixels" ).get ( ) );
		report.expect ( open [ 0 ] > 60 && worst <= 1, stock::writer ( ).add ( "ground with nothing over it does not shade itself, at worst by " ).number ( worst ).add ( " of 255" ).get ( ) );

	}

	gpu::device_close ( on );

}

void tests::softness_of_rays_matches_on_the_graphics_card ( check& report ) {

	const softness_case one = { .wide = 0.2f, .edge = 0.8f, .sun = true, .traced = true };
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;
	gpu_session session;
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && softness_draw ( report, on, one, plain );

	gpu::device_close ( on );

	if ( !drawn || !gpu_begin ( "softness_of_rays_matches_on_the_graphics_card", report, session ) )
		return;

	if ( softness_draw ( report, session.device, one, pixels ) ) {

		int32_t near = 0;

		for ( int32_t at = 0; at < pixels.count ( ); at++ )
			near += stock::abs ( static_cast < int32_t > ( pixels [ at ] ) - static_cast < int32_t > ( plain [ at ] ) ) <= 6 ? 1 : 0;

		report.expect ( near > pixels.count ( ) * 99 / 100, stock::writer ( ).add ( "the graphics card settles on the same shadow in " ).number ( near ).add ( " of " ).number ( pixels.count ( ) ).add ( " numbers" ).get ( ) );

	}

	gpu_end ( session );

}

void tests::softness_tests ( suite& into ) {

	into.add ( "softness_of_rays_follows_the_sun", softness_of_rays_follows_the_sun );
	into.add ( "softness_of_rays_ends_without_a_width", softness_of_rays_ends_without_a_width );
	into.add ( "softness_of_rays_matches_on_the_graphics_card", softness_of_rays_matches_on_the_graphics_card );
	into.add ( "softness_edges_fade_as_the_light_is_covered", softness_edges_fade_as_the_light_is_covered );
	into.add ( "softness_stays_sharp_without_a_width", softness_stays_sharp_without_a_width );
	into.add ( "softness_leaves_open_ground_lit", softness_leaves_open_ground_lit );
	into.add ( "softness_matches_on_the_graphics_card", softness_matches_on_the_graphics_card );

}
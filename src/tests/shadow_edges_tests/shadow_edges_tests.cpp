#include "tests/shadow_edges_tests/shadow_edges_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/meshes_tests/meshes_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::shadow_edges_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const shadow_edges_case& one = *static_cast < const shadow_edges_case* > ( given );
	const float half = SHADOW_EDGES_SIZE * SHADOW_EDGES_PIXEL * 0.5f;
	const float middle = SHADOW_EDGES_TOP - half;
	graphics::scene_view view;
	graphics::mesh_item column;
	graphics::mesh_item cap;
	stock::matrix4 both = stock::orthographic ( -half, half, middle - half, middle + half, 0.1f, 20.0f ) * stock::translation ( { 0.0f, 0.0f, -10.0f } );
	stock::matrix4 tall = stock::translation ( { 0.0f, 2.5f, 0.0f } ) * stock::scaling ( { 1.2f, 5.0f, 1.2f } );
	stock::matrix4 wide = stock::translation ( { 0.0f, 5.2f, 0.0f } ) * stock::scaling ( { 1.8f, 0.4f, 1.8f } );

	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( column.model, &tall, 64 );
	stock::bytes_copy ( cap.model, &wide, 64 );
	column.shape = graphics::solid::CYLINDER;
	column.rough = 1.0f;
	view.eye [ 1 ] = middle;
	view.eye [ 2 ] = 10.0f;
	view.light = one.light;
	view.items.push ( column );

	if ( one.capped )
		view.items.push ( cap );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( SHADOW_EDGES_SIZE ), static_cast < float > ( SHADOW_EDGES_SIZE ) );

}

float tests::shadow_edges_worked ( const float* toward, float x ) {

	float z = stock::sqrt ( 0.36f - x * x );
	float across = ( toward [ 0 ] > 0.0f ? 0.9f - x : 0.9f + x ) / stock::abs ( toward [ 0 ] );
	float along = ( toward [ 2 ] > 0.0f ? 0.9f - z : 0.9f + z ) / stock::abs ( toward [ 2 ] );

	return SHADOW_EDGES_TOP - toward [ 1 ] * stock::min ( across, along );

}

float tests::shadow_edges_seen ( const stock::list < uint8_t >& shaded, const stock::list < uint8_t >& open, int32_t x ) {

	float before = 0.0f;

	for ( int32_t y = 0; y < SHADOW_EDGES_SIZE; y++ ) {

		int32_t at = ( y * SHADOW_EDGES_SIZE + x ) * 4 + 1;
		float share = meshes_light ( shaded [ at ] ) / stock::max ( meshes_light ( open [ at ] ), 0.0001f );

		if ( share >= 0.5f )
			return SHADOW_EDGES_TOP - ( static_cast < float > ( y ) + 0.5f - ( share - 0.5f ) / stock::max ( share - before, 0.0001f ) ) * SHADOW_EDGES_PIXEL;

		before = share;

	}

	return 0.0f;

}

void tests::shadow_edges_measure ( check& report, gpu::device on ) {

	const float suns [ 2 ] [ 3 ] = { { -0.5116f, -0.5729f, -0.6402f }, { 0.75f, -0.45f, -0.4845f } };

	for ( const auto& sun : suns ) {

		shadow_edges_case one;
		stock::list < uint8_t > shaded;
		stock::list < uint8_t > open;
		stock::text why;
		const float toward [ 3 ] = { -sun [ 0 ], -sun [ 1 ], -sun [ 2 ] };
		float farthest = 0.0f;
		float roughest = 0.0f;
		float apart = 0.0f;
		int32_t measured = 0;
		int32_t specks = 0;

		for ( int32_t i = 0; i < 3; i++ ) {

			one.light.sun [ i ] = sun [ i ];
			one.light.sun_color [ i ] = 0.95f;
			one.light.ambient [ i ] = 0.0f;

		}

		one.light.sun_shadows = true;

		bool drawn = graphics::offscreen_draw ( on, SHADOW_EDGES_SIZE, SHADOW_EDGES_SIZE, nullptr, shadow_edges_fill, &one, shaded, why );

		one.capped = false;
		one.light.sun_shadows = false;
		drawn = drawn && graphics::offscreen_draw ( on, SHADOW_EDGES_SIZE, SHADOW_EDGES_SIZE, nullptr, shadow_edges_fill, &one, open, why );

		if ( !report.expect ( drawn, why.get ( ) ) )
			return;

		for ( int32_t x = 0; x < SHADOW_EDGES_SIZE; x++ ) {

			float place = SHADOW_EDGES_LEFT + ( static_cast < float > ( x ) + 0.5f ) * SHADOW_EDGES_PIXEL;

			if ( meshes_light ( open [ ( SHADOW_EDGES_SIZE - 1 ) * SHADOW_EDGES_SIZE * 4 + x * 4 + 1 ] ) < 0.04f )
				continue;

			float edge = shadow_edges_worked ( toward, place );
			float away = shadow_edges_seen ( shaded, open, x ) - edge;

			farthest = stock::max ( farthest, stock::abs ( away ) );

			if ( measured++ > 0 )
				roughest = stock::max ( roughest, stock::abs ( away - apart ) );

			apart = away;

			for ( int32_t y = static_cast < int32_t > ( ( SHADOW_EDGES_TOP - edge ) / SHADOW_EDGES_PIXEL ) + 20; y < SHADOW_EDGES_SIZE; y++ )
				specks += meshes_light ( shaded [ ( y * SHADOW_EDGES_SIZE + x ) * 4 + 1 ] ) < meshes_light ( open [ ( y * SHADOW_EDGES_SIZE + x ) * 4 + 1 ] ) * 0.95f;

		}

		report.expect ( measured > 80 && roughest < SHADOW_EDGES_PIXEL, stock::writer ( ).add ( "the edge of a cap's shadow round a column steps by at most " ).fixed ( roughest * 100.0f, 2 ).add ( " cm from one centimeter to the next, over " ).number ( measured ).add ( " cm" ).take ( ).get ( ) );
		report.expect ( farthest < 0.04f, stock::writer ( ).add ( "and stays within " ).fixed ( farthest * 100.0f, 2 ).add ( " cm of where the cap's corner falls, two texels of the ring" ).take ( ).get ( ) );
		report.same ( specks, 0, "and the column does not shade itself anywhere below" );

	}

}

void tests::shadow_edges_run_smoothly_round_a_column ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	shadow_edges_measure ( report, on );
	gpu::device_close ( on );

}

void tests::shadow_edges_run_smoothly_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "shadow_edges_run_smoothly_on_the_graphics_card", report, session ) )
		return;

	shadow_edges_measure ( report, session.device );
	gpu_end ( session );

}

void tests::shadow_edges_tests ( suite& into ) {

	into.add ( "shadow_edges_run_smoothly_round_a_column", shadow_edges_run_smoothly_round_a_column );
	into.add ( "shadow_edges_run_smoothly_on_the_graphics_card", shadow_edges_run_smoothly_on_the_graphics_card );

}
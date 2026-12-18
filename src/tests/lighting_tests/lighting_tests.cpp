#include "tests/lighting_tests/lighting_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/lighting/lighting.h"
#include "play/drawing/drawing.h"
#include "play/shadowing/shadowing.h"
#include "play/tiling/tiling.h"
#include "world/resources/resources.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::lighting_record ( void* given, const float* ambient, const graphics::flat_light* lights, int32_t count, const float* points, int32_t point_count, float width, float height ) {

	lighting_seen& seen = *static_cast < lighting_seen* > ( given );

	seen.layers++;
	seen.width = width;

	for ( int32_t c = 0; c < 4; c++ )
		seen.ambient [ c ] = ambient [ c ];

	seen.lights.clear ( );
	seen.points.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		seen.lights.push ( lights [ i ] );

	for ( int32_t i = 0; points && i < point_count * 2; i++ )
		seen.points.push ( points [ i ] );

}

bool tests::lighting_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float orange [ 4 ] = { 1.0f, 0.5f, 0.0f, 1.0f };
	const float ambient [ 4 ] = { 0.25f, 0.25f, 0.25f, 1.0f };
	graphics::flat_light lamp;

	graphics::canvas_rectangle ( paint, 0.0f, 0.0f, static_cast < float > ( LIGHTING_TESTS_SIZE ), static_cast < float > ( LIGHTING_TESTS_SIZE ), white );
	graphics::canvas_rectangle ( paint, 0.0f, 0.0f, 4.0f, 4.0f, orange );
	lamp.center [ 0 ] = 16.0f;
	lamp.center [ 1 ] = 16.0f;
	lamp.radius = 12.0f;

	return graphics::canvas_lights ( paint, ambient, &lamp, 1, nullptr, 0, 0.0f, 0.0f, static_cast < float > ( LIGHTING_TESTS_SIZE ), static_cast < float > ( LIGHTING_TESTS_SIZE ) );

}

void tests::lighting_falloff_fades_smoothly ( check& report ) {

	bool falling = true;

	for ( int32_t i = 1; i <= 100; i++ )
		falling = falling && graphics::lighting_strength ( static_cast < float > ( i ) / 100.0f, 1.0f ) <= graphics::lighting_strength ( static_cast < float > ( i - 1 ) / 100.0f, 1.0f );

	report.expect ( graphics::lighting_strength ( 0.0f, 2.0f ) == 1.0f && graphics::lighting_strength ( 2.0f, 2.0f ) == 0.0f && graphics::lighting_strength ( 5.0f, 2.0f ) == 0.0f && stock::abs ( graphics::lighting_strength ( 1.0f, 2.0f ) - 0.5f ) < 0.0001f, "a light is full at its middle, half at half its radius and gone at its radius" );
	report.expect ( falling, "and never brightens on the way out" );

}

void tests::lighting_lights_come_from_the_world ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen drawn;
	lighting_seen seen;
	lathe::view facts;
	lathe::light_2d lamp;
	lathe::light_2d sky;

	world::world_start ( game );
	output.given = &drawn;
	output.shape = drawing_record;
	output.lights = lighting_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( drawn.shapes.empty ( ), "a world without lights draws nothing" );

	output.given = &seen;
	output.shape = nullptr;
	output.picture = drawing_picture_record;
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.layers == 0, "and lays no light over the picture, so an unlit 2D game looks as it always did" );

	world::entity one = drawing_entity ( game, 2.0, 1.0, 0.0 );
	world::entity two = drawing_entity ( game, 0.0, 0.0, 0.0 );

	lamp.color = { 1.0f, 0.8f, 0.6f, 1.0f };
	lamp.intensity = 0.5f;
	lamp.radius = 3.0f;
	sky.kind = lathe::LIGHT_2D_GLOBAL;
	sky.color = { 0.2f, 0.25f, 0.4f, 1.0f };
	stock::bytes_copy ( world::world_add ( game, one, game.types.light_2d ), &lamp, sizeof ( lathe::light_2d ) );
	stock::bytes_copy ( world::world_add ( game, two, game.types.light_2d ), &sky, sizeof ( lathe::light_2d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.layers == 1 && seen.lights.count ( ) == 1, "with lights in the world, one layer covers the view with every point light in it" ) )
		return;

	const graphics::flat_light& got = seen.lights [ 0 ];

	report.expect ( drawing_near ( seen.ambient [ 0 ], 0.2f ) && drawing_near ( seen.ambient [ 2 ], 0.4f ) && seen.width == 200.0f, "global lights add up to the light everything gets" );
	report.expect ( drawing_near ( got.center [ 0 ], 120.0f ) && drawing_near ( got.center [ 1 ], 40.0f ) && drawing_near ( got.radius, 30.0f ) && drawing_near ( got.color [ 0 ], 0.5f ) && drawing_near ( got.color [ 1 ], 0.4f ), "a point light sits on its entity, its radius in units and its color times its intensity" );

}

void tests::lighting_layer_multiplies_the_picture ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, LIGHTING_TESTS_SIZE, LIGHTING_TESTS_SIZE, nullptr, lighting_fill, nullptr, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn && pixels.count ( ) == LIGHTING_TESTS_SIZE * LIGHTING_TESTS_SIZE * 4, why.empty ( ) ? "a lit picture is drawn" : why.get ( ) ) )
		return;

	auto at = [ & ] ( int32_t x, int32_t y, int32_t channel ) {

		return static_cast < int32_t > ( pixels [ ( y * LIGHTING_TESTS_SIZE + x ) * 4 + channel ] );

	};

	stock::writer said;

	said.add ( "a white floor under a light is full white at the light, " ).number ( at ( 16, 16, 0 ) ).add ( ", half lit halfway out, " ).number ( at ( 22, 16, 0 ) ).add ( ", and at the ambient a quarter in the corner, " ).number ( at ( 30, 30, 0 ) );
	report.expect ( at ( 16, 16, 0 ) >= 250 && stock::abs ( at ( 30, 30, 0 ) - 64 ) <= 2 && at ( 22, 16, 0 ) > 150 && at ( 22, 16, 0 ) < 225, said.get ( ) );
	report.expect ( stock::abs ( at ( 1, 1, 0 ) - 64 ) <= 2 && stock::abs ( at ( 1, 1, 1 ) - 32 ) <= 2 && at ( 1, 1, 2 ) <= 1, "and an orange tile in the dark corner keeps its hue, a quarter as bright" );

}

bool tests::lighting_inside ( const stock::list < double >& polygon, double x, double y ) {

	int32_t count = polygon.count ( ) / 2;
	bool inside = false;

	for ( int32_t i = 0, j = count - 1; i < count; j = i++ ) {

		double xi = polygon [ i * 2 ];
		double yi = polygon [ i * 2 + 1 ];
		double xj = polygon [ j * 2 ];
		double yj = polygon [ j * 2 + 1 ];

		if ( ( yi > y ) != ( yj > y ) && x < ( xj - xi ) * ( y - yi ) / ( yj - yi ) + xi )
			inside = !inside;

	}

	return inside;

}

bool tests::lighting_half_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float ambient [ 4 ] = { 0.25f, 0.25f, 0.25f, 1.0f };
	const float points [ 8 ] = { 4.0f, 4.0f, 16.0f, 4.0f, 16.0f, 28.0f, 4.0f, 28.0f };
	graphics::flat_light lamp;

	graphics::canvas_rectangle ( paint, 0.0f, 0.0f, static_cast < float > ( LIGHTING_TESTS_SIZE ), static_cast < float > ( LIGHTING_TESTS_SIZE ), white );
	lamp.center [ 0 ] = 16.0f;
	lamp.center [ 1 ] = 16.0f;
	lamp.radius = 12.0f;
	lamp.first = 0;
	lamp.count = 4;

	return graphics::canvas_lights ( paint, ambient, &lamp, 1, points, 4, 0.0f, 0.0f, static_cast < float > ( LIGHTING_TESTS_SIZE ), static_cast < float > ( LIGHTING_TESTS_SIZE ) );

}

void tests::lighting_shadows_stop_at_casters ( check& report ) {

	stock::list < play::shadow_edge > edges;
	stock::list < double > polygon;
	const double xs [ 4 ] = { 2.0, 3.0, 3.0, 2.0 };
	const double ys [ 4 ] = { -1.0, -1.0, 1.0, 1.0 };

	play::shadowing_shape ( xs, ys, 4, 0, edges );
	play::shadowing_polygon ( 0.0, 0.0, 5.0, edges, polygon );

	report.expect ( lighting_inside ( polygon, 1.9, 0.0 ) && lighting_inside ( polygon, -5.0, 0.0 ) && lighting_inside ( polygon, 0.0, 5.5 ) && lighting_inside ( polygon, 4.0, 3.5 ), "a light reaches everything around it up to the wall's near face" );
	report.expect ( !lighting_inside ( polygon, 2.1, 0.0 ) && !lighting_inside ( polygon, 4.0, 0.0 ) && !lighting_inside ( polygon, 5.5, 1.5 ), "and nothing in the wall or in the shadow behind it" );

	play::shadowing_polygon ( 2.5, 0.0, 5.0, edges, polygon );
	report.expect ( lighting_inside ( polygon, 6.0, 0.0 ) && lighting_inside ( polygon, -1.0, 0.0 ), "a light inside a caster is not shut in by it" );

}

void tests::lighting_shadowed_lights_come_from_the_world ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	lighting_seen seen;
	lathe::view facts;
	lathe::light_2d lamp;
	lathe::tile_map_2d map;

	world::world_start ( game );
	output.given = &seen;
	output.picture = drawing_picture_record;
	output.lights = lighting_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity light = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity wall = drawing_entity ( game, 2.0, -1.0, 0.0 );

	lamp.radius = 4.0f;
	stock::bytes_copy ( world::world_add ( game, light, game.types.light_2d ), &lamp, sizeof ( lathe::light_2d ) );
	map.width = 1;
	map.height = 2;
	map.solid = true;
	stock::bytes_copy ( world::world_add ( game, wall, game.types.tile_map_2d ), &map, sizeof ( lathe::tile_map_2d ) );
	play::tiling_set ( game, wall, 0, 0, 1 );
	play::tiling_set ( game, wall, 0, 1, 1 );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.lights.count ( ) == 1 && seen.lights [ 0 ].count == 0 && seen.points.empty ( ), "a light without shadows is a plain spot" );

	lamp.shadows = true;
	stock::bytes_copy ( world::world_write ( game, light, game.types.light_2d ), &lamp, sizeof ( lathe::light_2d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	stock::writer told;

	told.add ( "with shadows on it gets the polygon of what it reaches, and the wall in its reach is lit itself, as a shape of its own: " ).number ( seen.lights.count ( ) ).add ( " lights" );

	for ( const graphics::flat_light& one : seen.lights )
		told.add ( ", " ).number ( one.count ).add ( one.convex ? " convex" : " fan" );

	int32_t fan = -1;
	int32_t shape = -1;

	for ( int32_t i = 0; i < seen.lights.count ( ); i++ ) {

		if ( seen.lights [ i ].convex )
			shape = i;
		else
			fan = i;

	}

	if ( !report.expect ( seen.lights.count ( ) == 2 && fan >= 0 && shape >= 0 && seen.lights [ fan ].count >= 4 && seen.lights [ shape ].count == 4, told.get ( ) ) )
		return;

	stock::list < double > pixel_polygon;

	for ( int32_t p = 0; p < seen.lights [ fan ].count * 2; p++ )
		pixel_polygon.push ( static_cast < double > ( seen.points [ seen.lights [ fan ].first * 2 + p ] ) );

	report.expect ( lighting_inside ( pixel_polygon, 115.0, 50.0 ) && !lighting_inside ( pixel_polygon, 125.0, 50.0 ) && !lighting_inside ( pixel_polygon, 135.0, 50.0 ), "in view pixels, stopping at the solid tile map's face two units to the right" );

}

void tests::lighting_shadowed_light_fills_only_its_polygon ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, LIGHTING_TESTS_SIZE, LIGHTING_TESTS_SIZE, nullptr, lighting_half_fill, nullptr, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "a light with a polygon is drawn" : why.get ( ) ) )
		return;

	auto at = [ & ] ( int32_t x, int32_t y ) {

		return static_cast < int32_t > ( pixels [ ( y * LIGHTING_TESTS_SIZE + x ) * 4 ] );

	};

	stock::writer said;

	said.add ( "the light fills its polygon, " ).number ( at ( 13, 16 ) ).add ( " just left of its middle, and leaves the rest at the ambient, " ).number ( at ( 19, 16 ) ).add ( " just right of it" );
	report.expect ( at ( 13, 16 ) > 200 && stock::abs ( at ( 19, 16 ) - 64 ) <= 2, said.get ( ) );

}

void tests::lighting_tests ( suite& into ) {

	into.add ( "lighting_falloff_fades_smoothly", lighting_falloff_fades_smoothly );
	into.add ( "lighting_lights_come_from_the_world", lighting_lights_come_from_the_world );
	into.add ( "lighting_layer_multiplies_the_picture", lighting_layer_multiplies_the_picture );
	into.add ( "lighting_shadows_stop_at_casters", lighting_shadows_stop_at_casters );
	into.add ( "lighting_shadowed_lights_come_from_the_world", lighting_shadowed_lights_come_from_the_world );
	into.add ( "lighting_shadowed_light_fills_only_its_polygon", lighting_shadowed_light_fills_only_its_polygon );

}
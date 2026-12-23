#include "tests/lighting_tests/lighting_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/flats_tests/flats_tests.h"
#include "code/reflect/model/model.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/lighting/lighting.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/shadowing/shadowing.h"
#include "play/tiling/tiling.h"
#include "workshop/views/lamps/lamps.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::lighting_record ( void* given, const graphics::flat_lighting& lighting, float width, float height ) {

	lighting_seen& seen = *static_cast < lighting_seen* > ( given );
	int32_t points = 0;

	seen = lighting_seen { seen.layers + 1 };
	seen.width = width;
	stock::bytes_copy ( seen.ambient, lighting.ambient, 12 );
	seen.lights.add ( lighting.lights, lighting.light_count );
	seen.casters.add ( lighting.casters, lighting.caster_count );

	for ( int32_t count : seen.casters )
		points += count;

	seen.points.add ( lighting.points, points * 2 );

}

void tests::lighting_box ( lighting_stage& stage, float low_x, float low_y, float high_x, float high_y ) {

	const float corners [ 8 ] = { low_x, low_y, high_x, low_y, high_x, high_y, low_x, high_y };

	stage.points.add ( corners, 8 );
	stage.casters.push ( 4 );

}

bool tests::lighting_stage_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const lighting_stage& stage = *static_cast < const lighting_stage* > ( given );
	const float floor [ 4 ] = { stage.floor, stage.floor * 0.5f, 0.0f, 1.0f };
	const float side = static_cast < float > ( LIGHTING_TESTS_SIZE );
	graphics::flat_lighting lighting;

	paint.content_root = stage.root;
	graphics::canvas_rectangle ( paint, 0.0f, 0.0f, side, side, floor );

	for ( float& each : lighting.ambient )
		each = stage.ambient;

	lighting.lights = &stage.lamp;
	lighting.light_count = 1;
	lighting.points = stage.points.data ( );
	lighting.casters = stage.casters.data ( );
	lighting.caster_count = stage.casters.count ( );

	return graphics::canvas_lights ( paint, lighting, 0.0f, 0.0f, side, side );

}

bool tests::lighting_stage_draw ( check& report, lighting_stage& stage, stock::list < uint8_t >& pixels ) {

	gpu::device on = reference_device_open ( report );
	stock::text why;

	if ( !gpu::device_valid ( on ) )
		return false;

	bool drawn = graphics::offscreen_draw ( on, LIGHTING_TESTS_SIZE, LIGHTING_TESTS_SIZE, nullptr, lighting_stage_fill, &stage, pixels, why );

	gpu::device_close ( on );

	return report.expect ( drawn && pixels.count ( ) == LIGHTING_TESTS_SIZE * LIGHTING_TESTS_SIZE * 4, why.empty ( ) ? "a floor under a light is drawn" : why.get ( ) );

}

int32_t tests::lighting_red ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	return static_cast < int32_t > ( pixels [ ( y * LIGHTING_TESTS_SIZE + x ) * 4 ] );

}

bool tests::lighting_blocked ( const lighting_stage& stage, float x, float y, float to_x, float to_y ) {

	for ( int32_t i = 0; i < stage.casters.count ( ); i++ ) {

		const float* box = stage.points.data ( ) + i * 8;
		const float from [ 2 ] = { x, y };
		const float along [ 2 ] = { to_x - x, to_y - y };
		float enter = 0.0f;
		float leave = 1.0f;

		if ( to_x > box [ 0 ] && to_x < box [ 4 ] && to_y > box [ 1 ] && to_y < box [ 5 ] )
			continue;

		for ( int32_t axis = 0; axis < 2; axis++ ) {

			float a = ( box [ axis ] - from [ axis ] ) / along [ axis ];
			float b = ( box [ 4 + axis ] - from [ axis ] ) / along [ axis ];

			enter = stock::max ( enter, stock::min ( a, b ) );
			leave = stock::min ( leave, stock::max ( a, b ) );

		}

		if ( enter < leave )
			return true;

	}

	return false;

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
	report.expect ( got.kind == graphics::flat_light_kind::POINT && drawing_near ( got.center [ 0 ], 120.0f ) && drawing_near ( got.center [ 1 ], 40.0f ) && drawing_near ( got.radius, 30.0f ) && drawing_near ( got.color [ 0 ], 0.5f ) && drawing_near ( got.color [ 1 ], 0.4f ), "a point light sits on its entity, its radius in units and its color times its intensity" );

}

void tests::lighting_every_kind_comes_from_the_world ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::light_2d lamp;
	world::store_handle picture;
	play::drawing_frame frame;
	float quarter = stock::pi_float * 0.5f;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.light_2d );
	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::light_2d" ), stock::text ( ) );
	bool same = record->size == static_cast < int32_t > ( sizeof ( lamp ) ) && stock::bytes_equal ( record->defaults.data ( ) + 32, &lamp.height, 32 ) && found >= 0 && mirror.types [ found ].fields.count ( ) == record->fields.count ( );

	for ( int32_t f = 0; same && f < record->fields.count ( ); f++ )
		same = mirror.types [ found ].fields [ f ].name == record->fields [ f ].name;

	report.expect ( same, "light_2d has the SDK's size, defaults and fields" );

	world::entity one = drawing_entity ( game, 2.0, 1.0, 0.0 );

	stock::bytes_copy ( world::world_add ( game, one, game.types.rotation_2d ), &quarter, 4 );
	world::store_text_set ( game.data, picture, "window.png" );
	stock::bytes_copy ( &lamp.picture, &picture, 8 );
	lamp.kind = lathe::LIGHT_2D_SPOT;
	lamp.soft = 0.3f;
	frame.scale = 10.0f;
	frame.width = 200.0f;
	frame.height = 100.0f;

	graphics::flat_light spot = play::drawing_light_2d ( game, one, frame, lamp );

	report.expect ( spot.kind == graphics::flat_light_kind::SPOT && drawing_near ( spot.direction [ 0 ], 0.0f ) && drawing_near ( spot.direction [ 1 ], -1.0f ), "a spot light shines along its entity's right, so turned a quarter it shines up the screen" );
	report.expect ( drawing_near ( spot.outer, 0.8660254f ) && drawing_near ( spot.inner, 0.9396926f ) && drawing_near ( spot.soft, 3.0f ), "60 and 40 degrees across are the cosines of 30 and 20, and its own size is in view pixels" );
	report.expect ( spot.picture && stock::text ( spot.picture ) == "window.png" && spot.half [ 0 ] == 0.0f, "its picture goes with it, and only an area light has a box" );

	lamp.kind = lathe::LIGHT_2D_AREA;

	graphics::flat_light area = play::drawing_light_2d ( game, one, frame, lamp );

	report.expect ( area.kind == graphics::flat_light_kind::AREA && drawing_near ( area.half [ 0 ], 10.0f ) && drawing_near ( area.half [ 1 ], 2.5f ), "an area light 2 by a half units is 10 and 2.5 pixels from its middle to its sides" );
	lamp.kind = lathe::LIGHT_2D_SUN;

	graphics::flat_light sun = play::drawing_light_2d ( game, one, frame, lamp );

	report.expect ( sun.kind == graphics::flat_light_kind::SUN && !sun.picture, "and a sun shines everywhere, with no picture" );

}

void tests::lighting_layer_multiplies_the_picture ( check& report ) {

	lighting_stage stage;
	stock::list < uint8_t > pixels;
	stock::writer said;

	stage.lamp.center [ 0 ] = 16.5f;
	stage.lamp.center [ 1 ] = 16.5f;
	stage.lamp.radius = 12.0f;

	if ( !lighting_stage_draw ( report, stage, pixels ) )
		return;

	said.add ( "a floor under a light is lit fully at the light, " ).number ( lighting_red ( pixels, 16, 16 ) ).add ( ", half lit halfway out, " ).number ( lighting_red ( pixels, 22, 16 ) ).add ( ", and at the ambient a quarter in the corner, " ).number ( lighting_red ( pixels, 30, 30 ) );
	report.expect ( lighting_red ( pixels, 16, 16 ) == 255 && stock::abs ( lighting_red ( pixels, 22, 16 ) - 191 ) <= 2 && stock::abs ( lighting_red ( pixels, 30, 30 ) - 64 ) <= 2, said.get ( ) );

	const uint8_t* corner = pixels.data ( ) + ( 30 * LIGHTING_TESTS_SIZE + 30 ) * 4;

	report.expect ( stock::abs ( corner [ 1 ] - 32 ) <= 2 && corner [ 2 ] == 0, "and the orange floor keeps its hue in the dark, a quarter as bright" );

}

void tests::lighting_brightens_up_to_twice ( check& report ) {

	lighting_stage stage;
	stock::list < uint8_t > pixels;
	stock::writer said;

	stage.floor = 0.25f;
	stage.ambient = 0.0f;
	stage.lamp.center [ 0 ] = 16.5f;
	stage.lamp.center [ 1 ] = 16.5f;
	stage.lamp.radius = 12.0f;

	for ( float& each : stage.lamp.color )
		each = 3.0f;

	if ( !lighting_stage_draw ( report, stage, pixels ) )
		return;

	said.add ( "a floor a quarter bright under a light three times as strong comes out twice as bright, " ).number ( lighting_red ( pixels, 16, 16 ) ).add ( ", and halfway out one and a half times, " ).number ( lighting_red ( pixels, 22, 16 ) );
	report.expect ( stock::abs ( lighting_red ( pixels, 16, 16 ) - 128 ) <= 2 && stock::abs ( lighting_red ( pixels, 22, 16 ) - 96 ) <= 2, said.get ( ) );

}

void tests::lighting_spot_shines_in_its_cone ( check& report ) {

	lighting_stage stage;
	stock::list < uint8_t > pixels;
	stock::writer said;

	stage.ambient = 0.0f;
	stage.lamp.kind = graphics::flat_light_kind::SPOT;
	stage.lamp.center [ 0 ] = 6.5f;
	stage.lamp.center [ 1 ] = 16.5f;
	stage.lamp.radius = 40.0f;
	stage.lamp.inner = stock::cos ( stock::pi_float / 9.0f );
	stage.lamp.outer = stock::cos ( stock::pi_float / 6.0f );

	if ( !lighting_stage_draw ( report, stage, pixels ) )
		return;

	float full = graphics::lighting_strength ( 20.0f, 40.0f ) * 255.0f;
	int32_t ahead = lighting_red ( pixels, 26, 16 );
	int32_t inside = lighting_red ( pixels, 25, 10 );
	int32_t between = lighting_red ( pixels, 24, 8 );

	said.add ( "20 pixels ahead of a spot light a floor gets the plain falloff, " ).number ( ahead ).add ( " of " ).real ( full ).add ( ", 17.5 degrees aside the same, " ).number ( inside ).add ( ", 24 degrees aside a part of it, " ).number ( between );
	report.expect ( stock::abs ( static_cast < float > ( ahead ) - full ) < 2.0f && stock::abs ( inside - ahead ) <= 2 && between > ahead / 4 && between < ahead * 3 / 4 && lighting_red ( pixels, 24, 24 ) == between, said.get ( ) );
	report.expect ( lighting_red ( pixels, 16, 9 ) == 0 && lighting_red ( pixels, 16, 24 ) == 0 && lighting_red ( pixels, 2, 16 ) == 0, "and past 30 degrees and behind it nothing" );

}

void tests::lighting_area_shines_from_its_whole_box ( check& report ) {

	lighting_stage stage;
	stock::list < uint8_t > pixels;
	stock::writer said;

	stage.ambient = 0.0f;
	stage.lamp.kind = graphics::flat_light_kind::AREA;
	stage.lamp.center [ 0 ] = 16.0f;
	stage.lamp.center [ 1 ] = 16.0f;
	stage.lamp.half [ 0 ] = 8.0f;
	stage.lamp.half [ 1 ] = 2.0f;
	stage.lamp.radius = 8.0f;

	if ( !lighting_stage_draw ( report, stage, pixels ) )
		return;

	float near = graphics::lighting_strength ( 3.5f, 8.0f ) * 255.0f;

	said.add ( "an area light is full all along its box, " ).number ( lighting_red ( pixels, 9, 16 ) ).add ( " and " ).number ( lighting_red ( pixels, 22, 15 ) ).add ( ", and 3.5 pixels off its long side as bright as that far from a point, " ).number ( lighting_red ( pixels, 9, 21 ) ).add ( " and " ).number ( lighting_red ( pixels, 22, 10 ) ).add ( " of " ).real ( near );
	report.expect ( lighting_red ( pixels, 9, 16 ) == 255 && lighting_red ( pixels, 22, 15 ) == 255 && stock::abs ( static_cast < float > ( lighting_red ( pixels, 9, 21 ) ) - near ) < 2.0f && stock::abs ( static_cast < float > ( lighting_red ( pixels, 22, 10 ) ) - near ) < 2.0f, said.get ( ) );
	report.expect ( lighting_red ( pixels, 16, 27 ) == 0 && lighting_red ( pixels, 30, 26 ) == 0 && lighting_red ( pixels, 27, 16 ) > 0, "and dark past its radius from the nearest side" );

	stage.lamp.direction [ 0 ] = 0.0f;
	stage.lamp.direction [ 1 ] = 1.0f;

	if ( lighting_stage_draw ( report, stage, pixels ) )
		report.expect ( lighting_red ( pixels, 16, 9 ) == 255 && lighting_red ( pixels, 15, 22 ) == 255 && stock::abs ( static_cast < float > ( lighting_red ( pixels, 21, 9 ) ) - near ) < 2.0f && lighting_red ( pixels, 27, 16 ) == 0, "turned a quarter, its long side stands upright" );

}

void tests::lighting_sun_casts_shadows_of_one_length ( check& report ) {

	lighting_stage stage;
	stock::list < uint8_t > pixels;
	int32_t wrong = 0;

	stage.lamp.kind = graphics::flat_light_kind::SUN;
	stage.lamp.center [ 0 ] = -500.0f;
	stage.lamp.direction [ 0 ] = 0.6f;
	stage.lamp.direction [ 1 ] = 0.8f;
	stage.lamp.radius = 10.0f;
	stage.lamp.shadows = true;
	stage.ambient = 0.0f;
	lighting_box ( stage, 10.0f, 6.0f, 14.0f, 10.0f );

	for ( float& each : stage.lamp.color )
		each = 0.5f;

	if ( !lighting_stage_draw ( report, stage, pixels ) )
		return;

	for ( int32_t i = 0; i < LIGHTING_TESTS_SIZE * LIGHTING_TESTS_SIZE; i++ ) {

		float x = static_cast < float > ( i % LIGHTING_TESTS_SIZE ) + 0.5f;
		float y = static_cast < float > ( i / LIGHTING_TESTS_SIZE ) + 0.5f;
		bool inside = x > 10.0f && x < 14.0f && y > 6.0f && y < 10.0f;
		bool dark = !inside && lighting_blocked ( stage, x, y, x - 6.0f, y - 8.0f );

		if ( stock::abs ( lighting_red ( pixels, i % LIGHTING_TESTS_SIZE, i / LIGHTING_TESTS_SIZE ) - ( dark ? 0 : 128 ) ) > 2 )
			wrong++;

	}

	report.expect ( lighting_red ( pixels, 15, 13 ) == 0 && lighting_red ( pixels, 21, 21 ) > 120 && lighting_red ( pixels, 0, 31 ) > 120, "a sun lights the whole floor alike, and a box shades the floor behind it and no farther than its radius" );
	report.expect ( wrong == 0, stock::writer ( ).add ( "every pixel agrees with a ray walked back toward the sun, " ).number ( wrong ).add ( " do not" ).get ( ) );

	stage.lamp.radius = 0.0f;

	if ( !lighting_stage_draw ( report, stage, pixels ) )
		return;

	report.expect ( lighting_red ( pixels, 15, 13 ) > 120 && lighting_red ( pixels, 21, 21 ) > 120, "a sun whose shadows have no length still lights the floor, right behind the box too" );

}

void tests::lighting_outlines_show_each_kind ( check& report ) {

	world::world game;
	lathe::light_2d lamp;
	world::store_handle picture;
	stock::list < stock::vector3d > lines;
	float quarter = stock::pi_float * 0.5f;

	world::world_start ( game );

	world::entity one = drawing_entity ( game, 10.0, 20.0, 0.0 );

	report.expect ( !workshop::views_lamps_lines ( game, one, lines ) && lines.empty ( ), "an entity with no light has no outline" );
	stock::bytes_copy ( world::world_add ( game, one, game.types.rotation_2d ), &quarter, 4 );
	world::world_add ( game, one, game.types.light_2d );
	lamp.kind = lathe::LIGHT_2D_GLOBAL;
	report.expect ( !lighting_outline ( game, one, lamp, lines ), "nor has a global light, which has no place" );

	lamp.kind = lathe::LIGHT_2D_POINT;
	report.expect ( lighting_outline ( game, one, lamp, lines ) && lighting_spans ( lines, 6.0, 16.0, 14.0, 24.0 ) && lines.count ( ) == LAMPS_ROUND * 2, "a point light is a circle at its radius and nothing else" );

	lamp.kind = lathe::LIGHT_2D_SPOT;
	report.expect ( lighting_outline ( game, one, lamp, lines ) && lighting_spans ( lines, 8.0, 20.0, 12.0, 24.0 ), "a spot 60 degrees across, turned a quarter, is a cone upward and as wide as it reaches" );

	lamp.kind = lathe::LIGHT_2D_AREA;
	report.expect ( lighting_outline ( game, one, lamp, lines ) && lighting_spans ( lines, 5.75, 15.0, 14.25, 25.0 ), "an area light reaches its radius past every side of its box" );

	lamp.kind = lathe::LIGHT_2D_SUN;
	report.expect ( lighting_outline ( game, one, lamp, lines ) && lighting_spans ( lines, 9.1, 20.0, 10.9, 24.0 ), "a sun is arrows the way it shines, as long as its shadows" );

	world::store_text_set ( game.data, picture, "window.png" );
	stock::bytes_copy ( &lamp.picture, &picture, 8 );
	lamp.kind = lathe::LIGHT_2D_POINT;
	lighting_outline ( game, one, lamp, lines );

	int32_t corners = 0;

	for ( const stock::vector3d& point : lines )
		if ( stock::abs ( stock::abs ( point.x - 10.0 ) - 4.0 ) < 0.001 && stock::abs ( stock::abs ( point.y - 20.0 ) - 4.0 ) < 0.001 )
			corners++;

	report.expect ( corners >= 8, "a light with a picture shows the square the picture covers" );

}

bool tests::lighting_outline ( world::world& game, world::entity one, const lathe::light_2d& lamp, stock::list < stock::vector3d >& lines ) {

	stock::bytes_copy ( world::world_write ( game, one, game.types.light_2d ), &lamp, sizeof ( lamp ) );

	return workshop::views_lamps_lines ( game, one, lines ) && lines.count ( ) % 2 == 0;

}

bool tests::lighting_spans ( const stock::list < stock::vector3d >& lines, double low_x, double low_y, double high_x, double high_y ) {

	double seen [ 4 ] = { 1.0e30, 1.0e30, -1.0e30, -1.0e30 };

	for ( const stock::vector3d& point : lines ) {

		seen [ 0 ] = stock::min ( seen [ 0 ], point.x );
		seen [ 1 ] = stock::min ( seen [ 1 ], point.y );
		seen [ 2 ] = stock::max ( seen [ 2 ], point.x );
		seen [ 3 ] = stock::max ( seen [ 3 ], point.y );

	}

	return stock::abs ( seen [ 0 ] - low_x ) < 0.001 && stock::abs ( seen [ 1 ] - low_y ) < 0.001 && stock::abs ( seen [ 2 ] - high_x ) < 0.001 && stock::abs ( seen [ 3 ] - high_y ) < 0.001;

}

void tests::lighting_picture_shapes_the_light ( check& report ) {

	lighting_stage stage;
	stock::list < uint8_t > pixels;
	uint8_t shape [ 8 * 8 * 4 ] = { };

	for ( int32_t i = 0; i < 64; i++ ) {

		shape [ i * 4 ] = 255;
		shape [ i * 4 + 1 ] = 255;
		shape [ i * 4 + 2 ] = 255;
		shape [ i * 4 + 3 ] = i % 8 < 4 ? 255 : 0;

	}

	if ( !flats_folder ( report, stage.root ) )
		return;

	flats_picture ( stage.root, "half.png", 8, 8, shape );
	stage.ambient = 0.0f;
	stage.lamp.center [ 0 ] = 16.0f;
	stage.lamp.center [ 1 ] = 16.0f;
	stage.lamp.radius = 8.0f;
	stage.lamp.picture = "half.png";

	if ( lighting_stage_draw ( report, stage, pixels ) )
		report.expect ( lighting_red ( pixels, 9, 9 ) == 255 && lighting_red ( pixels, 12, 22 ) == 255 && lighting_red ( pixels, 19, 16 ) == 0 && lighting_red ( pixels, 6, 16 ) == 0, "a picture clear on its right lights its left half fully, corners and all, and nothing else" );

	stage.lamp.direction [ 0 ] = 0.0f;
	stage.lamp.direction [ 1 ] = 1.0f;

	if ( lighting_stage_draw ( report, stage, pixels ) )
		report.expect ( lighting_red ( pixels, 9, 9 ) == 255 && lighting_red ( pixels, 22, 12 ) == 255 && lighting_red ( pixels, 16, 19 ) == 0, "and turned a quarter down the screen, its left half is on top" );

	os::folder_remove_tree ( stage.root );

}

void tests::lighting_shadows_stop_at_casters ( check& report ) {

	lighting_stage stage;
	stock::list < uint8_t > pixels;
	stock::writer said;

	stage.lamp.center [ 0 ] = 8.0f;
	stage.lamp.center [ 1 ] = 16.0f;
	stage.lamp.radius = 60.0f;
	stage.lamp.shadows = true;
	lighting_box ( stage, 16.0f, 13.0f, 18.0f, 19.0f );

	if ( !lighting_stage_draw ( report, stage, pixels ) )
		return;

	said.add ( "a wall is lit on its own face, " ).number ( lighting_red ( pixels, 17, 16 ) ).add ( ", and leaves the ambient behind it, " ).number ( lighting_red ( pixels, 20, 16 ) ).add ( " and " ).number ( lighting_red ( pixels, 28, 9 ) );
	report.expect ( lighting_red ( pixels, 14, 16 ) > 200 && lighting_red ( pixels, 17, 16 ) > 200 && stock::abs ( lighting_red ( pixels, 20, 16 ) - 64 ) <= 1 && stock::abs ( lighting_red ( pixels, 28, 9 ) - 64 ) <= 1 && stock::abs ( lighting_red ( pixels, 28, 22 ) - 64 ) <= 1, said.get ( ) );
	report.expect ( lighting_red ( pixels, 28, 7 ) > 100 && lighting_red ( pixels, 28, 24 ) > 100, "and above and below the lines from the light past the wall's near corners the floor is lit" );

	stage.lamp.center [ 0 ] = 17.0f;

	if ( lighting_stage_draw ( report, stage, pixels ) )
		report.expect ( lighting_red ( pixels, 28, 16 ) > 150 && lighting_red ( pixels, 4, 16 ) > 150, "a light inside a caster is not shut in by it" );

}

void tests::lighting_shadows_match_rays_among_many_casters ( check& report ) {

	lighting_stage stage;
	stock::random_state dice = stock::random_seeded ( 20261221 );
	const float nudges [ 5 ] [ 2 ] = { { 0.0f, 0.0f }, { 0.05f, 0.0f }, { -0.05f, 0.0f }, { 0.0f, 0.05f }, { 0.0f, -0.05f } };

	stage.lamp.radius = 200.0f;
	stage.lamp.shadows = true;
	stage.ambient = 0.0f;

	for ( int32_t i = 0; i < LIGHTING_TESTS_BOXES; i++ ) {

		float x = stock::random_between ( dice, 0.0f, 31.0f );
		float y = stock::random_between ( dice, 0.0f, 31.0f );

		lighting_box ( stage, x, y, x + stock::random_between ( dice, 0.3f, 2.5f ), y + stock::random_between ( dice, 0.3f, 2.5f ) );

	}

	for ( int32_t place = 0; place < 4; place++ ) {

		stock::list < uint8_t > pixels;
		int32_t wrong = 0;
		int32_t dark = 0;
		int32_t sure = 0;

		stage.lamp.center [ 0 ] = stock::random_between ( dice, 2.0f, 30.0f );
		stage.lamp.center [ 1 ] = stock::random_between ( dice, 2.0f, 30.0f );

		if ( !lighting_stage_draw ( report, stage, pixels ) )
			return;

		for ( int32_t i = 0; i < LIGHTING_TESTS_SIZE * LIGHTING_TESTS_SIZE; i++ ) {

			float x = static_cast < float > ( i % LIGHTING_TESTS_SIZE ) + 0.5f;
			float y = static_cast < float > ( i / LIGHTING_TESTS_SIZE ) + 0.5f;
			int32_t blocked = 0;
			bool covered = false;

			for ( int32_t b = 0; b < LIGHTING_TESTS_BOXES && !covered; b++ ) {

				const float* box = stage.points.data ( ) + b * 8;

				covered = x > box [ 0 ] - 0.05f && x < box [ 4 ] + 0.05f && y > box [ 1 ] - 0.05f && y < box [ 5 ] + 0.05f;

			}

			for ( const float* nudge : nudges )
				blocked += lighting_blocked ( stage, x + nudge [ 0 ], y + nudge [ 1 ], stage.lamp.center [ 0 ], stage.lamp.center [ 1 ] );

			if ( covered || ( blocked != 0 && blocked != 5 ) )
				continue;

			sure++;
			dark += blocked == 5;
			wrong += ( lighting_red ( pixels, i % LIGHTING_TESTS_SIZE, i / LIGHTING_TESTS_SIZE ) < 20 ) != ( blocked == 5 );

		}

		report.expect ( wrong == 0 && dark > 50 && sure - dark > 50, stock::writer ( ).add ( "among 60 boxes the floor is lit where a ray reaches the light and dark where one is stopped: " ).number ( sure - dark ).add ( " lit, " ).number ( dark ).add ( " dark, " ).number ( wrong ).add ( " wrong" ).get ( ) );

	}

}

void tests::lighting_soft_shadows_widen_with_the_light ( check& report ) {

	lighting_stage hard;
	lighting_stage soft;
	lighting_stage bare;
	stock::list < uint8_t > hard_pixels;
	stock::list < uint8_t > soft_pixels;
	stock::list < uint8_t > bare_pixels;
	lighting_stage* stages [ 3 ] = { &hard, &soft, &bare };
	stock::list < uint8_t >* pictures [ 3 ] = { &hard_pixels, &soft_pixels, &bare_pixels };

	for ( int32_t i = 0; i < 3; i++ ) {

		stages [ i ]->lamp.center [ 0 ] = 8.0f;
		stages [ i ]->lamp.center [ 1 ] = 16.5f;
		stages [ i ]->lamp.radius = 100.0f;
		stages [ i ]->lamp.shadows = i < 2;
		stages [ i ]->ambient = 0.0f;
		lighting_box ( *stages [ i ], 16.0f, 16.5f, 16.5f, 60.0f );

		if ( i == 1 )
			stages [ i ]->lamp.soft = 4.0f;

		if ( !lighting_stage_draw ( report, *stages [ i ], *pictures [ i ] ) )
			return;

	}

	int32_t partial = 0;
	int32_t near = 0;
	bool falling = true;

	for ( int32_t y = 0; y < LIGHTING_TESTS_SIZE; y++ ) {

		int32_t open = lighting_red ( bare_pixels, 30, y );
		int32_t seen = lighting_red ( soft_pixels, 30, y );
		int32_t sharp = lighting_red ( hard_pixels, 30, y );

		partial += seen > 8 && seen < open - 8;
		near += lighting_red ( soft_pixels, 18, y ) > 8 && lighting_red ( soft_pixels, 18, y ) < lighting_red ( bare_pixels, 18, y ) - 8;
		falling = falling && ( y == 0 || seen <= lighting_red ( soft_pixels, 30, y - 1 ) + 8 ) && ( y == 16 || sharp < 3 || sharp > open - 3 );

	}

	float half = static_cast < float > ( lighting_red ( soft_pixels, 30, 16 ) ) / static_cast < float > ( lighting_red ( bare_pixels, 30, 16 ) );
	stock::writer said;

	said.add ( "on the line past a wall's corner half of a light 4 pixels in radius is seen, " ).real ( half );
	report.expect ( half > 0.44f && half < 0.56f, said.get ( ) );
	said = stock::writer ( );
	said.add ( "14 pixels behind the wall its shadow fades over " ).number ( partial ).add ( " pixels and 2 behind it over " ).number ( near ).add ( "; a light with no size has a sharp edge" );
	report.expect ( falling && partial >= 11 && partial <= 16 && near >= 1 && near <= 4, said.get ( ) );

}

void tests::lighting_casters_come_from_the_world ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	lighting_seen seen;
	lathe::view facts;
	lathe::light_2d lamp;
	lathe::tile_map_2d map;
	lathe::collider_2d ball;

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
	world::entity round = drawing_entity ( game, -3.0, 0.0, 0.0 );
	world::entity door = drawing_entity ( game, -5.0, 0.0, 0.0 );

	lamp.radius = 4.0f;
	stock::bytes_copy ( world::world_add ( game, light, game.types.light_2d ), &lamp, sizeof ( lathe::light_2d ) );
	map.width = 1;
	map.height = 2;
	map.solid = true;
	stock::bytes_copy ( world::world_add ( game, wall, game.types.tile_map_2d ), &map, sizeof ( lathe::tile_map_2d ) );
	play::tiling_set ( game, wall, 0, 0, 1 );
	play::tiling_set ( game, wall, 0, 1, 1 );
	ball.shape = 2;
	ball.radius = 0.5f;
	ball.height = 3.0f;
	stock::bytes_copy ( world::world_add ( game, round, game.types.collider_2d ), &ball, sizeof ( lathe::collider_2d ) );
	ball.sensor = true;
	stock::bytes_copy ( world::world_add ( game, door, game.types.collider_2d ), &ball, sizeof ( lathe::collider_2d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.lights.count ( ) == 1 && !seen.lights [ 0 ].shadows && seen.casters.empty ( ), "with no light that casts shadows no caster is gathered" );

	lamp.shadows = true;
	stock::bytes_copy ( world::world_write ( game, light, game.types.light_2d ), &lamp, sizeof ( lathe::light_2d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.lights.count ( ) == 1 && seen.lights [ 0 ].shadows && seen.casters.count ( ) == 2 && seen.casters [ 0 ] == 4, "with one, the solid tiles are one box and the capsule one outline, and the sensor casts nothing" ) )
		return;

	stock::polygon_box tiles = stock::polygon_bounds ( reinterpret_cast < const stock::vector2* > ( seen.points.data ( ) ), 4 );
	stock::polygon_box capsule = stock::polygon_bounds ( reinterpret_cast < const stock::vector2* > ( seen.points.data ( ) ) + 4, seen.casters [ 1 ] );

	report.expect ( drawing_near ( tiles.low_x, 120.0f ) && drawing_near ( tiles.high_x, 130.0f ) && drawing_near ( tiles.low_y, 40.0f ) && drawing_near ( tiles.high_y, 60.0f ), "two tiles two units to the right are the box they fill in view pixels" );
	report.expect ( stock::abs ( capsule.low_x - 65.0f ) < 0.2f && stock::abs ( capsule.high_x - 75.0f ) < 0.2f && stock::abs ( capsule.low_y - 35.0f ) < 0.2f && stock::abs ( capsule.high_y - 65.0f ) < 0.2f, "and a capsule 1 unit wide and 3 high reaches its sides and round ends" );

}

bool tests::lighting_faces_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const lighting_faces& scene = *static_cast < const lighting_faces* > ( given );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float center [ 2 ] = { 16.0f, 16.0f };
	const float size [ 2 ] = { 16.0f, 16.0f };
	const float whole [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float side = static_cast < float > ( LIGHTING_TESTS_SIZE );
	const float points [ 8 ] = { 0.0f, 0.0f, 2.0f, 0.0f, 2.0f, 2.0f, 0.0f, 2.0f };
	const int32_t corners = 4;
	graphics::flat_light lamp;
	graphics::flat_lighting lighting;

	paint.content_root = scene.root;
	graphics::canvas_rectangle ( paint, 0.0f, 0.0f, side, side, white );
	graphics::canvas_game_picture ( paint, stock::text ( "white.png" ), center, size, scene.angle, whole, white, scene.flip_x, false, true, scene.normals ? "faces.png" : nullptr );
	lamp.center [ 0 ] = 30.0f;
	lamp.center [ 1 ] = 16.0f;
	lamp.radius = 24.0f;
	lamp.height = scene.height;
	lamp.shadows = scene.shadowed;

	for ( float& each : lighting.ambient )
		each = 0.25f;

	lighting.lights = &lamp;
	lighting.light_count = 1;
	lighting.points = points;
	lighting.casters = &corners;
	lighting.caster_count = scene.shadowed ? 1 : 0;

	return graphics::canvas_lights ( paint, lighting, 0.0f, 0.0f, side, side );

}

bool tests::lighting_faces_draw_on ( check& report, gpu::device on, lighting_faces& scene, stock::list < uint8_t >& pixels ) {

	uint8_t white [ 4 * 4 * 4 ] = { };
	uint8_t faces [ 4 * 4 * 4 ] = { };

	for ( int32_t i = 0; i < 16; i++ ) {

		bool right = ( i % 4 ) >= 2;

		white [ i * 4 ] = 255;
		white [ i * 4 + 1 ] = 255;
		white [ i * 4 + 2 ] = 255;
		white [ i * 4 + 3 ] = 255;
		faces [ i * 4 ] = right ? 255 : 0;
		faces [ i * 4 + 1 ] = 128;
		faces [ i * 4 + 2 ] = 128;
		faces [ i * 4 + 3 ] = 255;

	}

	if ( !flats_folder ( report, scene.root ) )
		return false;

	flats_picture ( scene.root, "white.png", 4, 4, white );
	flats_picture ( scene.root, "faces.png", 4, 4, faces );

	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, LIGHTING_TESTS_SIZE, LIGHTING_TESTS_SIZE, nullptr, lighting_faces_fill, &scene, pixels, why );

	os::folder_remove_tree ( scene.root );

	return report.expect ( drawn && pixels.count ( ) == LIGHTING_TESTS_SIZE * LIGHTING_TESTS_SIZE * 4, why.empty ( ) ? "a sprite with normals is drawn under a light" : why.get ( ) );

}

bool tests::lighting_faces_draw ( check& report, lighting_faces& scene, stock::list < uint8_t >& pixels ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return false;

	bool drawn = lighting_faces_draw_on ( report, on, scene, pixels );

	gpu::device_close ( on );

	return drawn;

}

void tests::lighting_normals_turn_sprites_toward_lights ( check& report ) {

	lighting_faces plain;
	lighting_faces shaped;
	lighting_faces raised;
	lighting_faces shadowed;
	stock::list < uint8_t > flat_pixels;
	stock::list < uint8_t > shaped_pixels;
	stock::list < uint8_t > raised_pixels;
	stock::list < uint8_t > shadowed_pixels;

	plain.normals = false;
	raised.height = 12.0f;
	shadowed.shadowed = true;

	if ( !lighting_faces_draw ( report, plain, flat_pixels ) || !lighting_faces_draw ( report, shaped, shaped_pixels ) || !lighting_faces_draw ( report, raised, raised_pixels ) || !lighting_faces_draw ( report, shadowed, shadowed_pixels ) )
		return;

	stock::writer said;

	said.add ( "a light to the right of a sprite whose right half faces right and left half faces left lights the right half, " ).number ( lighting_red ( shaped_pixels, 20, 16 ) ).add ( ", and leaves the left half at the ambient, " ).number ( lighting_red ( shaped_pixels, 12, 16 ) ).add ( ", where the plain sprite is lit, " ).number ( lighting_red ( flat_pixels, 12, 16 ) );
	report.expect ( lighting_red ( shaped_pixels, 20, 16 ) > 200 && stock::abs ( lighting_red ( shaped_pixels, 12, 16 ) - 64 ) <= 3 && lighting_red ( flat_pixels, 12, 16 ) > 90 && stock::abs ( lighting_red ( shaped_pixels, 20, 16 ) - lighting_red ( flat_pixels, 20, 16 ) ) <= 4, said.get ( ) );
	report.expect ( lighting_red ( shaped_pixels, 26, 16 ) == lighting_red ( flat_pixels, 26, 16 ) && lighting_red ( shaped_pixels, 26, 16 ) > 200, "the floor around it, with no normals, is lit as before" );

	said = stock::writer ( );
	said.add ( "a light raised above the picture reaches the faces turned to it at a slant, " ).number ( lighting_red ( raised_pixels, 20, 16 ) ).add ( " against " ).number ( lighting_red ( shaped_pixels, 20, 16 ) ).add ( ", and still none turned away, " ).number ( lighting_red ( raised_pixels, 12, 16 ) );
	report.expect ( lighting_red ( raised_pixels, 20, 16 ) > 100 && lighting_red ( raised_pixels, 20, 16 ) + 20 < lighting_red ( shaped_pixels, 20, 16 ) && stock::abs ( lighting_red ( raised_pixels, 12, 16 ) - 64 ) <= 3, said.get ( ) );

	said = stock::writer ( );
	said.add ( "a light with shadows, drawn with a caster in the corner, turns by the normals the same way: " ).number ( lighting_red ( shadowed_pixels, 20, 16 ) ).add ( " and " ).number ( lighting_red ( shadowed_pixels, 12, 16 ) );
	report.expect ( lighting_red ( shadowed_pixels, 20, 16 ) == lighting_red ( shaped_pixels, 20, 16 ) && lighting_red ( shadowed_pixels, 12, 16 ) == lighting_red ( shaped_pixels, 12, 16 ), said.get ( ) );

}

void tests::lighting_normals_turn_and_flip_with_the_sprite ( check& report ) {

	lighting_faces turned;
	lighting_faces flipped;
	stock::list < uint8_t > turned_pixels;
	stock::list < uint8_t > flipped_pixels;

	turned.angle = stock::pi_float;
	flipped.flip_x = true;

	if ( !lighting_faces_draw ( report, turned, turned_pixels ) || !lighting_faces_draw ( report, flipped, flipped_pixels ) )
		return;

	stock::writer said;

	said.add ( "turned half round, the half that faced left now faces right and is lit, " ).number ( lighting_red ( turned_pixels, 20, 16 ) ).add ( ", the other dark, " ).number ( lighting_red ( turned_pixels, 12, 16 ) ).add ( "; mirrored the same, " ).number ( lighting_red ( flipped_pixels, 20, 16 ) ).add ( " and " ).number ( lighting_red ( flipped_pixels, 12, 16 ) );
	report.expect ( lighting_red ( turned_pixels, 20, 16 ) > 200 && stock::abs ( lighting_red ( turned_pixels, 12, 16 ) - 64 ) <= 3 && lighting_red ( flipped_pixels, 20, 16 ) > 200 && stock::abs ( lighting_red ( flipped_pixels, 12, 16 ) - 64 ) <= 3, said.get ( ) );

}

void tests::lighting_normals_and_height_come_from_the_world ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen drawn;
	lighting_seen seen;
	lathe::view facts;
	lathe::sprite_2d look;
	lathe::light_2d lamp;
	world::store_handle picture;
	world::store_handle normals;

	world::world_start ( game );
	output.given = &drawn;
	output.picture = drawing_picture_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity hero = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity light = drawing_entity ( game, 1.0, 0.0, 0.0 );

	world::store_text_set ( game.data, picture, "hero.png" );
	world::store_text_set ( game.data, normals, "hero_normal.png" );
	stock::bytes_copy ( &look.picture, &picture, 8 );
	stock::bytes_copy ( &look.normals, &normals, 8 );
	stock::bytes_copy ( world::world_add ( game, hero, game.types.sprite_2d ), &look, sizeof ( lathe::sprite_2d ) );
	lamp.height = 2.0f;
	stock::bytes_copy ( world::world_add ( game, light, game.types.light_2d ), &lamp, sizeof ( lathe::light_2d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( drawn.pictures.count ( ) == 1 && drawn.pictures [ 0 ].normals && stock::text ( drawn.pictures [ 0 ].normals ) == "hero_normal.png", "a sprite's normals picture goes with it to be drawn" );

	world::world_remove ( game, hero, game.types.sprite_2d );
	output.given = &seen;
	output.lights = lighting_record;
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	stock::writer said;

	said.add ( "and a light's height is in view pixels like its radius: " ).number ( seen.lights.count ( ) );

	if ( !seen.lights.empty ( ) )
		said.add ( " lights, " ).real ( seen.lights [ 0 ].height ).add ( " high, " ).real ( seen.lights [ 0 ].radius ).add ( " across" );

	report.expect ( seen.lights.count ( ) == 1 && drawing_near ( seen.lights [ 0 ].height, 20.0f ) && drawing_near ( seen.lights [ 0 ].radius, 40.0f ), said.get ( ) );

	lathe::light_2d fresh;
	lathe::sprite_2d bare;

	report.expect ( fresh.height == 1.0f && bare.normals.slot == 0 && bare.normals.generation == 0, "a light stands 1 unit above the picture and a sprite has no normals unless asked" );

}

void tests::lighting_tests ( suite& into ) {

	into.add ( "lighting_falloff_fades_smoothly", lighting_falloff_fades_smoothly );
	into.add ( "lighting_lights_come_from_the_world", lighting_lights_come_from_the_world );
	into.add ( "lighting_every_kind_comes_from_the_world", lighting_every_kind_comes_from_the_world );
	into.add ( "lighting_layer_multiplies_the_picture", lighting_layer_multiplies_the_picture );
	into.add ( "lighting_brightens_up_to_twice", lighting_brightens_up_to_twice );
	into.add ( "lighting_spot_shines_in_its_cone", lighting_spot_shines_in_its_cone );
	into.add ( "lighting_area_shines_from_its_whole_box", lighting_area_shines_from_its_whole_box );
	into.add ( "lighting_sun_casts_shadows_of_one_length", lighting_sun_casts_shadows_of_one_length );
	into.add ( "lighting_outlines_show_each_kind", lighting_outlines_show_each_kind );
	into.add ( "lighting_picture_shapes_the_light", lighting_picture_shapes_the_light );
	into.add ( "lighting_shadows_stop_at_casters", lighting_shadows_stop_at_casters );
	into.add ( "lighting_shadows_match_rays_among_many_casters", lighting_shadows_match_rays_among_many_casters );
	into.add ( "lighting_soft_shadows_widen_with_the_light", lighting_soft_shadows_widen_with_the_light );
	into.add ( "lighting_casters_come_from_the_world", lighting_casters_come_from_the_world );
	into.add ( "lighting_normals_turn_sprites_toward_lights", lighting_normals_turn_sprites_toward_lights );
	into.add ( "lighting_normals_turn_and_flip_with_the_sprite", lighting_normals_turn_and_flip_with_the_sprite );
	into.add ( "lighting_normals_and_height_come_from_the_world", lighting_normals_and_height_come_from_the_world );

}
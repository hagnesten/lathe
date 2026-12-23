#include "tests/flooding_tests/flooding_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "code/reflect/model/model.h"
#include "graphics/offscreen/offscreen.h"
#include "play/drawing/drawing.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

graphics::flat_glow tests::flooding_disc ( float x, float y, float across, float shine ) {

	graphics::flat_glow made;

	made.round = true;
	made.center [ 0 ] = x;
	made.center [ 1 ] = y;
	made.size [ 0 ] = across;
	made.size [ 1 ] = across;

	for ( float& each : made.shine )
		each = shine;

	return made;

}

graphics::flat_glow tests::flooding_box ( float x, float y, float width, float height ) {

	graphics::flat_glow made;

	made.center [ 0 ] = x;
	made.center [ 1 ] = y;
	made.size [ 0 ] = width;
	made.size [ 1 ] = height;

	return made;

}

bool tests::flooding_stage_fill ( graphics::canvas& paint, gpu::commands, void* given ) {

	const flooding_stage& stage = *static_cast < const flooding_stage* > ( given );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float side = static_cast < float > ( FLOODING_TESTS_SIZE );
	graphics::flat_lighting lighting;

	graphics::canvas_rectangle ( paint, 0.0f, 0.0f, side, side, white );

	for ( float& each : lighting.ambient )
		each = stage.ambient;

	lighting.lights = stage.lights.data ( );
	lighting.light_count = stage.lights.count ( );
	lighting.glows = stage.glows.data ( );
	lighting.glow_count = stage.glows.count ( );
	lighting.flood = stage.flood;
	lighting.points = stage.points.data ( );
	lighting.casters = stage.casters.data ( );
	lighting.caster_count = stage.casters.count ( );

	return graphics::canvas_lights ( paint, lighting, 0.0f, 0.0f, side, side );

}

bool tests::flooding_stage_draw ( check& report, flooding_stage& stage, stock::list < uint8_t >& pixels ) {

	gpu::device on = reference_device_open ( report );
	stock::text why;

	if ( !gpu::device_valid ( on ) )
		return false;

	bool drawn = graphics::offscreen_draw ( on, FLOODING_TESTS_SIZE, FLOODING_TESTS_SIZE, nullptr, flooding_stage_fill, &stage, pixels, why );

	gpu::device_close ( on );

	return report.expect ( drawn && pixels.count ( ) == FLOODING_TESTS_SIZE * FLOODING_TESTS_SIZE * 4, why.empty ( ) ? "a flooded floor is drawn" : why.get ( ) );

}

int32_t tests::flooding_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t channel ) {

	return static_cast < int32_t > ( pixels [ ( y * FLOODING_TESTS_SIZE + x ) * 4 + channel ] );

}

void tests::flooding_shape_skip ( void*, const lathe::shape& ) {

}

void tests::flooding_record ( void* given, const graphics::flat_lighting& lighting, float, float ) {

	flooding_seen& seen = *static_cast < flooding_seen* > ( given );

	seen.layers++;
	seen.casters = lighting.caster_count;
	seen.flood = lighting.flood;
	seen.glows.clear ( );
	seen.glows.add ( lighting.glows, lighting.glow_count );

}

void tests::flooding_disc_lights_by_the_angle_it_fills ( check& report ) {

	flooding_stage stage;
	stock::list < uint8_t > pixels;

	stage.flood.strength = 1.0f;
	stage.flood.pixels = 1;
	stage.glows.push ( flooding_disc ( 32.0f, 32.0f, 16.0f, 1.0f ) );

	if ( !flooding_stage_draw ( report, stage, pixels ) )
		return;

	const int32_t away [ 3 ] = { 12, 16, 24 };
	const int32_t wanted [ 3 ] = { 56, 41, 27 };

	for ( int32_t i = 0; i < 3; i++ ) {

		const int32_t seen [ 4 ] = { flooding_at ( pixels, 32 + away [ i ], 32, 0 ), flooding_at ( pixels, 31 - away [ i ], 32, 0 ), flooding_at ( pixels, 32, 32 + away [ i ], 0 ), flooding_at ( pixels, 32, 31 - away [ i ], 0 ) };
		stock::writer said;
		bool near = true;

		said.number ( away [ i ] ).add ( " and a half pixels from the middle of a disc 8 in radius the light is the share of the circle the disc fills, " ).number ( wanted [ i ] ).add ( " of 255:" );

		for ( int32_t each : seen ) {

			near = near && stock::abs ( each - wanted [ i ] ) <= 8;
			said.letter ( ' ' ).number ( each );

		}

		report.expect ( near, said.get ( ) );

	}

}

void tests::flooding_walls_stop_the_light ( check& report ) {

	flooding_stage stage;
	stock::list < uint8_t > open;
	stock::list < uint8_t > shut;
	const float wall [ 8 ] = { 28.0f, 0.0f, 36.0f, 0.0f, 36.0f, 64.0f, 28.0f, 64.0f };

	stage.flood.strength = 1.0f;
	stage.flood.pixels = 1;
	stage.glows.push ( flooding_disc ( 14.0f, 32.0f, 12.0f, 1.0f ) );

	if ( !flooding_stage_draw ( report, stage, open ) )
		return;

	stage.points.add ( wall, 8 );
	stage.casters.push ( 4 );

	if ( !flooding_stage_draw ( report, stage, shut ) )
		return;

	stock::writer said;

	said.add ( "a wall across the view leaves the far side dark, " ).number ( flooding_at ( open, 44, 32, 0 ) ).add ( " before and " ).number ( flooding_at ( shut, 44, 32, 0 ) ).add ( " after, and the near side lit, " ).number ( flooding_at ( shut, 24, 32, 0 ) );
	report.expect ( flooding_at ( open, 44, 32, 0 ) > 10 && flooding_at ( shut, 44, 32, 0 ) == 0 && flooding_at ( shut, 24, 32, 0 ) >= flooding_at ( open, 24, 32, 0 ), said.get ( ) );

	stage.flood.depth = 3.0f;

	if ( !flooding_stage_draw ( report, stage, shut ) )
		return;

	stock::writer deep;

	deep.add ( "light reaches 3 pixels into the wall and fades: " ).number ( flooding_at ( shut, 28, 32, 0 ) ).letter ( ' ' ).number ( flooding_at ( shut, 29, 32, 0 ) ).letter ( ' ' ).number ( flooding_at ( shut, 31, 32, 0 ) );
	report.expect ( flooding_at ( shut, 28, 32, 0 ) > flooding_at ( shut, 29, 32, 0 ) && flooding_at ( shut, 29, 32, 0 ) > 0 && flooding_at ( shut, 31, 32, 0 ) == 0, deep.get ( ) );

}

void tests::flooding_colored_walls_tint_the_light_they_pass_on ( check& report ) {

	flooding_stage stage;
	stock::list < uint8_t > once;
	stock::list < uint8_t > twice;
	graphics::flat_glow wall = flooding_box ( 50.0f, 32.0f, 8.0f, 48.0f );

	wall.tint [ 1 ] = 0.0f;
	wall.tint [ 2 ] = 0.0f;
	wall.bounce = 1.0f;
	stage.flood.strength = 1.0f;
	stage.flood.pixels = 1;
	stage.glows.push ( flooding_disc ( 20.0f, 32.0f, 16.0f, 1.0f ) );
	stage.glows.push ( wall );

	if ( !flooding_stage_draw ( report, stage, once ) )
		return;

	stage.flood.bounces = 2;

	if ( !flooding_stage_draw ( report, stage, twice ) )
		return;

	stock::writer said;

	said.add ( "white light of a glowing disc comes back red from a red wall on the second bounce, " ).number ( flooding_at ( twice, 43, 32, 0 ) ).add ( " red to " ).number ( flooding_at ( twice, 43, 32, 1 ) ).add ( " green, and not on the first, " ).number ( flooding_at ( once, 43, 32, 0 ) ).add ( " to " ).number ( flooding_at ( once, 43, 32, 1 ) );
	report.expect ( flooding_at ( once, 43, 32, 0 ) == flooding_at ( once, 43, 32, 1 ) && flooding_at ( twice, 43, 32, 1 ) == flooding_at ( once, 43, 32, 1 ) && flooding_at ( twice, 43, 32, 0 ) > flooding_at ( twice, 43, 32, 1 ) + 5, said.get ( ) );

	graphics::flat_light lamp;

	lamp.center [ 0 ] = 30.0f;
	lamp.center [ 1 ] = 32.0f;
	lamp.radius = 30.0f;
	stage.flood.bounces = 1;
	stage.lights.push ( lamp );
	stage.glows.remove ( 0 );

	if ( !flooding_stage_draw ( report, stage, once ) )
		return;

	stock::writer lit;

	lit.add ( "and a lamp's light comes back from it on the first, " ).number ( flooding_at ( once, 43, 32, 0 ) ).add ( " red to " ).number ( flooding_at ( once, 43, 32, 1 ) ).add ( " green" );
	report.expect ( flooding_at ( once, 43, 32, 0 ) > flooding_at ( once, 43, 32, 1 ) + 5, lit.get ( ) );

}

void tests::flooding_sky_shines_in_from_the_edges ( check& report ) {

	flooding_stage stage;
	stock::list < uint8_t > pixels;
	const float roof [ 8 ] = { 8.0f, 28.0f, 56.0f, 28.0f, 56.0f, 36.0f, 8.0f, 36.0f };

	stage.flood.strength = 1.0f;
	stage.flood.pixels = 1;

	for ( float& each : stage.flood.sky )
		each = 0.4f;

	if ( !flooding_stage_draw ( report, stage, pixels ) )
		return;

	stock::writer said;

	said.add ( "an open floor is lit evenly by the sky, 102 of 255: " ).number ( flooding_at ( pixels, 32, 32, 0 ) ).add ( " and " ).number ( flooding_at ( pixels, 2, 2, 0 ) );
	report.expect ( stock::abs ( flooding_at ( pixels, 32, 32, 0 ) - 102 ) <= 1 && stock::abs ( flooding_at ( pixels, 2, 2, 0 ) - 102 ) <= 1, said.get ( ) );
	stage.points.add ( roof, 8 );
	stage.casters.push ( 4 );

	if ( !flooding_stage_draw ( report, stage, pixels ) )
		return;

	stock::writer hidden;

	hidden.add ( "right against the middle of a long wall half the sky is hidden, " ).number ( flooding_at ( pixels, 32, 37, 0 ) );
	report.expect ( stock::abs ( flooding_at ( pixels, 32, 37, 0 ) - 53 ) <= 6, hidden.get ( ) );

}

void tests::flooding_glows_show_at_full_color_in_the_dark ( check& report ) {

	flooding_stage stage;
	stock::list < uint8_t > pixels;

	stage.glows.push ( flooding_box ( 32.0f, 32.0f, 16.0f, 16.0f ) );
	stage.glows [ 0 ].shine [ 0 ] = 1.0f;
	stage.glows [ 0 ].shine [ 1 ] = 0.5f;
	stage.glows.push ( flooding_box ( 36.0f, 32.0f, 8.0f, 8.0f ) );

	if ( !flooding_stage_draw ( report, stage, pixels ) )
		return;

	stock::writer said;

	said.add ( "with no flood light a glowing box is lit by its own color, " ).number ( flooding_at ( pixels, 28, 32, 0 ) ).letter ( ' ' ).number ( flooding_at ( pixels, 28, 32, 1 ) ).letter ( ' ' ).number ( flooding_at ( pixels, 28, 32, 2 ) ).add ( ", lights nothing beside it, " ).number ( flooding_at ( pixels, 44, 32, 0 ) ).add ( ", and is hidden where one that does not glow stands before it, " ).number ( flooding_at ( pixels, 36, 32, 0 ) );
	report.expect ( flooding_at ( pixels, 28, 32, 0 ) == 255 && stock::abs ( flooding_at ( pixels, 28, 32, 1 ) - 128 ) <= 1 && flooding_at ( pixels, 28, 32, 2 ) == 0 && flooding_at ( pixels, 44, 32, 0 ) == 0 && flooding_at ( pixels, 36, 32, 0 ) == 0, said.get ( ) );

}

void tests::flooding_glows_and_flood_come_from_the_world ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	flooding_seen seen;
	lathe::view facts;
	lathe::shape_2d ball;
	lathe::sprite_2d look;
	lathe::glow_2d glow;
	lathe::flood_2d flood;
	world::store_handle picture;

	world::world_start ( game );
	output.given = &seen;
	output.shape = flooding_shape_skip;
	output.lights = flooding_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( facts ) );

	world::entity near = drawing_entity ( game, 1.0, 2.0, 1.0 );
	world::entity far = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity plain = drawing_entity ( game, 3.0, 0.0, 0.0 );

	ball.kind = lathe::SHAPE_2D_CIRCLE;
	ball.color = { 0.5f, 1.0f, 1.0f, 1.0f };
	glow.color = { 1.0f, 0.5f, 0.0f, 1.0f };
	glow.intensity = 3.0f;
	glow.bounce = 0.25f;
	world::store_text_set ( game.data, picture, "lava.png" );
	stock::bytes_copy ( &look.picture, &picture, 8 );
	stock::bytes_copy ( world::world_add ( game, near, game.types.shape_2d ), &ball, sizeof ( ball ) );
	stock::bytes_copy ( world::world_add ( game, near, game.types.glow_2d ), &glow, sizeof ( glow ) );
	stock::bytes_copy ( world::world_add ( game, far, game.types.sprite_2d ), &look, sizeof ( look ) );
	world::world_add ( game, far, game.types.glow_2d );
	stock::bytes_copy ( world::world_add ( game, plain, game.types.shape_2d ), &ball, sizeof ( ball ) );
	world::world_add ( game, plain, game.types.collider_2d );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.layers == 0, "a glow alone lights nothing, so an unlit game stays as it was" );

	flood.strength = 0.5f;
	flood.sky = { 0.1f, 0.2f, 0.3f, 1.0f };
	flood.bounces = 9;
	stock::bytes_copy ( world::world_add ( game, plain, game.types.flood_2d ), &flood, sizeof ( flood ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.layers == 1 && seen.flood.strength == 0.5f && seen.flood.sky [ 2 ] == 0.3f && drawing_near ( seen.flood.depth, 4.0f ) && seen.flood.pixels == 2 && seen.flood.bounces == 2, "a flood_2d lights the view: 0.4 units deep is 4 pixels at 10 a unit, and light bounces twice at most" );
	report.same ( seen.casters, 1, "colliders stop its light with no light that casts shadows" );

	if ( !report.expect ( seen.glows.count ( ) == 2, "only what has a glow_2d glows" ) )
		return;

	const graphics::flat_glow& back = seen.glows [ 0 ];
	const graphics::flat_glow& front = seen.glows [ 1 ];

	report.expect ( back.picture && stock::text ( back.picture ) == "lava.png" && !back.round && !front.picture && front.round, "they come in the order they are drawn, the deepest first, a sprite by its picture and a circle as a disc" );
	report.expect ( drawing_near ( front.center [ 0 ], 110.0f ) && drawing_near ( front.center [ 1 ], 30.0f ) && drawing_near ( front.size [ 0 ], 10.0f ), "where they are drawn, in view pixels" );
	report.expect ( drawing_near ( front.shine [ 0 ], 3.0f ) && drawing_near ( front.shine [ 1 ], 1.5f ) && front.shine [ 2 ] == 0.0f && front.tint [ 0 ] == 0.5f && front.bounce == 0.25f && back.shine [ 2 ] == 1.0f, "with the glow's color times its intensity, their own color and how much they pass on" );

}

void tests::flooding_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::glow_2d glow;
	lathe::flood_2d flood;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const char* names [ 2 ] = { "lathe::glow_2d", "lathe::flood_2d" };
	const int32_t kinds [ 2 ] = { game.types.glow_2d, game.types.flood_2d };
	const void* defaults [ 2 ] = { &glow, &flood };
	const int32_t sizes [ 2 ] = { static_cast < int32_t > ( sizeof ( glow ) ), static_cast < int32_t > ( sizeof ( flood ) ) };

	for ( int32_t t = 0; t < 2; t++ ) {

		const world::type_record* record = world::types_at ( game.types, kinds [ t ] );
		int32_t found = code::model_find_type ( mirror, stock::text ( names [ t ] ), stock::text ( ) );
		bool same = record && record->size == sizes [ t ] && stock::bytes_equal ( record->defaults.data ( ), defaults [ t ], sizes [ t ] ) && found >= 0 && mirror.types [ found ].fields.count ( ) == record->fields.count ( );

		for ( int32_t f = 0; same && f < record->fields.count ( ); f++ )
			same = mirror.types [ found ].fields [ f ].name == record->fields [ f ].name;

		report.expect ( same, stock::writer ( ).add ( names [ t ] ).add ( " has the same size, defaults and fields in the engine, the SDK and the generator" ).get ( ) );

	}

}

void tests::flooding_tests ( suite& into ) {

	into.add ( "flooding_disc_lights_by_the_angle_it_fills", flooding_disc_lights_by_the_angle_it_fills );
	into.add ( "flooding_walls_stop_the_light", flooding_walls_stop_the_light );
	into.add ( "flooding_colored_walls_tint_the_light_they_pass_on", flooding_colored_walls_tint_the_light_they_pass_on );
	into.add ( "flooding_sky_shines_in_from_the_edges", flooding_sky_shines_in_from_the_edges );
	into.add ( "flooding_glows_show_at_full_color_in_the_dark", flooding_glows_show_at_full_color_in_the_dark );
	into.add ( "flooding_glows_and_flood_come_from_the_world", flooding_glows_and_flood_come_from_the_world );
	into.add ( "flooding_types_match_the_sdk", flooding_types_match_the_sdk );

}
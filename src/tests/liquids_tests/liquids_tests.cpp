#include "tests/liquids_tests/liquids_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/solids/solids.h"
#include "world/cells/cells.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

graphics::mesh_item tests::liquids_box ( const char* material, float fill, float lean ) {

	graphics::mesh_item made = materials_pane ( material, 1.5f, 0.0f );

	made.model [ 10 ] = 1.5f;
	made.liquid = true;
	made.fill = fill;
	made.lean [ 0 ] = lean;
	made.top [ 2 ] = 1.0f;
	made.top [ 3 ] = 1.0f;

	return made;

}

const uint8_t* tests::liquids_pixel ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	return pixels.data ( ) + ( y * MATERIALS_TEST_SIZE + x ) * 4;

}

int32_t tests::liquids_level ( const stock::list < uint8_t >& pixels, int32_t x ) {

	int32_t y = 0;

	while ( y < MATERIALS_TEST_SIZE && liquids_pixel ( pixels, x, y ) [ 0 ] < 128 )
		y++;

	return y;

}

void tests::liquids_run ( const lathe::liquid_3d& of, world::placed_transform& placed, float push, float step, int32_t ticks, play::slosh_state& state ) {

	float speed = state.speed.x;

	for ( int32_t t = 0; t < ticks; t++ ) {

		speed += push * step;
		placed.position.x += static_cast < double > ( speed * step );
		play::sloshing_step ( of, placed, step, state );

	}

}

uint32_t tests::liquids_edits ( const world::world& in ) {

	uint32_t edits = 0;

	for ( const world::table& rows : in.tables ) {

		int32_t column = world::table_column_of ( rows, in.types.liquid_3d );

		for ( const world::table_chunk& chunk : rows.chunks )
			edits += column == TABLE_NO_COLUMN ? 0 : chunk.edits [ column ];

	}

	return edits;

}

void tests::liquids_lean_against_a_push ( check& report ) {

	lathe::liquid_3d liquid;
	world::placed_transform placed;
	play::slosh_state state;
	stock::writer said;

	state.up.y = 1.0f;
	liquid.damping = 0.5f;
	liquids_run ( liquid, placed, 2.0f, 1.0f / 60.0f, 240, state );
	said.add ( "pushed along x at 2 m/s2 it comes to lean by 2 / 9.81 = 0.204: " ).fixed ( state.lean.x, 3 ).add ( ", " ).fixed ( state.lean.y, 3 );
	report.expect ( stock::abs ( state.lean.x - 0.2039f ) < 0.002f && stock::abs ( state.lean.y ) < 0.0001f, said.get ( ) );

	liquids_run ( liquid, placed, 0.0f, 1.0f / 60.0f, 300, state );
	report.expect ( stock::abs ( state.lean.x ) < 0.002f, "at a steady speed it is level again" );

	placed.position.x += 40.0;
	play::sloshing_step ( liquid, placed, 1.0f / 60.0f, state );
	report.expect ( stock::length ( state.lean ) < 0.002f && state.speed.x == 0.0f, "being put 40 m away does not throw it about" );

	placed.rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, -stock::pi_float / 6.0f );
	play::sloshing_step ( liquid, placed, 1.0f / 60.0f, state );
	report.expect ( state.lean.x > 0.1f && state.lean.x < 0.3f, "tipping the glass takes the liquid a part of the way along" );

	liquid.sway = 0.0f;
	state = play::slosh_state ( );
	state.up.y = 1.0f;
	placed = world::placed_transform ( );
	liquids_run ( liquid, placed, 20.0f, 1.0f / 60.0f, 30, state );
	report.expect ( stock::length ( state.lean ) == 0.0f, "without sway it stays level" );

}

void tests::liquids_swing_the_same_at_every_rate ( check& report ) {

	const int32_t rates [ 4 ] = { 20, 64, 128, 1000 };
	lathe::liquid_3d liquid;
	stock::writer said;
	bool near = true;

	said.add ( "let go at a lean of 0.2, swinging 2 times a second with a damping of 0.15, a quarter of a second later it leans -0.124 the other way at 20, 64, 128 and 1000 ticks a second:" );

	for ( int32_t rate : rates ) {

		world::placed_transform placed;
		play::slosh_state state;
		float step = 1.0f / static_cast < float > ( rate );

		state.up.y = 1.0f;
		state.lean.x = 0.2f;

		for ( int32_t t = 0; t < rate / 4; t++ )
			play::sloshing_step ( liquid, placed, step, state );

		said.add ( " " ).fixed ( state.lean.x, 4 );
		near = near && stock::abs ( state.lean.x + 0.1243f ) < 0.002f;

	}

	report.expect ( near, said.get ( ) );

}

void tests::liquids_reach_their_level ( check& report ) {

	const float fills [ 4 ] = { 0.0f, 0.25f, 0.75f, 1.0f };
	const char* square = "v -0.5 0 0\nv 0.5 0 0\nv 0.5 1 0\nv -0.5 1 0\nvn 0 0 1\nf 1//1 2//1 3//1 4//1\n";
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "red.material", "lathe material 1\ncolor 1 0 0 1\n" ) && materials_write ( one, "card.obj", square );

	one.items.push ( liquids_box ( "red.material", 0.0f, 0.0f ) );

	for ( int32_t i = 0; written && i < 4; i++ ) {

		stock::writer said;
		float level = ( fills [ i ] * 2.0f - 1.0f ) * 0.75f * 3.0f / 2.25f;
		int32_t wanted = i == 0 ? MATERIALS_TEST_SIZE : static_cast < int32_t > ( 32.0f - level * 32.0f + 0.5f );

		one.items [ 0 ].fill = fills [ i ];

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		said.add ( "a box filled to " ).fixed ( fills [ i ], 2 ).add ( " shows its liquid from row " ).number ( wanted ).add ( ": " ).number ( liquids_level ( pixels, 32 ) );
		report.expect ( stock::abs ( liquids_level ( pixels, 32 ) - wanted ) <= 1, said.get ( ) );

	}

	one.items [ 0 ].fill = 0.5f;
	one.items [ 0 ].lean [ 0 ] = 0.5f;

	if ( written && materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;
		int32_t left = liquids_level ( pixels, 16 );
		int32_t right = liquids_level ( pixels, 48 );

		said.add ( "leaning along x by 0.5 the surface drops 8 rows to the right and 8 rows rise to the left of the middle: " ).number ( left ).add ( ", " ).number ( right );
		report.expect ( stock::abs ( left - 24 ) <= 1 && stock::abs ( right - 40 ) <= 1, said.get ( ) );

	}

	one.items [ 0 ].lean [ 0 ] = 0.0f;
	one.eye = { 0.0f, 3.0f, 3.0f };

	if ( written && materials_draw ( report, on, one, pixels ) ) {

		const uint8_t* top = liquids_pixel ( pixels, 32, 32 );
		const uint8_t* side = liquids_pixel ( pixels, 32, 46 );

		report.expect ( top [ 0 ] == 0 && top [ 2 ] == 255 && side [ 0 ] == 255 && side [ 2 ] == 0, "from above its surface has the color of its top, and its side its own" );

	}

	one.eye = { 0.0f, 0.0f, 3.0f };
	one.items [ 0 ].file = stock::name ( "card.obj" );
	one.items [ 0 ].model [ 13 ] = -0.75f;
	one.items [ 0 ].fill = 0.25f;

	if ( written && materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;

		said.add ( "a model that stands on its origin fills from its own foot, to row 44: " ).number ( liquids_level ( pixels, 32 ) );
		report.expect ( stock::abs ( liquids_level ( pixels, 32 ) - 44 ) <= 1, said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::liquids_show_one_layer_when_seen_through ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "juice.material", "lathe material 1\ncolor 1 0 0 0.5\nblend see_through\n" ) && materials_write ( one, "white.material", "lathe material 1\n" );

	one.eye = { 0.0f, 3.0f, 3.0f };
	one.items.push ( materials_pane ( "white.material", 20.0f, -4.0f ) );
	one.items.push ( liquids_box ( "juice.material", 0.5f, 0.0f ) );

	for ( int32_t mirrored = 0; written && mirrored < 2; mirrored++ ) {

		stock::writer said;

		one.items [ 1 ].model [ 0 ] = mirrored ? -1.5f : 1.5f;

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		const uint8_t* top = liquids_pixel ( pixels, 32, 32 );
		const uint8_t* side = liquids_pixel ( pixels, 32, 46 );

		said.add ( mirrored ? "mirrored, " : "" ).add ( "half of the white behind shows through its side and through its surface, once: " );
		said.number ( side [ 0 ] ).add ( " " ).number ( side [ 1 ] ).add ( " " ).number ( side [ 2 ] ).add ( ", " ).number ( top [ 0 ] ).add ( " " ).number ( top [ 1 ] ).add ( " " ).number ( top [ 2 ] );
		report.expect ( side [ 0 ] == 255 && stock::abs ( side [ 1 ] - 188 ) <= 1 && stock::abs ( side [ 2 ] - 188 ) <= 1 && stock::abs ( top [ 0 ] - 188 ) <= 1 && stock::abs ( top [ 1 ] - 188 ) <= 1 && top [ 2 ] == 255, said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::liquids_cast_a_shadow_up_to_their_level ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "white.material", "lathe material 1\nrough 1\n" );

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun_shadows = true;
	one.light.sun [ 0 ] = 0.70710678f;
	one.light.sun [ 1 ] = 0.0f;
	one.light.sun [ 2 ] = -0.70710678f;
	one.items.push ( materials_pane ( "white.material", 6.0f, -1.0f ) );
	one.items.push ( liquids_box ( "white.material", 0.5f, 0.0f ) );
	one.items [ 1 ].model [ 0 ] = 0.4f;
	one.items [ 1 ].model [ 10 ] = 0.1f;
	one.items [ 1 ].model [ 12 ] = -0.4f;

	if ( written && materials_draw ( report, on, one, pixels, 2 ) ) {

		int32_t above = liquids_pixel ( pixels, 47, 24 ) [ 0 ];
		int32_t below = liquids_pixel ( pixels, 47, 40 ) [ 0 ];

		report.expect ( above > 180 && below < 10, stock::writer ( ).add ( "a half full box shades the wall behind it to half its height: " ).number ( above ).add ( " above, " ).number ( below ).add ( " below" ).take ( ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::liquids_are_drawn_from_the_world ( check& report ) {

	world::world game;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	graphics::solid_batch kept;
	stock::list < graphics::mesh_item > items;
	lathe::liquid_3d liquid;

	world::world_start ( game );
	materials_kept ( game, "", 0.0f, white );

	world::entity one = materials_kept ( game, "wine.material", 1.0f, white );

	liquid.fill = 0.7f;
	liquid.top = { 1.0f, 0.0f, 0.0f, 0.5f };
	world::cells_put ( game, one, game.types.liquid_3d, liquid );
	play::sloshing_tick ( game, 1.0f / 64.0f );

	lathe::vector3d place;

	world::cells_read ( game, one, game.types.position, place );
	place.x += 0.01;
	world::cells_write ( game, one, game.types.position, place );
	play::sloshing_tick ( game, 1.0f / 64.0f );
	play::solids_gather ( game, kept );
	play::sloshing_gather ( game, { }, LATHE_LAYERS_ALL, items );

	if ( report.expect ( graphics::batches_count ( kept ) == 1 && items.count ( ) == 1, "a mesh that holds liquid is drawn once, apart from the kept solids" ) )
		report.expect ( items [ 0 ].liquid && items [ 0 ].fill == 0.7f && items [ 0 ].lean [ 0 ] > 0.02f && items [ 0 ].lean [ 1 ] == 0.0f && items [ 0 ].top [ 3 ] == 0.5f && items [ 0 ].material == stock::name ( "wine.material" ), "with its level, its lean after a push, its top and its material" );

	for ( int32_t t = 0; t < 64 * 20; t++ )
		play::sloshing_tick ( game, 1.0f / 64.0f );

	uint32_t edits = liquids_edits ( game );

	play::sloshing_tick ( game, 1.0f / 64.0f );
	items.clear ( );
	play::sloshing_gather ( game, { }, LATHE_LAYERS_ALL, items );
	report.expect ( items [ 0 ].lean [ 0 ] == 0.0f && liquids_edits ( game ) == edits, "left alone it comes to rest, and is written no more" );

}

void tests::liquids_match_on_the_graphics_card ( check& report ) {

	materials_case one;
	gpu_session session;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;

	if ( !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "wall.material", "lathe material 1\ncolor 0.8 0.7 0.6 1\nrough 0.8\n" ) && materials_write ( one, "wine.material", "lathe material 1\ncolor 0.5 0.05 0.1 1\nrough 0.1\nglass 0.7\n" ) && materials_write ( one, "milk.material", "lathe material 1\nrough 0.3\ncode \"foam.shade\"\n" ) && materials_write ( one, "foam.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = lerp ( float3 ( 1.0, 0.9, 0.7 ), made.color.rgb, smoothstep ( 0.05, 0.1, at.below ) );\n\treturn made;\n}\n" );

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun_shadows = true;
	one.light.sun [ 0 ] = 0.4f;
	one.light.sun [ 1 ] = -0.7f;
	one.light.sun [ 2 ] = -0.59f;
	one.eye = { 0.5f, 2.0f, 3.0f };
	one.items.push ( materials_pane ( "wall.material", 6.0f, -1.0f ) );
	one.items.push ( liquids_box ( "wine.material", 0.6f, 0.3f ) );
	one.items.push ( liquids_box ( "milk.material", 0.7f, -0.2f ) );

	for ( int32_t i = 1; i < 3; i++ ) {

		one.items [ i ].shape = i == 1 ? graphics::solid::SPHERE : graphics::solid::CYLINDER;
		one.items [ i ].model [ 0 ] = 0.8f;
		one.items [ i ].model [ 5 ] = 0.8f;
		one.items [ i ].model [ 10 ] = 0.8f;
		one.items [ i ].model [ 12 ] = i == 1 ? -0.45f : 0.45f;

	}

	gpu::device on = reference_device_open ( report );
	bool drawn = written && gpu::device_valid ( on ) && materials_draw ( report, on, one, plain, 2 );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "liquids_match_on_the_graphics_card", report, session ) ) {

		int32_t apart = 0;

		drawn = materials_draw ( report, session.device, one, pixels, 2 );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < plain.count ( ); i++ )
			apart += stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) > 2 ? 1 : 0;

		report.expect ( drawn && apart < plain.count ( ) / 200, stock::writer ( ).add ( "a ball of wine and a jar of foaming milk look the same on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 2 apart" ).take ( ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::liquids_tests ( suite& into ) {

	into.add ( "liquids_lean_against_a_push", liquids_lean_against_a_push );
	into.add ( "liquids_swing_the_same_at_every_rate", liquids_swing_the_same_at_every_rate );
	into.add ( "liquids_reach_their_level", liquids_reach_their_level );
	into.add ( "liquids_show_one_layer_when_seen_through", liquids_show_one_layer_when_seen_through );
	into.add ( "liquids_cast_a_shadow_up_to_their_level", liquids_cast_a_shadow_up_to_their_level );
	into.add ( "liquids_are_drawn_from_the_world", liquids_are_drawn_from_the_world );
	into.add ( "liquids_match_on_the_graphics_card", liquids_match_on_the_graphics_card );

}
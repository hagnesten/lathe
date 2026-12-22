#include "tests/wind_tests/wind_tests.h"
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

bool tests::wind_begin ( check& report, materials_case& one ) {

	one.wind.toward [ 0 ] = 1.0f;
	one.wind.strength = 1.0f;

	return materials_begin ( report, one ) && report.expect ( materials_write ( one, "blade.material", "lathe material 1\nrough 1\nsway 0.4\n" ) && materials_write ( one, "stiff.material", "lathe material 1\nrough 1\n" ) && materials_write ( one, "blade.obj", "v -0.25 0 0\nv 0.25 0 0\nv -0.25 0.75 0\nv 0.25 0.75 0\nv -0.25 1.5 0\nv 0.25 1.5 0\nvn 0 0 1\nf 1//1 2//1 4//1 3//1\nf 3//1 4//1 6//1 5//1\n" ), "a blade of grass 1.5 m tall and two materials are written" );

}

graphics::mesh_item tests::wind_blade ( float across, float away ) {

	graphics::mesh_item made = materials_pane ( "blade.material", 1.0f, away );

	made.file = stock::name ( "blade.obj" );
	made.model [ 10 ] = 1.0f;
	made.model [ 12 ] = across;
	made.model [ 13 ] = -0.75f;

	return made;

}

int32_t tests::wind_edge ( const stock::list < uint8_t >& pixels, int32_t y, int32_t from, bool bright ) {

	int32_t x = from;

	while ( x < MATERIALS_TEST_SIZE && ( pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 ] > 100 ) != bright )
		x++;

	return x;

}

void tests::wind_repeats_each_turn ( check& report ) {

	graphics::wind_state wind;
	graphics::wind_values values;
	graphics::wind_values later;
	bool near = true;

	wind.toward [ 1 ] = 1.0f;
	wind.strength = 2.0f;
	wind.gusts = 0.5f;
	wind.turns = 0.25;
	graphics::wind_values_of ( wind, 0.3f, 0.1f, values );
	wind.turns = 1000000.25;
	graphics::wind_values_of ( wind, 0.3f, 0.1f, later );
	report.expect ( values.bend [ 0 ] == 0.0f && values.bend [ 1 ] == 2.0f && values.bend [ 2 ] == 0.3f && values.bend [ 3 ] == 0.1f && values.phase [ 3 ] == 0.5f, "the shaders get the way it blows, its strength and gusts, and the sway and flutter of the material" );
	report.expect ( stock::abs ( values.phase [ 0 ] - 4.712389f ) < 0.00001f && stock::abs ( values.phase [ 1 ] - 3.612832f ) < 0.00001f && stock::abs ( values.phase [ 2 ] - 4.712389f ) < 0.00001f, "a quarter of a gust in, its waves are at 0.75, 0.575 and 0.75 of their turns" );

	for ( int32_t i = 0; i < 3; i++ )
		near = near && stock::abs ( values.phase [ i ] - later.phase [ i ] ) < 0.0001f;

	report.expect ( near, "a million gusts later they are where they were, as exact as at the start" );
	wind.strength = 0.0f;
	graphics::wind_values_of ( wind, 0.3f, 0.1f, values );
	report.expect ( values.bend [ 2 ] == 0.0f && values.bend [ 3 ] == 0.0f, "in still air nothing sways" );

}

void tests::wind_bends_from_the_foot_up ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wind_begin ( report, one ) )
		return;

	one.items.push ( wind_blade ( 0.0f, 0.0f ) );

	if ( materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;
		int32_t foot = wind_edge ( pixels, 55, 0, true );
		int32_t middle = wind_edge ( pixels, 32, 0, true );
		int32_t top = wind_edge ( pixels, 11, 0, true );

		said.add ( "leaning 0.4 m at its top and a quarter of that halfway, its left edge is at 24.1, 27.2 and 36.2 of 64: " ).number ( foot ).add ( ", " ).number ( middle ).add ( ", " ).number ( top );
		report.expect ( foot == 24 && stock::abs ( middle - 27 ) <= 1 && stock::abs ( top - 36 ) <= 1, said.get ( ) );
		report.expect ( wind_edge ( pixels, 8, 0, true ) == MATERIALS_TEST_SIZE && wind_edge ( pixels, 10, 0, true ) < MATERIALS_TEST_SIZE, "and the top comes down by 1.5 - sqrt ( 1.5 x 1.5 - 0.4 x 0.4 ) = 0.054 m, 1.7 rows, so the blade keeps its length" );

	}

	one.wind.strength = 0.0f;

	if ( materials_draw ( report, on, one, pixels ) )
		report.expect ( wind_edge ( pixels, 55, 0, true ) == 24 && wind_edge ( pixels, 9, 0, true ) == 24, "in still air it stands straight" );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wind_moves_every_mesh_alike ( check& report ) {

	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const double place [ 3 ] = { 100.0, 0.0, -40.0 };
	world::world game;
	materials_case one;
	stock::list < uint8_t > still;
	stock::list < uint8_t > item;
	stock::list < uint8_t > kept;
	stock::list < uint8_t > thin;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wind_begin ( report, one ) )
		return;

	world::world_start ( game );
	world::cells_write ( game, materials_kept ( game, "blade.material", 0.0f, white ), game.types.position, place );
	materials_write ( one, "blade.material", "lathe material 1\nrough 1\nsway 0.4\nflutter 0.05\n" );
	stock::bytes_copy ( one.light.origin, place, sizeof ( place ) );
	one.wind.toward [ 0 ] = 0.6f;
	one.wind.toward [ 1 ] = 0.8f;
	one.wind.gusts = 0.5f;
	one.wind.turns = 0.3;
	one.items.push ( materials_pane ( "stiff.material", 2.0f, 0.0f ) );

	bool drawn = materials_draw ( report, on, one, still );

	one.items [ 0 ].material = stock::name ( "blade.material" );
	drawn = drawn && materials_draw ( report, on, one, item );
	materials_write ( one, "thin.material", "lathe material 1\nfrom \"blade.material\"\nblend see_through\n" );
	one.items [ 0 ].material = stock::name ( "thin.material" );
	drawn = drawn && materials_draw ( report, on, one, thin );
	one.items.clear ( );
	play::solids_gather ( game, one.kept );
	drawn = drawn && materials_draw ( report, on, one, kept );

	if ( drawn )
		report.expect ( materials_apart ( still, item ) > 40 && materials_apart ( item, kept ) <= 1, stock::writer ( ).add ( "a mesh drawn on its own and one kept on the graphics card sway the same, 108 m from the middle of the world: " ).number ( materials_apart ( still, item ) ).add ( " from standing still, " ).number ( materials_apart ( item, kept ) ).add ( " from each other" ).take ( ).get ( ) );

	if ( drawn )
		report.expect ( materials_apart ( item, thin ) <= 1, stock::writer ( ).add ( "and so does one with a see-through material: " ).number ( materials_apart ( item, thin ) ).take ( ).get ( ) );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wind_moves_shadows_too ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	int32_t edges [ 2 ] = { };
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wind_begin ( report, one ) )
		return;

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun_shadows = true;
	one.light.sun [ 0 ] = 0.70710678f;
	one.light.sun [ 2 ] = -0.70710678f;
	one.items.push ( materials_pane ( "stiff.material", 8.0f, -1.0f ) );
	one.items.push ( wind_blade ( -0.6f, 0.0f ) );

	for ( int32_t i = 0; i < 2; i++ ) {

		one.wind.strength = i == 0 ? 0.0f : 1.0f;

		if ( materials_draw ( report, on, one, pixels, 2 ) )
			edges [ i ] = wind_edge ( pixels, 16, 30, false );

	}

	report.expect ( edges [ 0 ] > 30 && stock::abs ( edges [ 1 ] - edges [ 0 ] - 9 ) <= 1, stock::writer ( ).add ( "near its top the blade's shadow on a wall leans with it, by 0.385 m or 9.2 columns: " ).number ( edges [ 0 ] ).add ( " to " ).number ( edges [ 1 ] ).take ( ).get ( ) );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wind_draws_only_the_shadows_it_changes ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !wind_begin ( report, one ) )
		return;

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun_shadows = true;
	one.blowing = 0.1;
	one.items.push ( wind_blade ( 0.0f, 0.0f ) );

	if ( materials_draw ( report, on, one, pixels, 3 ) )
		report.same ( one.shadow_draws, 7, "after two frames the four rings are drawn once, and three of them again: the last one's texels are 0.53 m wide, more than the 0.48 m the blade can move" );

	one.items [ 0 ].material = stock::name ( "stiff.material" );

	if ( materials_draw ( report, on, one, pixels, 3 ) )
		report.same ( one.shadow_draws, 4, "with nothing that sways, wind draws none of them again" );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::wind_blows_where_its_entity_faces ( check& report ) {

	world::world game;
	graphics::wind_state seen;
	lathe::wind_3d wind;

	world::world_start ( game );
	play::drawing_wind_read ( game, seen );
	report.expect ( seen.strength == 0.0f, "a scene without wind is still" );

	const int32_t types [ 2 ] = { game.types.rotation, game.types.wind_3d };
	world::entity first = world::world_create_with ( game, types, 2 );
	world::entity second = world::world_create_with ( game, types, 2 );

	wind.strength = 2.0f;
	wind.gusts = 0.25f;
	world::cells_write ( game, first, game.types.wind_3d, wind );
	world::cells_write ( game, first, game.types.rotation, stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f ) );
	wind.strength = 5.0f;
	world::cells_write ( game, second, game.types.wind_3d, wind );
	play::drawing_wind_read ( game, seen );
	report.expect ( stock::abs ( seen.toward [ 0 ] + 1.0f ) < 0.0001f && stock::abs ( seen.toward [ 1 ] ) < 0.0001f && seen.gusts == 0.25f, "turned a quarter to the left it blows toward -x" );
	report.expect ( seen.strength == 2.0f, "and of two winds the older one counts" );

}

void tests::wind_matches_on_the_graphics_card ( check& report ) {

	const float green [ 4 ] = { 0.4f, 0.8f, 0.3f, 1.0f };
	world::world game;
	materials_case one;
	gpu_session session;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;

	if ( !wind_begin ( report, one ) )
		return;

	world::world_start ( game );
	materials_kept ( game, "blade.material", -2.0f, green );
	play::solids_gather ( game, one.kept );
	materials_write ( one, "blade.material", "lathe material 1\nrough 0.7\nsway 0.4\nflutter 0.05\n" );
	one.wind.toward [ 0 ] = 0.6f;
	one.wind.toward [ 1 ] = 0.8f;
	one.wind.gusts = 0.5f;
	one.wind.turns = 0.3;
	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun_shadows = true;
	one.light.sun [ 0 ] = 0.4f;
	one.light.sun [ 1 ] = -0.3f;
	one.light.sun [ 2 ] = -0.866f;
	one.items.push ( wind_blade ( -0.4f, 0.0f ) );
	one.items.push ( materials_pane ( "stiff.material", 9.0f, -3.0f ) );

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && materials_draw ( report, on, one, plain, 2 );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "wind_matches_on_the_graphics_card", report, session ) ) {

		int32_t apart = 0;

		drawn = materials_draw ( report, session.device, one, pixels, 2 );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < plain.count ( ); i++ )
			apart += stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) > 2 ? 1 : 0;

		report.expect ( drawn && apart < plain.count ( ) / 200, stock::writer ( ).add ( "swaying meshes and their shadows look the same on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 2 apart" ).take ( ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::wind_tests ( suite& into ) {

	into.add ( "wind_repeats_each_turn", wind_repeats_each_turn );
	into.add ( "wind_bends_from_the_foot_up", wind_bends_from_the_foot_up );
	into.add ( "wind_moves_every_mesh_alike", wind_moves_every_mesh_alike );
	into.add ( "wind_moves_shadows_too", wind_moves_shadows_too );
	into.add ( "wind_draws_only_the_shadows_it_changes", wind_draws_only_the_shadows_it_changes );
	into.add ( "wind_blows_where_its_entity_faces", wind_blows_where_its_entity_faces );
	into.add ( "wind_matches_on_the_graphics_card", wind_matches_on_the_graphics_card );

}
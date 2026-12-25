#include "tests/palettes_tests/palettes_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "play/solids/solids.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::palettes_lay ( check& report, materials_case& one, world::world& game ) {

	const char* names [ PALETTES_TEST_LOOKS ] = { "", "one.material", "tiled.material", "dented.material", "waving.material", "held.material", "painted.material" };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float small [ 3 ] = { 0.5f, 0.5f, 0.5f };
	const uint8_t left [ 4 ] = { 200, 60, 20, 255 };
	const uint8_t right [ 4 ] = { 90, 160, 220, 255 };
	const uint8_t up [ 4 ] = { 128, 128, 255, 255 };
	const uint8_t tilted [ 4 ] = { 190, 100, 220, 255 };

	if ( !materials_begin ( report, one ) )
		return false;

	bool written = materials_picture ( one, "halves.tga", "aabb", left, right ) && materials_picture ( one, "dents.tga", "abba", up, tilted );

	written = written && materials_write ( one, "one.material", "lathe material 1\ncolor 1 0.2 0.1 1\nmetal 0.4\nrough 0.3\n" );
	written = written && materials_write ( one, "tiled.material", "lathe material 1\npicture \"halves.tga\"\ntiling 3 1\noffset 0.2 0\nglow 0.1 0.05 0 1\n" );
	written = written && materials_write ( one, "dented.material", "lathe material 1\ncolor 0.4 0.8 0.5 1\nbumps \"dents.tga\"\nbump_scale 1.5\nrough 0.5\n" );
	written = written && materials_write ( one, "waving.material", "lathe material 1\ncolor 0.2 0.4 1 1\nsway 0.2\n" );
	written = written && materials_write ( one, "held.material", "lathe material 1\npicture \"halves.tga\"\ntiling 2 1\nedges clamp\n" );
	written = written && materials_write ( one, "painted.material", "lathe material 1\ncode \"stripes.shade\"\n" );
	written = written && materials_write ( one, "stripes.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = lerp ( made.color.rgb, float3 ( 0.1, 0.6, 0.2 ), sin ( at.world.x * 30.0 ) * 0.5 + 0.5 );\n\treturn made;\n}\n" );

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun [ 0 ] = -0.4f;
	one.light.sun [ 1 ] = -0.3f;
	one.wind.toward [ 0 ] = 1.0f;
	one.wind.strength = 1.0f;
	world::world_start ( game );

	for ( int32_t i = 0; i < PALETTES_TEST_LOOKS; i++ ) {

		const double place [ 3 ] = { ( i % 3 ) * 0.65 - 0.65, ( i / 3 ) * 0.65 - 0.65, 0.0 };
		world::entity made = materials_kept ( game, names [ i ], 0.0f, white );

		world::cells_write ( game, made, game.types.position, place );
		world::cells_write ( game, made, game.types.scale, small );

	}

	play::solids_gather ( game, one.kept );

	return report.expect ( written && one.kept.materials.count ( ) == PALETTES_TEST_LOOKS, "seven cubes that each wear another material are laid out" );

}

void tests::palettes_draw_many_materials_at_once ( check& report ) {

	materials_case one;
	world::world game;
	stock::list < uint8_t > together;
	stock::list < uint8_t > separate;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && palettes_lay ( report, one, game ) && materials_draw ( report, on, one, together, 3 ) ) {

		int32_t few = one.kept_draws;

		one.apart = true;

		bool drawn = materials_draw ( report, on, one, separate, 3 );
		int32_t many = one.kept_draws;
		stock::writer said;

		said.add ( "drawn together they give the same picture as one by one, at most " ).number ( materials_apart ( together, separate ) ).add ( " apart" );
		report.expect ( drawn && together.count ( ) > 0 && materials_apart ( together, separate ) == 0, said.get ( ) );
		said = stock::writer ( );
		said.add ( "five of the seven share one draw, the held and the painted one keep their own: " ).number ( few ).add ( " draws a frame instead of " ).number ( many );
		report.expect ( many == PALETTES_TEST_LOOKS && few == PALETTES_TEST_LOOKS - PALETTES_TEST_MERGED + 1, said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::palettes_follow_a_changed_material ( check& report ) {

	materials_case one;
	world::world game;
	stock::list < uint8_t > before;
	stock::list < uint8_t > together;
	stock::list < uint8_t > separate;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && palettes_lay ( report, one, game ) && materials_draw ( report, on, one, before, 2 ) ) {

		one.later = "lathe material 1\npicture \"halves.tga\"\nglow 0 0 0.6 1\n";
		one.later_from = 2;

		bool drawn = materials_draw ( report, on, one, together, 4 );

		one.apart = true;
		drawn = drawn && materials_write ( one, "one.material", "lathe material 1\ncolor 1 0.2 0.1 1\nmetal 0.4\nrough 0.3\n" ) && materials_draw ( report, on, one, separate, 4 );
		report.expect ( drawn && materials_apart ( before, together ) > 40, "a material that changes and takes a picture while they are drawn together shows it" );
		report.expect ( drawn && materials_apart ( together, separate ) == 0, "and looks as it does drawn on its own" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::palettes_keep_the_colors_of_points ( check& report ) {

	materials_case one;
	world::world game;
	stock::list < uint8_t > white;
	stock::list < uint8_t > together;
	stock::list < uint8_t > separate;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && palettes_lay ( report, one, game ) && materials_draw ( report, on, one, white, 2 ) ) {

		one.hued = true;

		bool drawn = materials_draw ( report, on, one, together, 3 );
		int32_t few = one.kept_draws;
		stock::writer said;

		one.apart = true;
		drawn = drawn && materials_draw ( report, on, one, separate, 3 );
		said.add ( "cubes whose points have colors show them when they are drawn together, " ).number ( materials_apart ( white, together ) ).add ( " from white, in " ).number ( few ).add ( " draws instead of " ).number ( one.kept_draws );
		report.expect ( drawn && few < one.kept_draws && materials_apart ( white, together ) > 40, said.get ( ) );
		report.expect ( drawn && materials_apart ( together, separate ) == 0, "and look as they do drawn one by one" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::palettes_match_on_the_graphics_card ( check& report ) {

	materials_case one;
	world::world game;
	gpu_session session;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > together;
	stock::list < uint8_t > separate;
	gpu::device on = reference_device_open ( report );

	one.hued = true;

	bool drawn = gpu::device_valid ( on ) && palettes_lay ( report, one, game ) && materials_draw ( report, on, one, plain, 2 );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "palettes_match_on_the_graphics_card", report, session ) ) {

		drawn = materials_draw ( report, session.device, one, together, 2 );
		one.apart = true;
		drawn = drawn && materials_draw ( report, session.device, one, separate, 2 );

		int32_t off = 0;
		stock::writer said;

		for ( int32_t i = 0; drawn && i < plain.count ( ); i++ )
			off += stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( together [ i ] ) ) > 2 ? 1 : 0;

		said.add ( "drawn together on the graphics card they match the processor's picture: " ).number ( off ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 2 apart" );
		report.expect ( drawn && off < plain.count ( ) / 200, said.get ( ) );
		said = stock::writer ( );
		said.add ( "and on the card together and one by one are at most " ).number ( materials_apart ( together, separate ) ).add ( " apart" );
		report.expect ( drawn && materials_apart ( together, separate ) <= 1, said.get ( ) );
		gpu_end ( session );

	}

	os::folder_remove_tree ( one.root );

}

void tests::palettes_tests ( suite& into ) {

	into.add ( "palettes_draw_many_materials_at_once", palettes_draw_many_materials_at_once );
	into.add ( "palettes_follow_a_changed_material", palettes_follow_a_changed_material );
	into.add ( "palettes_keep_the_colors_of_points", palettes_keep_the_colors_of_points );
	into.add ( "palettes_match_on_the_graphics_card", palettes_match_on_the_graphics_card );

}
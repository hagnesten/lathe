#include "tests/coats_tests/coats_tests.h"
#include "tests/coarse_tests/coarse_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/stencil_tests/stencil_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

void tests::coats_wear ( lineup_bench& bench, world::entity one, const char* path, const lathe::vector4& own ) {

	lathe::material_2d coat;
	world::store_handle file;

	world::store_text_set ( bench.game.data, file, path );
	stock::bytes_copy ( &coat.file, &file, sizeof ( file ) );
	coat.own = own;
	lineup_put ( bench.game, one, bench.game.types.material_2d, &coat, sizeof ( coat ) );
	bench.game.tick++;

}

bool tests::coats_write ( const lineup_bench& bench, const char* name, const char* words ) {

	return os::file_replace ( stock::path_join ( bench.root, name ), words, stock::text ( words ).size ( ) ) == os::file_error::NONE;

}

bool tests::coats_draw ( lineup_bench& bench, gpu::device on, stock::list < uint8_t >& pixels ) {

	stock::text why;

	bench.game.tick++;

	return graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, lineup_fill, &bench, pixels, why ) && pixels.count ( ) == LINEUP_TEST_WIDTH * LINEUP_TEST_HEIGHT * 4;

}

int32_t tests::coats_differ ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b, int32_t slack ) {

	int32_t differs = a.count ( ) == b.count ( ) ? 0 : 1;

	for ( int32_t i = 0; differs >= 0 && i < stock::min ( a.count ( ), b.count ( ) ); i++ )
		differs += stock::abs ( static_cast < int32_t > ( a [ i ] ) - static_cast < int32_t > ( b [ i ] ) ) > slack ? 1 : 0;

	return differs;

}

int32_t tests::coats_channel ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t channel ) {

	int32_t at = ( y * LINEUP_TEST_WIDTH + x ) * 4 + channel;

	return at < pixels.count ( ) ? pixels [ at ] : -1;

}

bool tests::coats_change_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	coats_change& change = *static_cast < coats_change* > ( given );

	if ( change.frame == 1 && coats_write ( *change.bench, change.file, change.words ) )
		change.heard = graphics::canvas_reload ( paint, stock::path_join ( change.bench->root, change.file ) );

	change.frame++;

	return lineup_fill ( paint, list, change.bench );

}

void tests::coats_plain_material_looks_as_without ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > without;
		stock::list < uint8_t > with;
		const float turn = 0.6f;

		lineup_field ( bench, 60, 2 );
		lineup_put ( bench.game, bench.sprites [ 0 ], bench.game.types.rotation_2d, &turn, 4 );
		stencil_box ( bench, 5.0, 1.0, 3.0f, 2.0f, { 0.2f, 0.5f, 0.9f, 1.0f } );
		bench.sprites.push ( stencil_box ( bench, -5.0, 2.0, 3.0f, 2.0f, { 0.9f, 0.5f, 0.1f, 0.5f } ) );
		report.expect ( coats_draw ( bench, on, without ) && coats_write ( bench, "plain.material", "lathe material 1\n" ), "the scene draws" );

		for ( world::entity one : bench.sprites )
			coats_wear ( bench, one, "plain.material", { } );

		report.expect ( coats_draw ( bench, on, with ), "and draws with a material that says nothing" );
		report.same ( coats_differ ( without, with, 2 ), 0, "which looks the same" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_code_paints_sprites_and_shapes ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		world::entity picture = lineup_sprite ( bench, 0.0, 0.0, 0.0, "coin.png" );
		world::entity box = stencil_box ( bench, 4.0, 0.0, 2.0f, 2.0f, { 1.0f, 0.0f, 0.0f, 1.0f } );

		coats_write ( bench, "green.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = float3 ( 0.0, 1.0, 0.0 );\n\treturn made;\n}\n" );
		coats_write ( bench, "green.material", "lathe material 1\ncode \"green.shade\"\n" );
		coats_wear ( bench, picture, "green.material", { } );
		coats_wear ( bench, box, "green.material", { } );
		report.expect ( coats_draw ( bench, on, pixels ), "a sprite and a shape draw with code" );

		for ( int32_t x = 80; x <= 116; x += 36 ) {

			report.same ( coats_channel ( pixels, x, 45, 0 ), 0, "the code takes the red away" );
			report.same ( coats_channel ( pixels, x, 45, 1 ), 255, "and makes it green" );

		}

		report.same ( coats_channel ( pixels, 98, 45, 1 ), 0, "between them nothing is painted" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_numbers_belong_to_one_entity ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		world::entity left = stencil_box ( bench, -4.0, 0.0, 2.0f, 2.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );
		world::entity right = stencil_box ( bench, 4.0, 0.0, 2.0f, 2.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );

		coats_write ( bench, "own.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color = at.own;\n\treturn made;\n}\n" );
		coats_write ( bench, "own.material", "lathe material 1\ncode \"own.shade\"\n" );
		coats_wear ( bench, left, "own.material", { 1.0f, 0.0f, 0.0f, 1.0f } );
		coats_wear ( bench, right, "own.material", { 0.0f, 0.0f, 1.0f, 1.0f } );
		report.expect ( coats_draw ( bench, on, pixels ), "two shapes share a material" );
		report.same ( coats_channel ( pixels, 44, 45, 0 ), 255, "the left one has its own red" );
		report.same ( coats_channel ( pixels, 44, 45, 2 ), 0, "and no blue" );
		report.same ( coats_channel ( pixels, 116, 45, 2 ), 255, "the right one its own blue" );
		report.same ( coats_channel ( pixels, 116, 45, 0 ), 0, "and no red" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_code_knows_the_place ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		const double beside [ 3 ] = { 2.0, 1.0, 0.0 };
		world::entity box = stencil_box ( bench, 0.0, 0.0, 12.0f, 8.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );

		coats_write ( bench, "place.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = float3 ( step ( 1.0, at.world.x ), step ( 1.0, at.world.y ), 0.0 );\n\treturn made;\n}\n" );
		coats_write ( bench, "place.material", "lathe material 1\ncode \"place.shade\"\n" );
		coats_wear ( bench, box, "place.material", { } );
		report.expect ( coats_draw ( bench, on, pixels ), "code that reads the place draws" );
		report.same ( coats_channel ( pixels, 87, 45, 0 ), 0, "left of one meter" );
		report.same ( coats_channel ( pixels, 91, 45, 0 ), 255, "and right of it" );
		report.same ( coats_channel ( pixels, 80, 34, 1 ), 255, "above one meter" );
		report.same ( coats_channel ( pixels, 80, 38, 1 ), 0, "and under it" );
		lineup_put ( bench.game, bench.eye, bench.game.types.position, beside, 24 );
		report.expect ( coats_draw ( bench, on, pixels ), "the camera moves" );
		report.same ( coats_channel ( pixels, 69, 45, 0 ), 0, "and the edge stays in the world" );
		report.same ( coats_channel ( pixels, 73, 45, 0 ), 255, "two meters farther left on the screen" );
		report.same ( coats_channel ( pixels, 80, 43, 1 ), 255, "and one meter" );
		report.same ( coats_channel ( pixels, 80, 47, 1 ), 0, "lower" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_knobs_and_pictures_reach_the_code ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		world::entity box = stencil_box ( bench, 0.0, 0.0, 4.0f, 4.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );

		coats_write ( bench, "knobs.shade", "[material] uniform knobs { float high; }\n[material] texture2d worn_data;\nsurface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = float3 ( knobs.high, sample ( worn_data, mesh_picture_filter, float2 ( 0.25, 0.25 ) ).g, 0.0 );\n\treturn made;\n}\n" );
		coats_write ( bench, "knobs.material", "lathe material 1\ncode \"knobs.shade\"\nset high 1\nset worn_data \"coin.png\"\n" );
		coats_wear ( bench, box, "knobs.material", { } );
		report.expect ( coats_draw ( bench, on, pixels ), "code with a value and a picture draws" );
		report.same ( coats_channel ( pixels, 80, 45, 0 ), 255, "the value is what the material sets" );
		report.expect ( coats_channel ( pixels, 80, 45, 1 ) > 200, "and the picture is there" );
		report.same ( coats_channel ( pixels, 80, 45, 2 ), 0, "with nothing else" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_follow_a_changed_file ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		stock::text why;
		coats_change change;
		world::entity box = stencil_box ( bench, 0.0, 0.0, 4.0f, 4.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );

		change.bench = &bench;
		change.file = "one.material";
		change.words = "lathe material 1\ncolor 0 0 1 1\n";
		coats_write ( bench, "one.material", "lathe material 1\ncolor 1 0 0 1\n" );
		coats_wear ( bench, box, "one.material", { } );
		report.expect ( graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, coats_change_fill, &change, pixels, why, 3 ), why.get ( ) );
		report.expect ( change.heard > 0, "a changed material is heard of" );
		report.same ( coats_channel ( pixels, 80, 45, 0 ), 0, "the old color is gone" );
		report.same ( coats_channel ( pixels, 80, 45, 2 ), 255, "and the new one drawn" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_mistake_keeps_the_last_code ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		stock::text why;
		coats_change change;
		world::entity box = stencil_box ( bench, 0.0, 0.0, 4.0f, 4.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );

		change.bench = &bench;
		change.file = "one.shade";
		change.words = "surface paint ( surface made, surface_place at ) {\n\treturn nothing;\n}\n";
		coats_write ( bench, "one.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = float3 ( 0.0, 1.0, 0.0 );\n\treturn made;\n}\n" );
		coats_write ( bench, "one.material", "lathe material 1\ncode \"one.shade\"\n" );
		coats_wear ( bench, box, "one.material", { } );
		report.expect ( graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, coats_change_fill, &change, pixels, why, 3 ), why.get ( ) );
		report.expect ( change.heard > 0, "changed code is heard of" );
		report.same ( coats_channel ( pixels, 80, 45, 0 ), 0, "with a mistake in it" );
		report.same ( coats_channel ( pixels, 80, 45, 1 ), 255, "the last code that worked still paints" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_are_cut_by_stencils ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		lathe::stencil_2d look;
		world::entity cover = stencil_box ( bench, 0.0, 0.0, 8.0f, 8.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );
		world::entity hole = stencil_box ( bench, 0.0, 1.0, 4.0f, 4.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );

		coats_write ( bench, "red.material", "lathe material 1\ncolor 1 0 0 1\n" );
		coats_wear ( bench, cover, "red.material", { } );
		lineup_put ( bench.game, hole, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		stencil_cut ( bench, cover, hole, false );
		report.expect ( coats_draw ( bench, on, pixels ), "a shape with a material is cut" );
		report.same ( coats_channel ( pixels, 80, 45, 0 ), 255, "it shows inside the stencil" );
		report.same ( coats_channel ( pixels, 80, 45, 1 ), 0, "in its material" );
		report.same ( coats_channel ( pixels, 107, 45, 0 ), 0, "and not beside it" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_draw_in_a_coarse_view ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		const float turn = 0.6f;
		const float size [ 2 ] = { 4.0f, 4.0f };
		world::entity one = lineup_sprite ( bench, 0.0, 0.0, 0.0, "coin.png" );

		coats_write ( bench, "place.shade", "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = float3 ( step ( 0.0, at.world.x ), 1.0, 0.0 );\n\treturn made;\n}\n" );
		coats_write ( bench, "place.material", "lathe material 1\ncode \"place.shade\"\n" );
		lineup_put ( bench.game, one, bench.game.types.rotation_2d, &turn, 4 );
		lineup_put ( bench.game, one, bench.game.types.scale_2d, size, 8 );
		coats_wear ( bench, one, "place.material", { } );
		coarse_look ( bench, 0.0, true );
		report.expect ( coats_draw ( bench, on, pixels ), "a view at the art's resolution draws a material" );
		report.same ( coarse_uneven ( pixels, 0 ), 0, "in whole pixels of the art" );
		report.same ( coats_channel ( pixels, 76, 45, 0 ), 0, "and its code still knows the place" );
		report.same ( coats_channel ( pixels, 84, 45, 0 ), 255, "on both sides of the middle" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_material_chooses_the_picture ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;
		stock::list < uint8_t > coins;
		stock::list < uint8_t > leaves;
		world::entity one = lineup_sprite ( bench, 0.0, 0.0, 0.0, "leaf.png" );
		const float size [ 2 ] = { 4.0f, 4.0f };

		lineup_put ( bench.game, one, bench.game.types.scale_2d, size, 8 );
		report.expect ( coats_draw ( bench, on, leaves ), "a leaf draws" );
		coats_write ( bench, "own.material", "lathe material 1\npicture \"coin.png\"\n" );
		coats_write ( bench, "coin.material", "lathe material 1\npicture \"coin.png\"\nflat_picture material\n" );
		coats_wear ( bench, one, "own.material", { } );
		report.expect ( coats_draw ( bench, on, pixels ), "and draws with a material that has a picture" );
		report.same ( coats_differ ( leaves, pixels, 2 ), 0, "its own wins" );
		coats_wear ( bench, one, "coin.material", { } );
		report.expect ( coats_draw ( bench, on, pixels ), "unless the material says so" );

		world::world_destroy ( bench.game, one );
		one = lineup_sprite ( bench, 0.0, 0.0, 0.0, "coin.png" );
		lineup_put ( bench.game, one, bench.game.types.scale_2d, size, 8 );
		report.expect ( coats_draw ( bench, on, coins ), "a coin draws" );
		report.same ( coats_differ ( coins, pixels, 2 ), 0, "then it looks like a sprite with that picture" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_add_light ( check& report ) {

	lineup_bench bench;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stock::list < uint8_t > pixels;

		stencil_box ( bench, 0.0, 0.0, 8.0f, 8.0f, { 0.0f, 0.0f, 1.0f, 1.0f } );

		world::entity over = stencil_box ( bench, 0.0, 1.0, 2.0f, 2.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );

		coats_write ( bench, "beam.material", "lathe material 1\ncolor 1 0 0 1\nblend add\n" );
		coats_wear ( bench, over, "beam.material", { } );
		report.expect ( coats_draw ( bench, on, pixels ), "a material that adds draws" );
		report.same ( coats_channel ( pixels, 80, 45, 0 ), 255, "its red is there" );
		report.same ( coats_channel ( pixels, 80, 45, 2 ), 255, "on top of the blue behind it" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coats_tests ( suite& into ) {

	into.add ( "coats_plain_material_looks_as_without", coats_plain_material_looks_as_without );
	into.add ( "coats_code_paints_sprites_and_shapes", coats_code_paints_sprites_and_shapes );
	into.add ( "coats_numbers_belong_to_one_entity", coats_numbers_belong_to_one_entity );
	into.add ( "coats_code_knows_the_place", coats_code_knows_the_place );
	into.add ( "coats_knobs_and_pictures_reach_the_code", coats_knobs_and_pictures_reach_the_code );
	into.add ( "coats_follow_a_changed_file", coats_follow_a_changed_file );
	into.add ( "coats_mistake_keeps_the_last_code", coats_mistake_keeps_the_last_code );
	into.add ( "coats_are_cut_by_stencils", coats_are_cut_by_stencils );
	into.add ( "coats_draw_in_a_coarse_view", coats_draw_in_a_coarse_view );
	into.add ( "coats_material_chooses_the_picture", coats_material_chooses_the_picture );
	into.add ( "coats_add_light", coats_add_light );

}
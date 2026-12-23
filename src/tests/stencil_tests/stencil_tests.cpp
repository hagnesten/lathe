#include "tests/stencil_tests/stencil_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/outlining_tests/outlining_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "tests/grain_fields_tests/grain_fields_tests.h"
#include "tests/tiling_tests/tiling_tests.h"
#include "play/graining/graining.h"
#include "play/tiling/tiling.h"
#include "workshop/views/scene/scene.h"
#include "play/shadowing/shadowing.h"
#include "play/timing/timing.h"
#include "stock/math/polygons/polygons.h"
#include "code/reflect/model/model.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/stencils/stencils.h"
#include "os/files/folders/folders.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::stencil_box ( lineup_bench& bench, double x, double z, float across, float up, const lathe::vector4& color ) {

	const double at [ 3 ] = { x, 0.0, z };
	const float size [ 2 ] = { across, up };
	world::entity one = world::world_create ( bench.game );
	lathe::shape_2d box;

	box.color = color;
	lineup_put ( bench.game, one, bench.game.types.position, at, 24 );
	lineup_put ( bench.game, one, bench.game.types.scale_2d, size, 8 );
	lineup_put ( bench.game, one, bench.game.types.shape_2d, &box, sizeof ( box ) );

	return one;

}

void tests::stencil_cut ( lineup_bench& bench, world::entity one, world::entity by, bool outside ) {

	lathe::cut_2d cut;

	stock::bytes_copy ( &cut.by, &by, sizeof ( by ) );
	cut.outside = outside;
	lineup_put ( bench.game, one, bench.game.types.cut_2d, &cut, sizeof ( cut ) );

}

int32_t tests::stencil_red ( lineup_bench& bench, gpu::device on, int32_t x, int32_t y ) {

	stock::list < uint8_t > pixels;
	stock::text why;
	int32_t at = ( y * LINEUP_TEST_WIDTH + x ) * 4;

	bench.game.tick++;

	return graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, lineup_fill, &bench, pixels, why ) && at < pixels.count ( ) ? pixels [ at ] : -1;

}

void tests::stencil_shows_inside_or_outside ( check& report ) {

	lineup_bench bench;
	lathe::stencil_2d look;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		world::entity cover = stencil_box ( bench, 0.0, 0.0, 8.0f, 8.0f, { 1.0f, 0.0f, 0.0f, 1.0f } );
		world::entity hole = stencil_box ( bench, 0.0, 1.0, 4.0f, 4.0f, { 0.0f, 0.0f, 1.0f, 1.0f } );

		report.same ( stencil_red ( bench, on, 80, 45 ), 0, "before, the blue box covers the red one" );
		lineup_put ( bench.game, hole, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		report.same ( stencil_red ( bench, on, 80, 45 ), 255, "as a stencil it is not seen itself" );
		stencil_cut ( bench, cover, hole, false );
		report.same ( stencil_red ( bench, on, 80, 45 ), 255, "what it cuts shows inside it" );
		report.same ( stencil_red ( bench, on, 107, 45 ), 0, "and not beside it" );
		stencil_cut ( bench, cover, hole, true );
		report.same ( stencil_red ( bench, on, 80, 45 ), 0, "turned round, it is a hole" );
		report.same ( stencil_red ( bench, on, 107, 45 ), 255, "with all beside it shown" );
		look.shown = true;
		stencil_cut ( bench, cover, hole, false );
		lineup_put ( bench.game, hole, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		report.same ( stencil_red ( bench, on, 80, 45 ), 0, "a stencil that is shown draws where its depth puts it" );
		report.same ( stencil_red ( bench, on, 107, 45 ), 0, "and still cuts" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::stencil_edges_are_soft_or_hard ( check& report ) {

	lineup_bench bench;
	lathe::stencil_2d look;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		world::entity cover = stencil_box ( bench, 0.0, 0.0, 8.0f, 8.0f, { 1.0f, 0.0f, 0.0f, 1.0f } );
		world::entity hole = stencil_box ( bench, 0.0, 1.0, 4.0f, 4.0f, { 0.0f, 0.0f, 0.0f, 0.5f } );

		stencil_cut ( bench, cover, hole, false );
		lineup_put ( bench.game, hole, bench.game.types.stencil_2d, &look, sizeof ( look ) );

		int32_t soft = stencil_red ( bench, on, 80, 45 );

		report.expect ( soft >= 126 && soft <= 129, stock::writer ( ).add ( "a stencil half opaque shows half; red is " ).number ( soft ).take ( ).get ( ) );
		look.edge = 0.4f;
		lineup_put ( bench.game, hole, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		report.same ( stencil_red ( bench, on, 80, 45 ), 255, "with an edge below its alpha it counts as whole" );
		look.edge = 0.6f;
		lineup_put ( bench.game, hole, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		report.same ( stencil_red ( bench, on, 80, 45 ), 0, "and with one above it as nothing" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::stencil_cuts_all_under_an_entity ( check& report ) {

	lineup_bench bench;
	lathe::stencil_2d look;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		world::entity group = world::world_create ( bench.game );
		world::entity cover = stencil_box ( bench, 0.0, 0.0, 8.0f, 8.0f, { 1.0f, 0.0f, 0.0f, 1.0f } );
		world::entity middle = stencil_box ( bench, 0.0, 1.0, 4.0f, 4.0f, { 0.0f, 0.0f, 0.0f, 1.0f } );
		world::entity side = stencil_box ( bench, 3.0, 1.0, 1.0f, 4.0f, { 0.0f, 0.0f, 0.0f, 1.0f } );

		lineup_put ( bench.game, middle, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		lineup_put ( bench.game, side, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		world::hierarchy_set_parent ( bench.game, cover, group, 0 );
		report.same ( stencil_red ( bench, on, 107, 45 ), 255, "nothing is cut yet" );
		stencil_cut ( bench, group, middle, false );
		report.same ( stencil_red ( bench, on, 107, 45 ), 0, "a cut on the parent, added later, reaches its child" );
		report.same ( stencil_red ( bench, on, 80, 45 ), 255, "which shows in the stencil" );
		stencil_cut ( bench, cover, side, false );
		report.same ( stencil_red ( bench, on, 107, 45 ), 255, "a cut of its own takes the place of the parent's" );
		report.same ( stencil_red ( bench, on, 80, 45 ), 0, "all of it" );
		world::world_remove ( bench.game, cover, bench.game.types.cut_2d );
		world::world_remove ( bench.game, group, bench.game.types.cut_2d );
		report.same ( stencil_red ( bench, on, 45, 45 ), 255, "and with both removed it is whole again" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::stencil_gone_or_off_leaves_it_whole ( check& report ) {

	lineup_bench bench;
	lathe::stencil_2d look;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		world::entity cover = stencil_box ( bench, 0.0, 0.0, 8.0f, 8.0f, { 1.0f, 0.0f, 0.0f, 1.0f } );
		world::entity hole = stencil_box ( bench, 0.0, 1.0, 4.0f, 4.0f, { 0.0f, 0.0f, 0.0f, 1.0f } );

		stencil_cut ( bench, cover, hole, false );
		lineup_put ( bench.game, hole, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		report.same ( stencil_red ( bench, on, 107, 45 ), 0, "the stencil cuts" );
		world::world_add ( bench.game, hole, bench.game.types.switched_off );
		report.same ( stencil_red ( bench, on, 107, 45 ), 255, "turned off, it cuts nothing" );
		world::world_remove ( bench.game, hole, bench.game.types.switched_off );
		report.same ( stencil_red ( bench, on, 107, 45 ), 0, "turned on, it cuts again" );
		stencil_cut ( bench, cover, cover, false );
		report.same ( stencil_red ( bench, on, 107, 45 ), 255, "an entity cannot cut itself" );
		stencil_cut ( bench, cover, hole, false );
		world::world_destroy ( bench.game, hole );
		report.same ( stencil_red ( bench, on, 107, 45 ), 255, "and with the stencil gone it is whole" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::stencil_sheaves_and_pictures_cut_alike ( check& report ) {

	lineup_bench bench;
	lathe::stencil_2d look;

	if ( !lineup_start ( report, bench ) )
		return;

	lineup_field ( bench, 300, 2 );

	world::entity near = stencil_box ( bench, -3.0, 0.0, 9.0f, 7.0f, { 1.0f, 1.0f, 1.0f, 0.75f } );
	world::entity far = stencil_box ( bench, 4.0, 0.0, 6.0f, 6.0f, { 1.0f, 1.0f, 1.0f, 1.0f } );

	lineup_put ( bench.game, near, bench.game.types.stencil_2d, &look, sizeof ( look ) );
	lineup_put ( bench.game, far, bench.game.types.stencil_2d, &look, sizeof ( look ) );

	for ( int32_t i = 0; i < bench.sprites.count ( ); i++ )
		if ( i % 3 != 0 )
			stencil_cut ( bench, bench.sprites [ i ], i % 3 == 1 ? near : far, i % 5 == 0 );

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) )
		report.same ( lineup_differs ( bench, on ), 0, "sprites cut by two stencils look the same drawn together as one by one" );

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::stencil_past_the_most_draws_whole ( check& report ) {

	lineup_bench bench;
	lathe::stencil_2d look;
	stencil_told told;

	if ( !lineup_start ( report, bench ) )
		return;

	bench.output.teller = &told;
	bench.output.report = stencil_hear;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		for ( int32_t i = 0; i < STENCIL_TEST_MANY; i++ ) {

			double x = i * 0.9 - 7.65;
			world::entity bar = stencil_box ( bench, x, i * 0.01, 0.5f, 8.0f, { 1.0f, 0.0f, 0.0f, 1.0f } );
			world::entity gate = stencil_box ( bench, x, 1.0, 0.5f, 2.0f, { 0.0f, 0.0f, 0.0f, 1.0f } );

			lineup_put ( bench.game, gate, bench.game.types.stencil_2d, &look, sizeof ( look ) );
			stencil_cut ( bench, bar, gate, false );

		}

		int32_t whole = 0;

		for ( int32_t i = 0; i < STENCIL_TEST_MANY; i++ )
			whole += stencil_red ( bench, on, 80 + static_cast < int32_t > ( ( i * 0.9 - 7.65 ) * 9.0 ), 20 ) == 255 ? 1 : 0;

		report.same ( whole, STENCIL_TEST_MANY - STENCILING_MOST, "of more stencils than a view holds the last ones cut nothing" );
		report.expect ( told.count == whole && told.which.count ( ) == whole && told.most == STENCILING_MOST, "each of those is told of once, by name, however many frames are drawn" );
		bench.shelf.stencils_most = STENCIL_TEST_MANY;
		report.same ( stencil_red ( bench, on, 80 + static_cast < int32_t > ( ( ( STENCIL_TEST_MANY - 1 ) * 0.9 - 7.65 ) * 9.0 ), 20 ), 0, "and with a higher setting they cut too" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::stencil_hear ( void* teller, const code::module_report& one ) {

	stencil_told& told = *static_cast < stencil_told* > ( teller );

	told.count++;

	if ( one.count == 2 && one.level == lathe::report_level::WARNING ) {

		told.which.push ( one.given [ 0 ].which );
		told.most = static_cast < int32_t > ( one.given [ 1 ].whole );

	}

}

void tests::stencil_is_cut_by_another ( check& report ) {

	lineup_bench bench;
	lathe::stencil_2d look;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		world::entity cover = stencil_box ( bench, 0.0, 0.0, 10.0f, 8.0f, { 1.0f, 0.0f, 0.0f, 1.0f } );
		world::entity panel = stencil_box ( bench, 0.0, 1.0, 4.0f, 4.0f, { 0.0f, 0.0f, 0.0f, 1.0f } );
		world::entity mask = stencil_box ( bench, 2.0, 1.0, 4.0f, 4.0f, { 0.0f, 0.0f, 0.0f, 1.0f } );

		lineup_put ( bench.game, panel, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		lineup_put ( bench.game, mask, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		stencil_cut ( bench, cover, mask, false );
		report.expect ( stencil_red ( bench, on, 89, 45 ) == 255 && stencil_red ( bench, on, 107, 45 ) == 255, "the mask alone shows all it covers" );
		stencil_cut ( bench, mask, panel, false );
		report.same ( stencil_red ( bench, on, 89, 45 ), 255, "cut by the panel, the mask shows what lies in both" );
		report.same ( stencil_red ( bench, on, 107, 45 ), 0, "and not what lies past the panel" );
		report.same ( stencil_red ( bench, on, 71, 45 ), 0, "nor what is in the panel alone" );
		stencil_cut ( bench, mask, panel, true );
		report.same ( stencil_red ( bench, on, 89, 45 ), 0, "cut outside the panel, the mask loses that part" );
		report.same ( stencil_red ( bench, on, 107, 45 ), 255, "and keeps the rest" );
		stencil_cut ( bench, mask, panel, false );
		stencil_cut ( bench, panel, mask, false );
		report.expect ( stencil_red ( bench, on, 89, 45 ) == 255 && stencil_red ( bench, on, 107, 45 ) == 0, "two that cut each other still draw, one of them whole" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::stencil_most_is_a_setting ( check& report ) {

	play::timing set;
	play::timing back;
	stock::lines_writer written;
	stock::lines_document document;
	stock::text why;

	report.expect ( set.stencils == STENCILING_MOST && play::timing_set ( set, stock::text ( "stencils" ), stock::text ( "40" ), why ) && set.stencils == 40, "the most stencils of a view is set by name" );
	play::timing_write ( set, written );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && play::timing_read ( document, 0, back, why ) && back.stencils == 40, "and is kept in the file" );
	report.expect ( !play::timing_set ( set, stock::text ( "stencils" ), stock::text ( "-1" ), why ) && !play::timing_set ( set, stock::text ( "stencils" ), stock::text ( "257" ), why ) && set.stencils == 40, "a negative number and one past the most are refused" );

}

void tests::stencil_casters ( check& report, bodies_bench& bench, world::entity wall, world::entity gate, const char* kind ) {

	const char* said [ 3 ] = { "a wall that is cut casts whole unless asked", "trimmed inside, only the part in the stencil casts", "trimmed outside, only the part beside it" };
	lathe::cut_2d cut;
	play::drawing_frame frame;

	frame.x = 10.0;
	stock::bytes_copy ( &cut.by, &gate, sizeof ( gate ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::list < float > points;
		stock::list < int32_t > counts;
		bool inside = false;
		bool beside = false;

		cut.trims = i > 0;
		cut.outside = i == 2;
		lineup_put ( bench.game, wall, bench.game.types.cut_2d, &cut, sizeof ( cut ) );
		play::shadowing_outlines ( bench.game, frame, points, counts );

		const stock::vector2* from = reinterpret_cast < const stock::vector2* > ( points.data ( ) );

		for ( int32_t count : counts ) {

			inside = inside || stock::polygon_holds ( from, count, { 1.0f, -0.5f } );
			beside = beside || stock::polygon_holds ( from, count, { -1.0f, -0.5f } );
			from += count;

		}

		report.expect ( inside == ( i != 2 ) && beside == ( i != 1 ), stock::writer ( ).add ( kind ).add ( ": " ).add ( said [ i ] ).get ( ) );

	}

}

void tests::stencil_trims_the_shadow_when_asked ( check& report ) {

	bodies_bench bench;
	const lathe::vector2 block [ 4 ] = { { -2.0f, 0.0f }, { 2.0f, 0.0f }, { 2.0f, 1.0f }, { -2.0f, 1.0f } };
	const double at [ 2 ] = { 11.0, 0.5 };
	const float size [ 2 ] = { 2.0f, 4.0f };
	lathe::shape_2d box;
	lathe::stencil_2d look;

	bodies_bench_start ( bench );

	world::entity wall = outlining_add ( bench.game, 10.0, 0.0, block, 4, true, false );
	world::entity shape = world::world_create ( bench.game );
	world::entity tiles = tiling_map_make ( bench.game, 40, 4, "tiles.png" );
	world::entity grains = grain_fields_field ( bench.game, 40, 4, 1.0f );
	const world::entity gates [ 3 ] = { shape, tiles, grains };
	const char* kinds [ 3 ] = { "a box", "a tile map", "grains" };

	lineup_put ( bench.game, shape, bench.game.types.position_2d, at, 16 );
	lineup_put ( bench.game, shape, bench.game.types.scale_2d, size, 8 );
	lineup_put ( bench.game, shape, bench.game.types.shape_2d, &box, sizeof ( box ) );
	report.expect ( play::tiling_set ( bench.game, tiles, 10, 0, 1 ) && play::tiling_set ( bench.game, tiles, 11, 0, 1 ), "two tiles stand where the box does" );
	report.same ( play::graining_paint ( bench.game, grains, 11.0, 0.5, 1.0f, 1, true ), 2, "and two grains" );

	for ( int32_t i = 0; i < 3; i++ ) {

		lineup_put ( bench.game, gates [ i ], bench.game.types.stencil_2d, &look, sizeof ( look ) );
		stencil_casters ( report, bench, wall, gates [ i ], kinds [ i ] );

	}

	play::graining_close ( );

}

bool tests::stencil_scene_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	workshop::views_scene_draw ( given, paint, 0.0f, 0.0f, static_cast < float > ( LINEUP_TEST_WIDTH ), static_cast < float > ( LINEUP_TEST_HEIGHT ) );

	return true;

}

void tests::stencil_scene_view_shows_the_cut ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::writer line;
	float at [ 2 ] = { };
	float wide = static_cast < float > ( LINEUP_TEST_WIDTH );
	float high = static_cast < float > ( LINEUP_TEST_HEIGHT );
	const float hole_size [ 2 ] = { 2.0f, 2.0f };
	const float cover_size [ 2 ] = { 6.0f, 6.0f };
	lathe::shape_2d box;

	shell_bench_start ( bench );

	uint64_t hole = workshop::journal_create ( bench.doc );
	uint64_t cover = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, hole, "shape_2d" );
	workshop::journal_add ( bench.doc, cover, "shape_2d" );
	shell_bench_open ( bench );
	line.add ( "entity_cut outside=true by=@" ).natural ( hole ).add ( " ids=@" ).natural ( cover );
	workshop::shell_act ( made, line.get ( ) );
	box.color = { 1.0f, 0.0f, 0.0f, 1.0f };
	lineup_put ( bench.game, workshop::journal_entity ( bench.doc, hole ), bench.game.types.scale_2d, hole_size, 8 );
	lineup_put ( bench.game, workshop::journal_entity ( bench.doc, cover ), bench.game.types.scale_2d, cover_size, 8 );
	lineup_put ( bench.game, workshop::journal_entity ( bench.doc, cover ), bench.game.types.shape_2d, &box, sizeof ( box ) );
	made.selected = 0;
	made.chosen.clear ( );
	made.scene.camera.scale = 10.0;
	made.hiding.locked.push ( hole );
	workshop::views_scene_to_screen ( made.scene.camera, 0.0f, 0.0f, wide, high, 0.5, 0.5, at [ 0 ], at [ 1 ] );
	report.expect ( made.handles.cuts && workshop::views_scene_pick ( made, bench.game, 0.0f, 0.0f, wide, high, at [ 0 ], at [ 1 ] ) == 0, "a click in the hole passes through what is cut" );
	report.same ( static_cast < int64_t > ( workshop::views_scene_pick ( made, bench.game, 0.0f, 0.0f, wide, high, at [ 0 ] + 15.0f, at [ 1 ] ) ), static_cast < int64_t > ( cover ), "one beside it picks it" );

	gpu::device on = reference_device_open ( report );
	int32_t place = ( static_cast < int32_t > ( at [ 1 ] ) * LINEUP_TEST_WIDTH + static_cast < int32_t > ( at [ 0 ] ) ) * 4;

	for ( int32_t i = 0; gpu::device_valid ( on ) && i < 2; i++ ) {

		stock::list < uint8_t > pixels;
		stock::text why;

		if ( i == 1 )
			workshop::shell_act ( made, "scene_cuts shown=off" );

		bool drawn = graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, stencil_scene_fill, &made, pixels, why ) && place + 63 < pixels.count ( );

		report.expect ( drawn && pixels [ place + 60 ] == 255 && ( pixels [ place ] == 255 ) == ( i == 1 ), i == 0 ? "the 2D scene view draws the hole" : "and with the switch off it draws the art whole" );

	}

	gpu::device_close ( on );
	made.handles.cuts = false;
	report.same ( static_cast < int64_t > ( workshop::views_scene_pick ( made, bench.game, 0.0f, 0.0f, wide, high, at [ 0 ], at [ 1 ] ) ), static_cast < int64_t > ( cover ), "whole, it is picked anywhere" );

}

void tests::stencil_action_cuts_the_selected ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::writer line;
	lathe::cut_2d cut;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	uint64_t hole = workshop::journal_create ( bench.doc );
	uint64_t cover = workshop::journal_create ( bench.doc );

	line.add ( "entity_cut outside=true by=@" ).natural ( hole ).add ( " ids=@" ).natural ( cover );

	workshop::action_result done = workshop::actions_command ( registry, at, line.get ( ) );
	world::entity stencil = workshop::journal_entity ( bench.doc, hole );
	world::entity one = workshop::journal_entity ( bench.doc, cover );
	const world::world& in = *bench.doc.in;

	report.expect ( done.fine && world::cells_read ( in, one, in.types.cut_2d, cut ) && cut.outside && stock::bytes_equal ( &cut.by, &stencil, sizeof ( stencil ) ), "the entity is cut by the other, outside it" );
	report.expect ( world::world_has ( in, stencil, in.types.stencil_2d ), "which is made a stencil" );
	line.clear ( );
	line.add ( "entity_cut by=@" ).natural ( hole ).add ( " ids=@" ).natural ( hole );
	report.expect ( !workshop::actions_command ( registry, at, line.get ( ) ).fine, "an entity is not cut by itself" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_cut by=@999999" ).fine, "nor by one that is not there" );

}

void tests::stencil_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::stencil_2d stencil;
	lathe::cut_2d cut;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* first = world::types_at ( game.types, game.types.stencil_2d );
	const world::type_record* second = world::types_at ( game.types, game.types.cut_2d );

	report.expect ( first && first->size == static_cast < int32_t > ( sizeof ( stencil ) ) && stock::bytes_equal ( first->defaults.data ( ), &stencil, sizeof ( stencil ) ), "stencil_2d has the same size and defaults in the engine and the SDK" );
	report.expect ( second && second->size == static_cast < int32_t > ( sizeof ( cut ) ) && stock::bytes_equal ( second->defaults.data ( ), &cut, sizeof ( cut ) ), "and so has cut_2d" );
	report.expect ( code::model_find_type ( mirror, stock::text ( "lathe::stencil_2d" ), stock::text ( ) ) >= 0 && code::model_find_type ( mirror, stock::text ( "lathe::cut_2d" ), stock::text ( ) ) >= 0, "and the generator knows both" );

}

void tests::stencil_tests ( suite& into ) {

	into.add ( "stencil_shows_inside_or_outside", stencil_shows_inside_or_outside );
	into.add ( "stencil_edges_are_soft_or_hard", stencil_edges_are_soft_or_hard );
	into.add ( "stencil_cuts_all_under_an_entity", stencil_cuts_all_under_an_entity );
	into.add ( "stencil_gone_or_off_leaves_it_whole", stencil_gone_or_off_leaves_it_whole );
	into.add ( "stencil_sheaves_and_pictures_cut_alike", stencil_sheaves_and_pictures_cut_alike );
	into.add ( "stencil_past_the_most_draws_whole", stencil_past_the_most_draws_whole );
	into.add ( "stencil_is_cut_by_another", stencil_is_cut_by_another );
	into.add ( "stencil_most_is_a_setting", stencil_most_is_a_setting );
	into.add ( "stencil_trims_the_shadow_when_asked", stencil_trims_the_shadow_when_asked );
	into.add ( "stencil_scene_view_shows_the_cut", stencil_scene_view_shows_the_cut );
	into.add ( "stencil_action_cuts_the_selected", stencil_action_cuts_the_selected );
	into.add ( "stencil_types_match_the_sdk", stencil_types_match_the_sdk );

}
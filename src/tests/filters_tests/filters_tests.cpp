#include "tests/filters_tests/filters_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/filtering/filtering.h"
#include "play/singling/singling.h"
#include "play/solids/solids.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"

bool tests::filters_begin ( check& report, materials_case& one ) {

	bool written = materials_begin ( report, one )
		&& materials_write ( one, "gray.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 1 1 1\nglow_strength 0.25\n" )
		&& materials_write ( one, "invert.shade", "float3 filter ( float3 color, filter_place at ) {\n\treturn 1.0 - color;\n}\n" )
		&& materials_write ( one, "own.shade", "float3 filter ( float3 color, filter_place at ) {\n\treturn color * at.own.x;\n}\n" )
		&& materials_write ( one, "far.shade", "float3 filter ( float3 color, filter_place at ) {\n\treturn float3 ( saturate ( distance_at ( at.uv ) / 10.0 ), at.uv.x, at.size.y / 128.0 );\n}\n" );

	one.light.output = MESH_OUTPUT_LIT;

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun_color [ c ] = 0.0f;
		one.light.ambient [ c ] = 0.0f;

	}

	return report.expect ( written, "a glowing material and three filters are written" );

}

void tests::filters_add ( materials_case& one, const char* file, bool light, float share ) {

	graphics::filter_item made;

	made.file = stock::name ( file );
	made.light = light;
	made.share = share;
	made.own [ 0 ] = 0.5f;
	one.filters.push ( made );

}

void tests::filters_change_the_picture ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && filters_begin ( report, one ) ) {

		const filters_try cases [ 5 ] = {

			{ 0, 1.0f, false, 137, "a quarter of white light is shown as 137" },
			{ 1, 1.0f, false, 118, "a filter turns it into 255 - 137" },
			{ 1, 0.5f, false, 128, "half of it shows halfway between" },
			{ 2, 1.0f, false, 59, "a second one halves what the first made" },
			{ 2, 1.0f, true, 187, "and the other way round, the half is turned over" }

		};

		one.items.push ( materials_pane ( "gray.material", 1.0f, 0.0f ) );

		for ( const filters_try& each : cases ) {

			one.filters.clear ( );

			for ( int32_t i = 0; i < each.count; i++ )
				filters_add ( one, ( i == 0 ) == each.turned ? "own.shade" : "invert.shade", false, each.share );

			if ( materials_draw ( report, on, one, pixels ) )
				report.expect ( materials_near ( pixels, 32, each.wanted, each.wanted, each.wanted, 1 ), each.words );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::filters_change_the_light ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && filters_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "gray.material", 1.0f, 0.0f ) );
		filters_add ( one, "own.shade", true, 1.0f );
		one.filters [ 0 ].own [ 0 ] = 2.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 32, 188, 188, 188, 1 ), "twice the light, a half of white, is shown as 188" );

		filters_add ( one, "own.shade", true, 1.0f );
		filters_add ( one, "own.shade", true, 1.0f );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 32, 99, 99, 99, 1 ), "and halved twice more, an eighth is shown as 99" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::filters_know_how_far_things_are ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && filters_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "gray.material", 1.0f, -1.0f ) );
		filters_add ( one, "far.shade", false, 1.0f );

		if ( materials_draw ( report, on, one, pixels ) ) {

			const uint8_t* middle = pixels.data ( ) + ( 32 * MATERIALS_TEST_SIZE + 32 ) * 4;
			const uint8_t* corner = pixels.data ( ) + ( 2 * MATERIALS_TEST_SIZE + 2 ) * 4;

			report.expect ( stock::abs ( middle [ 0 ] - 102 ) <= 1 && corner [ 0 ] == 255, stock::writer ( ).add ( "a pane 4 m away is 4 of 10 m, shown as " ).number ( middle [ 0 ] ).add ( " for 102, and open sky is farther than that" ).get ( ) );
			report.expect ( stock::abs ( middle [ 1 ] - 130 ) <= 1 && stock::abs ( middle [ 2 ] - 128 ) <= 1, "the middle is halfway across a picture 64 high" );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::filters_are_painted_by_graphs ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const char* invert = "lathe wires 1\n@1 filter 0 0\n@1 color from @2\n@2 invert 0 0\n@2 a from @3\n@3 seen 0 0\n";
	const char* far = "lathe wires 1\n@1 filter 0 0\n@1 color from @2 three\n@2 join 0 0\n@2 x from @3\n@2 y from @5 x\n@2 z from @7\n@3 formula 0 0\n@3 formula \"saturate ( meters / 10.0 )\"\n@3 meters from @4\n@4 ahead 0 0\n@5 split 0 0\n@5 all from @6 uv\n@6 screen 0 0\n@7 formula 0 0\n@7 formula \"size.y / 128.0\"\n@7 size from @6 size\n";

	if ( gpu::device_valid ( on ) && filters_begin ( report, one ) && report.expect ( materials_write ( one, "invert.wires", invert ) && materials_write ( one, "far.wires", far ), "two graphs with a filter node are written" ) ) {

		one.items.push ( materials_pane ( "gray.material", 1.0f, -1.0f ) );
		filters_add ( one, "invert.wires", false, 1.0f );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 32, 118, 118, 118, 1 ), "a graph turns 137 into 255 - 137" );

		one.filters.clear ( );
		filters_add ( one, "far.wires", false, 1.0f );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 32, 102, 130, 128, 1 ), "and another shows 4 of 10 meters, halfway across, 64 high" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::filters_know_what_is_marked ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && filters_begin ( report, one ) && report.expect ( materials_write ( one, "marks.shade", "float3 filter ( float3 color, filter_place at ) {\n\tif ( mark_at ( at.uv ) != 5u )\n\t\treturn float3 ( 0.0 );\n\tbool hidden = mark_distance_at ( at.uv ) > distance_at ( at.uv ) + 0.1;\n\treturn hidden ? float3 ( 1.0, 0.0, 0.0 ) : float3 ( 0.0, 1.0, 0.0 );\n}\n" ), "a filter that reads marks is written" ) ) {

		one.items.push ( materials_pane ( "gray.material", 1.0f, -1.0f ) );
		one.items.push ( materials_pane ( "gray.material", 1.0f, 0.0f ) );
		one.items [ 0 ].mark = 5;
		one.items [ 1 ].model [ 12 ] = -0.5f;
		filters_add ( one, "marks.shade", false, 1.0f );

		if ( materials_draw ( report, on, one, pixels ) ) {

			int32_t wrong = 0;

			for ( int32_t x = 0; x < MATERIALS_TEST_SIZE; x++ ) {

				bool marked = x >= 20 && x < 44;

				wrong += materials_near ( pixels, x, marked && x < 32 ? 255 : 0, marked && x >= 32 ? 255 : 0, 0, 1 ) ? 0 : 1;

			}

			report.same ( wrong, 0, "a marked pane is found over 24 columns, 12 of them behind another pane" );

		}

		one.items [ 0 ].mark = 0;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 40, 0, 0, 0, 0 ), "with nothing marked the filter finds nothing" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::filters_marks_come_from_the_components ( check& report ) {

	world::world game;
	lathe::mark_3d mark;
	lathe::mesh_3d mesh;
	graphics::solid_batch kept;
	stock::list < graphics::mesh_item > found;

	world::world_start ( game );

	for ( int32_t i = 0; i < 2; i++ ) {

		world::entity one = world::world_create ( game );

		mark.number = 99;
		stock::bytes_copy ( world::world_add ( game, one, game.types.mesh_3d ), &mesh, sizeof ( mesh ) );

		if ( i == 1 )
			stock::bytes_copy ( world::world_add ( game, one, game.types.mark_3d ), &mark, sizeof ( mark ) );

	}

	play::solids_gather ( game, kept );
	play::singling_gather ( game, { }, 2, found );
	report.expect ( found.empty ( ), "a camera that leaves out its layer does not draw a marked mesh" );
	play::singling_gather ( game, { }, LATHE_LAYERS_ALL, found );
	report.expect ( graphics::batches_count ( kept ) == 1 && found.count ( ) == 1 && found [ 0 ].mark == MESH_MARKS_MOST, "a marked mesh is drawn on its own, once, with a number held to 63" );

}

void tests::filters_say_what_is_wrong ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	graphics::paint_program read;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && filters_begin ( report, one ) && report.expect ( materials_write ( one, "typo.shade", "float3 filter ( float3 color, filter_place at ) {\n\treturn colour;\n}\n" ) && materials_write ( one, "bound.shade", "[material] texture2d mask;\n\nfloat3 filter ( float3 color, filter_place at ) {\n\treturn load ( mask, int2 ( 0, 0 ), 0 ).rgb;\n}\n" ), "two broken filters are written" ) ) {

		report.expect ( !graphics::filters_compile ( one.root, stock::text ( "typo.shade" ), read ) && read.problem.starts ( "typo.shade, line 2: " ), read.problem.get ( ) );
		report.expect ( !graphics::filters_compile ( one.root, stock::text ( "bound.shade" ), read ) && read.problem.starts ( "bound.shade: mask cannot be bound" ), read.problem.get ( ) );
		report.expect ( !graphics::filters_compile ( one.root, stock::text ( "lost.shade" ), read ) && read.problem.starts ( "lost.shade: " ), read.problem.get ( ) );
		one.items.push ( materials_pane ( "gray.material", 1.0f, 0.0f ) );
		filters_add ( one, "typo.shade", false, 1.0f );
		filters_add ( one, "invert.shade", false, 1.0f );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 32, 118, 118, 118, 1 ), "a broken filter is left out and the next one still works" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::filters_come_from_the_components ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	stock::list < graphics::filter_item > found;
	lathe::camera_3d lens;
	lathe::zone_3d zone;
	const char* files [ 4 ] = { "all.shade", "mine.shade", "other.shade", "zone.shade" };
	const int32_t orders [ 4 ] = { 5, 2, 0, 1 };

	world::world_start ( game );

	for ( int32_t i = 0; i < 4; i++ ) {

		world::entity one = world::world_create ( game );
		lathe::filter_3d filter;
		world::store_handle handle;

		filter.order = orders [ i ];
		filter.share = 0.5f;
		world::store_text_set ( game.data, handle, files [ i ] );
		stock::bytes_copy ( &filter.file, &handle, sizeof ( handle ) );
		stock::bytes_copy ( world::world_add ( game, one, game.types.filter_3d ), &filter, sizeof ( filter ) );

		if ( i == 1 || i == 2 )
			stock::bytes_copy ( world::world_add ( game, one, game.types.camera_3d ), &lens, sizeof ( lens ) );

		if ( i == 1 )
			eye.camera = world::scene_key ( game, one ) + 1;

		if ( i == 3 )
			stock::bytes_copy ( world::world_add ( game, one, game.types.zone_3d ), &zone, sizeof ( zone ) );

	}

	eye.place = { 2.5, 0.0, 0.0 };
	play::filtering_gather ( game, eye, found );
	report.expect ( found.count ( ) == 3 && found [ 0 ].file == stock::name ( "zone.shade" ) && found [ 1 ].file == stock::name ( "mine.shade" ) && found [ 2 ].file == stock::name ( "all.shade" ), "a camera takes its own filters and those on no camera, lowest order first" );
	report.expect ( found.count ( ) == 3 && stock::abs ( found [ 0 ].share - 0.25f ) < 0.001f && found [ 1 ].share == 0.5f, "a zone's filter comes in over its soft edge: half of a half at half a meter out" );
	eye.place = { 9.0, 0.0, 0.0 };
	found.clear ( );
	play::filtering_gather ( game, eye, found );
	report.same ( found.count ( ), 2, "and is not drawn at all outside it" );

	graphics::scene_keep kept;

	for ( int32_t frame = 0; frame < 3; frame++ )
		play::drawing_scene_view ( game, eye, 1.0f, kept );

	report.same ( kept.view.filters.count ( ), 2, "a view kept from frame to frame has each filter once" );

}

void tests::filters_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && filters_begin ( report, one ) && report.expect ( materials_write ( one, "marked.shade", "float3 filter ( float3 color, filter_place at ) {\n\treturn color * ( 0.5 + 0.1 * float ( mark_at ( at.uv ) ) ) * saturate ( mark_distance_at ( at.uv ) / 5.0 );\n}\n" ), "and one that reads marks" );

	if ( drawn ) {

		one.items.push ( materials_pane ( "gray.material", 1.0f, -1.0f ) );
		filters_add ( one, "own.shade", true, 1.0f );
		filters_add ( one, "far.shade", false, 0.5f );
		filters_add ( one, "invert.shade", false, 1.0f );
		filters_add ( one, "marked.shade", false, 1.0f );
		one.items [ 0 ].mark = 3;
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "filters_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 2 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "four filters over a pane are within 2 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::filters_tests ( suite& into ) {

	into.add ( "filters_change_the_picture", filters_change_the_picture );
	into.add ( "filters_change_the_light", filters_change_the_light );
	into.add ( "filters_know_how_far_things_are", filters_know_how_far_things_are );
	into.add ( "filters_are_painted_by_graphs", filters_are_painted_by_graphs );
	into.add ( "filters_know_what_is_marked", filters_know_what_is_marked );
	into.add ( "filters_marks_come_from_the_components", filters_marks_come_from_the_components );
	into.add ( "filters_say_what_is_wrong", filters_say_what_is_wrong );
	into.add ( "filters_come_from_the_components", filters_come_from_the_components );
	into.add ( "filters_match_on_the_graphics_card", filters_match_on_the_graphics_card );

}
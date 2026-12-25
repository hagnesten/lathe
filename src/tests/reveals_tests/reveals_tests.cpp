#include "tests/reveals_tests/reveals_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "tests/coarsening_tests/coarsening_tests.h"
#include "graphics/reveals/reveals.h"
#include "workshop/revealing/revealing.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::reveals_begin ( check& report, materials_case& one ) {

	return materials_begin ( report, one ) && report.expect ( materials_write ( one, "one.material", "lathe material 1\ncolor 0.2 0.4 0.8 1\nglow 0.6 0.2 0.0 1\nmetal 0.25\nrough 0.5\n" ) && materials_write ( one, "two.material", "lathe material 1\ncolor 0.9 0.1 0.1 1\nmetal 1\nrough 0.5\n" ), "two materials are written" );

}

bool tests::reveals_near_step ( const stock::list < uint8_t >& pixels, int32_t step ) {

	const float* color = graphics::reveals_colors [ step ];

	return materials_near ( pixels, MATERIALS_TEST_SIZE / 2, static_cast < int32_t > ( color [ 0 ] * 255.0f + 0.5f ), static_cast < int32_t > ( color [ 1 ] * 255.0f + 0.5f ), static_cast < int32_t > ( color [ 2 ] * 255.0f + 0.5f ), 3 );

}

void tests::reveals_show_what_a_material_says ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	const int32_t expected [ 7 ] [ 4 ] = {
		{ graphics::REVEAL_COLOR, 51, 102, 204 },
		{ graphics::REVEAL_GLOW, 153, 51, 0 },
		{ graphics::REVEAL_METAL, 64, 64, 64 },
		{ graphics::REVEAL_ROUGH, 128, 128, 128 },
		{ graphics::REVEAL_SHADE, 255, 255, 255 },
		{ graphics::REVEAL_NORMALS, 128, 128, 255 },
		{ graphics::REVEAL_FACETS, 128, 128, 255 }
	};

	if ( gpu::device_valid ( on ) && reveals_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "one.material", 1.0f, 0.0f ) );
		one.items [ 0 ].metal = 1.0f;
		one.items [ 0 ].rough = 1.0f;

		for ( const int32_t ( &row ) [ 4 ] : expected ) {

			one.light.output = row [ 0 ];

			if ( !materials_draw ( report, on, one, pixels ) )
				break;

			stock::writer said;

			said.add ( "part " ).number ( row [ 0 ] ).add ( " shows the number in the file as it stands there: " );
			materials_say_a_pixel ( pixels, MATERIALS_TEST_SIZE / 2, said );
			report.expect ( materials_near ( pixels, MATERIALS_TEST_SIZE / 2, row [ 1 ], row [ 2 ], row [ 3 ], 1 ), said.get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::reveals_show_light_alone ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ] [ 2 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && reveals_begin ( report, one ) ) {

		const int32_t outputs [ 2 ] = { MESH_OUTPUT_LIT, graphics::REVEAL_GRAY };
		bool drawn = true;

		for ( int32_t i = 0; drawn && i < 4; i++ ) {

			one.items.clear ( );
			one.items.push ( materials_pane ( i % 2 == 0 ? "one.material" : "two.material", 1.0f, 0.0f ) );
			one.light.output = outputs [ i / 2 ];
			drawn = materials_draw ( report, on, one, pixels [ i / 2 ] [ i % 2 ] );

		}

		if ( drawn ) {

			report.expect ( materials_apart ( pixels [ 0 ] [ 0 ], pixels [ 0 ] [ 1 ] ) > 50, "a blue glowing pane and a red metal one look different when lit" );
			report.expect ( materials_apart ( pixels [ 1 ] [ 0 ], pixels [ 1 ] [ 1 ] ) == 0 && pixels [ 1 ] [ 0 ] [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + MATERIALS_TEST_SIZE / 2 ) * 4 ] > 50, "and the same to the last bit when the light alone is shown" );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::reveals_count_rings_lamps_and_levels ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && reveals_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "one.material", 1.0f, 0.0f ) );
		one.light.output = graphics::REVEAL_RINGS;
		report.expect ( materials_draw ( report, on, one, pixels ) && reveals_near_step ( pixels, 0 ), "without shadows no ring is shown" );
		one.light.sun_shadows = true;
		one.light.shadow_reach = 10.0f;
		report.expect ( materials_draw ( report, on, one, pixels ) && reveals_near_step ( pixels, 1 ), "a pane 3 m away lies in the first ring" );
		one.light.sun_shadows = false;
		one.light.output = graphics::REVEAL_LAMPS;

		const int32_t counts [ 4 ] = { 0, 1, 3, 40 };
		const int32_t steps [ 4 ] = { 0, 1, 2, 6 };

		for ( int32_t i = 0; i < 4; i++ ) {

			while ( one.light.lamps.count ( ) < counts [ i ] ) {

				graphics::mesh_lamp lamp;

				lamp.position [ 2 ] = 1.0f;
				lamp.range = 5.0f;
				one.light.lamps.push ( lamp );

			}

			report.expect ( materials_draw ( report, on, one, pixels ) && reveals_near_step ( pixels, steps [ i ] ), stock::writer ( ).number ( counts [ i ] ).add ( " lamps that reach a pixel show step " ).number ( steps [ i ] ).get ( ) );

		}

		graphics::mesh_item ball;

		ball.file = stock::name ( "ball.obj" );
		one.light.lamps.clear ( );
		one.items.clear ( );
		one.items.push ( ball );
		one.light.output = graphics::REVEAL_LEVELS;
		one.detail.error = 0.0f;

		if ( report.expect ( coarsening_write ( one, "ball.obj" ), "a ball is written" ) ) {

			report.expect ( materials_draw ( report, on, one, pixels, 2 ) && reveals_near_step ( pixels, 0 ), "a model drawn whole shows step 0" );
			one.detail.error = 64.0f;

			bool drawn = materials_draw ( report, on, one, pixels, 2 );
			const uint8_t* at = pixels.data ( ) + ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + MATERIALS_TEST_SIZE / 2 ) * 4;
			const float* last = graphics::reveals_colors [ one.levels ];
			float share = drawn ? static_cast < float > ( at [ 0 ] ) / ( last [ 0 ] * 255.0f ) : 0.0f;

			report.expect ( one.levels >= 3 && share > 0.75f && share < 1.01f && stock::abs ( at [ 1 ] - share * last [ 1 ] * 255.0f ) < 3.0f && stock::abs ( at [ 2 ] - share * last [ 2 ] * 255.0f ) < 3.0f, stock::writer ( ).add ( "one that may be far off shows its last level, " ).number ( one.levels ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::reveals_draw_the_edges_of_triangles ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && reveals_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "one.material", 1.0f, 0.0f ) );
		one.light.output = graphics::REVEAL_COLOR;

		bool drawn = materials_draw ( report, on, one, pixels [ 0 ] );

		one.light.output = graphics::REVEAL_EDGES;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ] );

		int32_t filled = 0;
		int32_t lines = 0;

		for ( int32_t p = 0; drawn && p < pixels [ 0 ].count ( ); p += 4 ) {

			filled += pixels [ 0 ] [ p + 2 ] > 150 ? 1 : 0;
			lines += pixels [ 1 ] [ p + 2 ] > 150 ? 1 : 0;

		}

		report.expect ( drawn && lines > 0 && lines * 4 < filled, stock::writer ( ).add ( "the edges of a pane light " ).number ( lines ).add ( " pixels where the whole pane lights " ).number ( filled ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::reveals_count_what_is_drawn_over ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && reveals_begin ( report, one ) ) {

		one.light.output = graphics::REVEAL_LAYERS;

		for ( int32_t step = 1; step <= 3; step++ ) {

			float color [ 4 ];

			while ( one.items.count ( ) < 1 << ( step - 1 ) )
				one.items.push ( materials_pane ( "one.material", 1.0f, static_cast < float > ( one.items.count ( ) ) * 0.1f ) );

			graphics::reveals_step_color ( graphics::REVEAL_LAYERS, step + 1, color );

			if ( !materials_draw ( report, on, one, pixels ) )
				break;

			stock::writer said;

			said.number ( one.items.count ( ) ).add ( " thin boxes behind each other show the color the key gives their fronts and backs: " );
			materials_say_a_pixel ( pixels, MATERIALS_TEST_SIZE / 2, said );
			report.expect ( materials_near ( pixels, MATERIALS_TEST_SIZE / 2, static_cast < int32_t > ( color [ 0 ] * 255.0f + 0.5f ), static_cast < int32_t > ( color [ 1 ] * 255.0f + 0.5f ), static_cast < int32_t > ( color [ 2 ] * 255.0f + 0.5f ), 3 ), said.get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::reveals_are_picked_in_the_scene_view ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	made.scene.space = true;
	made.scene.chosen = true;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* choice = shell_node ( made, gui::node_kind::CHOICE, "Lit" );
	const gui::node* stats = shell_node ( made, gui::node_kind::SELECTABLE, "Stats" );

	if ( !report.expect ( choice && stats, "the 3D Scene view's tools hold a choice of what to show" ) )
		return;

	report.expect ( choice->height == stats->height && choice->y == stats->y, "as tall as the tools beside it and on their line" );
	report.expect ( !shell_node ( made, gui::node_kind::SWATCH, nullptr ), "the finished picture needs no key" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "scene_show part=smell" ).fine && made.scene_part == 0, "a part there is not is refused" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "scene_show part=lamps" ).fine && workshop::revealing_rows [ made.scene_part ].output == graphics::REVEAL_LAMPS, "scene_show picks one by its name" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	int32_t swatches = 0;
	float ended = 0.0f;
	bool even = true;

	for ( int32_t i = 0; i + 1 < made.ui.nodes.count ( ); i++ ) {

		const gui::node& swatch = made.ui.nodes [ i ];
		const gui::node& words = made.ui.nodes [ i + 1 ];

		if ( swatch.kind != gui::node_kind::SWATCH || swatch.width != REVEALING_SWATCH )
			continue;

		even = even && swatch.height == REVEALING_SWATCH && stock::abs ( swatch.y + swatch.height * 0.5f - words.y - words.height * 0.5f ) <= 0.5f && words.words == workshop::revealing_step_words ( graphics::REVEAL_LAMPS, swatches );
		even = even && ( swatches == 0 || stock::abs ( swatch.x - ended - ( words.x - swatch.x - swatch.width ) * 2.0f ) <= 0.5f );
		ended = words.x + words.width;
		swatches++;

	}

	report.expect ( swatches == REVEAL_STEPS && even, stock::writer ( ).add ( "a key names all " ).number ( swatches ).add ( " colors, each centered on its words and twice as far from the ones beside it" ).get ( ) );
	report.expect ( workshop::revealing_step_words ( graphics::REVEAL_LAMPS, 3 ) == "4-7" && workshop::revealing_step_words ( graphics::REVEAL_LAMPS, 6 ) == "32+" && workshop::revealing_step_words ( graphics::REVEAL_LEVELS, 0 ) == "Whole" && workshop::revealing_step_words ( graphics::REVEAL_RINGS, 2 ) == "Ring 2", "in plain words" );

	graphics::scene_view view;

	view.light.sky = true;
	workshop::revealing_view ( 1, view );
	report.expect ( view.light.output == graphics::REVEAL_GRAY && view.light.sky, "the light alone keeps the sky's light" );
	workshop::revealing_view ( made.scene_part, view );
	report.expect ( view.light.output == graphics::REVEAL_LAMPS && !view.light.sky, "the other parts leave the sky out" );
	view.clear [ 0 ] = 0.5f;
	workshop::revealing_view ( made.scene_part, view );
	report.expect ( view.clear [ 0 ] == 0.5f, "and keep the background" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "scene_show part=layers" ).fine, "overdraw is picked by its name" );
	workshop::revealing_view ( made.scene_part, view );
	report.expect ( view.clear [ 0 ] == 0.0f && view.clear [ 1 ] == 0.0f && view.clear [ 2 ] == 0.0f, "overdraw counts up from black" );

}

void tests::reveals_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ] [ 2 ];
	const int32_t outputs [ 2 ] = { graphics::REVEAL_FACETS, graphics::REVEAL_LEVELS };
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && reveals_begin ( report, one ) && coarsening_write ( one, "ball.obj" );
	graphics::mesh_item ball;

	ball.file = stock::name ( "ball.obj" );
	one.items.push ( ball );

	for ( int32_t i = 0; drawn && i < 2; i++ ) {

		one.light.output = outputs [ i ];
		drawn = materials_draw ( report, on, one, pixels [ 0 ] [ i ], 2 );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "reveals_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		for ( int32_t i = 0; drawn && i < 2; i++ ) {

			one.light.output = outputs [ i ];
			drawn = materials_draw ( report, session.device, one, pixels [ 1 ] [ i ], 2 );

			for ( int32_t p = 0; drawn && p < pixels [ 0 ] [ i ].count ( ); p++ )
				off += stock::abs ( pixels [ 0 ] [ i ] [ p ] - pixels [ 1 ] [ i ] [ p ] ) > 3 ? 1 : 0;

		}

		gpu_end ( session );
		report.expect ( drawn && off <= pixels [ 0 ] [ 0 ].count ( ) / 100, stock::writer ( ).add ( "facets and levels are within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 32768 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::reveals_tests ( suite& into ) {

	into.add ( "reveals_show_what_a_material_says", reveals_show_what_a_material_says );
	into.add ( "reveals_show_light_alone", reveals_show_light_alone );
	into.add ( "reveals_count_rings_lamps_and_levels", reveals_count_rings_lamps_and_levels );
	into.add ( "reveals_draw_the_edges_of_triangles", reveals_draw_the_edges_of_triangles );
	into.add ( "reveals_count_what_is_drawn_over", reveals_count_what_is_drawn_over );
	into.add ( "reveals_are_picked_in_the_scene_view", reveals_are_picked_in_the_scene_view );
	into.add ( "reveals_match_on_the_graphics_card", reveals_match_on_the_graphics_card );

}
#include "tests/lamps_tests/lamps_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/materials_tests/materials_tests.h"
#include "tests/models_tests/models_tests.h"
#include "graphics/lamps/lamps.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/solids/solids.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

float tests::lamps_chance ( uint32_t& seed ) {

	seed = seed * 1664525u + 1013904223u;

	return static_cast < float > ( seed >> 8 ) / 16777216.0f;

}

void tests::lamps_scatter ( int32_t count, uint32_t seed, stock::list < graphics::mesh_lamp >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		graphics::mesh_lamp& lamp = out.push ( graphics::mesh_lamp ( ) );

		lamp.position [ 0 ] = lamps_chance ( seed ) * 80.0f - 40.0f;
		lamp.position [ 1 ] = lamps_chance ( seed ) * 12.0f - 6.0f;
		lamp.position [ 2 ] = lamps_chance ( seed ) * 90.0f - 80.0f;
		lamp.range = 0.5f + lamps_chance ( seed ) * 5.5f;

	}

}

int32_t tests::lamps_cell ( const graphics::lamp_grid& grid, const float* view_projection, const float* place ) {

	const float* m = view_projection;
	float clip [ 4 ] = { };
	float ahead = grid.ahead [ 3 ];

	for ( int32_t i = 0; i < 4; i++ )
		clip [ i ] = m [ i ] * place [ 0 ] + m [ 4 + i ] * place [ 1 ] + m [ 8 + i ] * place [ 2 ] + m [ 12 + i ];

	for ( int32_t i = 0; i < 3; i++ )
		ahead += place [ i ] * grid.ahead [ i ];

	int32_t x = static_cast < int32_t > ( stock::clamp ( ( clip [ 0 ] / clip [ 3 ] * 0.5f + 0.5f ) * static_cast < float > ( LAMPS_ACROSS ), 0.0f, static_cast < float > ( LAMPS_ACROSS - 1 ) ) );
	int32_t y = static_cast < int32_t > ( stock::clamp ( ( clip [ 1 ] / clip [ 3 ] * 0.5f + 0.5f ) * static_cast < float > ( LAMPS_DOWN ), 0.0f, static_cast < float > ( LAMPS_DOWN - 1 ) ) );
	int32_t slice = static_cast < int32_t > ( stock::clamp ( ( grid.flat ? ahead - grid.start : stock::log2 ( stock::max ( ahead, LAMPS_NEAR ) / LAMPS_NEAR ) ) * grid.steps, 0.0f, static_cast < float > ( LAMPS_DEEP - 1 ) ) );

	return ( slice * LAMPS_DOWN + y ) * LAMPS_ACROSS + x;

}

void tests::lamps_cells_hold_every_lamp_that_reaches_them ( check& report ) {

	const char* kinds [ 3 ] = { "a wide camera", "a turned narrow camera", "a camera without perspective" };
	const stock::vector3 eyes [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { 10.0f, 5.0f, 8.0f }, { 0.0f, 3.0f, 5.0f } };
	const stock::matrix4 lenses [ 3 ] = { stock::perspective ( stock::pi_float * 0.5f, 16.0f / 9.0f, 0.1f, 500.0f ), stock::perspective ( stock::pi_float / 6.0f, 1.0f, 0.1f, 500.0f ), stock::orthographic ( -12.0f, 12.0f, -8.0f, 8.0f, 0.1f, 500.0f ) };
	stock::list < graphics::mesh_lamp > lamps;
	graphics::lamp_grid grid;

	lamps_scatter ( 3000, 7u, lamps );

	for ( int32_t k = 0; k < 3; k++ ) {

		stock::matrix4 both = lenses [ k ] * stock::look_at ( eyes [ k ], { 0.0f, 0.0f, -20.0f }, { 0.0f, 1.0f, 0.0f } );
		float seen [ 16 ] = { };
		uint32_t seed = 99u + static_cast < uint32_t > ( k );
		int32_t points = 0;
		int32_t reached = 0;
		int32_t listed = 0;
		int32_t missed = 0;
		int32_t unsorted = 0;

		stock::bytes_copy ( seen, &both, 64 );
		graphics::lamps_sort ( seen, &eyes [ k ].x, lamps, grid );

		for ( int32_t p = 0; p < 40000; p++ ) {

			float place [ 3 ] = { lamps_chance ( seed ) * 80.0f - 40.0f, lamps_chance ( seed ) * 12.0f - 6.0f, lamps_chance ( seed ) * 90.0f - 80.0f };
			stock::vector4 shown = both * stock::vector4 { place [ 0 ], place [ 1 ], place [ 2 ], 1.0f };

			if ( shown.w <= 0.0f || stock::abs ( shown.x ) > shown.w || stock::abs ( shown.y ) > shown.w || shown.z < 0.0f || shown.z > shown.w )
				continue;

			int32_t cell = lamps_cell ( grid, seen, place );
			int32_t at = grid.starts [ cell ];
			int32_t end = grid.starts [ cell + 1 ];

			points++;
			listed += end - at;

			for ( int32_t i = at + 1; i < end; i++ )
				unsorted += grid.listed [ i ] <= grid.listed [ i - 1 ];

			for ( int32_t i = 0; i < lamps.count ( ); i++ ) {

				float dx = lamps [ i ].position [ 0 ] - place [ 0 ];
				float dy = lamps [ i ].position [ 1 ] - place [ 1 ];
				float dz = lamps [ i ].position [ 2 ] - place [ 2 ];

				if ( dx * dx + dy * dy + dz * dz >= lamps [ i ].range * lamps [ i ].range )
					continue;

				reached++;

				while ( at < end && grid.listed [ at ] < i )
					at++;

				missed += at == end || grid.listed [ at ] != i;

			}

		}

		stock::writer said;

		said.add ( "in " ).add ( kinds [ k ] ).add ( " " ).number ( missed ).add ( " of " ).number ( reached ).add ( " lamps that reach one of " ).number ( points ).add ( " points are missing from its cell" );
		report.expect ( points > 500 && reached > points && missed == 0 && unsorted == 0, said.get ( ) );
		said = stock::writer ( );
		said.add ( "a point in " ).add ( kinds [ k ] ).add ( " walks " ).number ( listed / stock::max ( points, 1 ) ).add ( " of 3000 lamps, where " ).number ( reached / stock::max ( points, 1 ) ).add ( " reach it" );
		report.expect ( listed < points * 60, said.get ( ) );

	}

}

void tests::lamps_lists_stay_within_their_room ( check& report ) {

	stock::matrix4 lens = stock::perspective ( stock::pi_float * 0.5f, 1.0f, 0.1f, 500.0f );
	const float eye [ 3 ] = { 0.0f, 0.0f, 0.0f };
	stock::list < graphics::mesh_lamp > lamps;
	graphics::lamp_grid grid;
	float seen [ 16 ] = { };

	stock::bytes_copy ( seen, &lens, 64 );
	graphics::lamps_sort ( seen, eye, lamps, grid );
	report.expect ( grid.ends.empty ( ) && graphics::lamps_bytes ( grid ) == 0, "a scene without lamps sends no cells" );
	lamps.resize ( 400 );

	for ( graphics::mesh_lamp& lamp : lamps )
		lamp.range = 10000.0f;

	graphics::lamps_sort ( seen, eye, lamps, grid );
	report.same ( grid.ends.count ( ), LAMPS_LISTED_MOST / LAMPS_CELLS, "lamps that reach every cell are kept, nearest first, until the lists are full" );
	report.expect ( grid.listed.count ( ) == grid.ends.count ( ) * LAMPS_CELLS && grid.starts [ LAMPS_CELLS ] == grid.listed.count ( ), "and every cell lists all that were kept" );

}

void tests::lamps_come_nearest_first ( check& report ) {

	int32_t wrong = 0;

	for ( int32_t count = 0; count < 70; count++ ) {

		stock::list < graphics::mesh_lamp > lamps;
		uint32_t seed = static_cast < uint32_t > ( count );
		uint64_t keys = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			graphics::mesh_lamp& lamp = lamps.push ( graphics::mesh_lamp ( ) );

			lamp.weight = stock::floor ( lamps_chance ( seed ) * 12.0f );
			lamp.key = static_cast < uint64_t > ( count - i );

		}

		play::drawing_lamps_order ( lamps );

		for ( int32_t i = 0; i < count; i++ ) {

			keys += lamps [ i ].key;
			wrong += i > 0 && ( lamps [ i ].weight < lamps [ i - 1 ].weight || ( lamps [ i ].weight == lamps [ i - 1 ].weight && lamps [ i ].key < lamps [ i - 1 ].key ) );

		}

		wrong += keys != static_cast < uint64_t > ( count ) * static_cast < uint64_t > ( count + 1 ) / 2;

	}

	report.same ( wrong, 0, "from none to 69 lamps, each comes once, nearest first, the stable id breaking ties" );

}

bool tests::lamps_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	graphics::scene_view& view = *static_cast < graphics::scene_view* > ( given );

	static_cast < void > ( list );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( LAMPS_TEST_SIZE ), static_cast < float > ( LAMPS_TEST_SIZE ) );

}

bool tests::lamps_draw ( check& report, gpu::device on, stock::list < uint8_t >& pixels ) {

	graphics::scene_view view;
	graphics::mesh_item floor;
	stock::matrix4 both = stock::orthographic ( -4.0f, 4.0f, -4.0f, 4.0f, 0.1f, 100.0f ) * stock::look_at ( { 0.0f, LAMPS_TEST_HEIGHT, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 wide = stock::scaling ( { 20.0f, 1.0f, 20.0f } );
	stock::text why;

	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( floor.model, &wide, 64 );
	view.eye [ 1 ] = LAMPS_TEST_HEIGHT;
	floor.shape = graphics::solid::PLANE;
	floor.rough = 1.0f;
	view.items.push ( floor );

	for ( int32_t i = 0; i < 3; i++ ) {

		view.light.sun_color [ i ] = 0.0f;
		view.light.ambient [ i ] = 0.0f;

	}

	for ( int32_t i = 0; i < LAMPS_TEST_ACROSS * LAMPS_TEST_ACROSS; i++ ) {

		graphics::mesh_lamp& lamp = view.light.lamps.push ( graphics::mesh_lamp ( ) );

		lamp.position [ 0 ] = -3.875f + static_cast < float > ( i % LAMPS_TEST_ACROSS ) * 0.25f;
		lamp.position [ 1 ] = 0.05f;
		lamp.position [ 2 ] = -3.875f + static_cast < float > ( i / LAMPS_TEST_ACROSS ) * 0.25f;
		lamp.range = 0.12f;

		for ( int32_t c = 0; c < 3; c++ )
			lamp.color [ c ] = c == i % 3 ? 2.0f : 0.0f;

	}

	return report.expect ( graphics::offscreen_draw ( on, LAMPS_TEST_SIZE, LAMPS_TEST_SIZE, nullptr, lamps_fill, &view, pixels, why ) && pixels.count ( ) == LAMPS_TEST_SIZE * LAMPS_TEST_SIZE * 4, why.empty ( ) ? "1024 lamps over a floor are drawn" : why.get ( ) );

}

void tests::lamps_by_the_thousand_light_the_ground ( check& report ) {

	gpu::device on = reference_device_open ( report );
	stock::list < uint8_t > pixels;

	if ( !gpu::device_valid ( on ) )
		return;

	if ( lamps_draw ( report, on, pixels ) ) {

		int32_t step = LAMPS_TEST_SIZE / LAMPS_TEST_ACROSS;
		int32_t wrong = 0;
		int32_t least = 255;

		for ( int32_t i = 0; i < LAMPS_TEST_ACROSS * LAMPS_TEST_ACROSS; i++ ) {

			const uint8_t* under = pixels.data ( ) + ( ( i / LAMPS_TEST_ACROSS * step + step / 2 ) * LAMPS_TEST_SIZE + i % LAMPS_TEST_ACROSS * step + step / 2 ) * 4;
			const uint8_t* between = pixels.data ( ) + ( ( i / LAMPS_TEST_ACROSS * step ) * LAMPS_TEST_SIZE + i % LAMPS_TEST_ACROSS * step ) * 4;

			least = stock::min ( least, static_cast < int32_t > ( under [ i % 3 ] ) );
			wrong += under [ ( i + 1 ) % 3 ] > 4 || under [ ( i + 2 ) % 3 ] > 4 || between [ 0 ] > 4 || between [ 1 ] > 4 || between [ 2 ] > 4;

		}

		stock::writer said;

		said.add ( "each of the 1024 lamps lights the ground under it in its own color, the dimmest at " ).number ( least );
		report.expect ( least > 100, said.get ( ) );
		report.same ( wrong, 0, "and nothing outside its range" );

	}

	gpu::device_close ( on );

}

void tests::lamps_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	stock::list < uint8_t > pixels [ 2 ];

	if ( !gpu_begin ( "lamps_match_on_the_graphics_card", report, session ) )
		return;

	bool drawn = lamps_draw ( report, session.device, pixels [ 0 ] );

	gpu_end ( session );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	if ( lamps_draw ( report, on, pixels [ 1 ] ) && drawn ) {

		int32_t apart = 0;

		for ( int32_t i = 0; i < pixels [ 0 ].count ( ); i++ )
			apart += stock::abs ( static_cast < int32_t > ( pixels [ 0 ] [ i ] ) - static_cast < int32_t > ( pixels [ 1 ] [ i ] ) ) > 2;

		report.expect ( apart < pixels [ 0 ].count ( ) / 200, stock::writer ( ).number ( apart ).add ( " values are more than 2 of 255 from the processor's picture" ).get ( ) );

	}

	gpu::device_close ( on );

}

void tests::lamps_light_only_their_layers ( check& report ) {

	const char* ways [ LAMPS_TEST_WAYS ] = { "a plain mesh", "a mesh with a material", "a see-through mesh", "a model", "a picture", "a crisp picture", "a mesh that stands still", "a bent model" };
	const uint32_t on_layers [ 4 ] = { 1, 2, 32768, 6 };
	const uint32_t lit_layers [ 4 ] = { 1, 1, 32768, 4 };
	const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
	const float plain [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const char* square = "v -0.5 -0.5 0\nv 0.5 -0.5 0\nv 0.5 0.5 0\nv -0.5 0.5 0\nvn 0 0 1\nf 1//1 2//1 3//1 4//1\n";
	materials_case one;
	stock::list < uint8_t > model;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	models_skin_glb ( false, model );

	bool written = materials_write ( one, "one.material", "lathe material 1\n" ) && materials_write ( one, "clear.material", "lathe material 1\nblend see_through\n" ) && materials_write ( one, "square.obj", square ) && materials_picture ( one, "white.tga", "aaaa", white, white ) && os::file_replace ( stock::path_join ( one.root, "body.glb" ), model ) == os::file_error::NONE;

	one.light.output = MESH_OUTPUT_LIT;
	report.expect ( written, "the materials, models and picture are written" );

	for ( int32_t way = 0; written && way < LAMPS_TEST_WAYS; way++ ) {

		int32_t wrong = 0;

		for ( int32_t k = 0; k < 8; k++ ) {

			bool sun = k < 4;
			bool lit = k % 4 != 1;
			graphics::mesh_item item = materials_pane ( way == 1 ? "one.material" : way == 2 ? "clear.material" : "", way == 7 ? 1.0f : 2.0f, 0.0f );
			graphics::mesh_lamp lamp;
			world::world game;
			stock::list < uint8_t > pixels;

			one.items.clear ( );
			one.kept = graphics::solid_batch ( );
			one.light.lamps.clear ( );
			one.light.sun_layers = lit_layers [ k % 4 ];
			lamp.position [ 2 ] = 2.0f;
			lamp.range = 8.0f;
			lamp.layers = lit_layers [ k % 4 ];
			item.layers = on_layers [ k % 4 ];

			for ( int32_t c = 0; c < 3; c++ )
				one.light.sun_color [ c ] = sun ? 1.0f : 0.0f;

			if ( !sun )
				one.light.lamps.push ( lamp );

			if ( way == 3 || way == 7 )
				item.file = stock::name ( way == 3 ? "square.obj" : "body.glb" );

			if ( way == 4 || way == 5 ) {

				item.shape = graphics::solid::CARD;
				item.picture = stock::name ( "white.tga" );
				item.crisp = way == 5;

			}

			if ( way == 6 ) {

				world::world_start ( game );

				world::entity made = materials_kept ( game, "", 0.0f, plain );

				reinterpret_cast < lathe::lit_3d* > ( world::world_add ( game, made, game.types.lit_3d ) )->layers = item.layers;
				play::solids_gather ( game, one.kept );

			} else {

				one.items.push ( item );

			}

			bool drawn = materials_draw ( report, on, one, pixels );
			int32_t shown = drawn ? pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + MATERIALS_TEST_SIZE / 2 ) * 4 ] : -1;

			wrong += lit ? shown < 60 : shown != 0;

		}

		report.same ( wrong, 0, stock::writer ( ).add ( ways [ way ] ).add ( " is lit by a sun and a lamp that share a layer with it, and black under ones that do not" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lamps_shade_only_by_their_casters ( check& report ) {

	const char* ways [ 5 ] = { "a plain mesh", "a model", "a picture", "a mesh that stands still", "a bent model" };
	const uint32_t masks [ 3 ] = { 65535, 2, 65533 };
	const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
	const float plain [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const char* square = "v -0.5 -0.5 0\nv 0.5 -0.5 0\nv 0.5 0.5 0\nv -0.5 0.5 0\nvn 0 0 1\nf 1//1 2//1 3//1 4//1\n";
	materials_case one;
	stock::list < uint8_t > model;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	models_skin_glb ( false, model );

	bool written = materials_write ( one, "square.obj", square ) && materials_picture ( one, "white.tga", "aaaa", white, white ) && os::file_replace ( stock::path_join ( one.root, "body.glb" ), model ) == os::file_error::NONE;

	one.light.output = MESH_OUTPUT_LIT;
	one.light.shadow_reach = 4.0f;
	one.light.rings = 1;
	one.light.sun [ 0 ] = 0.0f;
	one.light.sun [ 1 ] = -1.0f;
	one.light.sun [ 2 ] = -1.0f;
	report.expect ( written, "the models and picture are written" );

	for ( int32_t way = 0; written && way < 5; way++ ) {

		int32_t wrong = 0;

		for ( int32_t k = 0; k < 6; k++ ) {

			bool sun = k < 3;
			graphics::mesh_item caster = materials_pane ( "", way == 4 ? 0.4f : 0.6f, 1.0f );
			graphics::mesh_lamp lamp;
			world::world game;
			stock::list < uint8_t > pixels;

			one.items.clear ( );
			one.kept = graphics::solid_batch ( );
			one.light.lamps.clear ( );
			one.light.sun_shadows = sun;
			one.light.sun_casters = masks [ k % 3 ];
			lamp.position [ 1 ] = 2.0f;
			lamp.position [ 2 ] = 2.0f;
			lamp.range = 8.0f;
			lamp.shadows = true;
			lamp.casters = masks [ k % 3 ];
			caster.model [ 13 ] = 1.0f;
			caster.layers = 2;
			one.items.push ( materials_pane ( "", 2.0f, 0.0f ) );

			for ( int32_t c = 0; c < 3; c++ )
				one.light.sun_color [ c ] = sun ? 1.0f : 0.0f;

			if ( !sun )
				one.light.lamps.push ( lamp );

			if ( way == 1 || way == 4 )
				caster.file = stock::name ( way == 1 ? "square.obj" : "body.glb" );

			if ( way == 2 ) {

				caster.shape = graphics::solid::CARD;
				caster.picture = stock::name ( "white.tga" );

			}

			if ( way == 3 ) {

				const double place [ 3 ] = { 0.0, 1.0, 1.0 };
				const float scale [ 3 ] = { 0.6f, 0.6f, 0.01f };

				world::world_start ( game );

				world::entity made = materials_kept ( game, "", 1.0f, plain );

				stock::bytes_copy ( world::world_write ( game, made, game.types.position ), place, 24 );
				stock::bytes_copy ( world::world_write ( game, made, game.types.scale ), scale, 12 );
				reinterpret_cast < lathe::lit_3d* > ( world::world_add ( game, made, game.types.lit_3d ) )->layers = 2;
				play::solids_gather ( game, one.kept );

			} else {

				one.items.push ( caster );

			}

			bool drawn = materials_draw ( report, on, one, pixels );
			int32_t middle = drawn ? pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + MATERIALS_TEST_SIZE / 2 ) * 4 ] : -1;
			int32_t beside = drawn ? pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + 4 ) * 4 ] : -1;

			wrong += beside < 60 || ( k % 3 == 2 ? middle < 60 : middle != 0 );

		}

		report.same ( wrong, 0, stock::writer ( ).add ( ways [ way ] ).add ( " shades the wall behind it from a sun and a lamp that count its layer, and not from ones that leave it out" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lamps_take_layers_from_components ( check& report ) {

	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const uint32_t masks [ 2 ] = { 0, 12 };
	world::world game;
	graphics::solid_batch kept;
	graphics::mesh_light light;
	lathe::light_3d lamp;
	world::store_handle path;

	world::world_start ( game );

	world::entity still = materials_kept ( game, "", 0.0f, white );
	world::entity card = world::world_create ( game );
	world::entity body = world::world_create ( game );

	world::world_add ( game, card, game.types.sprite_3d );
	world::store_text_set ( game.data, path, "body.glb" );
	stock::bytes_copy ( world::world_add ( game, body, game.types.model_3d ), &path, 8 );

	for ( uint32_t mask : masks ) {

		stock::list < graphics::mesh_item > items;
		const world::entity all [ 3 ] = { still, card, body };
		uint32_t wanted = mask ? mask : 1;

		for ( world::entity one : all )
			if ( mask )
				reinterpret_cast < lathe::lit_3d* > ( world::world_add ( game, one, game.types.lit_3d ) )->layers = mask;

		play::solids_gather ( game, kept );
		play::drawing_sprites_gather ( game, { }, { 0.0f, 0.0f, -1.0f }, LATHE_LAYERS_ALL, items );
		play::drawing_files_gather ( game, { }, LATHE_LAYERS_ALL, items );

		bool fine = kept.used == 1 && items.count ( ) == 2 && items [ 0 ].layers == wanted && items [ 1 ].layers == wanted;

		for ( const graphics::solid_block& block : kept.blocks )
			for ( const graphics::solid_look& look : block.looks )
				fine = fine && look.layers == wanted;

		report.expect ( fine, mask ? "lit_3d puts a mesh, a sprite and a model on its layers" : "without lit_3d they are on the first layer" );

	}

	for ( int32_t k = 0; k < 2; k++ ) {

		world::entity one = world::world_create ( game );

		lamp.kind = k == 0 ? lathe::LIGHT_3D_SUN : lathe::LIGHT_3D_POINT;
		lamp.layers = k == 0 ? 5 : 9;
		lamp.casters = k == 0 ? 6 : 10;
		stock::bytes_copy ( world::world_add ( game, one, game.types.light_3d ), &lamp, sizeof ( lamp ) );

	}

	play::drawing_light ( game, { }, { }, light );
	report.expect ( light.sun_layers == 5 && light.lamps.count ( ) == 1 && light.lamps [ 0 ].layers == 9 && light.sun_casters == 6 && light.lamps [ 0 ].casters == 10, "and a sun and a lamp keep the layers and casters of their light_3d" );

}

void tests::lamps_tests ( suite& into ) {

	into.add ( "lamps_cells_hold_every_lamp_that_reaches_them", lamps_cells_hold_every_lamp_that_reaches_them );
	into.add ( "lamps_lists_stay_within_their_room", lamps_lists_stay_within_their_room );
	into.add ( "lamps_come_nearest_first", lamps_come_nearest_first );
	into.add ( "lamps_by_the_thousand_light_the_ground", lamps_by_the_thousand_light_the_ground );
	into.add ( "lamps_light_only_their_layers", lamps_light_only_their_layers );
	into.add ( "lamps_shade_only_by_their_casters", lamps_shade_only_by_their_casters );
	into.add ( "lamps_take_layers_from_components", lamps_take_layers_from_components );
	into.add ( "lamps_match_on_the_graphics_card", lamps_match_on_the_graphics_card );

}
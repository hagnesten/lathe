#include "tests/flats_tests/flats_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "play/drawing/drawing.h"
#include "play/flattening/flats/flats.h"
#include "play/tiling/tiling.h"
#include "graphics/slices/slices.h"
#include "graphics/offscreen/offscreen.h"
#include "workshop/actions/actions.h"
#include "code/reflect/model/model.h"
#include "world/store/store.h"
#include "world/scenes/scenes.h"
#include "image/png/png.h"
#include "image/picture/picture.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "sdk/lathe/lathe.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"

bool tests::flats_folder ( check& report, stock::text& root ) {

	return report.expect ( os::folder_temp_make ( "lathe-flats", root ) == os::file_error::NONE, "a temporary folder is made" );

}

void tests::flats_picture ( const stock::text& root, const char* name, int32_t width, int32_t height, const uint8_t* rgba ) {

	image::picture made;
	stock::list < uint8_t > png;

	made.create ( width, height, image::layout::RGBA8 );
	stock::bytes_copy ( made.pixels, rgba, width * height * 4 );
	image::png_write ( made, png );
	os::file_replace ( stock::path_join ( root, name ), png.data ( ), png.count ( ) );

}

world::entity tests::flats_map ( world::world& game, double x, double y, double z, const char* picture, int32_t tiles, float thickness ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { x, y, z };
	lathe::tile_map_2d map;
	lathe::flat_3d flat;
	world::store_handle named;
	world::store_handle cells;
	stock::list < uint8_t > bytes;
	uint16_t head [ 2 ] = { static_cast < uint16_t > ( tiles ), 1 };
	uint16_t full = 1;

	bytes.add ( reinterpret_cast < const uint8_t* > ( head ), 4 );

	for ( int32_t t = 0; t < tiles; t++ )
		bytes.add ( reinterpret_cast < const uint8_t* > ( &full ), 2 );

	world::store_text_set ( game.data, named, picture );
	world::store_put ( game.data, cells, bytes.data ( ), bytes.count ( ) );
	stock::bytes_copy ( &map.picture, &named, 8 );
	stock::bytes_copy ( &map.cells, &cells, 8 );
	map.width = static_cast < uint32_t > ( tiles );
	map.height = 1;
	flat.thickness = thickness;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.tile_map_2d ), &map, sizeof ( map ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.flat_3d ), &flat, sizeof ( flat ) );

	return one;

}

world::entity tests::flats_solid ( world::world& game, double x, double y, double z, float size, uint32_t shape, const float* color ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { x, y, z };
	const float scaled [ 3 ] = { size, shape == lathe::MESH_3D_PLANE ? 1.0f : size, size };
	lathe::mesh_3d look;

	look.shape = shape;
	look.color = { color [ 0 ], color [ 1 ], color [ 2 ], 1.0f };
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.scale ), scaled, 12 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.mesh_3d ), &look, sizeof ( look ) );

	return one;

}

void tests::flats_aim ( world::world& game, world::entity one, stock::vector3 toward ) {

	stock::quaternion turn = stock::rotation_between ( { 0.0f, 0.0f, -1.0f }, stock::normalize ( toward ) );
	uint8_t* cell = world::world_has ( game, one, game.types.rotation ) ? world::world_write ( game, one, game.types.rotation ) : world::world_add ( game, one, game.types.rotation );

	stock::bytes_copy ( cell, &turn, 16 );

}

bool tests::flats_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	flats_scene& scene = *static_cast < flats_scene* > ( given );

	paint.content_root = scene.root;

	return graphics::canvas_scene ( paint, scene.kept.view, 0.0f, 0.0f, static_cast < float > ( FLATS_TEST_SIZE ), static_cast < float > ( FLATS_TEST_SIZE ) );

}

bool tests::flats_draw_on ( check& report, gpu::device on, flats_scene& scene, stock::list < uint8_t >& pixels ) {

	return flats_view ( report, scene ) && flats_shoot_on ( report, on, scene, pixels );

}

bool tests::flats_view ( check& report, flats_scene& scene ) {

	play::drawing_eye eye;
	stock::text why;

	if ( !report.expect ( play::drawing_find_eye ( scene.game, eye ), "the scene has a camera" ) )
		return false;

	scene.eye = eye.place;
	play::drawing_scene_view ( scene.game, eye, 1.0f, scene.kept );

	return true;

}

bool tests::flats_shoot_on ( check& report, gpu::device on, flats_scene& scene, stock::list < uint8_t >& pixels ) {

	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, FLATS_TEST_SIZE, FLATS_TEST_SIZE, nullptr, flats_fill, &scene, pixels, why );

	return report.expect ( drawn && pixels.count ( ) == FLATS_TEST_SIZE * FLATS_TEST_SIZE * 4, why.empty ( ) ? "the scene is drawn" : why.get ( ) );

}

bool tests::flats_draw ( check& report, flats_scene& scene, stock::list < uint8_t >& pixels ) {

	return flats_view ( report, scene ) && flats_shoot ( report, scene, pixels );

}

bool tests::flats_shoot ( check& report, flats_scene& scene, stock::list < uint8_t >& pixels ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return false;

	bool drawn = flats_shoot_on ( report, on, scene, pixels );

	gpu::device_close ( on );

	return drawn;

}

const uint8_t* tests::flats_at ( const flats_scene& scene, const stock::list < uint8_t >& pixels, double x, double y, double z ) {

	stock::matrix4 both;

	stock::bytes_copy ( &both, scene.kept.view.view_projection, 64 );

	stock::vector3 seen = stock::project_point ( both, { static_cast < float > ( x - scene.eye.x ), static_cast < float > ( y - scene.eye.y ), static_cast < float > ( z - scene.eye.z ) } );
	int32_t px = stock::clamp ( static_cast < int32_t > ( ( seen.x * 0.5f + 0.5f ) * FLATS_TEST_SIZE ), 0, FLATS_TEST_SIZE - 1 );
	int32_t py = stock::clamp ( static_cast < int32_t > ( ( 0.5f - seen.y * 0.5f ) * FLATS_TEST_SIZE ), 0, FLATS_TEST_SIZE - 1 );

	return pixels.data ( ) + ( py * FLATS_TEST_SIZE + px ) * 4;

}

void tests::flats_type_matches_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::flat_3d made;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.flat_3d );
	bool same = record && record->size == static_cast < int32_t > ( sizeof ( made ) );

	for ( int32_t f = 0; same && f < record->fields.count ( ); f++ ) {

		const world::field_record& field = record->fields [ f ];

		same = field.kind == world::field_kind::TEXT || stock::bytes_equal ( record->defaults.data ( ) + field.offset, reinterpret_cast < const uint8_t* > ( &made ) + field.offset, world::field_bytes ( game.types, field ) );

	}

	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::flat_3d" ), stock::text ( ) );

	report.expect ( same && __builtin_offsetof ( lathe::flat_3d, relief ) == 8 && __builtin_offsetof ( lathe::flat_3d, shadows ) == 20, "flat_3d has the SDK's size, places and defaults" );
	report.expect ( found >= 0 && mirror.types [ found ].builtin && mirror.types [ found ].fields.count ( ) == 5, "and game code's generator knows it" );

}

void tests::flats_slices_cut_a_cell_and_carve_relief ( check& report ) {

	stock::text root;

	if ( !flats_folder ( report, root ) )
		return;

	uint8_t sheet [ 8 * 4 * 4 ] = { };
	uint8_t height [ 8 * 4 * 4 ] = { };

	for ( int32_t y = 0; y < 4; y++ ) {

		for ( int32_t x = 0; x < 8; x++ ) {

			int32_t index = ( y / 2 ) * 4 + x / 2;
			uint8_t* spot = sheet + ( y * 8 + x ) * 4;
			uint8_t* level = height + ( y * 8 + x ) * 4;
			uint8_t tall = static_cast < uint8_t > ( ( x % 2 ) == 0 ? 40 : 230 );

			spot [ 0 ] = static_cast < uint8_t > ( index * 30 );
			spot [ 1 ] = static_cast < uint8_t > ( 200 - index * 20 );
			spot [ 2 ] = 7;
			spot [ 3 ] = 255;
			level [ 0 ] = tall;
			level [ 1 ] = tall;
			level [ 2 ] = tall;
			level [ 3 ] = 255;

		}

	}

	flats_picture ( root, "sheet.png", 8, 4, sheet );
	flats_picture ( root, "height.png", 8, 4, height );

	graphics::slice_spec spec;
	image::picture cut;
	stock::text why;
	stock::text name = graphics::slices_name ( "sheet.png", 5, 4, 2, 0, 1, nullptr );

	report.expect ( name == "sheet.png#flat=5,4,2,0,1" && graphics::slices_spec ( name, spec ) && spec.file == "sheet.png" && spec.index == 5 && spec.columns == 4 && spec.rows == 2 && spec.height.empty ( ), "a flat's cut of a sheet is named after the picture, read back the same" );
	report.expect ( !graphics::slices_spec ( stock::text ( "sheet.png#flat=8,4,2,0,1" ), spec ) && !graphics::slices_spec ( stock::text ( "sheet.png" ), spec ), "a cell past the sheet or a plain picture is not a cut" );

	graphics::slices_spec ( name, spec );

	bool fine = graphics::slices_make ( root, spec, cut, why ) && cut.width == 2 && cut.height == 2;
	bool exact = fine;

	for ( int32_t i = 0; exact && i < 4; i++ )
		exact = cut.pixels [ i * 4 ] == 150 && cut.pixels [ i * 4 + 1 ] == 100 && cut.pixels [ i * 4 + 3 ] == 255;

	report.expect ( exact, fine ? "cell 5 of a sheet four across and two down is cut exactly, counted across the rows from the top left" : why.get ( ) );

	graphics::slices_spec ( graphics::slices_name ( "sheet.png", 5, 4, 2, 1, 2, "height.png" ), spec );
	fine = graphics::slices_make ( root, spec, cut, why ) && cut.width == 2;
	report.expect ( fine && cut.pixels [ 3 ] == 0 && cut.pixels [ 7 ] == 255 && cut.pixels [ 11 ] == 0 && cut.pixels [ 15 ] == 255, fine ? "the upper slice of a relief keeps only what the height map raises above half way" : why.get ( ) );

	os::folder_remove_tree ( root );

}

void tests::flats_gather_lays_tiles_layers_and_relief ( check& report ) {

	world::world game;
	stock::list < graphics::mesh_item > items;
	const stock::vector3d origin;

	world::world_start ( game );

	world::entity map = flats_map ( game, 2.0, 0.0, -1.0, "sheet.png", 3, 0.0f );

	play::flats_gather ( game, origin, LATHE_LAYERS_ALL, items );

	bool laid = items.count ( ) == 3;

	for ( int32_t i = 0; laid && i < 3; i++ ) {

		stock::matrix4 model;

		stock::bytes_copy ( &model, items [ i ].model, 64 );
		laid = items [ i ].shape == graphics::solid::CARD && items [ i ].picture == "sheet.png" && stock::abs ( model.columns [ 3 ].x - ( 2.5f + i ) ) < 1.0e-5f && model.columns [ 3 ].z == -1.0f && model.columns [ 0 ].x == 1.0f;

	}

	report.expect ( laid, "a tile map with a flat_3d becomes a lit card per tile, where each tile stands in its entity's plane" );

	uint8_t* written = world::world_write ( game, map, game.types.tile_map_2d );
	uint32_t sheet [ 2 ] = { 4, 2 };

	stock::bytes_copy ( written + 40, sheet, 8 );

	uint8_t* flat = world::world_write ( game, map, game.types.flat_3d );
	float thick = 0.04f;
	uint32_t layers = 4;

	stock::bytes_copy ( flat, &thick, 4 );
	stock::bytes_copy ( flat + 4, &layers, 4 );
	reinterpret_cast < lathe::lit_3d* > ( world::world_add ( game, map, game.types.lit_3d ) )->layers = 6;
	items.clear ( );
	play::flats_gather ( game, origin, LATHE_LAYERS_ALL, items );

	stock::matrix4 back;
	stock::matrix4 face;

	if ( !report.expect ( items.count ( ) == 3 * ( 4 + 4 ), stock::writer ( ).add ( "a thick map gives each tile four slices and four edges, got " ).number ( items.count ( ) ).add ( " cards, the first " ).add ( items.empty ( ) ? "" : items [ 0 ].picture.get ( ) ).get ( ) ) )
		return;

	stock::bytes_copy ( &back, items [ 0 ].model, 64 );
	stock::bytes_copy ( &face, items [ 3 ].model, 64 );
	report.expect ( items.count ( ) == 3 * ( 4 + 4 ) && items [ 0 ].picture == "sheet.png#flat=0,4,2,0,1" && stock::abs ( back.columns [ 3 ].z + 1.02f ) < 1.0e-5f && stock::abs ( face.columns [ 3 ].z + 0.98f ) < 1.0e-5f, "4 cm thick in four slices, each tile is cut from its sheet, from 2 cm behind its plane to 2 cm in front, with four edges" );
	report.expect ( items [ 1 ].color [ 0 ] < items [ 0 ].color [ 0 ] && items [ 3 ].color [ 0 ] == items [ 0 ].color [ 0 ], "the inner slices are a shade darker, so the edges read as paper" );

	int32_t layered = 0;

	for ( const graphics::mesh_item& item : items )
		layered += item.layers == 6 ? 1 : 0;

	report.same ( layered, items.count ( ), "every slice and edge is on the light layers of its map" );

	world::store_handle named;

	world::store_text_set ( game.data, named, "height.png" );
	stock::bytes_copy ( world::world_write ( game, map, game.types.flat_3d ) + 8, &named, 8 );
	items.clear ( );
	play::flats_gather ( game, origin, LATHE_LAYERS_ALL, items );
	report.expect ( items [ 2 ].picture == "sheet.png#flat=0,4,2,2,4,height.png" && items [ 0 ].picture == "sheet.png#flat=0,4,2,0,1", "with a height map each slice above the back one keeps only what is raised that high" );

	world::entity sprite = world::world_create ( game );
	lathe::sprite_2d look;
	lathe::flat_3d card;
	const double at [ 3 ] = { 0.0, 0.0, 0.0 };

	look.size = { 2.0f, 1.0f };
	look.pivot = { 0.5f, 0.0f };
	look.flip_x = true;
	stock::bytes_copy ( world::world_add ( game, sprite, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, sprite, game.types.sprite_2d ), &look, sizeof ( look ) );
	stock::bytes_copy ( world::world_add ( game, sprite, game.types.flat_3d ), &card, sizeof ( card ) );
	world::world_remove ( game, map, game.types.flat_3d );
	items.clear ( );
	play::flats_gather ( game, origin, LATHE_LAYERS_ALL, items );

	stock::matrix4 model;

	if ( items.count ( ) == 1 )
		stock::bytes_copy ( &model, items [ 0 ].model, 64 );

	report.expect ( items.count ( ) == 1 && model.columns [ 0 ].x == -2.0f && model.columns [ 3 ].y == 0.5f, "a sprite becomes one card, its size, pivot and flip kept" );

}

void tests::flats_turned_tiles_match_the_flat_view ( check& report ) {

	world::world game;
	stock::list < graphics::mesh_item > items;
	const uint8_t cells [ 7 ] = { 1, 0, 1, 0, 1, 0, TILING_FLIP_X | TILING_FLIP_DIAGONAL };
	world::store_handle kept;
	stock::matrix4 model;

	world::world_start ( game );

	world::entity map = flats_map ( game, 0.0, 0.0, 0.0, "sheet.png", 1, 0.0f );

	world::store_put ( game.data, kept, cells, 7 );
	stock::bytes_copy ( world::world_write ( game, map, game.types.tile_map_2d ) + 8, &kept, 8 );
	play::flats_gather ( game, stock::vector3d ( ), LATHE_LAYERS_ALL, items );

	if ( !report.expect ( items.count ( ) == 1, "a turned tile is one card" ) )
		return;

	stock::bytes_copy ( &model, items [ 0 ].model, 64 );
	report.expect ( model.columns [ 0 ].y == -1.0f && model.columns [ 1 ].x == 1.0f, "a tile turned a quarter clockwise has its picture's top at the right, as when the map is drawn flat" );

}

bool tests::flats_build ( check& report, flats_scene& scene, float thickness ) {

	world::world& game = scene.game;
	const uint8_t red [ 4 ] = { 230, 30, 25, 255 };
	const float gray [ 3 ] = { 0.6f, 0.6f, 0.6f };
	const float blue [ 3 ] = { 0.1f, 0.2f, 0.9f };
	const float green [ 3 ] = { 0.1f, 0.8f, 0.2f };

	if ( !flats_folder ( report, scene.root ) )
		return false;

	flats_picture ( scene.root, "red.png", 1, 1, red );
	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	world::entity sun = world::world_create ( game );
	lathe::camera_3d lens;
	lathe::light_3d light;
	const double eye [ 3 ] = { 0.0, 2.5, 6.0 };

	lens.field_y = 50.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), eye, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	flats_aim ( game, camera, { 0.0f, -2.0f, -6.0f } );
	stock::bytes_copy ( world::world_add ( game, sun, game.types.light_3d ), &light, sizeof ( light ) );
	flats_aim ( game, sun, { 0.6f, -0.6f, -0.5f } );
	flats_solid ( game, 0.0, 0.0, 0.0, 20.0f, lathe::MESH_3D_PLANE, gray );
	flats_map ( game, -1.0, 0.0, 0.0, "red.png", 2, thickness );
	flats_solid ( game, -0.6, 0.4, 1.5, 0.6f, lathe::MESH_3D_CUBE, blue );
	flats_solid ( game, 0.5, 0.5, -1.5, 0.8f, lathe::MESH_3D_CUBE, green );
	flats_solid ( game, -0.8, 1.6, 0.6, 0.5f, lathe::MESH_3D_CUBE, gray );

	return true;

}

void tests::flats_draw_in_depth_order_lit_and_shadowed ( check& report ) {

	flats_scene scene;
	stock::list < uint8_t > pixels;

	if ( !flats_build ( report, scene, 0.0f ) || !flats_draw ( report, scene, pixels ) ) {

		os::folder_remove_tree ( scene.root );

		return;

	}

	const uint8_t* front = flats_at ( scene, pixels, -0.6, 0.4, 1.8 );
	const uint8_t* flat = flats_at ( scene, pixels, 0.5, 0.9, 0.0 );
	const uint8_t* behind = flats_at ( scene, pixels, 0.5, 0.9, -1.5 );
	const uint8_t* dark = flats_at ( scene, pixels, 1.4, 0.0, -0.415 );
	const uint8_t* bright = flats_at ( scene, pixels, 1.4, 0.0, 0.6 );
	const uint8_t* shaded = flats_at ( scene, pixels, -0.08, 0.8, 0.0 );
	const uint8_t* lit = flats_at ( scene, pixels, 0.6, 0.3, 0.0 );
	stock::writer line;

	line.add ( "a cube in front of a flat hides it, blue " ).number ( front [ 2 ] ).letter ( '/' ).number ( front [ 0 ] ).add ( "; the flat hides a cube behind it, red " ).number ( flat [ 0 ] ).letter ( '/' ).number ( flat [ 1 ] ).add ( "; above the flat that cube shows, green " ).number ( behind [ 1 ] ).letter ( '/' ).number ( behind [ 0 ] );
	report.expect ( front [ 2 ] > front [ 0 ] + 30 && flat [ 0 ] > flat [ 1 ] + 40 && flat [ 0 ] > flat [ 2 ] + 40 && behind [ 1 ] > behind [ 0 ] + 20 && behind [ 1 ] > behind [ 2 ] + 20, line.get ( ) );
	line = stock::writer ( );
	line.add ( "the flat casts its shadow on the ground, " ).number ( dark [ 1 ] ).add ( " against " ).number ( bright [ 1 ] ).add ( ", and takes a cube's shadow, red " ).number ( shaded [ 0 ] ).add ( " against " ).number ( lit [ 0 ] );
	report.expect ( dark [ 1 ] + 25 < bright [ 1 ] && shaded [ 0 ] + 30 < lit [ 0 ], line.get ( ) );
	os::folder_remove_tree ( scene.root );

}

void tests::flats_thickness_shows_edge_on ( check& report ) {

	int32_t counts [ 2 ] = { };

	for ( int32_t thick = 0; thick < 2; thick++ ) {

		flats_scene scene;
		world::world& game = scene.game;
		const uint8_t red [ 4 ] = { 230, 30, 25, 255 };

		if ( !flats_folder ( report, scene.root ) )
			return;

		flats_picture ( scene.root, "red.png", 1, 1, red );
		world::world_start ( game );

		world::entity camera = world::world_create ( game );
		lathe::camera_3d lens;
		const double eye [ 3 ] = { 0.0, 0.5, 5.0 };
		stock::quaternion side = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );

		lens.field_y = 50.0f;
		lens.background = { 0.0f, 0.0f, 0.0f, 1.0f };
		stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), eye, 24 );
		stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );

		world::entity map = flats_map ( game, 0.0, 0.0, 0.0, "red.png", 2, thick == 1 ? 0.3f : 0.0f );

		stock::bytes_copy ( world::world_add ( game, map, game.types.rotation ), &side, 16 );

		stock::list < uint8_t > pixels;

		if ( !flats_draw ( report, scene, pixels ) ) {

			os::folder_remove_tree ( scene.root );

			return;

		}

		for ( int32_t i = 0; i < FLATS_TEST_SIZE * FLATS_TEST_SIZE; i++ )
			if ( pixels [ i * 4 ] > pixels [ i * 4 + 1 ] + 40 && pixels [ i * 4 ] > pixels [ i * 4 + 2 ] + 40 )
				counts [ thick ]++;

		os::folder_remove_tree ( scene.root );

	}

	stock::writer line;

	line.add ( "seen edge on, a card is a line and a flat 30 cm thick shows its edge: " ).number ( counts [ 0 ] ).add ( " red pixels against " ).number ( counts [ 1 ] );
	report.expect ( counts [ 1 ] > counts [ 0 ] + 40, line.get ( ) );

}

void tests::flats_action_makes_a_flat ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	uint64_t bare = workshop::journal_create ( bench.doc );
	uint64_t map = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, map, "tile_map_2d" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "flat_make id=@" ).natural ( bare ).get ( ) ).fine, "flat_make refuses an entity with no 2D art" );

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, stock::writer ( ).add ( "flat_make thickness=0.02 id=@" ).natural ( map ).get ( ) );
	world::entity one = world::scenes_find ( bench.game, map );
	float thick = 0.0f;

	if ( made.fine && world::world_has ( bench.game, one, bench.game.types.flat_3d ) )
		stock::bytes_copy ( &thick, world::world_read ( bench.game, one, bench.game.types.flat_3d ), 4 );

	report.expect ( made.fine && thick == 0.02f && bench.doc.at == steps + 1, made.fine ? "flat_make gives a tile map a flat_3d 2 cm thick, as one step" : made.message.get ( ) );

}

void tests::flats_tests ( suite& into ) {

	into.add ( "flats_type_matches_the_sdk", flats_type_matches_the_sdk );
	into.add ( "flats_slices_cut_a_cell_and_carve_relief", flats_slices_cut_a_cell_and_carve_relief );
	into.add ( "flats_gather_lays_tiles_layers_and_relief", flats_gather_lays_tiles_layers_and_relief );
	into.add ( "flats_turned_tiles_match_the_flat_view", flats_turned_tiles_match_the_flat_view );
	into.add ( "flats_draw_in_depth_order_lit_and_shadowed", flats_draw_in_depth_order_lit_and_shadowed );
	into.add ( "flats_thickness_shows_edge_on", flats_thickness_shows_edge_on );
	into.add ( "flats_action_makes_a_flat", flats_action_makes_a_flat );

}
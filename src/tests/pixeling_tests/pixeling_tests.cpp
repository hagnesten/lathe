#include "tests/pixeling_tests/pixeling_tests.h"
#include "tests/depth_tests/depth_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/skinning_tests/skinning_tests.h"
#include "play/drawing/drawing.h"
#include "play/pixeling/pixeling.h"
#include "code/reflect/model/model.h"
#include "models/boxes/boxes.h"
#include "models/gltf/gltf.h"
#include "world/store/store.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::pixeling_scene ( check& report, flats_scene& scene ) {

	if ( !depth_scene ( report, scene, { 0.0, 1.0, 7.0 }, { 0.0f, 0.0f, -1.0f }, { 0.5f, -0.7f, -0.6f } ) )
		return false;

	world::entity level = world::world_create ( scene.game );
	lathe::flatten_3d straight;

	straight.height = 6.0f;
	stock::bytes_copy ( world::world_add ( scene.game, level, scene.game.types.flatten_3d ), &straight, sizeof ( straight ) );

	return true;

}

world::entity tests::pixeling_solid ( world::world& game, double x, double y, double z, float size, uint32_t shape, const char* palette, stock::vector4 outline ) {

	const float red [ 3 ] = { 0.8f, 0.2f, 0.15f };
	world::entity one = flats_solid ( game, x, y, z, size, shape, red );
	world::store_handle named;
	lathe::pixel_3d look;

	world::store_text_set ( game.data, named, palette );
	stock::bytes_copy ( &look.palette, &named, 8 );
	look.pixels = 4.0f;
	stock::bytes_copy ( &look.outline, &outline, 16 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.pixel_3d ), &look, sizeof ( look ) );

	return one;

}

bool tests::pixeling_blocks ( check& report, const stock::list < uint8_t >& pixels, uint32_t* out ) {

	int32_t mixed = 0;

	for ( int32_t i = 0; i < FLATS_TEST_SIZE * FLATS_TEST_SIZE; i++ ) {

		int32_t x = i % FLATS_TEST_SIZE;
		int32_t y = i / FLATS_TEST_SIZE;
		uint32_t& block = out [ y / PIXELING_TEST_BLOCK * PIXELING_TEST_BLOCKS + x / PIXELING_TEST_BLOCK ];
		const uint8_t* at = pixels.data ( ) + i * 4;
		uint32_t color = static_cast < uint32_t > ( at [ 0 ] ) << 16 | static_cast < uint32_t > ( at [ 1 ] ) << 8 | at [ 2 ];

		if ( x % PIXELING_TEST_BLOCK == 0 && y % PIXELING_TEST_BLOCK == 0 )
			block = color;
		else if ( block != color )
			mixed++;

	}

	return report.expect ( mixed == 0, stock::writer ( ).add ( "every quarter-meter block of the view is one color, " ).number ( mixed ).add ( " pixels are not" ).get ( ) );

}

void tests::pixeling_type_matches_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::pixel_3d made;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.pixel_3d );
	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::pixel_3d" ), stock::text ( ) );
	bool same = record && record->size == static_cast < int32_t > ( sizeof ( made ) ) && record->fields.count ( ) == 3 && found >= 0 && mirror.types [ found ].fields.count ( ) == 3;

	for ( int32_t f = 0; same && f < 3; f++ )
		same = mirror.types [ found ].fields [ f ].name == record->fields [ f ].name;

	report.expect ( same, "pixel_3d has the SDK's size, and the same fields for the inspector and for game code's generator" );
	report.expect ( same && stock::bytes_equal ( record->defaults.data ( ) + 8, &made.pixels, 24 ), "and the SDK's defaults" );

}

void tests::pixeling_boxes_hold_a_bent_arm ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < models::model_box > boxes;
	models::model arm;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), arm, why ), why.empty ( ) ? "the generated arm is read" : why.get ( ) ) )
		return;

	models::boxes_fill ( arm, boxes );
	report.same ( boxes.count ( ), 3, "the arm has one box for each joint that moves points" );

	float over = 0.0f;
	float loose = 0.0f;

	for ( int32_t step = 0; step <= 8; step++ ) {

		stock::list < float > posed;
		stock::list < stock::matrix4 > deltas;
		stock::list < stock::matrix4 > poses;
		float time = static_cast < float > ( step ) * 0.125f;
		int32_t clip = models::model_clip_find ( arm, stock::text ( "Bend" ) );

		skinning_posed ( arm, "Bend", time, posed );
		models::model_pose ( arm.nodes, &arm.clips [ clip ], time, deltas );
		models::boxes_pose ( boxes, arm.nodes, arm.skins, deltas, poses );

		for ( int32_t axis = 0; axis < 3; axis++ ) {

			float least = posed [ axis ];
			float most = posed [ axis ];
			float low = 1.0e9f;
			float high = -1.0e9f;

			for ( int32_t v = axis; v < posed.count ( ); v += 3 ) {

				least = stock::min ( least, posed [ v ] );
				most = stock::max ( most, posed [ v ] );

			}

			for ( int32_t corner = 0; corner < boxes.count ( ) * 8; corner++ ) {

				const models::model_box& box = boxes [ corner / 8 ];
				stock::vector3 at = stock::transform_point ( poses [ corner / 8 ], { corner & 1 ? box.high.x : box.low.x, corner & 2 ? box.high.y : box.low.y, corner & 4 ? box.high.z : box.low.z } );
				const float parts [ 3 ] = { at.x, at.y, at.z };

				low = stock::min ( low, parts [ axis ] );
				high = stock::max ( high, parts [ axis ] );

			}

			over = stock::max ( over, stock::max ( low - least, most - high ) );
			loose = stock::max ( loose, stock::max ( least - low, high - most ) );

		}

	}

	report.expect ( over < 1.0e-5f && loose < 0.4f, stock::writer ( ).add ( "through its bend no point leaves the boxes, by " ).real ( over ).add ( " m, and the boxes reach at most " ).real ( loose ).add ( " m past the points" ).get ( ) );

}

void tests::pixeling_gather_steps_clips_and_looks ( check& report ) {

	world::world game;
	graphics::scene_keep kept;
	const graphics::scene_view& view = kept.view;
	const float gray [ 3 ] = { 0.5f, 0.5f, 0.5f };

	world::world_start ( game );
	flats_solid ( game, 0.0, 0.0, 0.0, 1.0f, lathe::MESH_3D_CUBE, gray );

	world::entity one = pixeling_solid ( game, 1.0, 0.0, 0.0, 1.0f, lathe::MESH_3D_CUBE, "ink.png", { 0.0f, 0.0f, 0.0f, 1.0f } );
	world::store_handle named;
	lathe::model_3d figure;
	lathe::animation_3d clip;
	lathe::stepped_3d stepped;

	world::store_text_set ( game.data, named, "hero.glb" );
	stock::bytes_copy ( &figure, &named, 8 );
	clip.time = 0.5f;
	clip.start = 0.3f;
	stepped.rate = 4.0f;
	stock::bytes_copy ( world::world_add ( game, one, game.types.stepped_3d ), &stepped, sizeof ( stepped ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.model_3d ), &figure, sizeof ( figure ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.animation_3d ), &clip, sizeof ( clip ) );
	play::drawing_scene_view ( game, play::drawing_eye ( ), 1.0f, kept );

	if ( !report.expect ( view.items.count ( ) == 1 && view.looks.count ( ) == 1 && kept.standing.blocks [ 0 ].spots.count ( ) == 1 && kept.standing.used == 1, "a mesh drawn as pixels is drawn once, apart from the plain cube" ) )
		return;

	report.expect ( view.items [ 0 ].file == stock::name ( "hero.glb" ) && view.looks [ 0 ].palette == "ink.png" && view.looks [ 0 ].pixels == 4.0f && view.looks [ 0 ].outline [ 3 ] == 1.0f, "with its model and its look" );
	report.expect ( view.items [ 0 ].clip_time == 0.75f, "beside a stepped_3d of 4 steps a second, 0.8 s into its clip it holds the step at 0.75 s" );

}

void tests::pixeling_draws_whole_palette_pixels ( check& report ) {

	const uint8_t inks [ 16 ] = { 40, 20, 40, 255, 120, 30, 50, 255, 220, 70, 60, 255, 250, 200, 120, 255 };
	flats_scene scene;
	stock::list < uint8_t > pixels;
	uint32_t blocks [ PIXELING_TEST_BLOCKS * PIXELING_TEST_BLOCKS ] = { };

	if ( !pixeling_scene ( report, scene ) )
		return;

	flats_picture ( scene.root, "ink.png", 4, 1, inks );

	world::entity one = pixeling_solid ( scene.game, 0.1, 1.05, 0.0, 3.0f, lathe::MESH_3D_SPHERE, "ink.png", { } );

	if ( flats_draw ( report, scene, pixels ) && pixeling_blocks ( report, pixels, blocks ) ) {

		int32_t uses [ 4 ] = { };
		int32_t others = 0;

		for ( uint32_t block : blocks ) {

			bool known = block == blocks [ 0 ];

			for ( int32_t c = 0; c < 4; c++ ) {

				if ( block != ( static_cast < uint32_t > ( inks [ c * 4 ] ) << 16 | static_cast < uint32_t > ( inks [ c * 4 + 1 ] ) << 8 | inks [ c * 4 + 2 ] ) )
					continue;

				uses [ c ]++;
				known = true;

			}

			if ( !known )
				others++;

		}

		int32_t covered = uses [ 0 ] + uses [ 1 ] + uses [ 2 ] + uses [ 3 ];

		report.expect ( others == 0 && ( uses [ 0 ] > 0 ) + ( uses [ 1 ] > 0 ) + ( uses [ 2 ] > 0 ) + ( uses [ 3 ] > 0 ) >= 3, stock::writer ( ).add ( "a lit ball is shaded in the palette's colors, " ).number ( uses [ 0 ] ).letter ( ' ' ).number ( uses [ 1 ] ).letter ( ' ' ).number ( uses [ 2 ] ).letter ( ' ' ).number ( uses [ 3 ] ).add ( " blocks of them, and in no other, " ).number ( others ).get ( ) );
		report.expect ( covered >= 105 && covered <= 121, stock::writer ( ).add ( "a ball 3 m across covers about 36 pi = 113 blocks of a quarter meter, " ).number ( covered ).get ( ) );

	}

	reinterpret_cast < lathe::pixel_3d* > ( world::world_write ( scene.game, one, scene.game.types.pixel_3d ) )->pixels = 0.0f;

	if ( flats_draw ( report, scene, pixels ) ) {

		int32_t shades = 0;

		for ( int32_t i = 1; i < FLATS_TEST_SIZE; i++ )
			if ( !stock::bytes_equal ( pixels.data ( ) + ( FLATS_TEST_SIZE / 2 * FLATS_TEST_SIZE + i ) * 4, pixels.data ( ) + ( FLATS_TEST_SIZE / 2 * FLATS_TEST_SIZE + i - 1 ) * 4, 3 ) )
				shades++;

		report.expect ( shades > PIXELING_TEST_BLOCKS, stock::writer ( ).add ( "with 0 pixels a meter it is drawn as a plain mesh, " ).number ( shades ).add ( " changes of color across the middle" ).get ( ) );

	}

	os::folder_remove_tree ( scene.root );

}

void tests::pixeling_moves_by_whole_pixels ( check& report ) {

	const double places [ 3 ] = { 0.0, 0.1, 0.2 };
	flats_scene scene;
	stock::list < uint8_t > pixels [ 3 ];

	if ( !pixeling_scene ( report, scene ) )
		return;

	world::entity one = pixeling_solid ( scene.game, 0.0, 1.0, 0.0, 1.6f, lathe::MESH_3D_CONE, "", { 0.0f, 0.0f, 0.0f, 1.0f } );
	bool drawn = true;

	for ( int32_t p = 0; p < 3; p++ ) {

		stock::bytes_copy ( world::world_write ( scene.game, one, scene.game.types.position ), &places [ p ], 8 );
		drawn = drawn && flats_draw ( report, scene, pixels [ p ] );

	}

	if ( drawn ) {

		int32_t still = 0;
		int32_t moved = 0;

		for ( int32_t i = 0; i < FLATS_TEST_SIZE * FLATS_TEST_SIZE; i++ ) {

			if ( !stock::bytes_equal ( pixels [ 0 ].data ( ) + i * 4, pixels [ 1 ].data ( ) + i * 4, 4 ) )
				still++;

			if ( i % FLATS_TEST_SIZE >= PIXELING_TEST_BLOCK && !stock::bytes_equal ( pixels [ 0 ].data ( ) + ( i - PIXELING_TEST_BLOCK ) * 4, pixels [ 2 ].data ( ) + i * 4, 4 ) )
				moved++;

		}

		report.same ( still, 0, "a tenth of a meter, less than half a texel, moves nothing" );
		report.same ( moved, 0, "and two tenths move the same picture over by one whole texel" );

	}

	os::folder_remove_tree ( scene.root );

}

void tests::pixeling_outline_is_one_pixel_round ( check& report ) {

	flats_scene scene;
	stock::list < uint8_t > pixels;
	uint32_t bare [ PIXELING_TEST_BLOCKS * PIXELING_TEST_BLOCKS ] = { };
	uint32_t lined [ PIXELING_TEST_BLOCKS * PIXELING_TEST_BLOCKS ] = { };

	if ( !pixeling_scene ( report, scene ) )
		return;

	world::entity one = pixeling_solid ( scene.game, 0.0, 1.0, 0.0, 2.6f, lathe::MESH_3D_SPHERE, "", { } );
	bool drawn = flats_draw ( report, scene, pixels ) && pixeling_blocks ( report, pixels, bare );

	reinterpret_cast < lathe::pixel_3d* > ( world::world_write ( scene.game, one, scene.game.types.pixel_3d ) )->outline = { 0.0f, 0.0f, 1.0f, 1.0f };
	drawn = drawn && flats_draw ( report, scene, pixels ) && pixeling_blocks ( report, pixels, lined );

	if ( drawn ) {

		int32_t wrong = 0;
		int32_t edge = 0;

		for ( int32_t i = 0; i < PIXELING_TEST_BLOCKS * PIXELING_TEST_BLOCKS; i++ ) {

			int32_t x = i % PIXELING_TEST_BLOCKS;
			int32_t y = i / PIXELING_TEST_BLOCKS;
			bool clear = bare [ i ] == bare [ 0 ];
			bool beside = ( x > 0 && bare [ i - 1 ] != bare [ 0 ] ) || ( x + 1 < PIXELING_TEST_BLOCKS && bare [ i + 1 ] != bare [ 0 ] ) || ( y > 0 && bare [ i - PIXELING_TEST_BLOCKS ] != bare [ 0 ] ) || ( y + 1 < PIXELING_TEST_BLOCKS && bare [ i + PIXELING_TEST_BLOCKS ] != bare [ 0 ] );

			if ( lined [ i ] != ( clear && beside ? 0x0000FFu : bare [ i ] ) )
				wrong++;

			if ( clear && beside )
				edge++;

		}

		report.expect ( wrong == 0 && edge > 20, stock::writer ( ).add ( "the outline is the " ).number ( edge ).add ( " clear blocks beside the ball and nothing else, " ).number ( wrong ).add ( " differ" ).get ( ) );

	}

	os::folder_remove_tree ( scene.root );

}

void tests::pixeling_sorts_each_pixel_among_meshes ( check& report ) {

	const float green [ 3 ] = { 0.1f, 0.8f, 0.2f };
	const char* views [ 2 ] = { "in perspective", "straight on" };

	for ( int32_t v = 0; v < 2; v++ ) {

		flats_scene scene;
		stock::list < uint8_t > pixels;

		if ( !( v == 0 ? depth_scene ( report, scene, { 0.0, 1.0, 7.0 }, { 0.0f, 0.0f, -1.0f }, { 0.2f, -0.4f, -1.0f } ) : pixeling_scene ( report, scene ) ) )
			return;

		pixeling_solid ( scene.game, 0.0, 1.0, 0.0, 3.0f, lathe::MESH_3D_SPHERE, "", { } );
		world::world_add ( scene.game, world::world_create ( scene.game ), scene.game.types.sky_3d );
		flats_solid ( scene.game, 0.0, 1.0, 1.4, 0.6f, lathe::MESH_3D_CUBE, green );
		flats_solid ( scene.game, 1.1, 1.0, 0.9, 0.4f, lathe::MESH_3D_CUBE, green );
		flats_solid ( scene.game, 0.0, 2.0, 0.6, 0.4f, lathe::MESH_3D_CUBE, green );
		flats_solid ( scene.game, 1.3, 2.3, -0.5, 0.4f, lathe::MESH_3D_CUBE, green );

		if ( flats_draw ( report, scene, pixels ) ) {

			const uint8_t* front = flats_at ( scene, pixels, 0.0, 1.0, 1.7 );
			const uint8_t* side = flats_at ( scene, pixels, 1.1, 1.0, 1.1 );
			const uint8_t* inside = flats_at ( scene, pixels, 0.0, 2.0, 0.8 );
			const uint8_t* corner = flats_at ( scene, pixels, 1.3, 2.3, -0.3 );
			stock::writer line;

			line.add ( views [ v ] ).add ( " before a sky, a cube stuck in the front of a pixel ball shows, green over red " ).number ( front [ 1 ] - front [ 0 ] ).add ( ", so does one in its side, " ).number ( side [ 1 ] - side [ 0 ] ).add ( ", one inside it does not, " ).number ( inside [ 1 ] - inside [ 0 ] ).add ( ", and one past its edge shows through the clear corner, " ).number ( corner [ 1 ] - corner [ 0 ] );
			report.expect ( front [ 1 ] > front [ 0 ] + 40 && side [ 1 ] > side [ 0 ] + 40 && inside [ 0 ] > inside [ 1 ] + 40 && corner [ 1 ] > corner [ 0 ] + 40, line.get ( ) );

		}

		os::folder_remove_tree ( scene.root );

	}

}

void tests::pixeling_tests ( suite& into ) {

	into.add ( "pixeling_type_matches_the_sdk", pixeling_type_matches_the_sdk );
	into.add ( "pixeling_boxes_hold_a_bent_arm", pixeling_boxes_hold_a_bent_arm );
	into.add ( "pixeling_gather_steps_clips_and_looks", pixeling_gather_steps_clips_and_looks );
	into.add ( "pixeling_draws_whole_palette_pixels", pixeling_draws_whole_palette_pixels );
	into.add ( "pixeling_moves_by_whole_pixels", pixeling_moves_by_whole_pixels );
	into.add ( "pixeling_outline_is_one_pixel_round", pixeling_outline_is_one_pixel_round );
	into.add ( "pixeling_sorts_each_pixel_among_meshes", pixeling_sorts_each_pixel_among_meshes );

}
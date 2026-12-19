#include "tests/skeleton_tests/skeleton_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "animation/affine/affine.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "animation/skins/skins.h"
#include "animation/weights/weights.h"
#include "play/drawing/drawing.h"
#include "workshop/views/scene/scene.h"
#include "graphics/offscreen/offscreen.h"
#include "image/png/png.h"
#include "fonts/builtin/pixel/pixel.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/resources/resources.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

world::entity tests::skeleton_bone ( world::world& game, world::entity parent, double x, double y, float angle, float length ) {

	world::entity one = world::world_create ( game );
	double at [ 3 ] = { x, y, 0.0 };
	float shape [ 6 ] = { length, static_cast < float > ( x ), static_cast < float > ( y ), angle, 1.0f, 1.0f };

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.rotation_2d ), &angle, 4 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.bone_2d ), shape, 24 );

	if ( parent.valid ( ) ) {

		const world::entity* children = nullptr;

		world::hierarchy_set_parent ( game, one, parent, world::hierarchy_children ( game, parent, children ) );

	}

	return one;

}

world::entity tests::skeleton_sprite ( world::world& game, double x, double y, float width, float height ) {

	world::entity one = world::world_create ( game );
	double at [ 3 ] = { x, y, 0.0 };
	const float size [ 2 ] = { width, height };
	world::store_handle handle;

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );

	uint8_t* cell = world::world_add ( game, one, game.types.sprite_2d );

	world::store_text_set ( game.data, handle, "skin.png" );
	stock::bytes_copy ( cell, &handle, 8 );
	stock::bytes_copy ( cell + 24, size, 8 );

	return one;

}

void tests::skeleton_mesh_record ( void* given, const code::module_mesh& one ) {

	skeleton_seen& seen = *static_cast < skeleton_seen* > ( given );

	seen.meshes++;
	seen.count = one.count;
	seen.path = stock::text ( one.path ? one.path : "" );

	for ( int32_t i = 0; i < 6 && i < one.count * 2; i++ ) {

		seen.first [ i ] = one.points [ i ];
		seen.corners [ i ] = one.corners [ i ];

	}

}

void tests::skeleton_picture_record ( void* given, const code::module_picture& one ) {

	static_cast < skeleton_seen* > ( given )->pictures++;

}

bool tests::skeleton_close ( double a, double b, double slack ) {

	return stock::abs ( a - b ) <= slack;

}

void tests::skeleton_affine_math_is_exact ( check& report ) {

	animation::affine_2d stretched = animation::affine_make ( 1.0, 2.0, 0.0f, 2.0f, 3.0f );
	double x = 0.0;
	double y = 0.0;

	animation::affine_point ( stretched, 1.0, 1.0, x, y );
	report.expect ( x == 3.0 && y == 5.0, "an unturned transform scales then moves, exactly" );

	animation::affine_2d turned = animation::affine_make ( 0.0, 0.0, 1.5707964f, 1.0f, 1.0f );

	animation::affine_point ( turned, 1.0, 0.0, x, y );
	report.expect ( y == 1.0 && stock::abs ( x ) < 1.0e-7, "a quarter turn takes x to y" );

	animation::affine_2d both = animation::affine_then ( stretched, turned );
	double check_x = 0.0;
	double check_y = 0.0;

	animation::affine_point ( both, 0.5, 0.25, x, y );
	animation::affine_point ( turned, 0.5, 0.25, check_x, check_y );
	animation::affine_point ( stretched, check_x, check_y, check_x, check_y );
	report.expect ( skeleton_close ( x, check_x, 1.0e-6 ) && skeleton_close ( y, check_y, 1.0e-6 ), "one transform then another is the two composed" );

	animation::affine_2d back;

	report.expect ( animation::affine_invert ( both, back ), "a transform with a size can be undone" );
	animation::affine_point ( both, -3.0, 7.5, x, y );
	animation::affine_point ( back, x, y, x, y );
	report.expect ( skeleton_close ( x, -3.0, 1.0e-5 ) && skeleton_close ( y, 7.5, 1.0e-5 ), "and its inverse brings a point back" );
	report.expect ( !animation::affine_invert ( animation::affine_make ( 0.0, 0.0, 0.0f, 0.0f, 1.0f ), back ), "one squashed to nothing cannot be undone" );
	report.expect ( stock::abs ( animation::affine_wrap ( 7.0f ) - 0.7168147f ) < 1.0e-6f && animation::affine_wrap ( 0.25f ) == 0.25f && animation::affine_wrap ( stock::float_nan ) == 0.0f, "angles wrap into a half turn either way" );
	report.expect ( stock::abs ( animation::affine_turn ( stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 0.5f ) ) - 0.5f ) < 1.0e-6f, "and a turn about z reads back as its angle" );

}

void tests::skeleton_bones_place_tips_and_aim ( check& report ) {

	world::world game;

	world::world_start ( game );

	world::entity root = skeleton_bone ( game, world::entity ( ), 1.0, 2.0, 0.0f, 2.0f );
	world::entity arm = skeleton_bone ( game, root, 2.0, 0.0, 1.5707964f, 1.0f );
	world::entity loose = world::world_create ( game );
	double x = 0.0;
	double y = 0.0;

	animation::bones_tip ( game, root, x, y );
	report.expect ( x == 3.0 && y == 2.0, "a bone's tip lies its length along its x" );
	animation::bones_tip ( game, arm, x, y );
	report.expect ( skeleton_close ( x, 3.0, 1.0e-6 ) && skeleton_close ( y, 3.0, 1.0e-6 ), "a child bone starts where its parent places it and turns with it" );
	report.expect ( animation::bones_parent ( game, arm ) == root && !animation::bones_parent ( game, root ).valid ( ) && !animation::bones_is ( game, loose ), "a bone's parent is the nearest bone above it" );

	stock::list < world::entity > under;

	animation::bones_under ( game, root, under );
	report.expect ( under.count ( ) == 2 && under [ 0 ] == root && under [ 1 ] == arm, "the bones under one are found parent first" );

	float aimed = animation::bones_aim ( game, root, 2.0, 0.0, 1.0, 5.0 );

	report.expect ( stock::abs ( aimed - 1.5707964f ) < 1.0e-6f, "aiming a bone's tip straight up turns it a quarter" );
	animation::channels_set ( game, root, CHANNELS_ANGLE, aimed );
	animation::bones_tip ( game, arm, x, y );
	report.expect ( skeleton_close ( x, 0.0, 1.0e-5 ) && skeleton_close ( y, 4.0, 1.0e-5 ), "and its child swings with it" );

	animation::channels_set ( game, root, CHANNELS_X, 9.0f );
	animation::channels_set ( game, root, CHANNELS_SCALE_Y, 2.0f );
	report.expect ( animation::bones_rest ( game, root ), "a bone goes back to rest" );

	float values [ 5 ] = { };

	for ( uint32_t c = 0; c < 5; c++ )
		animation::channels_get ( game, root, c, values [ c ] );

	report.expect ( values [ 0 ] == 1.0f && values [ 1 ] == 2.0f && values [ 2 ] == 0.0f && values [ 3 ] == 1.0f && values [ 4 ] == 1.0f, "with its place, turn and size from bone_2d" );

	float made [ 4 ] = { };
	uint32_t channel = 0;

	report.expect ( animation::channels_find ( "scale_y", channel ) && channel == CHANNELS_SCALE_Y && !animation::channels_find ( "speed", channel ) && animation::channels_stepped ( CHANNELS_PICTURE ) && !animation::channels_stepped ( CHANNELS_ANGLE ), "channels are found by name" );
	animation::channels_set ( game, root, CHANNELS_ANGLE, 0.25f );
	animation::bones_rest_take ( game, root );
	stock::bytes_copy ( made, world::world_read ( game, root, game.types.bone_2d ) + 4, 12 );
	report.expect ( made [ 0 ] == 1.0f && made [ 1 ] == 2.0f && made [ 2 ] == 0.25f, "and the pose it is in can become its rest" );

}

void tests::skeleton_skin_follows_its_bones ( check& report ) {

	world::world game;
	stock::text why;

	world::world_start ( game );

	world::entity first = skeleton_bone ( game, world::entity ( ), -1.0, 0.0, 0.0f, 1.0f );
	world::entity second = skeleton_bone ( game, first, 1.0, 0.0, 0.0f, 1.0f );
	world::entity sprite = skeleton_sprite ( game, 0.0, 0.0, 2.0f, 1.0f );
	const world::entity bones [ 2 ] = { first, second };
	stock::list < animation::skin_vertex > weights;

	report.expect ( animation::skins_bind ( game, sprite, bones, 2, why ), why.get ( ) );

	for ( int32_t i = 0; i < 6; i++ ) {

		float raw [ SKINS_BONES ] = { };
		animation::skin_vertex made;
		int32_t column = i % 3;

		raw [ 0 ] = column == 0 ? 1.0f : column == 1 ? 0.5f : 0.0f;
		raw [ 1 ] = 1.0f - raw [ 0 ];
		animation::weights_pack ( raw, made );
		weights.push ( made );

	}

	report.expect ( animation::skins_weights_write ( game, sprite, 2, 1, weights ), "weights for a two by one grid are stored" );

	animation::skin_mesh mesh;

	report.expect ( animation::skins_mesh ( game, sprite, mesh ) && mesh.points.count ( ) == 12 && mesh.triangles.count ( ) == 12, "the skin is a grid of six points in four triangles" );

	const double rest [ 12 ] = { -1.0, -0.5, 0.0, -0.5, 1.0, -0.5, -1.0, 0.5, 0.0, 0.5, 1.0, 0.5 };
	bool same = mesh.points.count ( ) == 12;

	for ( int32_t i = 0; same && i < 12; i++ )
		same = skeleton_close ( mesh.points [ i ], rest [ i ], 1.0e-6 );

	report.expect ( same, "at the pose it was bound in the skin lies where the sprite does" );

	animation::channels_set ( game, second, CHANNELS_ANGLE, 1.5707964f );
	animation::skins_mesh ( game, sprite, mesh );
	report.expect ( skeleton_close ( mesh.points [ 4 ], 0.5, 1.0e-6 ) && skeleton_close ( mesh.points [ 5 ], 1.0, 1.0e-6 ), "a point that leans on one bone turns with it about its joint" );
	report.expect ( skeleton_close ( mesh.points [ 2 ], 0.25, 1.0e-4 ) && skeleton_close ( mesh.points [ 3 ], -0.25, 1.0e-4 ), "a point that leans on two bones halfway lies halfway between where each would take it" );
	report.expect ( skeleton_close ( mesh.points [ 0 ], -1.0, 1.0e-6 ) && skeleton_close ( mesh.points [ 1 ], -0.5, 1.0e-6 ), "and a point on the still bone stays" );

	animation::channels_set ( game, sprite, CHANNELS_X, 40.0f );
	animation::skins_mesh ( game, sprite, mesh );
	report.expect ( skeleton_close ( mesh.points [ 0 ], -1.0, 1.0e-6 ), "the skinned sprite's own place is set aside: its bones alone place it" );

	world::store_handle empty;

	stock::bytes_copy ( world::world_write ( game, sprite, game.types.skin_2d ) + 64, &empty, 8 );
	animation::channels_set ( game, first, CHANNELS_Y, 3.0f );
	animation::skins_mesh ( game, sprite, mesh );
	report.expect ( skeleton_close ( mesh.points [ 1 ], 2.5, 1.0e-6 ) && skeleton_close ( mesh.points [ 9 ], 3.5, 1.0e-6 ), "with no weights every point follows the first bone whole" );

	world::world_destroy ( game, first );
	animation::skins_mesh ( game, sprite, mesh );
	report.expect ( mesh.points.count ( ) == 12, "a bone that is gone is passed over" );

}

void tests::skeleton_weights_pack_exactly ( check& report ) {

	float raw [ SKINS_BONES ] = { 0.5f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	animation::skin_vertex made;

	animation::weights_pack ( raw, made );
	report.expect ( made.slots [ 0 ] == 0 && made.slots [ 1 ] == 1 && made.slots [ 2 ] == 2 && made.slots [ 3 ] == SKINS_NO_SLOT, "the strongest bones come first" );
	report.expect ( made.weights [ 0 ] == 32767 && made.weights [ 1 ] == 16384 && made.weights [ 2 ] == 16384 && made.weights [ 3 ] == 0, "and the weights add up to exactly 65535, the remainders going to the largest parts" );

	float many [ SKINS_BONES ] = { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.0f, 0.05f };

	animation::weights_pack ( many, made );
	report.expect ( made.slots [ 0 ] == 5 && made.slots [ 1 ] == 4 && made.slots [ 2 ] == 3 && made.slots [ 3 ] == 2 && made.weights [ 0 ] + made.weights [ 1 ] + made.weights [ 2 ] + made.weights [ 3 ] == SKINS_WHOLE, "only the four strongest of more are kept" );

	float none [ SKINS_BONES ] = { };

	animation::weights_pack ( none, made );
	report.expect ( made.slots [ 0 ] == SKINS_NO_SLOT && made.weights [ 0 ] == 0, "nothing packs to nothing" );

	animation::weights_pack ( raw, made );
	animation::weights_lean ( made, 0, 0.25f );
	report.expect ( stock::abs ( animation::weights_of ( made, 0 ) - 0.75f ) < 0.0001f && stock::abs ( animation::weights_of ( made, 1 ) - 0.125f ) < 0.0001f && made.weights [ 0 ] + made.weights [ 1 ] + made.weights [ 2 ] == SKINS_WHOLE, "leaning a point on a bone takes the same share from the others" );
	animation::weights_lean ( made, 6, 0.5f );
	report.expect ( stock::abs ( animation::weights_of ( made, 6 ) - 0.5f ) < 0.0001f, "and a bone it did not lean on can be added" );

	float alone [ SKINS_BONES ] = { 0.0f, 1.0f };

	animation::weights_pack ( alone, made );
	animation::weights_lean ( made, 1, -0.5f );
	report.expect ( made.weights [ 0 ] == SKINS_WHOLE && made.slots [ 0 ] == 1, "a point on one bone alone keeps all of it" );

	stock::list < animation::skin_vertex > grid;
	float left [ SKINS_BONES ] = { 1.0f };
	float right [ SKINS_BONES ] = { 0.0f, 1.0f };

	for ( int32_t i = 0; i < 4; i++ ) {

		animation::weights_pack ( i % 2 == 0 ? left : right, made );
		grid.push ( made );

	}

	animation::weights_smooth ( grid, 1, 1, 0, 1.0f );
	report.expect ( stock::abs ( animation::weights_of ( grid [ 0 ], 0 ) - 0.5f ) < 0.0001f && grid [ 0 ].weights [ 0 ] + grid [ 0 ].weights [ 1 ] == SKINS_WHOLE, "smoothing takes a point toward the mean of its neighbors" );

}

void tests::skeleton_skin_refuses_damage_with_reasons ( check& report ) {

	world::world game;
	stock::text why;
	animation::skin_data data;

	world::world_start ( game );

	world::entity bone = skeleton_bone ( game, world::entity ( ), 0.0, 0.0, 0.0f, 1.0f );
	world::entity sprite = skeleton_sprite ( game, 0.0, 0.0, 1.0f, 1.0f );

	animation::skins_bind ( game, sprite, &bone, 1, why );
	report.expect ( animation::skins_read ( game, sprite, data, why ) && data.bound && !data.weighted, "a fresh skin reads" );

	auto damage = [ & ] ( int32_t offset, const void* bytes, int32_t size, const char* wanted ) {

		world::world_remove ( game, sprite, game.types.skin_2d );
		animation::skins_bind ( game, sprite, &bone, 1, why );

		uint8_t* cell = world::world_write ( game, sprite, game.types.skin_2d );

		if ( offset >= 64 && offset < 80 ) {

			world::store_handle handle;

			stock::bytes_copy ( &handle, cell + offset, 8 );
			world::store_put ( game.data, handle, bytes, size );
			stock::bytes_copy ( world::world_write ( game, sprite, game.types.skin_2d ) + offset, &handle, 8 );

		} else {

			stock::bytes_copy ( cell + offset, bytes, size );

		}

		why = stock::text ( );

		stock::list < float > points;
		stock::list < float > corners;
		code::module_mesh mesh;
		play::drawing_frame frame;
		bool refused = !animation::skins_read ( game, sprite, data, why ) && why.find ( wanted ) >= 0 && !play::drawing_skin ( game, sprite, frame, points, corners, mesh );

		report.expect ( refused, stock::writer ( ).add ( "refused with a reason: " ).add ( why ).get ( ) );

	};

	uint32_t zero = 0;
	uint8_t short_weights [ 10 ] = { };
	uint8_t far_slot [ 48 ] = { };
	uint8_t uneven [ 48 ] = { };
	uint8_t short_binds [ 10 ] = { };
	float broken [ 48 ] = { };
	uint16_t hundred = 100;
	uint16_t whole = 65535;

	far_slot [ 0 ] = 9;
	stock::bytes_copy ( far_slot + 4, &whole, 2 );
	stock::bytes_copy ( uneven + 4, &hundred, 2 );
	broken [ 0 ] = stock::float_nan;
	damage ( 80, &zero, 4, "1 to 64 cells each way, this one is 0 by 1" );
	damage ( 64, short_weights, 10, "the weights hold 10 bytes but the grid's 4 points need 48" );
	damage ( 64, far_slot, 48, "point 0 leans on slot 9 but a skin has 8" );
	damage ( 64, uneven, 48, "the weights of point 0 add up to 100, not 65535" );
	damage ( 72, short_binds, 10, "the binds hold 10 bytes, a skin's are 192" );
	damage ( 72, broken, 192, "the bind of slot 0 is not a number" );

	world::entity loose = world::world_create ( game );

	report.expect ( !animation::skins_bind ( game, sprite, &loose, 1, why ) && why.find ( "not an entity with a bone_2d" ) >= 0, "binding to something that is not a bone is refused" );

}

void tests::skeleton_skin_draws_as_triangles ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	skeleton_seen seen;
	lathe::view facts;
	stock::text why;

	world::world_start ( game );
	output.given = &seen;
	output.mesh = skeleton_mesh_record;
	output.picture = skeleton_picture_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( facts ) );

	world::entity bone = skeleton_bone ( game, world::entity ( ), 0.0, 0.0, 0.0f, 1.0f );
	world::entity sprite = skeleton_sprite ( game, 0.0, 0.0, 2.0f, 2.0f );
	world::entity plain = skeleton_sprite ( game, 3.0, 0.0, 1.0f, 1.0f );
	stock::list < animation::skin_vertex > weights;

	animation::skins_bind ( game, sprite, &bone, 1, why );
	weights.fill ( animation::skins_vertex_count ( 3, 2 ), animation::skin_vertex ( ) );

	for ( animation::skin_vertex& one : weights ) {

		one.slots [ 0 ] = 0;
		one.weights [ 0 ] = SKINS_WHOLE;

	}

	animation::skins_weights_write ( game, sprite, 3, 2, weights );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.meshes == 1 && seen.pictures == 1 && seen.count == 36, "a skinned sprite is drawn as its mesh, three by two cells in 36 corners, and a plain one as a picture" );
	report.expect ( seen.path == "skin.png" && seen.first [ 0 ] == 90.0f && seen.first [ 1 ] == 60.0f && stock::abs ( seen.first [ 2 ] - 96.666664f ) < 0.001f && seen.first [ 3 ] == 60.0f && stock::abs ( seen.first [ 4 ] - 96.666664f ) < 0.001f && seen.first [ 5 ] == 50.0f, "its corners are placed in the view like the sprite would be" );
	report.expect ( seen.corners [ 0 ] == 0.0f && seen.corners [ 1 ] == 1.0f && stock::abs ( seen.corners [ 4 ] - 0.33333334f ) < 1.0e-6f && stock::abs ( seen.corners [ 5 ] - 0.5f ) < 1.0e-6f, "with its picture spread over the grid, the top row at the picture's top" );

	animation::channels_set ( game, bone, CHANNELS_ANGLE, 3.1415927f );
	seen = skeleton_seen ( );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.meshes == 1 && stock::abs ( seen.first [ 0 ] - 110.0f ) < 0.001f && stock::abs ( seen.first [ 1 ] - 40.0f ) < 0.001f, "turning the bone a half turns the drawn mesh with it" );

	world::entity unused = plain;

	report.expect ( unused.valid ( ), "the plain sprite stays a picture" );

}

bool tests::skeleton_mesh_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const stock::text& root = *static_cast < const stock::text* > ( given );
	const float points [ 12 ] = { 0.0f, 0.0f, 32.0f, 0.0f, 32.0f, 16.0f, 0.0f, 0.0f, 32.0f, 16.0f, 0.0f, 16.0f };
	const float corners [ 12 ] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float lower [ 12 ] = { };

	for ( int32_t i = 0; i < 12; i++ )
		lower [ i ] = i % 2 == 1 ? points [ i ] + 16.0f : points [ i ];

	paint.content_root = root;

	return graphics::canvas_game_mesh ( paint, stock::text ( "two.png" ), points, corners, 6, white, true ) && graphics::canvas_game_mesh ( paint, stock::text ( "two.png" ), lower, corners, 6, white, false );

}

void tests::skeleton_meshes_draw_on_the_reference_renderer ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-skin", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	image::picture two;
	stock::list < uint8_t > png;

	two.create ( 2, 1, image::layout::RGBA8 );
	two.pixels [ 0 ] = 255;
	two.pixels [ 3 ] = 255;
	two.pixels [ 6 ] = 255;
	two.pixels [ 7 ] = 255;
	image::png_write ( two, png );
	os::file_replace ( stock::path_join ( root, "two.png" ), png.data ( ), png.count ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, 32, 32, nullptr, skeleton_mesh_fill, &root, pixels, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( root );

	if ( !report.expect ( drawn && pixels.count ( ) == 32 * 32 * 4, why.empty ( ) ? "two meshes of a two-pixel picture are drawn" : why.get ( ) ) )
		return;

	const uint8_t* crisp_left = pixels.data ( ) + ( 8 * 32 + 14 ) * 4;
	const uint8_t* crisp_right = pixels.data ( ) + ( 8 * 32 + 17 ) * 4;
	const uint8_t* smooth_left = pixels.data ( ) + ( 24 * 32 + 14 ) * 4;
	stock::writer said;

	said.add ( "a crisp mesh keeps each texel square, red then blue, while a smooth one blends them near the seam: " ).number ( crisp_left [ 0 ] ).letter ( '/' ).number ( crisp_left [ 2 ] ).add ( ", " ).number ( crisp_right [ 2 ] ).add ( ", " ).number ( smooth_left [ 2 ] );
	report.expect ( crisp_left [ 0 ] == 255 && crisp_left [ 2 ] == 0 && crisp_right [ 2 ] == 255 && smooth_left [ 2 ] > 30, said.get ( ) );

}

void tests::skeleton_scenes_keep_skins ( check& report ) {

	journal_bench bench;
	journal_bench copy;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	journal_bench_start ( copy );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result first = workshop::actions_command ( registry, at, "bone_create name=Upper x=-1 length=1" );
	workshop::action_result second = workshop::actions_command ( registry, at, stock::writer ( ).add ( "bone_create name=Lower x=1 length=1 angle=0.5 parent=" ).add ( first.value ).get ( ) );
	uint64_t sprite = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, sprite, "sprite_2d.picture", "\"arm.png\"" );
	workshop::journal_set ( bench.doc, sprite, "sprite_2d.size", "2 0.5" );

	workshop::action_result bound = workshop::actions_command ( registry, at, stock::writer ( ).add ( "skin_bind id=@" ).natural ( sprite ).add ( " columns=4 rows=2 bones=\"" ).add ( first.value ).letter ( ' ' ).add ( second.value ).letter ( '"' ).get ( ) );

	if ( !report.expect ( first.fine && second.fine && bound.fine, bound.message.get ( ) ) )
		return;

	stock::text saved = journal_text ( bench );
	stock::text why;
	uint32_t loaded = world::scenes_load ( copy.game, copy.set, "level", saved.get ( ), saved.size ( ), why );

	report.expect ( loaded != SCENE_NONE, why.empty ( ) ? "the scene with the skin loads again" : why.get ( ) );

	animation::skin_mesh before;
	animation::skin_mesh after;
	world::entity here = world::scenes_find ( bench.game, sprite );
	world::entity there = world::scenes_find ( copy.game, sprite );
	bool same = animation::skins_mesh ( bench.game, here, before ) && animation::skins_mesh ( copy.game, there, after ) && before.points.count ( ) == 30 && before.points.count ( ) == after.points.count ( );

	for ( int32_t i = 0; same && i < before.points.count ( ); i++ )
		same = stock::double_bits ( before.points [ i ] ) == stock::double_bits ( after.points [ i ] );

	report.expect ( same, "its bones, weights and binds come back, so the mesh lands on the same bits" );

	animation::skin_data data;

	report.expect ( animation::skins_read ( copy.game, there, data, why ) && data.weighted && data.columns == 4 && data.rows == 2 && world::scene_key ( copy.game, data.bones [ 1 ] ) == workshop::actions_id ( second.value.get ( ) ), "and its bone links point at the same bones" );
	stock::lines_writer again;

	world::scenes_save ( copy.game, loaded, again );
	report.expect ( stock::text ( again.out.get ( ), again.out.size ( ) ) == saved, "and it saves to the same text" );

}

void tests::skeleton_actions_bind_weigh_and_undo ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	stock::text empty = journal_text ( bench );
	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "bone_create name=Spine x=0.5 y=1 angle=1.5 length=2" );
	world::entity spine = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );
	animation::bone_shape shape;

	report.expect ( made.fine && bench.doc.at == steps + 1 && animation::bones_read ( bench.game, spine, shape ) && shape.length == 2.0f && shape.rest_position [ 0 ] == 0.5f && shape.rest_position [ 1 ] == 1.0f && shape.rest_angle == 1.5f, "bone_create makes a bone whose rest is where it starts, in one step" );

	uint64_t sprite = workshop::journal_create ( bench.doc );
	stock::writer line;

	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "skin_bind id=@" ).natural ( sprite ).add ( " bones=" ).add ( made.value ).get ( ) ).fine, "binding an entity with no sprite is refused" );
	workshop::journal_set ( bench.doc, sprite, "sprite_2d.size", "1 3" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "skin_bind id=@" ).natural ( sprite ).add ( " bones=@" ).natural ( sprite ).get ( ) ).fine, "binding to an entity that is not a bone is refused" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "skin_bind id=@" ).natural ( sprite ).add ( " bones=nine" ).get ( ) ).fine, "and so are bones that are not ids" );

	int32_t before_bind = bench.doc.at;
	stock::text unbound = journal_text ( bench );
	workshop::action_result bound = workshop::actions_command ( registry, at, stock::writer ( ).add ( "skin_bind id=@" ).natural ( sprite ).add ( " bones=" ).add ( made.value ).get ( ) );

	report.expect ( bound.fine && bench.doc.at == before_bind + 1 && bound.message.starts ( "bound Entity" ) && bound.message.ends ( " to 1 bone on a 1 by 1 mesh" ), bound.message.get ( ) );

	workshop::action_result weighed = workshop::actions_command ( registry, at, stock::writer ( ).add ( "skin_weights_auto id=@" ).natural ( sprite ).add ( " columns=2 rows=6" ).get ( ) );
	animation::skin_data data;
	stock::text why;

	report.expect ( weighed.fine && animation::skins_read ( bench.game, world::scenes_find ( bench.game, sprite ), data, why ) && data.columns == 2 && data.rows == 6 && data.vertices.count ( ) == 21, weighed.message.get ( ) );
	workshop::actions_command ( registry, at, "edit_undo" );
	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( journal_text ( bench ) == unbound, "undo takes the weights and then the binding away" );
	workshop::actions_command ( registry, at, "edit_redo" );

	line.add ( "field_set id=" ).add ( made.value ).add ( " field=rotation_2d.angle values=0.2" );
	workshop::actions_command ( registry, at, line.get ( ) );

	workshop::action_result rest = workshop::actions_command ( registry, at, stock::writer ( ).add ( "bones_rest id=" ).add ( made.value ).get ( ) );
	float angle = 0.0f;

	stock::bytes_copy ( &angle, world::world_read ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ), bench.game.types.rotation_2d ), 4 );
	report.expect ( rest.fine && angle == 1.5f && rest.message == "put 1 bone back at rest", rest.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "bones_rest id=@" ).natural ( sprite ).get ( ) ).fine, "an entity with no bones has no rest to go to" );

	while ( bench.doc.at > steps )
		workshop::actions_command ( registry, at, "edit_undo" );

	report.expect ( journal_text ( bench ) == empty, "and every step undoes" );

}

uint64_t tests::skeleton_hash_pose ( world::world& game, world::entity skin, const stock::list < world::entity >& bones, int32_t ticks ) {

	uint64_t hash = 0;
	animation::skin_mesh mesh;

	for ( int32_t tick = 0; tick < ticks; tick++ ) {

		for ( int32_t b = 0; b < bones.count ( ); b++ )
			animation::channels_set ( game, bones [ b ], CHANNELS_ANGLE, 0.6f * stock::sin ( 0.05f * static_cast < float > ( tick ) + static_cast < float > ( b ) ) );

		animation::skins_mesh ( game, skin, mesh );
		hash = stock::hash_bytes ( mesh.points.data ( ), static_cast < int64_t > ( mesh.points.count ( ) ) * 8, hash );

	}

	return hash;

}

void tests::skeleton_skinning_is_the_same_everywhere ( check& report ) {

	world::world game;
	stock::list < world::entity > bones;
	stock::list < animation::skin_vertex > weights;
	stock::text why;

	world::world_start ( game );
	bones.push ( skeleton_bone ( game, world::entity ( ), -1.5, 0.1, 0.0f, 1.0f ) );
	bones.push ( skeleton_bone ( game, bones [ 0 ], 1.0, 0.0, 0.0f, 1.0f ) );
	bones.push ( skeleton_bone ( game, bones [ 1 ], 1.0, 0.0, 0.0f, 1.0f ) );

	world::entity skin = skeleton_sprite ( game, 0.0, 0.0, 3.0f, 0.6f );

	report.expect ( animation::skins_bind ( game, skin, bones.data ( ), bones.count ( ), why ) && animation::weights_auto ( game, skin, 8, 4, 4.0f, weights, why ) && animation::skins_weights_write ( game, skin, 8, 4, weights ), why.get ( ) );

	uint64_t hash = skeleton_hash_pose ( game, skin, bones, SKELETON_TESTS_TICKS );
	stock::writer said;

	said.add ( "120 ticks of a bending three-bone arm give the same bits on every system and build: " ).hex ( hash, 16 );
	report.expect ( hash == SKELETON_TESTS_HASH, said.get ( ) );

}

void tests::skeleton_scene_view_picks_and_turns_bones ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	workshop::action_result bone = workshop::actions_command ( registry, at, "bone_create name=Arm length=2" );
	uint64_t id = workshop::actions_id ( bone.value.get ( ) );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is there" ) )
		return;

	gui::node view = *found;
	float mid_x = 0.0f;
	float mid_y = 0.0f;
	float up_x = 0.0f;
	float up_y = 0.0f;

	made.selected = 0;
	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 1.5, 0.0, mid_x, mid_y );
	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 0.0, 2.0, up_x, up_y );
	shell_pointer_held ( made, mid_x, mid_y, false, false );
	shell_pointer_held ( made, mid_x, mid_y, true, false );
	shell_pointer_held ( made, mid_x, mid_y, false, false );
	report.expect ( made.selected == id, "a click on a bone's body picks it" );

	int32_t steps = bench.doc.steps.count ( );

	shell_pointer_held ( made, mid_x, mid_y, false, false );
	shell_pointer_held ( made, mid_x, mid_y, true, false );
	shell_pointer_held ( made, up_x, up_y, true, false );
	shell_pointer_held ( made, up_x, up_y, false, false );

	float angle = 0.0f;
	world::entity it = world::scenes_find ( bench.game, id );

	stock::bytes_copy ( &angle, world::world_read ( bench.game, it, bench.game.types.rotation_2d ), 4 );
	report.expect ( stock::abs ( angle - 1.5708f ) < 0.001f && bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).title == "Turn entity", "dragging a picked bone's body turns it to point at the pointer, as one step" );

	float near_x = 0.0f;
	float near_y = 0.0f;

	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 0.0, 0.0, near_x, near_y );
	shell_pointer_held ( made, near_x, near_y, false, false );
	shell_pointer_held ( made, near_x, near_y, true, false );
	shell_pointer_held ( made, near_x + 40.0f, near_y, true, false );
	shell_pointer_held ( made, near_x + 40.0f, near_y, false, false );

	double place [ 3 ] = { };

	it = world::scenes_find ( bench.game, id );
	stock::bytes_copy ( place, world::world_read ( bench.game, it, bench.game.types.position ), 24 );
	report.expect ( place [ 0 ] > 0.1 && bench.doc.steps.back ( ).title == "Move entity", "dragging it by its joint moves it" );

}

void tests::skeleton_tests ( suite& into ) {

	into.add ( "skeleton_affine_math_is_exact", skeleton_affine_math_is_exact );
	into.add ( "skeleton_bones_place_tips_and_aim", skeleton_bones_place_tips_and_aim );
	into.add ( "skeleton_skin_follows_its_bones", skeleton_skin_follows_its_bones );
	into.add ( "skeleton_weights_pack_exactly", skeleton_weights_pack_exactly );
	into.add ( "skeleton_skin_refuses_damage_with_reasons", skeleton_skin_refuses_damage_with_reasons );
	into.add ( "skeleton_skin_draws_as_triangles", skeleton_skin_draws_as_triangles );
	into.add ( "skeleton_meshes_draw_on_the_reference_renderer", skeleton_meshes_draw_on_the_reference_renderer );
	into.add ( "skeleton_scenes_keep_skins", skeleton_scenes_keep_skins );
	into.add ( "skeleton_actions_bind_weigh_and_undo", skeleton_actions_bind_weigh_and_undo );
	into.add ( "skeleton_skinning_is_the_same_everywhere", skeleton_skinning_is_the_same_everywhere );
	into.add ( "skeleton_scene_view_picks_and_turns_bones", skeleton_scene_view_picks_and_turns_bones );

}
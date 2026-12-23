#include "tests/drawing_tests/drawing_tests.h"
#include "play/session/session.h"
#include "play/animating/animating.h"
#include "world/resources/resources.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/matrices/matrices.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/store/store.h"
#include "world/cells/cells.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "graphics/offscreen/offscreen.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"

void tests::drawing_record ( void* given, const lathe::shape& one ) {

	static_cast < drawing_seen* > ( given )->shapes.push ( one );

}

world::entity tests::drawing_entity ( world::world& game, double x, double y, double z ) {

	world::entity one = world::world_create ( game );
	double at [ 3 ] = { x, y, z };

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );

	return one;

}

bool tests::drawing_near ( float a, float b ) {

	return stock::abs ( a - b ) < 0.01f;

}

void tests::drawing_places_shapes_in_the_view ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;
	lathe::shape_2d red;
	lathe::shape_2d round;
	lathe::camera_2d lens;
	const float twice [ 3 ] = { 2.0f, 2.0f, 1.0f };
	const float quarter = 1.5707963f;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	play::drawing_add ( plan, &output );
	play::drawing_add ( plan, &output );
	report.expect ( plan.systems.count ( ) == 3 && world::schedule_build ( plan ) && world::schedule_find ( plan, DRAWING_MESHES_SYSTEM ) >= 0 && world::schedule_find ( plan, ANIMATING_SYSTEM ) >= 0, "the mesh and shape drawing and clip playing are three engine systems, added once" );

	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.shapes.empty ( ), "a world without shapes draws nothing" );

	red.color = { 1.0f, 0.0f, 0.0f, 1.0f };
	round.kind = lathe::SHAPE_2D_CIRCLE;

	world::entity box = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity holder = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity ball = drawing_entity ( game, 1.0, 0.0, -1.0 );

	stock::bytes_copy ( world::world_add ( game, box, game.types.shape_2d ), &red, sizeof ( lathe::shape_2d ) );
	stock::bytes_copy ( world::world_add ( game, holder, game.types.rotation_2d ), &quarter, 4 );
	stock::bytes_copy ( world::world_add ( game, holder, game.types.scale ), twice, 12 );
	stock::bytes_copy ( world::world_add ( game, ball, game.types.shape_2d ), &round, sizeof ( lathe::shape_2d ) );
	world::hierarchy_set_parent ( game, ball, holder, 0 );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.shapes.count ( ) == 2, "every entity with a shape is drawn" ) )
		return;

	const lathe::shape& first = seen.shapes [ 0 ];
	const lathe::shape& second = seen.shapes [ 1 ];

	report.expect ( first.kind == lathe::shape_kind::ELLIPSE && second.kind == lathe::shape_kind::BOX, "the deeper one first, then the nearer" );
	report.expect ( drawing_near ( second.center [ 0 ], 100.0f ) && drawing_near ( second.center [ 1 ], 50.0f ) && drawing_near ( second.size [ 0 ], 10.0f ) && second.color [ 0 ] == 1.0f && second.color [ 1 ] == 0.0f, "with no camera, the origin is the view's middle and ten units fill its height" );
	report.expect ( drawing_near ( first.center [ 0 ], 100.0f ) && drawing_near ( first.center [ 1 ], 30.0f ) && drawing_near ( first.size [ 0 ], 20.0f ) && drawing_near ( first.angle, -quarter ), "a child is turned, scaled and moved by its parent" );

	world::entity eye = drawing_entity ( game, 2.0, 0.0, 0.0 );

	lens.height = 20.0f;
	stock::bytes_copy ( world::world_add ( game, eye, game.types.camera_2d ), &lens, sizeof ( lathe::camera_2d ) );
	seen.shapes.clear ( );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.shapes.count ( ) == 2 && drawing_near ( seen.shapes [ 1 ].center [ 0 ], 90.0f ) && drawing_near ( seen.shapes [ 1 ].size [ 0 ], 5.0f ), "a camera centers the view on itself and shows its height in units" );

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;

	world::world_start ( authored );
	world::world_create ( authored );
	report.expect ( play::play_start ( play, authored, none ) && world::schedule_find ( play.plan, DRAWING_SYSTEM ) >= 0 && play.plan.built, "every play world, the editor's and a shipped game's, draws its shapes" );

}

void tests::drawing_camera_background_fills_the_view ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;
	lathe::camera_2d lens;
	lathe::shape_2d look;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity eye = drawing_entity ( game, 5.0, 3.0, 0.0 );
	world::entity box = drawing_entity ( game, 5.0, 3.0, 0.0 );

	stock::bytes_copy ( world::world_add ( game, eye, game.types.camera_2d ), &lens, sizeof ( lathe::camera_2d ) );
	stock::bytes_copy ( world::world_add ( game, box, game.types.shape_2d ), &look, sizeof ( lathe::shape_2d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.shapes.count ( ) == 1, "a camera with a clear background adds nothing behind the scene" );

	lens.background = { 0.46f, 0.7f, 0.92f, 1.0f };
	stock::bytes_copy ( world::world_write ( game, eye, game.types.camera_2d ), &lens, sizeof ( lathe::camera_2d ) );
	seen.shapes.clear ( );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	report.expect ( seen.shapes.count ( ) == 2 && drawing_near ( seen.shapes [ 0 ].size [ 0 ], 200.0f ) && drawing_near ( seen.shapes [ 0 ].size [ 1 ], 100.0f ) && drawing_near ( seen.shapes [ 0 ].center [ 0 ], 100.0f ) && seen.shapes [ 0 ].color [ 2 ] == 0.92f, "with a background it fills the whole view in its color first, under everything" );

}

void tests::drawing_pixel_cameras_land_on_whole_pixels ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;
	lathe::camera_2d lens;
	lathe::sprite_2d hero;
	lathe::shape_2d block;
	world::store_handle path;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	output.picture = drawing_picture_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 320;
	facts.height = 180;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity eye = drawing_entity ( game, 0.03, 0.01, 0.0 );
	world::entity one = drawing_entity ( game, 0.3, 0.2, 0.0 );
	world::entity two = drawing_entity ( game, -1.13, 0.47, 0.0 );

	stock::bytes_copy ( world::world_add ( game, eye, game.types.camera_2d ), &lens, sizeof ( lathe::camera_2d ) );

	uint8_t* cell = world::world_add ( game, one, game.types.sprite_2d );

	stock::bytes_copy ( cell, &hero, sizeof ( lathe::sprite_2d ) );
	world::store_text_set ( game.data, path, "art/hero.png" );
	stock::bytes_copy ( cell, &path, 8 );
	stock::bytes_copy ( world::world_add ( game, two, game.types.shape_2d ), &block, sizeof ( lathe::shape_2d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	auto whole = [ ] ( float value ) {

		return stock::abs ( value - stock::round ( value ) ) < 0.001f;

	};

	report.expect ( seen.pictures.count ( ) == 1 && !whole ( seen.pictures [ 0 ].center [ 0 ] - seen.pictures [ 0 ].size [ 0 ] * 0.5f ), "without pixels set, a sprite lands where its place falls, between pixels" );

	lens.pixels = 16.0f;
	stock::bytes_copy ( world::world_write ( game, eye, game.types.camera_2d ), &lens, sizeof ( lathe::camera_2d ) );
	seen.pictures.clear ( );
	seen.shapes.clear ( );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.pictures.count ( ) == 1 && seen.shapes.count ( ) == 1, "a pixel camera draws the same things" ) )
		return;

	const code::module_picture& sprite = seen.pictures [ 0 ];
	const lathe::shape& box = seen.shapes [ 0 ];

	report.expect ( drawing_near ( sprite.size [ 0 ], 16.0f ), "at sixteen art pixels a unit and a view 180 high, one art pixel is one screen pixel, the whole step that comes nearest to showing ten units" );
	report.expect ( whole ( sprite.center [ 0 ] - sprite.size [ 0 ] * 0.5f ) && whole ( sprite.center [ 1 ] - sprite.size [ 1 ] * 0.5f ) && whole ( box.center [ 0 ] - box.size [ 0 ] * 0.5f ) && whole ( box.center [ 1 ] - box.size [ 1 ] * 0.5f ), "and a sprite's and a shape's edges land on whole screen pixels" );

	facts.height = 360;
	facts.width = 641;
	stock::bytes_copy ( world::resource_write ( game, game.types.view ), &facts, sizeof ( lathe::view ) );
	seen.pictures.clear ( );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.pictures.count ( ) == 1 && drawing_near ( seen.pictures [ 0 ].size [ 0 ], 32.0f ) && whole ( seen.pictures [ 0 ].center [ 0 ] - 16.0f ), "a view 360 high doubles every art pixel, still on whole pixels with an odd width" );

}

void tests::drawing_picture_record ( void* given, const code::module_picture& one ) {

	drawing_seen& seen = *static_cast < drawing_seen* > ( given );

	seen.pictures.push ( one );
	seen.picture_paths.push ( stock::text ( one.path ) );
	seen.order.push ( 1 );

}

void tests::drawing_places_sprites_with_shapes ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;
	lathe::shape_2d floor;
	lathe::sprite_2d hero;
	world::store_handle path;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	output.picture = drawing_picture_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity back = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity front = drawing_entity ( game, 2.0, 0.0, -1.0 );

	stock::bytes_copy ( world::world_add ( game, back, game.types.shape_2d ), &floor, sizeof ( lathe::shape_2d ) );
	hero.size = { 2.0f, 1.0f };
	hero.pivot = { 0.5f, 0.0f };
	hero.frame = 5;
	hero.columns = 4;
	hero.rows = 2;
	hero.flip_x = true;

	uint8_t* cell = world::world_add ( game, front, game.types.sprite_2d );

	stock::bytes_copy ( cell, &hero, sizeof ( lathe::sprite_2d ) );
	world::store_text_set ( game.data, path, "art/hero.png" );
	stock::bytes_copy ( cell, &path, 8 );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.pictures.count ( ) == 1 && seen.shapes.count ( ) == 1, "a sprite_2d is drawn as a picture beside the shapes" ) )
		return;

	const code::module_picture& one = seen.pictures [ 0 ];

	report.expect ( seen.picture_paths [ 0 ] == "art/hero.png" && one.crisp && one.flip_x, "with its picture, crisp unless smooth is on, and flipped as asked" );
	report.expect ( drawing_near ( one.window [ 0 ], 0.25f ) && drawing_near ( one.window [ 1 ], 0.5f ) && drawing_near ( one.window [ 2 ], 0.25f ) && drawing_near ( one.window [ 3 ], 0.5f ), "frame 5 of a sheet four across and two down is the second cell of the second row" );
	report.expect ( drawing_near ( one.size [ 0 ], 20.0f ) && drawing_near ( one.size [ 1 ], 10.0f ) && drawing_near ( one.center [ 0 ], 120.0f ) && drawing_near ( one.center [ 1 ], 45.0f ), "two units wide and one high at ten pixels a unit, standing on its bottom middle" );

}

void tests::drawing_flipbooks_step_sprite_frames ( check& report ) {

	report.expect ( play::animating_page ( 4, 3, 10.0f, 0.25f, true ) == 6 && play::animating_page ( 4, 3, 10.0f, 0.35f, true ) == 4 && play::animating_page ( 4, 3, 10.0f, 0.95f, false ) == 6, "ten frames a second over three frames from the fifth: 0.25 seconds in is the seventh, looping wraps back, and without looping it holds the last" );

	world::world game;
	world::schedule plan;
	lathe::flipbook pages;
	lathe::sprite_2d hero;
	const double step [ 2 ] = { 0.1, 0.0 };
	uint32_t frame = 0;

	world::world_start ( game );
	play::animating_add ( plan );
	world::schedule_build ( plan );
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), step, 16 );

	world::entity one = drawing_entity ( game, 0.0, 0.0, 0.0 );

	pages.first = 2;
	pages.count = 4;
	pages.rate = 10.0f;
	stock::bytes_copy ( world::world_add ( game, one, game.types.sprite_2d ), &hero, sizeof ( lathe::sprite_2d ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.flipbook ), &pages, sizeof ( lathe::flipbook ) );

	for ( int32_t t = 0; t < 3; t++ )
		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );

	stock::bytes_copy ( &frame, world::world_read ( game, one, game.types.sprite_2d ) + 40, 4 );
	report.expect ( frame == 5, "three ticks of a tenth of a second move the sprite three frames on from the third" );

}

bool tests::drawing_crisp_fill (graphics::canvas& paint, gpu::commands list, void* given ) {

	const stock::text& root = *static_cast < const stock::text* > ( given );
	const float center [ 2 ] = { 16.0f, 8.0f };
	const float size [ 2 ] = { 32.0f, 16.0f };
	const float whole [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float lower [ 2 ] = { 16.0f, 24.0f };

	paint.content_root = root;

	return graphics::canvas_game_picture ( paint, stock::text ( "two.png" ), center, size, 0.0f, whole, white, false, false, true ) && graphics::canvas_game_picture ( paint, stock::text ( "two.png" ), lower, size, 0.0f, whole, white, false, false, false );

}

void tests::drawing_sprites_stay_crisp_or_smooth ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-crisp", root ) == os::file_error::NONE, "a temporary folder is made" ) )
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
	bool drawn = graphics::offscreen_draw ( on, 32, 32, nullptr, drawing_crisp_fill, &root, pixels, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( root );

	if ( !report.expect ( drawn && pixels.count ( ) == 32 * 32 * 4, why.empty ( ) ? "two copies of a two-pixel picture are drawn" : why.get ( ) ) )
		return;

	const uint8_t* crisp_left = pixels.data ( ) + ( 8 * 32 + 14 ) * 4;
	const uint8_t* crisp_right = pixels.data ( ) + ( 8 * 32 + 17 ) * 4;
	const uint8_t* smooth_left = pixels.data ( ) + ( 24 * 32 + 14 ) * 4;
	stock::writer said;

	said.add ( "a crisp sprite keeps each texel square, red then blue, while a smooth one blends them near the seam: " ).number ( crisp_left [ 0 ] ).letter ( '/' ).number ( crisp_left [ 2 ] ).add ( ", " ).number ( crisp_right [ 2 ] ).add ( ", " ).number ( smooth_left [ 2 ] );
	report.expect ( crisp_left [ 0 ] == 255 && crisp_left [ 2 ] == 0 && crisp_right [ 2 ] == 255 && smooth_left [ 2 ] > 30, said.get ( ) );

}

void tests::drawing_scene_record ( void* given, const graphics::scene_view& view, float x, float y, float width, float height ) {

	drawing_seen& seen = *static_cast < drawing_seen* > ( given );

	seen.scenes++;
	seen.items = view.items.count ( ) + graphics::batches_count ( *view.standing );
	seen.width = width;
	seen.parts.push ( x );
	seen.parts.push ( y );
	seen.parts.push ( width );
	seen.parts.push ( height );
	stock::bytes_copy ( seen.view_projection, view.view_projection, 64 );
	stock::bytes_copy ( seen.clear, view.clear, 16 );

	for ( int32_t i = 0; seen.items > 0 && i < 3; i++ )
		seen.first_place [ i ] = static_cast < float > ( view.standing->blocks [ 0 ].spots [ 0 ].place [ i ] - view.light.origin [ i ] );

}

void tests::drawing_places_meshes_for_a_camera ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	graphics::scene_keep kept;
	drawing_seen seen;
	lathe::view facts;
	lathe::mesh_3d cube;
	lathe::mesh_3d ball;
	lathe::camera_3d lens;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	output.scene = drawing_scene_record;
	output.kept = &kept;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity block = drawing_entity ( game, 10.0, 0.0, 0.0 );
	world::entity round = drawing_entity ( game, 12.0, 1.0, 0.0 );

	ball.shape = lathe::MESH_3D_SPHERE;
	stock::bytes_copy ( world::world_add ( game, block, game.types.mesh_3d ), &cube, sizeof ( lathe::mesh_3d ) );
	stock::bytes_copy ( world::world_add ( game, round, game.types.mesh_3d ), &ball, sizeof ( lathe::mesh_3d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.scenes == 0, "meshes without a 3D camera draw nothing" );

	world::entity eye = drawing_entity ( game, 10.0, 0.0, 5.0 );

	lens.background = { 0.2f, 0.3f, 0.4f, 1.0f };
	stock::bytes_copy ( world::world_add ( game, eye, game.types.camera_3d ), &lens, sizeof ( lathe::camera_3d ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.scenes == 1 && seen.items == 2 && seen.width == 200.0f, "a 3D camera draws every mesh as one scene in the view" ) )
		return;

	stock::matrix4 both;

	stock::bytes_copy ( &both, seen.view_projection, 64 );

	stock::vector4 middle = both * stock::vector4 { seen.first_place [ 0 ], seen.first_place [ 1 ], seen.first_place [ 2 ], 1.0f };

	report.expect ( drawing_near ( seen.first_place [ 0 ], 0.0f ) && drawing_near ( seen.first_place [ 2 ], -5.0f ), "meshes are placed relative to the camera, so far-off worlds keep their precision" );
	report.expect ( middle.w > 0.0f && drawing_near ( middle.x / middle.w, 0.0f ) && drawing_near ( middle.y / middle.w, 0.0f ) && middle.z / middle.w > 0.0f && middle.z / middle.w < 1.0f, "a mesh straight ahead lands in the middle of the view, inside the depth range" );
	report.expect ( drawing_near ( seen.clear [ 0 ], 0.0331f ) && drawing_near ( seen.clear [ 2 ], 0.1329f ), "the camera's background clears the view, as the light its color stands for" );

}

void tests::drawing_cameras_draw_without_perspective ( check& report ) {

	const float points [ 3 ] [ 3 ] = { { 3.0f, 2.0f, -5.0f }, { 3.0f, 2.0f, -50.0f }, { 0.0f, 0.0f, -10.0f } };
	world::world game;
	play::drawing_eye eye;
	lathe::camera_3d lens;
	stock::matrix4 both;

	world::world_start ( game );

	world::entity one = drawing_entity ( game, 0.0, 0.0, 0.0 );

	lens.height = 8.0f;
	world::cells_put ( game, one, game.types.camera_3d, lens );

	if ( !report.expect ( play::drawing_find_eye ( game, eye ) && eye.flat == 8.0f, "a camera with a height has no perspective" ) )
		return;

	play::drawing_eye_matrix ( eye, 2.0f, &both.columns [ 0 ].x );

	stock::vector4 near = both * stock::vector4 { points [ 0 ] [ 0 ], points [ 0 ] [ 1 ], points [ 0 ] [ 2 ], 1.0f };
	stock::vector4 far = both * stock::vector4 { points [ 1 ] [ 0 ], points [ 1 ] [ 1 ], points [ 1 ] [ 2 ], 1.0f };

	report.expect ( near.w == 1.0f && drawing_near ( near.x, 3.0f / 8.0f ) && drawing_near ( near.y, 0.5f ) && drawing_near ( far.x, near.x ) && drawing_near ( far.y, near.y ), "in a view 16 by 8 meters, a point 3 across and 2 up is at 3 eighths and a half, near or far" );
	report.expect ( near.z > far.z && far.z > 0.0f, "and nearer points still hide farther ones" );
	lens.height = 0.0f;
	lens.field_y = 90.0f;
	lens.shift = { 0.5f, -0.25f };
	world::cells_write ( game, one, game.types.camera_3d, lens );
	play::drawing_find_eye ( game, eye );
	play::drawing_eye_matrix ( eye, 1.0f, &both.columns [ 0 ].x );

	stock::vector4 ahead = both * stock::vector4 { points [ 2 ] [ 0 ], points [ 2 ] [ 1 ], points [ 2 ] [ 2 ], 1.0f };
	stock::vector4 beside = both * stock::vector4 { 10.0f, -5.0f, -10.0f, 1.0f };

	report.expect ( drawing_near ( ahead.x / ahead.w, -1.0f ) && drawing_near ( ahead.y / ahead.w, 0.5f ), "shifted half a view right and a quarter down, what is straight ahead moves to the left edge and half way up" );
	report.expect ( drawing_near ( beside.x / beside.w, 0.0f ) && drawing_near ( beside.y / beside.w, 0.0f ), "and the middle shows what is 45 degrees to the right" );

}

void tests::drawing_cameras_share_the_window ( check& report ) {

	const float wanted [ 12 ] = { 0.0f, 0.0f, 201.0f, 100.0f, 0.0f, 0.0f, 101.0f, 100.0f, 101.0f, 0.0f, 100.0f, 100.0f };
	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;
	lathe::camera_3d lens;
	graphics::scene_keep kept;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	output.scene = drawing_scene_record;
	output.kept = &kept;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 201;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );
	lens.view = { 0.0f, 0.0f, 0.5f, 1.0f };
	world::cells_put ( game, drawing_entity ( game, 0.0, 0.0, 0.0 ), game.types.camera_3d, lens );
	lens.view = { 0.5f, 0.0f, 0.5f, 1.0f };
	world::cells_put ( game, drawing_entity ( game, 1.0, 0.0, 0.0 ), game.types.camera_3d, lens );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.scenes == 2 && stock::bytes_equal ( seen.parts.data ( ), wanted + 4, 32 ), "two cameras with half a window each draw side by side, with no gap in an odd width" );
	lens.view = { 0.0f, 0.0f, 1.0f, 1.0f };
	world::cells_put ( game, drawing_entity ( game, 2.0, 0.0, 0.0 ), game.types.camera_3d, lens );
	world::cells_put ( game, drawing_entity ( game, 3.0, 0.0, 0.0 ), game.types.camera_3d, lens );
	seen.scenes = 0;
	seen.parts.clear ( );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.scenes == 3 && stock::bytes_equal ( seen.parts.data ( ), wanted, 48 ), "a camera for the whole window is drawn behind them, and only the first such one" );

}
void tests::drawing_types_match_the_sdk ( check& report ) {

	world::world game;
	stock::lines_writer out;
	lathe::shape_2d look;

	world::world_start ( game );

	const world::type_record* shape = world::types_at ( game.types, game.types.shape_2d );
	const world::type_record* camera = world::types_at ( game.types, game.types.camera_2d );

	report.expect ( shape && camera && shape->size == static_cast < int32_t > ( sizeof ( lathe::shape_2d ) ) && camera->size == static_cast < int32_t > ( sizeof ( lathe::camera_2d ) ), "shape_2d and camera_2d have the SDK's layout" );
	report.expect ( shape && shape->defaults.count ( ) == 20 && stock::bytes_equal ( shape->defaults.data ( ), &look, 20 ), "and its defaults: a white box" );

	const world::type_record* mesh = world::types_at ( game.types, game.types.mesh_3d );
	const world::type_record* lens = world::types_at ( game.types, game.types.camera_3d );
	const world::type_record* light = world::types_at ( game.types, game.types.light_3d );
	lathe::mesh_3d mesh_look;
	lathe::camera_3d lens_look;
	lathe::light_3d light_look;

	report.expect ( mesh && lens && light && mesh->size == static_cast < int32_t > ( sizeof ( lathe::mesh_3d ) ) && lens->size == static_cast < int32_t > ( sizeof ( lathe::camera_3d ) ) && light->size == static_cast < int32_t > ( sizeof ( lathe::light_3d ) ), "mesh_3d, camera_3d and light_3d have the SDK's layout" );
	report.expect ( mesh && lens && light && stock::bytes_equal ( mesh->defaults.data ( ), &mesh_look, mesh->size ) && stock::bytes_equal ( lens->defaults.data ( ), &lens_look, lens->size ) && stock::bytes_equal ( light->defaults.data ( ), &light_look, static_cast < int32_t > ( __builtin_offsetof ( lathe::light_3d, shadows ) ) + 1 ), "and the SDK's defaults: a white cube, a 60 degree lens and a warm white sun with a 10 meter reach, a 45 degree cone and shadows" );

	world::entity one = world::world_create ( game );

	look.color = { 1.0f, 0.5f, 0.0f, 1.0f };
	stock::bytes_copy ( world::world_add ( game, one, game.types.shape_2d ), &look, sizeof ( lathe::shape_2d ) );
	world::scene_write_entity ( game, one, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	report.expect ( written.find ( "shape_2d.color 1.0 0.5 0.0 1.0" ) >= 0, written.get ( ) );

}

void tests::drawing_sun_rings_stay_in_bounds ( check& report ) {

	world::world game;
	graphics::mesh_light light;
	lathe::light_3d sun;

	world::world_start ( game );

	world::entity one = world::world_create ( game );
	void* cell = world::world_add ( game, one, game.types.light_3d );

	sun.shadow_reach = 40.0f;
	sun.rings = 2;
	sun.ring_step = 5.0f;
	sun.ring_blend = 0.4f;
	sun.ring_size = 2048;
	stock::bytes_copy ( cell, &sun, sizeof ( sun ) );
	play::drawing_light ( game, { }, { }, light );
	report.expect ( light.shadow_reach == 40.0f && light.rings == 2 && light.ring_step == 5.0f && light.ring_blend == 0.4f && light.ring_size == 2048, "the sun's shadow settings reach the renderer as the scene gives them" );

	sun.shadow_reach = -5.0f;
	sun.rings = 0;
	sun.ring_step = 0.0f;
	sun.ring_blend = -1.0f;
	sun.ring_size = 0;
	stock::bytes_copy ( cell, &sun, sizeof ( sun ) );
	play::drawing_light ( game, { }, { }, light );
	report.expect ( light.shadow_reach == 1.0f && light.rings == 1 && light.ring_step == 1.1f && light.ring_blend == 0.0f && light.ring_size == 256, "values too low become 1 meter, one ring, a step of 1.1, no blend and 256 texels" );

	sun.rings = 4000000000u;
	sun.ring_blend = 7.0f;
	sun.ring_size = 4000000000u;
	stock::bytes_copy ( cell, &sun, sizeof ( sun ) );
	play::drawing_light ( game, { }, { }, light );
	report.expect ( light.rings == 4 && light.ring_blend == 1.0f && light.ring_size == 4096, "and values too high become four rings, a full blend and 4096 texels" );

}

void tests::drawing_a_night_scene_has_no_sun ( check& report ) {

	world::world game;
	lathe::light_3d lamp;
	float sun [ 3 ] = { };

	world::world_start ( game );

	for ( int32_t k = 0; k < 3; k++ ) {

		graphics::mesh_light light;

		if ( k > 0 ) {

			world::entity one = world::world_create ( game );

			lamp.kind = k == 1 ? lathe::LIGHT_3D_POINT : lathe::LIGHT_3D_SUN;
			stock::bytes_copy ( world::world_add ( game, one, game.types.light_3d ), &lamp, sizeof ( lamp ) );

		}

		play::drawing_light ( game, { }, { }, light );
		sun [ k ] = light.sun_color [ 1 ];

	}

	report.expect ( sun [ 0 ] > 0.5f, "a scene without lights is lit by a sun, so its first mesh can be seen" );
	report.expect ( sun [ 1 ] == 0.0f, "one with a lamp and no sun is lit by the lamp alone" );
	report.expect ( sun [ 2 ] > 0.5f, "and a sun of its own shines beside the lamp" );

}

void tests::drawing_tests ( suite& into ) {

	into.add ( "drawing_places_shapes_in_the_view", drawing_places_shapes_in_the_view );
	into.add ( "drawing_camera_background_fills_the_view", drawing_camera_background_fills_the_view );
	into.add ( "drawing_pixel_cameras_land_on_whole_pixels", drawing_pixel_cameras_land_on_whole_pixels );
	into.add ( "drawing_places_sprites_with_shapes", drawing_places_sprites_with_shapes );
	into.add ( "drawing_sprites_stay_crisp_or_smooth", drawing_sprites_stay_crisp_or_smooth );
	into.add ( "drawing_flipbooks_step_sprite_frames", drawing_flipbooks_step_sprite_frames );
	into.add ( "drawing_places_meshes_for_a_camera", drawing_places_meshes_for_a_camera );
	into.add ( "drawing_cameras_draw_without_perspective", drawing_cameras_draw_without_perspective );
	into.add ( "drawing_cameras_share_the_window", drawing_cameras_share_the_window );
	into.add ( "drawing_types_match_the_sdk", drawing_types_match_the_sdk );
	into.add ( "drawing_sun_rings_stay_in_bounds", drawing_sun_rings_stay_in_bounds );
	into.add ( "drawing_a_night_scene_has_no_sun", drawing_a_night_scene_has_no_sun );

}
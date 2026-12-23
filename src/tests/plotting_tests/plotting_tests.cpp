#include "tests/plotting_tests/plotting_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "code/loader/host/host.h"
#include "os/files/folders/folders.h"
#include "play/plotting/plotting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "world/world/world.h"

constinit int32_t tests::plotting_known = -1;

template < >
int32_t lathe::id_of < lathe::shaped_3d > ( ) {

	return tests::plotting_known;

}

void tests::plotting_make_glue ( lathe::context& at ) {

	const lathe::vector3 points [ 4 ] = { { -0.5f, -0.5f, 0.0f }, { 0.5f, -0.5f, 0.0f }, { 0.5f, 0.5f, 0.0f }, { -0.5f, 0.5f, 0.0f } };
	const uint32_t corners [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	lathe::query < lathe::shaped_3d& > things;
	lathe::commands make;
	bool any = false;

	things.at = &at;
	things.index = 0;
	make.at = &at;

	for ( auto [ shape ] : things ) {

		any = true;
		shape.metal = static_cast < float > ( make.read ( shape.points ).count );
		shape.rough = make.read ( shape.points ) [ 2 ].y;

	}

	if ( any )
		return;

	lathe::shaped_3d shape;
	lathe::entity made = make.create < lathe::shaped_3d > ( );

	shape.color = { 0.0f, 1.0f, 0.0f, 1.0f };
	make.set ( made, shape );
	make.fill ( made, shape, shape.points, points, 4 );
	make.fill ( made, shape, shape.corners, corners, 6 );

}

int32_t tests::plotting_entry ( lathe::registry* into ) {

	const lathe::access access = lathe::access::WRITE;
	lathe::query_info query;
	lathe::system_info make;

	plotting_known = into->calls->type_find ( into, "shaped_3d" );
	query.types = &plotting_known;
	query.accesses = &access;
	query.count = 1;
	make.name = "plotting_make";
	make.when = lathe::phase::TICK;
	make.run = plotting_make_glue;
	make.writes = &plotting_known;
	make.write_count = 1;
	make.queries = &query;
	make.query_count = 1;

	return plotting_known >= 0 && into->calls->system_add ( into, &make ) >= 0 ? 0 : 1;

}

bool tests::plotting_play ( check& report, world::world& game, int32_t ticks ) {

	world::schedule plan;
	code::module_host host;
	stock::text why;

	code::module_host_start ( host, game, plan );

	if ( !report.expect ( code::module_register ( host, plotting_entry, why ), why.get ( ) ) )
		return false;

	for ( int32_t t = 0; t < ticks; t++ )
		world::schedule_tick ( plan, game, nullptr );

	return true;

}

graphics::shaped_mesh tests::plotting_square ( ) {

	graphics::shaped_mesh made;

	made.key = stock::name ( "a square" );
	made.version = 1;
	made.points = plotting_points;
	made.corners = plotting_corners;
	made.point_count = 4;
	made.corner_count = 6;

	return made;

}

void tests::plotting_fills_lists_from_game_code ( check& report ) {

	world::world game;
	world::query_walk walk;
	world::query_chunk chunk;
	lathe::shaped_3d shape;
	graphics::shaped_mesh made;

	world::world_start ( game );

	if ( !plotting_play ( report, game, 2 ) || !report.expect ( world::query_each ( game, game.types.shaped_3d, walk, chunk ) && chunk.count == 1, "a system of the game makes one shape" ) )
		return;

	world::cells_read ( game, chunk.ids [ 0 ], game.types.shaped_3d, shape );
	report.expect ( play::plotting_read ( game, chunk.ids [ 0 ], shape, 1, made ) && made.point_count == 4 && made.corner_count == 6 && !made.normals && !made.across, "it holds the four points and six corners it was filled with" );
	report.expect ( made.points && made.points [ 7 ] == 0.5f && made.corners && made.corners [ 5 ] == 3, "with their values" );

	graphics::shaped_mesh other;

	report.expect ( play::plotting_read ( game, chunk.ids [ 0 ], shape, 2, other ) && !( other.key == made.key ), "the same shape of another game on the same window is a mesh of its own" );
	report.expect ( shape.metal == 4.0f && shape.rough == 0.5f, "and the next tick's code reads them back" );

}

void tests::plotting_draws_what_was_filled ( check& report ) {

	materials_case one;
	world::world game;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	world::world_start ( game );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) && plotting_play ( report, game, 1 ) ) {

		play::plotting_gather ( game, { }, 2, 1, one.shaped, one.items );
		report.expect ( one.items.empty ( ), "a camera that leaves out its layer does not draw it" );
		play::plotting_gather ( game, { }, LATHE_LAYERS_ALL, 1, one.shaped, one.items );

		if ( materials_draw ( report, on, one, pixels ) ) {

			int32_t green = 0;

			for ( int32_t i = 0; i < pixels.count ( ); i += 4 )
				green += pixels [ i ] == 0 && pixels [ i + 1 ] == 255 && pixels [ i + 2 ] == 0 ? 1 : 0;

			report.expect ( green == 32 * 32, stock::writer ( ).add ( "a square of 1 m filled by the game covers 32 by 32 pixels of 1/32 m: " ).number ( green ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::plotting_shades_without_normals ( check& report ) {

	const float points [ 12 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
	const uint32_t corners [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	graphics::shaped_mesh from;
	models::model bent;
	models::model flat;
	stock::text why;

	from.points = points;
	from.corners = corners;
	from.point_count = 4;
	from.corner_count = 6;
	report.expect ( graphics::shaped_model ( from, bent, why ) && bent.vertices.count ( ) == 4, why.get ( ) );
	from.smooth = false;
	report.expect ( graphics::shaped_model ( from, flat, why ) && flat.vertices.count ( ) == 6, why.get ( ) );

	if ( bent.vertices.count ( ) != 4 || flat.vertices.count ( ) != 6 )
		return;

	const float half = 0.70711f;

	report.expect ( stock::abs ( bent.vertices [ 0 ].normal [ 0 ] - half ) < 0.0001f && stock::abs ( bent.vertices [ 0 ].normal [ 2 ] - half ) < 0.0001f, "two triangles at a right angle share a normal halfway between them" );
	report.expect ( flat.vertices [ 0 ].normal [ 2 ] == 1.0f && flat.vertices [ 3 ].normal [ 0 ] == 1.0f, "and have their own when it is not smooth" );

}

void tests::plotting_says_what_is_wrong ( check& report ) {

	const uint32_t corners [ 6 ] = { 0, 1, 2, 0, 2, 4 };
	const float broken [ 9 ] = { 0.0f, 0.0f, 0.0f, 1.0f, stock::float_infinity, 0.0f, 0.0f, 1.0f, 0.0f };
	graphics::shaped_mesh one = plotting_square ( );
	stock::text why;

	one.corners = corners;
	report.expect ( !graphics::shaped_check ( one, why ) && why == "corner 5 of a shaped_3d is point 4, and it has 4", why.get ( ) );
	one.corner_count = 5;
	report.expect ( !graphics::shaped_check ( one, why ) && why == "a shaped_3d has 5 corners, which are not whole triangles", why.get ( ) );
	one.points = broken;
	one.point_count = 3;
	one.corner_count = 0;
	report.expect ( !graphics::shaped_check ( one, why ) && why == "point 1 of a shaped_3d is not a number", why.get ( ) );

}

void tests::plotting_frees_what_is_gone ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) ) {

		one.shaped.push ( plotting_square ( ) );
		materials_draw ( report, on, one, pixels, 4 );
		report.same ( one.files, 1, "a shape that stays the same is kept on the card once" );
		one.shaped_frames = 2;
		materials_draw ( report, on, one, pixels, SHAPED_KEPT_FRAMES + 6 );
		report.same ( one.files, 0, "and is freed 120 frames after it was last drawn" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::plotting_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	world::world game;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );

	world::world_start ( game );

	bool drawn = gpu::device_valid ( on ) && materials_begin ( report, one ) && plotting_play ( report, game, 1 );

	if ( drawn ) {

		play::plotting_gather ( game, { }, LATHE_LAYERS_ALL, 1, one.shaped, one.items );
		one.light.output = MESH_OUTPUT_LIT;
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "plotting_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 2 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "the card's shape is within 2 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );
		gpu_end ( session );

	}

	os::folder_remove_tree ( one.root );

}

void tests::plotting_tests ( suite& into ) {

	into.add ( "plotting_fills_lists_from_game_code", plotting_fills_lists_from_game_code );
	into.add ( "plotting_draws_what_was_filled", plotting_draws_what_was_filled );
	into.add ( "plotting_shades_without_normals", plotting_shades_without_normals );
	into.add ( "plotting_says_what_is_wrong", plotting_says_what_is_wrong );
	into.add ( "plotting_frees_what_is_gone", plotting_frees_what_is_gone );
	into.add ( "plotting_matches_on_the_graphics_card", plotting_matches_on_the_graphics_card );

}
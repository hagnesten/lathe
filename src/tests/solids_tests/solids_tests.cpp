#include "tests/solids_tests/solids_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "play/solids/solids.h"
#include "graphics/batches/batches.h"
#include "graphics/shadows/shadows.h"
#include "graphics/offscreen/offscreen.h"
#include "play/drawing/drawing.h"
#include "gpu/drawing/drawing.h"
#include "gpu/formats/formats.h"
#include "gpu/frames/frames.h"
#include "gpu/timing/timing.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/smoothing/smoothing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::solids_place ( world::world& in, world::entity one, double x, double y, double z ) {

	const double place [ 3 ] = { x, y, z };

	stock::bytes_copy ( world::world_write ( in, one, in.types.position ), place, 24 );

}

void tests::solids_field ( world::world& in, stock::list < world::entity >& made ) {

	world::world_start ( in );

	for ( int32_t i = 0; i < SOLIDS_TEST_COUNT; i++ ) {

		const int32_t types [ 2 ] = { in.types.position, in.types.mesh_3d };
		world::entity one = world::world_create_with ( in, types, 2 );
		uint32_t shape = static_cast < uint32_t > ( i % 5 );

		solids_place ( in, one, i % 40 - 20.0, 0.0, -( i / 40 ) - 4.0 );
		stock::bytes_copy ( world::world_write ( in, one, in.types.mesh_3d ), &shape, 4 );
		made.push ( one );

	}

}

void tests::solids_gather_only_what_changed ( check& report ) {

	world::world game;
	stock::list < world::entity > made;
	graphics::solid_batch kept;

	solids_field ( game, made );

	int32_t first = play::solids_gather ( game, kept );
	int64_t blocks = stock::memory_blocks ( );
	int32_t still = play::solids_gather ( game, kept );
	int64_t after = stock::memory_blocks ( );

	report.expect ( first > 1 && first == kept.used && graphics::batches_count ( kept ) == SOLIDS_TEST_COUNT, "the first gather reads every block of the world's meshes" );
	report.expect ( still == 0 && blocks == after, "when nothing changed the next one reads none and keeps the same memory" );

	solids_place ( game, made [ 0 ], 7.0, 8.0, 9.0 );
	report.same ( play::solids_gather ( game, kept ), 1, "moving one mesh reads its block alone, in the same tick too" );
	report.expect ( kept.blocks [ 0 ].spots [ 0 ].place [ 0 ] == 7.0 && kept.blocks [ 0 ].spots [ 0 ].place [ 2 ] == 9.0, "and its new place is kept" );

	world::world_destroy ( game, made.back ( ) );
	report.expect ( play::solids_gather ( game, kept ) == 1 && graphics::batches_count ( kept ) == SOLIDS_TEST_COUNT - 1, "a mesh that is gone leaves the list" );

	world::world_add ( game, made [ 0 ], game.types.model_3d );
	play::solids_gather ( game, kept );
	report.same ( graphics::batches_count ( kept ), SOLIDS_TEST_COUNT - 2, "and one that draws a model file instead leaves it too" );

}

void tests::solids_follow_parents_and_blending ( check& report ) {

	world::world game;
	world::smoothing smooth;
	graphics::solid_batch kept;

	world::world_start ( game );

	const int32_t types [ 2 ] = { game.types.position, game.types.mesh_3d };
	world::entity parent = world::world_create_with ( game, types, 1 );
	world::entity child = world::world_create_with ( game, types, 2 );

	solids_place ( game, child, 1.0, 0.0, 0.0 );
	world::hierarchy_set_parent ( game, child, parent, 0 );
	play::solids_gather ( game, kept );
	solids_place ( game, parent, 10.0, 0.0, 0.0 );
	play::solids_gather ( game, kept );
	report.expect ( graphics::batches_count ( kept ) == 1 && kept.blocks [ 0 ].spots [ 0 ].place [ 0 ] == 11.0, "a mesh follows its parent though its own place was not written" );

	world::smoothing_capture ( smooth, game );
	game.tick++;
	solids_place ( game, parent, 20.0, 0.0, 0.0 );
	game.tick++;
	smooth.blend = 0.25f;
	game.smooth = &smooth;
	play::solids_gather ( game, kept );
	report.expect ( stock::abs ( kept.blocks [ 0 ].spots [ 0 ].place [ 0 ] - 13.5 ) < 0.001, "between two ticks it stands between its two places" );
	smooth.blend = 0.5f;
	play::solids_gather ( game, kept );
	report.expect ( stock::abs ( kept.blocks [ 0 ].spots [ 0 ].place [ 0 ] - 16.0 ) < 0.001, "and moves on with every frame" );
	game.smooth = nullptr;
	play::solids_gather ( game, kept );
	report.expect ( kept.blocks [ 0 ].spots [ 0 ].place [ 0 ] == 21.0 && play::solids_gather ( game, kept ) == 0, "until it settles where it belongs and is read no more" );

}

void tests::solids_view ( graphics::scene_view& view ) {

	stock::matrix4 look = stock::look_at ( { 0.0f, 3.0f, 3.0f }, { 0.0f, 0.0f, -6.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 1 ] = 3.0f;
	view.eye [ 2 ] = 3.0f;
	view.light.sun_shadows = true;
	view.light.ring_size = MESH_RING_SIZE_LEAST;

}

void tests::solids_cuts_never_lose_what_shows ( check& report ) {

	world::world game;
	stock::list < world::entity > made;
	graphics::solid_batch kept;
	graphics::solid_cut cut;
	graphics::solid_picks picks;
	graphics::scene_view view;
	const double origin [ 3 ] = { };

	solids_field ( game, made );
	play::solids_gather ( game, kept );
	solids_view ( view );
	graphics::batches_cut ( view.view_projection, view.eye, SOLIDS_TEST_SIZE, cut );
	graphics::batches_pick ( kept, origin, cut, picks );

	stock::list < bool > picked;
	stock::matrix4 both;
	int32_t showing = 0;
	int32_t lost = 0;

	picked.fill ( kept.rooms, false );
	stock::bytes_copy ( &both, view.view_projection, 64 );

	for ( const auto& level : picks.groups [ 0 ].found )
		for ( const stock::list < uint32_t >& shape : level )
			for ( uint32_t row : shape )
				picked [ static_cast < int32_t > ( row ) ] = true;

	for ( int32_t b = 0; b < kept.used; b++ ) {

		for ( int32_t r = 0; r < kept.blocks [ b ].spots.count ( ); r++ ) {

			const double* place = kept.blocks [ b ].spots [ r ].place;
			bool shows = false;

			for ( int32_t corner = 0; corner < 9; corner++ ) {

				float reach = corner == 8 ? 0.0f : 0.5f;
				stock::vector4 at = both * stock::vector4 { static_cast < float > ( place [ 0 ] ) + ( corner & 1 ? reach : -reach ), static_cast < float > ( place [ 1 ] ) + ( corner & 2 ? reach : -reach ), static_cast < float > ( place [ 2 ] ) + ( corner & 4 ? reach : -reach ), 1.0f };

				shows = shows || ( stock::abs ( at.x ) <= at.w && stock::abs ( at.y ) <= at.w && at.z >= 0.0f && at.z <= at.w );

			}

			showing += shows ? 1 : 0;
			lost += shows && !picked [ kept.blocks [ b ].first + r ] ? 1 : 0;

		}

	}

	stock::writer said;

	said.add ( "of " ).number ( SOLIDS_TEST_COUNT ).add ( " meshes " ).number ( showing ).add ( " have a corner in view and " ).number ( picks.total ).add ( " are drawn, none of the first left out" );
	report.expect ( showing > 100 && lost == 0 && picks.total >= showing && picks.total < showing + showing / 4, said.get ( ) );

}

void tests::solids_levels_keep_the_outline_within_a_quarter_pixel ( check& report ) {

	graphics::solid_cut cut;
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 2.0f, 1.0f, 0.1f, 1000.0f );
	const float eye [ 3 ] = { };
	float matrix [ 16 ] = { };
	bool kept = true;
	int32_t before = 0;

	stock::bytes_copy ( matrix, &lens, 64 );
	graphics::batches_cut ( matrix, eye, 1000.0f, cut );

	for ( float away = 1.0f; away < 900.0f; away *= 1.1f ) {

		int32_t level = graphics::batches_level ( cut, graphics::solid::SPHERE, 0.5f, away );
		float segments = level == 0 ? 32.0f : level == 1 ? 16.0f : 8.0f;
		float gap = 0.5f * ( 1.0f - stock::cos ( stock::pi_float / segments ) );
		float pixels = gap * 500.0f / stock::max ( away - 0.5f, 0.001f );

		kept = kept && level >= before && ( level == 0 || pixels <= 0.2501f );
		before = level;

	}

	report.expect ( kept && before == 2, "a sphere loses segments with distance, never moving its outline more than a quarter of a pixel, and ends at eight" );
	report.same ( graphics::batches_level ( cut, graphics::solid::CUBE, 0.5f, 900.0f ), 0, "a cube always keeps its corners" );

}

bool tests::solids_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	return graphics::canvas_scene ( paint, *static_cast < const graphics::scene_view* > ( given ), 0.0f, 0.0f, SOLIDS_TEST_SIZE, SOLIDS_TEST_SIZE );

}

bool tests::solids_draw ( check& report, const graphics::scene_view& view, stock::list < uint8_t >& pixels, int64_t& triangles ) {

	gpu::device on = reference_device_open ( report );
	stock::text why;

	if ( !gpu::device_valid ( on ) )
		return false;

	bool drawn = graphics::offscreen_draw ( on, SOLIDS_TEST_SIZE, SOLIDS_TEST_SIZE, nullptr, solids_fill, const_cast < graphics::scene_view* > ( &view ), pixels, why );

	uint64_t frame = 0;
	int64_t draws = 0;

	gpu::frame_counts ( on, frame, draws, triangles );
	gpu::device_close ( on );

	return report.expect ( drawn && pixels.count ( ) == SOLIDS_TEST_SIZE * SOLIDS_TEST_SIZE * 4, why.empty ( ) ? "the field is drawn on the reference renderer" : why.get ( ) );

}

void tests::solids_whole_view ( const graphics::solid_batch& kept, graphics::scene_view& out ) {

	solids_view ( out );

	for ( int32_t b = 0; b < kept.used; b++ ) {

		for ( const graphics::solid_spot& spot : kept.blocks [ b ].spots ) {

			graphics::mesh_item item;

			item.shape = spot.shape;

			for ( int32_t i = 0; i < 3; i++ )
				item.model [ 12 + i ] = static_cast < float > ( spot.place [ i ] );

			out.items.push ( item );

		}

	}

}

void tests::solids_kept_draw_the_same_picture ( check& report ) {

	world::world game;
	stock::list < world::entity > made;
	graphics::solid_batch kept;
	graphics::scene_view cut;
	graphics::scene_view whole;
	stock::list < uint8_t > cut_pixels;
	stock::list < uint8_t > whole_pixels;
	int64_t cut_triangles = 0;
	int64_t whole_triangles = 0;

	solids_field ( game, made );
	play::solids_gather ( game, kept );
	solids_view ( cut );
	solids_whole_view ( kept, whole );
	cut.standing = &kept;
	cut.post.anti_aliasing = POST_SUPERSAMPLE;
	whole.post.anti_aliasing = POST_SUPERSAMPLE;

	if ( !solids_draw ( report, cut, cut_pixels, cut_triangles ) || !solids_draw ( report, whole, whole_pixels, whole_triangles ) )
		return;

	int32_t lit = 0;
	float worst = 0.0f;
	float apart = 0.0f;
	float total = 0.0f;

	for ( int32_t i = 0; i < cut_pixels.count ( ); i++ ) {

		if ( i % 4 == 3 )
			continue;

		float light = gpu::format_srgb_decode ( whole_pixels [ i ] / 255.0f );
		float off = stock::abs ( gpu::format_srgb_decode ( cut_pixels [ i ] / 255.0f ) - light );

		apart += off;
		total += light;
		worst = stock::max ( worst, off );
		lit += whole_pixels [ i ] > 40 ? 1 : 0;

	}

	stock::writer said;

	said.add ( "culled and with fewer segments far away, the field looks as it does drawn whole: " ).real ( apart / total * 100.0f ).add ( " percent of its light is elsewhere, and no pixel changes by more than one of its four samples, the worst by " ).real ( worst );
	report.expect ( lit > 1250 && apart < total * 0.01f && worst < 0.3f, said.get ( ) );
	said.clear ( );
	said.add ( "for " ).number ( cut_triangles ).add ( " triangles in place of " ).number ( whole_triangles );
	report.expect ( cut_triangles * 2 < whole_triangles, said.get ( ) );

	int64_t sampled_triangles = 0;

	cut.post.anti_aliasing = POST_SAMPLES_4;
	said.clear ( );

	if ( !solids_draw ( report, cut, cut_pixels, sampled_triangles ) )
		return;

	said.add ( "four samples a pixel keep as many segments as four shaded pixels for one, and take one more triangle to mix: " ).number ( sampled_triangles );
	report.same ( sampled_triangles, cut_triangles + 1, said.get ( ) );

}

void tests::solids_kept_cubes_draw_to_the_pixel ( check& report ) {

	world::world game;
	stock::list < world::entity > made;
	graphics::solid_batch kept;
	graphics::scene_view cut;
	graphics::scene_view whole;
	stock::list < uint8_t > cut_pixels;
	stock::list < uint8_t > whole_pixels;
	const uint32_t cube = 0;
	int64_t cut_triangles = 0;
	int64_t whole_triangles = 0;
	int32_t apart = 0;
	int32_t worst = 0;

	solids_field ( game, made );

	for ( world::entity one : made )
		stock::bytes_copy ( world::world_write ( game, one, game.types.mesh_3d ), &cube, 4 );

	play::solids_gather ( game, kept );
	solids_view ( cut );
	solids_whole_view ( kept, whole );
	cut.standing = &kept;

	if ( !solids_draw ( report, cut, cut_pixels, cut_triangles ) || !solids_draw ( report, whole, whole_pixels, whole_triangles ) )
		return;

	for ( int32_t i = 0; i < cut_pixels.count ( ); i++ ) {

		int32_t off = stock::abs ( static_cast < int32_t > ( cut_pixels [ i ] ) - static_cast < int32_t > ( whole_pixels [ i ] ) );

		apart += off > 0 ? 1 : 0;
		worst = stock::max ( worst, off );

	}

	stock::writer said;

	said.add ( "cubes, which keep every corner, draw the same through the kept rows as one by one: " ).number ( apart ).add ( " of " ).number ( cut_pixels.count ( ) ).add ( " values differ, the worst by " ).number ( worst );
	report.expect ( worst <= 1, said.get ( ) );

}

void tests::solids_draw_only_what_a_view_or_ring_holds ( check& report ) {

	world::world game;
	graphics::solid_batch kept;
	graphics::scene_view ahead;
	graphics::scene_view behind;
	graphics::scene_view* views [ 2 ] = { &ahead, &behind };
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 1000.0f );
	stock::matrix4 forward = lens * stock::look_at ( { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 back = lens * stock::look_at ( { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f } );
	const double away [ 5 ] = { 5.0, 20.0, 60.0, 200.0, 2000.0 };
	stock::list < uint8_t > pixels;
	int64_t bare = 0;
	int64_t seen = 0;
	int64_t unseen = 0;

	world::world_start ( game );

	const int32_t types [ 2 ] = { game.types.position, game.types.mesh_3d };

	for ( double z : away )
		solids_place ( game, world::world_create_with ( game, types, 2 ), 0.0, 0.0, -z );

	play::solids_gather ( game, kept );
	stock::bytes_copy ( ahead.view_projection, &forward, 64 );
	stock::bytes_copy ( behind.view_projection, &back, 64 );

	if ( !solids_draw ( report, ahead, pixels, bare ) )
		return;

	for ( graphics::scene_view* view : views ) {

		view->standing = &kept;
		view->light.sun_shadows = true;
		view->light.ring_size = MESH_RING_SIZE_LEAST;
		view->light.sun [ 0 ] = 0.0f;
		view->light.sun [ 1 ] = -1.0f;
		view->light.sun [ 2 ] = 0.0f;

	}

	if ( !solids_draw ( report, ahead, pixels, seen ) || !solids_draw ( report, behind, pixels, unseen ) )
		return;

	stock::writer said;

	said.add ( "of five cubes 5 to 2,000 meters ahead the view draws the four in its reach and the rings of 10, 30, 90 and 270 meters draw 1, 2, 3 and 4, together " ).number ( ( seen - bare ) / 12 ).add ( "; looking away leaves the rings' " ).number ( ( unseen - bare ) / 12 );
	report.expect ( seen - bare == 14 * 12 && unseen - bare == 10 * 12, said.get ( ) );

}

void tests::solids_shadows_redraw_only_what_changed ( check& report ) {

	world::world game;
	stock::list < world::entity > made;
	graphics::scene_keep kept;
	graphics::canvas paint;
	play::drawing_eye eye;
	gpu::texture_desc desc;
	const double steps [ 5 ] = { 0.0, 0.0, 0.3, 0.8, 0.8 };
	const int32_t wanted [ 5 ] = { 4, 0, 0, 1, 4 };
	const int32_t wanted_picks [ 5 ] = { 5, 0, 1, 2, 5 };
	int32_t drawn [ 5 ] = { };
	int32_t picks [ 5 ] = { };
	int64_t sent [ 5 ] = { };

	solids_field ( game, made );

	const int32_t sun [ 2 ] = { game.types.light_3d, game.types.rotation };
	stock::quaternion down = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );

	stock::bytes_copy ( world::world_write ( game, world::world_create_with ( game, sun, 2 ), game.types.rotation ), &down, 16 );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	desc.width = SOLIDS_TEST_SMALL;
	desc.height = SOLIDS_TEST_SMALL;
	desc.uses = GPU_TEXTURE_COLOR_TARGET;
	desc.name = "solids";

	gpu::texture target = gpu::texture_make ( on, desc );
	bool fine = graphics::canvas_start ( paint, on, gpu::format::RGBA8_UNORM ) && target.value;
	int64_t memory = 0;

	for ( int32_t f = 0; fine && f < 5; f++ ) {

		int32_t before = paint.meshes.shadow_draws;
		int32_t picks_before = paint.meshes.standing.picked;
		int64_t sent_before = paint.meshes.standing.rows_sent;

		if ( f == 4 )
			solids_place ( game, made [ 0 ], 1.0, 2.0, 3.0 );

		eye.place.x = steps [ f ];
		play::drawing_scene_view ( game, eye, 1.0f, kept );
		fine = solids_frame ( paint, on, target, kept.view, memory );
		drawn [ f ] = paint.meshes.shadow_draws - before;
		picks [ f ] = paint.meshes.standing.picked - picks_before;
		sent [ f ] = paint.meshes.standing.rows_sent - sent_before;

	}

	gpu::wait_idle ( on );
	graphics::canvas_stop ( paint );
	gpu::texture_destroy ( on, target );
	gpu::device_close ( on );

	stock::writer said;
	bool right = fine;

	said.add ( "rings drawn: " );

	for ( int32_t f = 0; f < 5; f++ ) {

		said.number ( drawn [ f ] ).letter ( ' ' );
		right = right && drawn [ f ] == wanted [ f ];

	}

	said.add ( "for the first frame, a still one, a step of 30 cm, one of 80 cm that leaves the nearest ring's square, and a moved mesh" );
	report.expect ( right, said.get ( ) );
	said.clear ( );
	right = fine;
	said.add ( "lists picked over the same frames: " );

	for ( int32_t f = 0; f < 5; f++ ) {

		said.number ( picks [ f ] ).letter ( ' ' );
		right = right && picks [ f ] == wanted_picks [ f ];

	}

	report.expect ( right, said.get ( ) );
	said.clear ( );
	said.add ( "meshes sent to the graphics card: " ).number ( sent [ 0 ] ).add ( " at first, " ).number ( sent [ 1 ] + sent [ 2 ] + sent [ 3 ] ).add ( " while only the eye moves, " ).number ( sent [ 4 ] ).add ( " in the moved mesh's block" );
	report.expect ( sent [ 0 ] == SOLIDS_TEST_COUNT && sent [ 1 ] + sent [ 2 ] + sent [ 3 ] == 0 && sent [ 4 ] > 0 && sent [ 4 ] < SOLIDS_TEST_COUNT, said.get ( ) );

}

void tests::solids_rings_hold_still_while_the_eye_moves ( check& report ) {

	graphics::mesh_light first;
	graphics::mesh_light second;
	const float point [ 3 ] = { 40.0f, 3.0f, -25.0f };
	bool same = true;
	float worst = 0.0f;

	first.sun_shadows = true;
	second = first;
	first.origin [ 0 ] = 5000.0;
	second.origin [ 0 ] = 5000.05;

	for ( int32_t c = 0; c < MESH_RINGS; c++ ) {

		stock::matrix4 before;
		stock::matrix4 after;

		same = same && graphics::shadows_matrix ( first, c, &before.columns [ 0 ].x ) == graphics::shadows_matrix ( second, c, &after.columns [ 0 ].x );

		stock::vector4 a = before * stock::vector4 { point [ 0 ], point [ 1 ], point [ 2 ], 1.0f };
		stock::vector4 b = after * stock::vector4 { point [ 0 ] - 0.05f, point [ 1 ], point [ 2 ], 1.0f };

		worst = stock::max ( worst, stock::max ( stock::abs ( a.x - b.x ), stock::abs ( a.y - b.y ) ) * MESH_RING_SIZE * 0.5f );

	}

	stock::writer said;

	said.add ( "a point 5 km out keeps its place in a ring's map while the eye moves 5 cm, within " ).real ( worst ).add ( " of a texel" );
	report.expect ( same && worst < 0.02f, said.get ( ) );

}

bool tests::solids_frame ( graphics::canvas& paint, gpu::device on, gpu::texture target, const graphics::scene_view& view, int64_t& made ) {

	gpu::pass_desc pass;

	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );

	pass.colors [ 0 ].target = gpu::texture_view ( on, target );
	pass.color_count = 1;
	pass.width = SOLIDS_TEST_SMALL;
	pass.height = SOLIDS_TEST_SMALL;
	pass.name = "canvas";
	graphics::canvas_begin ( paint, SOLIDS_TEST_SMALL, SOLIDS_TEST_SMALL );

	int64_t before = stock::memory_made_here ( );
	bool fine = graphics::canvas_scene ( paint, view, 0.0f, 0.0f, SOLIDS_TEST_SMALL, SOLIDS_TEST_SMALL ) && graphics::canvas_upload ( paint, list );

	made = stock::memory_made_here ( ) - before;
	fine = fine && gpu::pass_begin ( list, pass ) && graphics::canvas_draw ( paint, list );
	gpu::pass_end ( list );
	gpu::commands_submit ( on, list );
	gpu::frame_end ( on );

	return fine;

}

void tests::solids_still_frames_make_no_memory ( check& report ) {

	world::world game;
	stock::list < world::entity > made;
	graphics::scene_keep kept;
	graphics::canvas paint;
	play::drawing_eye eye;
	gpu::texture_desc desc;
	stock::text picture ( "a/picture/with/a/longer/name/than/a/short/text/holds.png" );

	solids_field ( game, made );

	const int32_t cards [ 2 ] = { game.types.position, game.types.sprite_3d };
	const int32_t sun [ 1 ] = { game.types.light_3d };

	for ( int32_t i = 0; i < 100; i++ ) {

		world::entity one = world::world_create_with ( game, cards, 2 );
		world::store_handle named;

		world::store_text_set ( game.data, named, picture.get ( ) );

		solids_place ( game, one, i - 50.0, 1.0, -8.0 );
		stock::bytes_copy ( world::world_write ( game, one, game.types.sprite_3d ), &named, 8 );

	}

	world::world_create_with ( game, sun, 1 );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	desc.width = SOLIDS_TEST_SMALL;
	desc.height = SOLIDS_TEST_SMALL;
	desc.uses = GPU_TEXTURE_COLOR_TARGET;
	desc.name = "solids";

	gpu::texture target = gpu::texture_make ( on, desc );
	bool fine = graphics::canvas_start ( paint, on, gpu::format::RGBA8_UNORM ) && target.value;
	int64_t gathered = 0;
	int64_t drawn = 0;

	for ( int32_t f = 0; fine && f < 4; f++ ) {

		int64_t before = stock::memory_made_here ( );

		play::drawing_scene_view ( game, eye, 1.0f, kept );
		gathered = stock::memory_made_here ( ) - before;
		kept.view.light.ring_size = MESH_RING_SIZE_LEAST;
		fine = solids_frame ( paint, on, target, kept.view, drawn );

	}

	gpu::wait_idle ( on );
	graphics::canvas_stop ( paint );
	gpu::texture_destroy ( on, target );
	gpu::device_close ( on );

	stock::writer said;

	said.add ( "once settled, a frame of a thousand meshes and a hundred cards is gathered with " ).number ( gathered ).add ( " blocks of memory made and recorded with " ).number ( drawn );
	report.expect ( fine && kept.view.items.count ( ) == 100 && gathered == 0 && drawn == 0, said.get ( ) );

}

world::entity tests::solids_corner_world ( world::world& in, const float* color, double across, bool halves ) {

	lathe::position place;
	lathe::scale size;
	lathe::mesh_3d look;
	lathe::camera_3d lens;

	world::world_start ( in );

	world::entity wall = world::world_create ( in );
	world::entity body = world::world_create ( in );

	place.value = { 2.0, 0.0, -4.0 };
	size.value = { 4.0f, 4.0f, 0.2f };
	look.color = { 0.5f, 0.5f, 0.5f, 1.0f };
	look.rough = 1.0f;
	world::cells_put ( in, wall, in.types.position, place );
	world::cells_put ( in, wall, in.types.scale, size );
	world::cells_put ( in, wall, in.types.mesh_3d, look );
	place.value = { across, 0.0, -6.0 };
	size.value = { 1.0f, 1.8f, 0.8f };
	stock::bytes_copy ( &look.color, color, 16 );
	world::cells_put ( in, body, in.types.position, place );
	world::cells_put ( in, body, in.types.scale, size );
	world::cells_put ( in, body, in.types.mesh_3d, look );
	place.value = { 0.0, 0.0, 0.0 };
	lens.field_y = 30.0f;
	lens.background = { 0.0f, 0.0f, 0.0f, 1.0f };

	world::entity eye;

	for ( int32_t i = 0; i < ( halves ? 2 : 1 ); i++ ) {

		eye = world::world_create ( in );

		if ( halves )
			lens.view = { i * 0.5f, 0.0f, 0.5f, 1.0f };

		world::cells_put ( in, eye, in.types.position, place );
		world::cells_put ( in, eye, in.types.camera_3d, lens );

	}

	return eye;

}

bool tests::solids_corners_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	solids_corners& all = *static_cast < solids_corners* > ( given );

	paint.content_root = all.root;
	all.time += 0.25;

	for ( int32_t i = 0; i < all.plays.count ( ); i++ )
		play::play_draw ( *all.plays [ i ]->in, all.plays [ i ]->plan, all.plays [ i ]->host, all.screen, paint, static_cast < float > ( i * SOLIDS_TEST_SIZE ), 0.0f, all.wide, SOLIDS_TEST_SIZE, all.time, nullptr );

	return true;

}

void tests::solids_corners_draw ( check& report, gpu::device on, const char* where ) {

	const float colors [ 3 ] [ 4 ] = { { 1.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f, 1.0f } };
	const int32_t counts [ 4 ] = { 1, 2, 4, 6 };
	stock::list < code::module_entry > modules;

	for ( int32_t c = 0; c < 5; c++ ) {

		bool halves = c == 4;
		int32_t worlds = halves ? 1 : counts [ c ];
		int32_t views = halves ? 2 : worlds;
		solids_corners all;
		stock::list < uint8_t > pixels;
		stock::text why;
		stock::writer wrong;
		bool fine = true;

		all.wide = static_cast < float > ( halves ? SOLIDS_TEST_SIZE * 2 : SOLIDS_TEST_SIZE );

		for ( int32_t i = 0; i < worlds; i++ ) {

			world::world authored;

			solids_corner_world ( authored, colors [ i % 3 ], i > 0 && i == worlds - 1 ? 2.0 : 0.0, halves );
			all.plays.push ( stock::create < play::play_state > ( stock::memory_tag::TESTS ) );
			fine = fine && play::play_start ( *all.plays.back ( ), authored, modules );

		}

		fine = fine && graphics::offscreen_draw ( on, views * SOLIDS_TEST_SIZE, SOLIDS_TEST_SIZE, nullptr, solids_corners_fill, &all, pixels, why, 2 );

		for ( int32_t i = 0; fine && i < views; i++ ) {

			bool hidden = !halves && i > 0 && i == worlds - 1;
			const uint8_t* beside = pixels.data ( ) + ( SOLIDS_TEST_SIZE / 2 * views * SOLIDS_TEST_SIZE + i * SOLIDS_TEST_SIZE + SOLIDS_TEST_SIZE / 2 - 5 ) * 4;
			const uint8_t* wall = beside + 10 * 4;
			int32_t own = halves ? 0 : i % 3;
			bool seen = beside [ own ] > 60 && beside [ ( own + 1 ) % 3 ] * 2 < beside [ own ] && beside [ ( own + 2 ) % 3 ] * 2 < beside [ own ];
			bool empty = beside [ 0 ] == 0 && beside [ 1 ] == 0 && beside [ 2 ] == 0;

			if ( ( hidden ? empty : seen ) && wall [ 0 ] > 40 && wall [ 0 ] == wall [ 1 ] )
				continue;

			wrong.add ( ", but view " ).number ( i + 1 ).add ( " shows " ).number ( beside [ 0 ] ).letter ( ' ' ).number ( beside [ 1 ] ).letter ( ' ' ).number ( beside [ 2 ] ).add ( " beside the wall and " ).number ( wall [ 0 ] ).add ( " on it" );

		}

		for ( play::play_state* one : all.plays )
			stock::destroy ( one );

		report.expect ( fine && wrong.empty ( ), stock::writer ( ).add ( where ).add ( ", " ).number ( views ).add ( halves ? " cameras of one world" : views == 1 ? " world" : " worlds on one canvas" ).add ( ": each view shows its own body past the wall's edge, or none when the wall hides it" ).add ( wrong.get ( ) ).add ( why.empty ( ) ? "" : ": " ).add ( why ).take ( ).get ( ) );

	}

}

void tests::solids_game_effects ( world::world& in, world::entity eye, world::entity floor, int32_t which, const float* color ) {

	float more = static_cast < float > ( which + 1 );
	lathe::crease_3d creases;
	lathe::mirror_3d mirror;
	lathe::spill_3d spill;
	lathe::focus_3d focus;
	lathe::motion_3d motion;
	lathe::fog_3d fog;
	lathe::decal_3d mark;
	lathe::surround_3d room;
	lathe::cloud_3d clouds;
	lathe::mesh_3d shine;
	lathe::position place;
	lathe::rotation turn;
	stock::quaternion down = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	world::entity laid = world::world_create ( in );

	creases.reach = 0.4f * more;
	creases.bounce = 0.3f * more;
	room.size = { 6.0f + more, 5.0f, 9.0f };
	room.light = 0.3f * more;
	clouds.cover = 0.25f * more;
	clouds.steps = 8;
	clouds.shadow = 0.0f;
	mirror.strength = 0.3f * more;
	focus.distance = 2.0f * more;
	focus.blur = 4.0f;
	fog.density = 0.03f * more;
	shine.metal = 1.0f;
	shine.rough = 0.05f;
	place.value = { 0.2 * which, -1.1, -4.0 };
	stock::bytes_copy ( &turn.value, &down, 16 );
	stock::bytes_copy ( &fog.color, color, 16 );
	stock::bytes_copy ( &mark.color, color, 16 );
	world::cells_put ( in, eye, in.types.crease_3d, creases );
	world::cells_put ( in, eye, in.types.mirror_3d, mirror );

	if ( which == 1 )
		world::cells_put ( in, eye, in.types.spill_3d, spill );

	world::cells_put ( in, eye, in.types.focus_3d, focus );
	world::cells_put ( in, eye, in.types.motion_3d, motion );
	world::cells_put ( in, floor, in.types.fog_3d, fog );
	world::cells_put ( in, floor, in.types.cloud_3d, clouds );
	world::cells_put ( in, floor, in.types.mesh_3d, shine );
	world::cells_put ( in, laid, in.types.position, place );
	world::cells_put ( in, laid, in.types.rotation, turn );
	world::cells_put ( in, laid, in.types.decal_3d, mark );
	world::cells_put ( in, laid, in.types.surround_3d, room );

}

bool tests::solids_game_start ( play::play_state& into, int32_t which, bool effects ) {

	const float colors [ 3 ] [ 4 ] = { { 1.0f, 0.3f, 0.3f, 1.0f }, { 0.3f, 1.0f, 0.3f, 1.0f }, { 0.4f, 0.4f, 1.0f, 1.0f } };
	const float bright [ 3 ] = { 0.05f, 0.6f, 4.0f };
	const int32_t kinds [ 2 ] = { lathe::LIGHT_3D_SUN, lathe::LIGHT_3D_POINT };
	stock::list < code::module_entry > modules;
	world::world in;
	world::store_handle words [ 2 ];
	lathe::position place;
	lathe::rotation turn;
	lathe::scale size;
	lathe::mesh_3d shape;
	lathe::material_3d wears;
	lathe::shared_value tint;
	lathe::liquid_3d liquid;
	lathe::post_3d post;
	lathe::wind_3d wind;
	world::entity eye = solids_corner_world ( in, colors [ which ], which * 0.3 - 0.3, false );
	world::entity floor = world::world_create ( in );
	world::entity flag = world::world_create ( in );
	world::entity bottle = world::world_create ( in );
	world::entity around = world::world_create ( in );
	stock::quaternion down = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -0.6f - 0.3f * static_cast < float > ( which ) );

	post.anti_aliasing = lathe::POST_3D_TEMPORAL;
	world::cells_put ( in, eye, in.types.post_3d, post );
	world::cells_put ( in, eye, in.types.exposure_3d, lathe::exposure_3d ( ) );
	place.value = { 0.0, -1.2, -5.0 };
	size.value = { 8.0f, 0.2f, 8.0f };
	world::cells_put ( in, floor, in.types.position, place );
	world::cells_put ( in, floor, in.types.scale, size );
	world::cells_put ( in, floor, in.types.mesh_3d, shape );
	place.value = { -0.8, 0.0, -5.0 };
	world::store_text_set ( in.data, words [ 0 ], "flag.material" );
	stock::bytes_copy ( &wears.file, &words [ 0 ], sizeof ( wears.file ) );
	world::cells_put ( in, flag, in.types.position, place );
	world::cells_put ( in, flag, in.types.mesh_3d, shape );
	world::cells_put ( in, flag, in.types.material_3d, wears );
	place.value = { 0.6, -0.6, -3.4 };
	size.value = { 0.6f, 0.6f, 0.6f };
	liquid.fill = 0.3f + 0.2f * static_cast < float > ( which );
	world::cells_put ( in, bottle, in.types.position, place );
	world::cells_put ( in, bottle, in.types.scale, size );
	world::cells_put ( in, bottle, in.types.mesh_3d, shape );
	world::cells_put ( in, bottle, in.types.liquid_3d, liquid );
	world::store_text_set ( in.data, words [ 1 ], "tint" );
	stock::bytes_copy ( &tint.name, &words [ 1 ], sizeof ( tint.name ) );
	stock::bytes_copy ( &tint.value, colors [ ( which + 1 ) % 3 ], 16 );
	wind.strength = static_cast < float > ( which );
	world::cells_put ( in, around, in.types.shared_value, tint );
	world::cells_put ( in, around, in.types.wind_3d, wind );
	place.value = { which - 1.0, 1.5, -3.0 };
	stock::bytes_copy ( &turn.value, &down, 16 );

	for ( int32_t i = 0; i < 2; i++ ) {

		lathe::light_3d light;
		world::entity lamp = world::world_create ( in );

		light.kind = kinds [ i ];
		light.intensity = bright [ which ] * ( i > 0 ? 3.0f : 1.0f );
		light.ring_size = MESH_RING_SIZE_LEAST;
		stock::bytes_copy ( &light.color, colors [ which ], 16 );
		world::cells_put ( in, lamp, in.types.position, place );
		world::cells_put ( in, lamp, in.types.rotation, turn );
		world::cells_put ( in, lamp, in.types.light_3d, light );

	}

	if ( effects && which != 1 )
		solids_game_effects ( in, eye, floor, which, colors [ which ] );

	return play::play_start ( into, in, modules );

}

bool tests::solids_games_draw ( gpu::device on, const stock::text& root, bool effects, int32_t first, int32_t count, stock::list < uint8_t >& pixels, stock::text& why ) {

	solids_corners all;
	bool fine = true;

	all.root = root;
	all.wide = SOLIDS_TEST_SIZE;

	for ( int32_t i = 0; i < count; i++ ) {

		all.plays.push ( stock::create < play::play_state > ( stock::memory_tag::TESTS ) );
		fine = fine && solids_game_start ( *all.plays.back ( ), first + i, effects );

	}

	fine = fine && graphics::offscreen_draw ( on, count * SOLIDS_TEST_SIZE, SOLIDS_TEST_SIZE, nullptr, solids_corners_fill, &all, pixels, why, SOLIDS_TEST_FRAMES );

	for ( play::play_state* one : all.plays )
		stock::destroy ( one );

	return fine;

}

void tests::solids_games_compare ( check& report, gpu::device on, bool effects, const char* where ) {

	const char* flag = "lathe material 1\ncolor 1 1 1 1 shared tint\nsway 0.4\n";
	stock::list < uint8_t > together;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-games", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::file_replace ( stock::path_join ( root, "flag.material" ), reinterpret_cast < const uint8_t* > ( flag ), stock::length ( flag ) );

	bool fine = solids_games_draw ( on, root, effects, 0, 3, together, why );

	for ( int32_t i = 0; fine && i < 3; i++ ) {

		stock::list < uint8_t > alone;
		int32_t apart = 0;
		int32_t worst = 0;
		int32_t changes = 0;

		fine = solids_games_draw ( on, root, effects, i, 1, alone, why );

		for ( int32_t p = 0; fine && p < alone.count ( ); p++ ) {

			int32_t row = p / ( SOLIDS_TEST_SIZE * 4 );
			int32_t across = p % ( SOLIDS_TEST_SIZE * 4 );
			int32_t at = ( row * 3 + i ) * SOLIDS_TEST_SIZE * 4 + across;
			int32_t other = ( row * 3 + ( i + 1 ) % 3 ) * SOLIDS_TEST_SIZE * 4 + across;
			int32_t off = stock::abs ( static_cast < int32_t > ( alone [ p ] ) - static_cast < int32_t > ( together [ at ] ) );

			apart += off > 1 ? 1 : 0;
			worst = stock::max ( worst, off );
			changes += stock::abs ( static_cast < int32_t > ( together [ other ] ) - static_cast < int32_t > ( together [ at ] ) ) > 8 ? 1 : 0;

		}

		report.expect ( fine && apart == 0 && changes > alone.count ( ) / 4, stock::writer ( ).add ( where ).add ( ", game " ).number ( i + 1 ).add ( " of three on one canvas looks as it does alone, with its own lights, shadows, exposure, smoothing, wind, shared color and liquid" ).add ( effects ? ", and with creases that throw light, mirrors, a room, focus, motion, fog, clouds and a decal in two of them: " : ": " ).number ( apart ).add ( " values differ, the worst by " ).number ( worst ).add ( "; " ).number ( changes ).add ( " differ from the game beside it" ).take ( ).get ( ) );

	}

	report.expect ( fine, why.empty ( ) ? "the games are drawn" : why.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::solids_show_past_a_corner_in_every_view ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) )
		solids_corners_draw ( report, on, "on the processor" );

	gpu::device_close ( on );

}

void tests::solids_show_past_a_corner_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "solids_show_past_a_corner_on_the_graphics_card", report, session ) )
		return;

	solids_corners_draw ( report, session.device, "on the graphics card" );
	gpu_end ( session );

}

void tests::solids_games_look_as_they_do_alone ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) )
		solids_games_compare ( report, on, false, "on the processor" );

	gpu::device_close ( on );

}

void tests::solids_games_look_as_they_do_alone_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "solids_games_look_as_they_do_alone_on_the_graphics_card", report, session ) )
		return;

	solids_games_compare ( report, session.device, false, "on the graphics card" );
	gpu_end ( session );

}

void tests::solids_games_keep_their_effects ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) )
		solids_games_compare ( report, on, true, "on the processor" );

	gpu::device_close ( on );

}

void tests::solids_games_keep_their_effects_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "solids_games_keep_their_effects_on_the_graphics_card", report, session ) )
		return;

	solids_games_compare ( report, session.device, true, "on the graphics card" );
	gpu_end ( session );

}

void tests::solids_tests ( suite& into ) {
	into.add ( "solids_gather_only_what_changed", solids_gather_only_what_changed );
	into.add ( "solids_follow_parents_and_blending", solids_follow_parents_and_blending );
	into.add ( "solids_cuts_never_lose_what_shows", solids_cuts_never_lose_what_shows );
	into.add ( "solids_levels_keep_the_outline_within_a_quarter_pixel", solids_levels_keep_the_outline_within_a_quarter_pixel );
	into.add ( "solids_kept_draw_the_same_picture", solids_kept_draw_the_same_picture );
	into.add ( "solids_kept_cubes_draw_to_the_pixel", solids_kept_cubes_draw_to_the_pixel );
	into.add ( "solids_draw_only_what_a_view_or_ring_holds", solids_draw_only_what_a_view_or_ring_holds );
	into.add ( "solids_shadows_redraw_only_what_changed", solids_shadows_redraw_only_what_changed );
	into.add ( "solids_rings_hold_still_while_the_eye_moves", solids_rings_hold_still_while_the_eye_moves );
	into.add ( "solids_still_frames_make_no_memory", solids_still_frames_make_no_memory );
	into.add ( "solids_show_past_a_corner_in_every_view", solids_show_past_a_corner_in_every_view );
	into.add ( "solids_show_past_a_corner_on_the_graphics_card", solids_show_past_a_corner_on_the_graphics_card );
	into.add ( "solids_games_look_as_they_do_alone", solids_games_look_as_they_do_alone );
	into.add ( "solids_games_look_as_they_do_alone_on_the_graphics_card", solids_games_look_as_they_do_alone_on_the_graphics_card );
	into.add ( "solids_games_keep_their_effects", solids_games_keep_their_effects );
	into.add ( "solids_games_keep_their_effects_on_the_graphics_card", solids_games_keep_their_effects_on_the_graphics_card );

}
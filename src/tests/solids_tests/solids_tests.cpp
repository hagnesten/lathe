#include "tests/solids_tests/solids_tests.h"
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
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/smoothing/smoothing.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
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

}
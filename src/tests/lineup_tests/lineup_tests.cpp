#include "tests/lineup_tests/lineup_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/smoothing/smoothing.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "graphics/offscreen/offscreen.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "os/time/clock/clock.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::lineup_start ( check& report, lineup_bench& bench ) {

	const char* names [ 2 ] = { "leaf.png", "coin.png" };
	const uint8_t colors [ 2 ] [ 4 ] [ 4 ] = { { { 40, 160, 60, 255 }, { 90, 210, 80, 255 }, { 20, 90, 40, 255 }, { 0, 0, 0, 0 } }, { { 250, 200, 40, 255 }, { 200, 140, 20, 255 }, { 255, 240, 160, 255 }, { 120, 80, 10, 255 } } };
	lathe::view facts;

	if ( !report.expect ( os::folder_temp_make ( "lathe-lineup", bench.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	for ( int32_t n = 0; n < 2; n++ ) {

		image::picture made;
		stock::list < uint8_t > png;

		made.create ( 2, 2, image::layout::RGBA8 );
		stock::bytes_copy ( made.pixels, colors [ n ], 16 );
		image::png_write ( made, png );
		os::file_replace ( stock::path_join ( bench.root, names [ n ] ), png.data ( ), png.count ( ) );

	}

	world::world_start ( bench.game );
	code::screen_output ( bench.screen, bench.output );
	bench.output.lineup = &bench.shelf;
	play::drawing_add ( bench.plan, &bench.output );
	world::schedule_build ( bench.plan );
	facts.width = LINEUP_TEST_WIDTH;
	facts.height = LINEUP_TEST_HEIGHT;
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.view ), &facts, sizeof ( lathe::view ) );
	bench.eye = world::world_create ( bench.game );
	lineup_put ( bench.game, bench.eye, bench.game.types.camera_2d, &bench.lens, sizeof ( lathe::camera_2d ) );

	return true;

}

void tests::lineup_put ( world::world& in, world::entity one, int32_t type, const void* value, int32_t bytes ) {

	stock::bytes_copy ( world::world_has ( in, one, type ) ? world::world_write ( in, one, type ) : world::world_add ( in, one, type ), value, bytes );

}

world::entity tests::lineup_sprite ( lineup_bench& bench, double x, double y, double z, const char* picture ) {

	const double at [ 3 ] = { x, y, z };
	world::entity one = world::world_create ( bench.game );
	world::store_handle path;
	lathe::sprite_2d look;

	world::store_text_set ( bench.game.data, path, picture );
	stock::bytes_copy ( &look.picture, &path, 8 );
	lineup_put ( bench.game, one, bench.game.types.position, at, 24 );
	lineup_put ( bench.game, one, bench.game.types.sprite_2d, &look, sizeof ( lathe::sprite_2d ) );
	bench.sprites.push ( one );

	return one;

}

void tests::lineup_field ( lineup_bench& bench, int32_t count, int32_t pictures ) {

	for ( int32_t i = 0; i < count; i++ )
		lineup_sprite ( bench, ( i * 7919 % 1900 ) * 0.01 - 9.5, ( i * 104729 % 1000 ) * 0.01 - 5.0, 0.0, i % pictures == 0 ? "leaf.png" : "coin.png" );

}

void tests::lineup_draw ( lineup_bench& bench, graphics::canvas& paint, gpu::device on, lineup_frames& out ) {

	lineup_frames before { stock::memory_cache_taken ( ), bench.shelf.whole.work.placed, bench.shelf.whole.work.sorted, bench.shelf.whole.work.named, paint.pictures.resolved, paint.sheaves.sent };

	bench.screen.paint = &paint;
	paint.content_root = bench.root;
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	int64_t began = stock::memory_cache_taken ( );

	graphics::canvas_begin ( paint, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT );
	world::schedule_run_phase ( bench.plan, bench.game, world::phase::DRAW, nullptr );
	graphics::canvas_upload ( paint, list );
	out = lineup_frames { stock::memory_cache_taken ( ) - began, bench.shelf.whole.work.placed - before.placed, bench.shelf.whole.work.sorted - before.sorted, bench.shelf.whole.work.named - before.named, paint.pictures.resolved - before.resolved, paint.sheaves.sent - before.sent };
	gpu::commands_submit ( on, list );
	gpu::frame_end ( on );

}

void tests::lineup_still_sprites_cost_nothing ( check& report ) {

	lineup_bench bench;
	graphics::canvas paint;
	lineup_frames first;
	lineup_frames later;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && report.expect ( graphics::canvas_start ( paint, on, gpu::format::RGBA8_UNORM ), "a canvas starts" ) ) {

		lineup_field ( bench, 10000, 2 );
		lineup_draw ( bench, paint, on, first );
		report.same ( first.placed, 10000, "the first frame places every sprite" );
		report.same ( first.sorted, 10000, "sorts every sprite" );
		report.same ( first.resolved, 2, "looks up each of the two pictures once" );
		report.same ( first.sent, 10000, "and sends every sprite to the graphics card" );

		for ( int32_t i = 0; i < 4; i++ )
			lineup_draw ( bench, paint, on, later );

		report.same ( later.placed, 0, "once they hold still, no sprite is placed again" );
		report.same ( later.sorted, 0, "none is sorted" );
		report.same ( later.named + later.resolved, 0, "no picture name is looked up" );
		report.same ( later.sent, 0, "nothing is sent" );
		report.same ( later.taken, 0, "and the frame takes no memory" );
		report.expect ( bench.shelf.whole.runs.count ( ) > 1 && paint.sheaf_draws.count ( ) == 1 && paint.sheaf_draws [ 0 ].count == 10000, "while every sprite is still drawn, in one call, because both pictures lie on one page" );
		graphics::canvas_stop ( paint );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::lineup_touches_only_what_changed ( check& report ) {

	lineup_bench bench;
	graphics::canvas paint;
	lineup_frames seen;
	const double near [ 3 ] = { 1.0, 2.0, 0.0 };
	const double front [ 3 ] = { 1.0, 2.0, 4.0 };
	const double aside [ 3 ] = { 3.0, 0.0, 0.0 };

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && report.expect ( graphics::canvas_start ( paint, on, gpu::format::RGBA8_UNORM ), "a canvas starts" ) ) {

		lineup_field ( bench, 10000, 2 );

		for ( int32_t i = 0; i < 3; i++ )
			lineup_draw ( bench, paint, on, seen );

		int32_t together = bench.game.tables [ world::entities_slot ( bench.game.entities, bench.sprites [ 5000 ] )->table ].capacity;

		lineup_put ( bench.game, bench.sprites [ 5000 ], bench.game.types.position, near, 24 );
		lineup_draw ( bench, paint, on, seen );
		report.expect ( seen.placed > 0 && seen.placed <= together, "one sprite that moves makes only the sprites stored with it be placed again" );
		report.same ( seen.sorted, 0, "nothing is sorted, because its depth is the same" );
		report.same ( seen.sent, 1, "and one sprite is sent" );
		lineup_draw ( bench, paint, on, seen );
		lineup_draw ( bench, paint, on, seen );
		report.same ( seen.placed, 0, "then the scene is still again" );

		lineup_put ( bench.game, bench.sprites [ 5000 ], bench.game.types.position, front, 24 );
		lineup_draw ( bench, paint, on, seen );
		report.same ( seen.sorted, 1, "a sprite that comes forward is the only one sorted" );
		report.expect ( bench.shelf.whole.items.back ( ).drawn.one == bench.sprites [ 5000 ], "and it is drawn last" );

		lineup_put ( bench.game, bench.eye, bench.game.types.position, aside, 24 );
		lineup_draw ( bench, paint, on, seen );
		lineup_draw ( bench, paint, on, seen );
		report.expect ( seen.placed == 0 && seen.sent == 0, "a moving camera neither places nor sends any sprite" );
		graphics::canvas_stop ( paint );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

bool tests::lineup_same ( const play::lineup_state& kept, const play::lineup_state& fresh ) {

	bool same = kept.items.count ( ) == fresh.items.count ( ) && kept.runs.count ( ) == fresh.runs.count ( ) && kept.spans.count ( ) == fresh.spans.count ( );

	for ( int32_t i = 0; same && i < kept.items.count ( ); i++ ) {

		const play::lineup_item& a = kept.items [ i ];
		const play::lineup_item& b = fresh.items [ i ];

		same = a.drawn.one == b.drawn.one && ( a.name < 0 ) == ( b.name < 0 ) && a.crisp == b.crisp;
		same = same && ( a.name < 0 || ( kept.names.keys [ a.name ] == fresh.names.keys [ b.name ] && stock::bytes_equal ( &kept.shown [ i ], &fresh.shown [ i ], sizeof ( graphics::sprite_instance ) ) ) );

	}

	for ( int32_t i = 0; same && i < kept.runs.count ( ); i++ )
		same = kept.runs [ i ].first == fresh.runs [ i ].first && kept.runs [ i ].count == fresh.runs [ i ].count;

	return same;

}

void tests::lineup_matches_a_fresh_one ( check& report ) {

	lineup_bench bench;
	stock::random_state luck = stock::random_seeded ( 41 );
	const world::type_registry& types = bench.game.types;

	if ( !lineup_start ( report, bench ) )
		return;

	lineup_field ( bench, 600, 2 );

	play::drawing_frame frame = play::drawing_frame_of ( play::drawing_find_camera ( bench.game, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT ), LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT );
	int32_t wrong = -1;

	for ( int32_t step = 0; step < 400 && wrong < 0; step++ ) {

		int32_t which = static_cast < int32_t > ( stock::random_below ( luck, static_cast < uint32_t > ( bench.sprites.count ( ) ) ) );
		int32_t other = static_cast < int32_t > ( stock::random_below ( luck, static_cast < uint32_t > ( bench.sprites.count ( ) ) ) );
		world::entity one = bench.sprites [ which ];
		const double at [ 3 ] = { stock::random_between ( luck, -8.0f, 8.0f ), stock::random_between ( luck, -5.0f, 5.0f ), static_cast < double > ( stock::random_below ( luck, 3 ) ) };
		const float turn = stock::random_unit ( luck );
		lathe::sprite_2d look;
		lathe::shape_2d box;
		world::store_handle path;

		switch ( stock::random_below ( luck, 8 ) ) {

			case 0: lineup_put ( bench.game, one, types.position, at, 24 ); break;
			case 1: lineup_put ( bench.game, one, types.rotation_2d, &turn, 4 ); break;
			case 2: lineup_sprite ( bench, at [ 0 ], at [ 1 ], at [ 2 ], "coin.png" ); break;
			case 3: world::hierarchy_set_parent ( bench.game, one, bench.sprites [ other ], 0 ); break;
			case 4: lineup_put ( bench.game, one, types.shape_2d, &box, sizeof ( lathe::shape_2d ) ); break;
			case 5: world::world_remove ( bench.game, one, types.shape_2d ); break;

			case 6:

				world::hierarchy_destroy ( bench.game, one );
				bench.sprites.remove_fast ( which );

				break;

			case 7:

				world::store_text_set ( bench.game.data, path, step % 3 == 0 ? "" : step % 3 == 1 ? "leaf.png" : "coin.png" );
				stock::bytes_copy ( &look.picture, &path, 8 );
				look.smooth = step % 2 == 0;
				lineup_put ( bench.game, one, types.sprite_2d, &look, sizeof ( lathe::sprite_2d ) );

				break;

		}

		if ( step % 3 == 1 )
			continue;

		play::lineup_state fresh;

		bench.game.tick++;
		play::lineup_update ( bench.shelf.whole, bench.game, frame );
		play::lineup_update ( fresh, bench.game, frame );
		wrong = lineup_same ( bench.shelf.whole, fresh ) ? -1 : step;

	}

	report.same ( wrong, -1, "after 400 moves, turns, new parents, additions, removals and changed pictures the kept list is what a fresh one would be" );
	os::folder_remove_tree ( bench.root );

}

void tests::lineup_moves_without_looking_again ( check& report ) {

	lineup_bench bench;
	world::smoothing smooth;
	stock::random_state luck = stock::random_seeded ( 97 );

	if ( !lineup_start ( report, bench ) )
		return;

	const world::type_registry& types = bench.game.types;

	lineup_field ( bench, 400, 2 );

	for ( int32_t i = 0; i < bench.sprites.count ( ); i++ ) {

		stock::quaternion turn = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, i % 4 == 0 ? 0.0f : stock::random_between ( luck, -3.0f, 3.0f ) );
		lathe::sprite_2d look;

		world::cells_read ( bench.game, bench.sprites [ i ], types.sprite_2d, look );
		look.pivot = { stock::random_unit ( luck ), stock::random_unit ( luck ) };
		lineup_put ( bench.game, bench.sprites [ i ], types.sprite_2d, &look, sizeof ( lathe::sprite_2d ) );
		lineup_put ( bench.game, bench.sprites [ i ], types.rotation, &turn, 16 );

	}

	play::drawing_frame frame = play::drawing_frame_of ( play::drawing_find_camera ( bench.game, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT ), LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT );

	for ( int32_t i = 0; i < 2; i++ ) {

		bench.game.tick++;
		play::lineup_update ( bench.shelf.whole, bench.game, frame );

	}

	int64_t before = bench.shelf.whole.work.moved;
	int32_t wrong = -1;

	for ( int32_t step = 0; step < 60 && wrong < 0; step++ ) {

		if ( step == 30 ) {

			world::smoothing_capture ( smooth, bench.game );
			bench.game.smooth = &smooth;

		}

		if ( step > 30 && step % 3 == 0 )
			world::smoothing_capture ( smooth, bench.game );

		smooth.blend = static_cast < float > ( step % 3 ) * 0.4f;
		bench.game.tick++;

		for ( int32_t i = step % 7; step % 3 == 0 && i < bench.sprites.count ( ); i += 7 ) {

			const double at [ 3 ] = { stock::random_between ( luck, -8.0f, 8.0f ), stock::random_between ( luck, -5.0f, 5.0f ), i % 35 == 0 ? static_cast < double > ( step % 2 ) : 0.0 };

			lineup_put ( bench.game, bench.sprites [ i ], types.position, at, 24 );

		}

		play::lineup_state fresh;

		play::lineup_update ( bench.shelf.whole, bench.game, frame );
		play::lineup_update ( fresh, bench.game, frame );
		wrong = lineup_same ( bench.shelf.whole, fresh ) ? -1 : step;

	}

	bench.game.smooth = nullptr;
	report.same ( wrong, -1, "turned sprites with their own pivots land exactly where a fresh list puts them, between ticks too" );
	report.expect ( bench.shelf.whole.work.moved - before > 10000, stock::writer ( ).add ( "and " ).number ( bench.shelf.whole.work.moved - before ).add ( " of those moves looked up nothing but the place" ).get ( ) );
	os::folder_remove_tree ( bench.root );

}

bool tests::lineup_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	lineup_bench& bench = *static_cast < lineup_bench* > ( given );

	paint.content_root = bench.root;
	bench.screen.paint = &paint;

	return world::schedule_run_phase ( bench.plan, bench.game, world::phase::DRAW, nullptr );

}

int32_t tests::lineup_differs ( lineup_bench& bench, gpu::device on ) {

	stock::list < uint8_t > together;
	stock::list < uint8_t > apart;
	stock::text why;
	int32_t differs = 0;
	int32_t painted = 0;

	bench.output.sheaf = code::screen_sheaf;

	bool drawn = graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, lineup_fill, &bench, together, why );

	bench.output.sheaf = nullptr;
	drawn = graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, lineup_fill, &bench, apart, why ) && drawn;

	if ( !drawn )
		return -1;

	for ( int32_t i = 0; i < together.count ( ); i += 4 ) {

		differs += stock::bytes_equal ( together.data ( ) + i, apart.data ( ) + i, 4 ) ? 0 : 1;
		painted += together [ i ] != 0 ? 1 : 0;

	}

	return painted > 1000 ? differs : -1;

}

void tests::lineup_sheaf_draws_the_same_picture ( check& report ) {

	lineup_bench bench;
	const float turn = 0.6f;
	const float squash [ 2 ] = { -1.5f, 0.75f };
	const double beside [ 3 ] = { 1.25, -0.5, 0.0 };

	if ( !lineup_start ( report, bench ) )
		return;

	lineup_field ( bench, 120, 2 );

	for ( int32_t i = 0; i < bench.sprites.count ( ); i++ ) {

		lathe::shape_2d box;

		if ( i % 3 == 0 )
			lineup_put ( bench.game, bench.sprites [ i ], bench.game.types.rotation_2d, &turn, 4 );

		if ( i % 4 == 0 )
			lineup_put ( bench.game, bench.sprites [ i ], bench.game.types.scale_2d, squash, 8 );

		box.color = { 0.3f, 0.3f, 0.9f, 0.5f };

		if ( i % 10 == 0 )
			lineup_put ( bench.game, bench.sprites [ i ], bench.game.types.shape_2d, &box, sizeof ( lathe::shape_2d ) );

	}

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		report.same ( lineup_differs ( bench, on ), 0, "sprites sent together look exactly as sprites sent one by one, turned, flipped and between shapes" );
		bench.lens.pixels = 9.0f;
		lineup_put ( bench.game, bench.eye, bench.game.types.camera_2d, &bench.lens, sizeof ( lathe::camera_2d ) );
		report.same ( lineup_differs ( bench, on ), 0, "under a pixel camera too" );
		lineup_put ( bench.game, bench.eye, bench.game.types.position, beside, 24 );
		report.same ( lineup_differs ( bench, on ), 0, "and after that camera has moved, though no sprite was placed again" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::lineup_blends_what_moved ( check& report ) {

	lineup_bench bench;
	world::smoothing smooth;
	const double there [ 3 ] = { 4.0, 0.0, 0.0 };

	if ( !lineup_start ( report, bench ) )
		return;

	lineup_field ( bench, 1000, 2 );

	play::drawing_frame frame = play::drawing_frame_of ( play::drawing_find_camera ( bench.game, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT ), LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT );
	world::entity mover = bench.sprites [ 0 ];

	lineup_put ( bench.game, mover, bench.game.types.position, &there [ 1 ], 16 );
	bench.game.tick++;
	world::smoothing_capture ( smooth, bench.game );
	report.same ( smooth.captured, 1000, "the first tick keeps where all sprites were" );
	bench.game.tick++;
	lineup_put ( bench.game, mover, bench.game.types.position, there, 24 );
	bench.game.smooth = &smooth;

	auto shown_at = [ & ] ( float blend ) {

		smooth.blend = blend;
		bench.game.tick++;
		play::lineup_update ( bench.shelf.whole, bench.game, frame );

		for ( int32_t i = 0; i < bench.shelf.whole.items.count ( ); i++ )
			if ( bench.shelf.whole.items [ i ].drawn.one == mover )
				return ( bench.shelf.whole.shown [ i ].center [ 0 ] - LINEUP_TEST_WIDTH * 0.5f ) / frame.scale;

		return -1.0f;

	};

	report.close ( shown_at ( 0.25f ), 1.0, 0.001, "a quarter of the way through the tick it is a quarter of the way there" );
	report.close ( shown_at ( 0.75f ), 3.0, 0.001, "and later in the same tick three quarters, though nothing was written between" );

	world::smoothing_capture ( smooth, bench.game );

	int64_t placed = bench.shelf.whole.work.placed;

	report.expect ( smooth.captured < 1200, "the next tick looks only at the sprites stored with the one that moved" );
	report.close ( shown_at ( 0.5f ), 4.0, 0.001, "a tick without a move settles it at its place" );
	shown_at ( 0.5f );
	report.expect ( bench.shelf.whole.work.placed - placed < 200, "and only its neighbors in storage were placed for that" );
	placed = bench.shelf.whole.work.placed;
	shown_at ( 0.5f );
	report.same ( bench.shelf.whole.work.placed - placed, 0, "then nothing is placed, blending or not" );
	bench.game.smooth = nullptr;
	os::folder_remove_tree ( bench.root );

}

void tests::lineup_budget ( check& report, int32_t count, double still, double moving ) {

	lineup_bench bench;
	graphics::canvas paint;
	lineup_frames work;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && report.expect ( graphics::canvas_start ( paint, on, gpu::format::RGBA8_UNORM ), "a canvas starts" ) ) {

		lineup_field ( bench, count, 1 );
		lineup_draw ( bench, paint, on, work );
		lineup_draw ( bench, paint, on, work );

		for ( int32_t moves = 0; moves < 2; moves++ ) {

			stock::list < int64_t > times;
			double budget = moves == 0 ? still : moving;

#if defined ( LATHE_CHECKS )
			budget *= 8.0;
#endif

			for ( int32_t frame = 0; frame < 100; frame++ ) {

				for ( int32_t i = 0; moves > 0 && i < count; i++ ) {

					double height = 0.0;
					uint8_t* cell = world::world_write ( bench.game, bench.sprites [ i ], bench.game.types.position );

					stock::bytes_copy ( &height, cell + 8, 8 );
					height += frame % 2 == 0 ? 0.25 : -0.25;
					stock::bytes_copy ( cell + 8, &height, 8 );

				}

				int64_t began = os::clock_now ( );

				lineup_draw ( bench, paint, on, work );
				times.push ( os::clock_now ( ) - began );

			}

			stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

				return a < b;

			} );

			double middle = static_cast < double > ( times [ 50 ] ) / 1.0e6;
			stock::writer line;
			stock::writer note;

			line.number ( count ).add ( moves == 0 ? " still" : " moving" ).add ( " sprites are readied for the graphics card in under " ).fixed ( budget, 2 ).add ( " ms a frame: median " ).fixed ( middle, 3 ).add ( " ms, slowest 1% " ).fixed ( static_cast < double > ( times [ 99 ] ) / 1.0e6, 3 ).add ( " ms" );
			note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
			os::console_write ( note.get ( ), note.size ( ) );
			report.expect ( middle < budget, line.get ( ) );

		}

		graphics::canvas_stop ( paint );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::lineup_10000_sprites_within_budget ( check& report ) {

	lineup_budget ( report, 10000, 0.05, 2.0 );

}

void tests::lineup_100000_sprites_within_budget ( check& report ) {

	lineup_budget ( report, 100000, 0.2, 20.0 );

}

void tests::lineup_tests ( suite& into ) {

	into.add ( "lineup_still_sprites_cost_nothing", lineup_still_sprites_cost_nothing );
	into.add ( "lineup_touches_only_what_changed", lineup_touches_only_what_changed );
	into.add ( "lineup_matches_a_fresh_one", lineup_matches_a_fresh_one );
	into.add ( "lineup_moves_without_looking_again", lineup_moves_without_looking_again );
	into.add ( "lineup_sheaf_draws_the_same_picture", lineup_sheaf_draws_the_same_picture );
	into.add ( "lineup_blends_what_moved", lineup_blends_what_moved );
	into.add ( "lineup_10000_sprites_within_budget", lineup_10000_sprites_within_budget );
	into.add ( "lineup_100000_sprites_within_budget", lineup_100000_sprites_within_budget );

}
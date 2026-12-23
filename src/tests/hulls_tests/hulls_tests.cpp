#include "tests/hulls_tests/hulls_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/timing/timing.h"
#include "stock/math/polygons/polygons.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::hulls_sheet ( stock::list < uint8_t >& rgba, bool swapped ) {

	const int32_t cell = HULLS_TEST_SHEET / HULLS_TEST_CELLS;

	rgba.resize ( HULLS_TEST_SHEET * HULLS_TEST_SHEET * 4 );

	for ( int32_t y = 0; y < HULLS_TEST_SHEET; y++ ) {

		for ( int32_t x = 0; x < HULLS_TEST_SHEET; x++ ) {

			int32_t which = ( x / cell + y / cell * HULLS_TEST_CELLS + ( swapped ? 3 : 0 ) ) % 8;
			int32_t across = x % cell;
			int32_t down = y % cell;
			int32_t from_middle = ( across * 2 - cell + 1 ) * ( across * 2 - cell + 1 ) + ( down * 2 - cell + 1 ) * ( down * 2 - cell + 1 );
			bool seen = which == 0 ? from_middle < cell * cell : which == 1 ? across + down < cell - 3 : which == 2 ? stock::abs ( across - down ) < 2 : which == 3 ? across > 9 && down > 4 && down < 9 : which == 4 ? true : which == 5 ? false : which == 6 ? across == 7 : from_middle < 40;
			bool inside = across > 0 && across < cell - 1 && down > 0 && down < cell - 1;
			uint8_t* at = rgba.data ( ) + ( y * HULLS_TEST_SHEET + x ) * 4;

			at [ 0 ] = static_cast < uint8_t > ( 60 + across * 12 );
			at [ 1 ] = static_cast < uint8_t > ( 60 + down * 12 );
			at [ 2 ] = static_cast < uint8_t > ( 40 + which * 25 );
			at [ 3 ] = static_cast < uint8_t > ( seen && inside ? 255 - across * 5 : 0 );

		}

	}

}

bool tests::hulls_write ( const hulls_stage& stage, bool swapped ) {

	stock::list < uint8_t > rgba;
	stock::list < uint8_t > png;
	image::picture made;

	hulls_sheet ( rgba, swapped );
	made.create ( HULLS_TEST_SHEET, HULLS_TEST_SHEET, image::layout::RGBA8 );
	stock::bytes_copy ( made.pixels, rgba.data ( ), rgba.count ( ) );

	return image::png_write ( made, png ) && os::file_replace ( stock::path_join ( stage.bench.root, "shapes.png" ), png.data ( ), png.count ( ) ) == os::file_error::NONE;

}

bool tests::hulls_holds ( const graphics::sprite_hull& hull, float x, float y ) {

	stock::list < stock::vector2 > corners;
	stock::list < stock::vector2 > around;

	for ( int32_t i = 0; i < 8; i++ )
		corners.push ( { static_cast < float > ( hull.corners [ i * 2 ] ), static_cast < float > ( hull.corners [ i * 2 + 1 ] ) } );

	stock::polygon_hull ( corners.data ( ), corners.count ( ), around );

	float side = 0.0f;

	for ( int32_t i = 0; i < around.count ( ); i++ ) {

		float turn = stock::polygon_cross ( around [ i ], around [ ( i + 1 ) % around.count ( ) ], { x, y } );

		if ( turn * side < 0.0f )
			return false;

		side = turn != 0.0f ? turn : side;

	}

	return around.count ( ) > 2;

}

float tests::hulls_area ( const graphics::sprite_hull& hull ) {

	float area = 0.0f;

	for ( int32_t i = 0; i < 6; i++ ) {

		const uint8_t* at = hull.corners + i * 2;

		area += stock::abs ( stock::polygon_cross ( { static_cast < float > ( at [ 0 ] ), static_cast < float > ( at [ 1 ] ) }, { static_cast < float > ( at [ 2 ] ), static_cast < float > ( at [ 3 ] ) }, { static_cast < float > ( at [ 4 ] ), static_cast < float > ( at [ 5 ] ) } ) ) * 0.5f;

	}

	return area / ( 255.0f * 255.0f );

}

void tests::hulls_hold_all_that_is_seen ( check& report ) {

	stock::random_state luck = stock::random_seeded ( 19 );
	int32_t missed = 0;
	int32_t windows = 0;

	for ( int32_t round = 0; round < 40; round++ ) {

		int32_t width = 16 + static_cast < int32_t > ( stock::random_below ( luck, 40 ) );
		int32_t height = 16 + static_cast < int32_t > ( stock::random_below ( luck, 40 ) );
		stock::list < uint8_t > rgba;
		graphics::hull_shelf shelf;

		rgba.resize ( width * height * 4 );

		for ( uint8_t& value : rgba )
			value = 0;

		for ( int32_t i = 0; i < 1 + round % 9; i++ )
			rgba [ static_cast < int32_t > ( stock::random_below ( luck, static_cast < uint32_t > ( width * height ) ) ) * 4 + 3 ] = 1;

		graphics::hulls_mark ( shelf, rgba.data ( ), width, height );

		for ( int32_t way = 0; way < 4; way++ ) {

			uint16_t low [ 2 ] = { static_cast < uint16_t > ( stock::random_below ( luck, 20000 ) ), static_cast < uint16_t > ( stock::random_below ( luck, 20000 ) ) };
			uint16_t high [ 2 ] = { static_cast < uint16_t > ( 65535 - stock::random_below ( luck, 10000 ) ), static_cast < uint16_t > ( 65535 - stock::random_below ( luck, 10000 ) ) };

			if ( way & 1 )
				stock::swap ( low [ 0 ], high [ 0 ] );

			if ( way & 2 )
				stock::swap ( low [ 1 ], high [ 1 ] );

			graphics::sprite_hull hull = graphics::hulls_find ( shelf, low, high );

			windows++;

			for ( int32_t y = 0; y < height; y++ ) {

				for ( int32_t x = 0; x < width; x++ ) {

					float u = ( ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( width ) * 65535.0f - low [ 0 ] ) / static_cast < float > ( high [ 0 ] - low [ 0 ] );
					float v = ( ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( height ) * 65535.0f - low [ 1 ] ) / static_cast < float > ( high [ 1 ] - low [ 1 ] );

					if ( graphics::hulls_seen ( shelf, x, y ) && u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f )
						missed += hulls_holds ( hull, u * 255.0f, v * 255.0f ) ? 0 : 1;

				}

			}

		}

	}

	report.same ( windows, 160, "shapes are fitted to parts of pictures, turned over both ways" );
	report.same ( missed, 0, "and every pixel that can be seen lies inside its shape" );

}

void tests::hulls_leave_clear_parts_out ( check& report ) {

	stock::list < uint8_t > rgba;
	graphics::hull_shelf shelf;
	graphics::sprite_hull made [ 8 ];

	hulls_sheet ( rgba, false );
	graphics::hulls_mark ( shelf, rgba.data ( ), HULLS_TEST_SHEET, HULLS_TEST_SHEET );

	for ( int32_t i = 0; i < 8; i++ ) {

		uint16_t low [ 2 ] = { static_cast < uint16_t > ( i % 4 * 16384 ), static_cast < uint16_t > ( i / 4 * 16384 ) };
		uint16_t high [ 2 ] = { static_cast < uint16_t > ( stock::min ( i % 4 * 16384 + 16384, 65535 ) ), static_cast < uint16_t > ( i / 4 * 16384 + 16384 ) };

		made [ i ] = graphics::hulls_find ( shelf, low, high );

	}

	report.expect ( made [ 1 ].cut && hulls_area ( made [ 1 ] ) < 0.65f, "half a cell cut across is drawn as little more than half" );
	report.expect ( made [ 2 ].cut && hulls_area ( made [ 2 ] ) < 0.6f, "a thin slanted line leaves both far corners out" );
	report.expect ( !made [ 3 ].cut && hulls_area ( made [ 3 ] ) < 0.35f, "a small box is drawn as a small box, with four corners" );
	report.expect ( !made [ 4 ].cut && hulls_area ( made [ 4 ] ) == 1.0f, "a cell that is full but for its edge keeps its rectangle" );
	report.expect ( hulls_area ( made [ 5 ] ) == 0.0f, "an empty cell draws nothing" );

	for ( int64_t i = 3; i < rgba.count ( ); i += 4 )
		rgba [ static_cast < int32_t > ( i ) ] = 255;

	graphics::hulls_mark ( shelf, rgba.data ( ), HULLS_TEST_SHEET, HULLS_TEST_SHEET );
	report.expect ( shelf.seen.empty ( ), "a picture with no clear pixel keeps nothing in memory for this" );

}

bool tests::hulls_start ( check& report, hulls_stage& stage ) {

	if ( !lineup_start ( report, stage.bench ) || !report.expect ( hulls_write ( stage, false ), "a sheet of shapes is written" ) )
		return false;

	for ( int32_t i = 0; i < 40; i++ ) {

		world::entity one = lineup_sprite ( stage.bench, i % 8 * 2.0 - 7.0, i / 8 * 1.8 - 3.6, 0.0, "shapes.png" );
		const float turn = static_cast < float > ( i ) * 0.21f;
		const float size [ 2 ] = { i % 3 == 0 ? -1.7f : 1.7f, i % 4 == 0 ? -1.4f : 1.4f };
		lathe::sprite_2d look;

		stock::bytes_copy ( &look, world::world_read ( stage.bench.game, one, stage.bench.game.types.sprite_2d ), sizeof ( look ) );
		look.columns = HULLS_TEST_CELLS;
		look.rows = HULLS_TEST_CELLS;
		look.frame = static_cast < uint32_t > ( i % 16 );
		look.flip_x = i % 5 == 0;
		look.flip_y = i % 7 == 0;
		look.smooth = i / 8 % 2 == 0;
		lineup_put ( stage.bench.game, one, stage.bench.game.types.sprite_2d, &look, sizeof ( look ) );
		lineup_put ( stage.bench.game, one, stage.bench.game.types.scale_2d, size, 8 );

		if ( i % 2 == 0 )
			lineup_put ( stage.bench.game, one, stage.bench.game.types.rotation_2d, &turn, 4 );

	}

	return true;

}

bool tests::hulls_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	hulls_stage& stage = *static_cast < hulls_stage* > ( given );

	graphics::pictures_cutting ( paint.pictures, stage.cuts );

	if ( stage.changes && stage.frame == 1 ) {

		hulls_write ( stage, true );
		graphics::canvas_reload ( paint, stock::path_join ( stage.bench.root, "shapes.png" ) );

	}

	stage.frame++;

	bool fine = lineup_fill ( paint, list, &stage.bench );

	stage.cornered = paint.sprites.cut || paint.crisp.cut;

	for ( const graphics::canvas_sheaf_draw& one : paint.sheaf_draws )
		stage.cornered = stage.cornered || one.cut;

	return fine;

}

bool tests::hulls_shot ( check& report, hulls_stage& stage, gpu::device on, bool cuts, bool together, int32_t frames, stock::list < uint8_t >& pixels ) {

	stock::text why;

	stage.cuts = cuts;
	stage.frame = 0;
	stage.bench.output.sheaf = together ? code::screen_sheaf : nullptr;

	return report.expect ( graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, hulls_fill, &stage, pixels, why, frames ), stock::writer ( ).add ( "the sprites draw " ).add ( why ).get ( ) );

}

int32_t tests::hulls_differ ( const stock::list < uint8_t >& one, const stock::list < uint8_t >& other ) {

	int32_t differs = 0;
	int32_t painted = 0;

	if ( one.count ( ) != other.count ( ) )
		return -1;

	for ( int32_t i = 0; i < one.count ( ); i += 4 ) {

		int32_t most = 0;

		for ( int32_t c = 0; c < 4; c++ )
			most = stock::max ( most, stock::abs ( one [ i + c ] - other [ i + c ] ) );

		differs += most > HULLS_TEST_SLACK ? 1 : 0;
		painted += one [ i ] != 0 ? 1 : 0;

	}

	return painted > 500 ? differs : -1;

}

void tests::hulls_draw_the_same_picture ( check& report ) {

	hulls_stage stage;
	stock::list < uint8_t > tight;
	stock::list < uint8_t > whole;

	if ( !hulls_start ( report, stage ) )
		return;

	gpu::device on = reference_device_open ( report );

	for ( int32_t way = 0; gpu::device_valid ( on ) && way < 2; way++ ) {

		bool together = way == 0;

		hulls_shot ( report, stage, on, true, together, 2, tight );
		report.expect ( stage.cornered, "sprites are drawn as tight shapes" );
		hulls_shot ( report, stage, on, false, together, 2, whole );
		report.expect ( !stage.cornered, "or as whole rectangles" );
		report.same ( hulls_differ ( tight, whole ), 0, together ? "with not a pixel more than a rounding apart, turned, turned over, smooth and crisp" : "sent one by one too" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( stage.bench.root );

}

void tests::hulls_follow_changed_files ( check& report ) {

	hulls_stage stage;
	stock::list < uint8_t > changed;
	stock::list < uint8_t > whole;

	if ( !hulls_start ( report, stage ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stage.changes = true;
		hulls_shot ( report, stage, on, true, true, 3, changed );
		stage.changes = false;
		hulls_shot ( report, stage, on, false, true, 1, whole );
		report.same ( hulls_differ ( changed, whole ), 0, "a picture that changes on disk gets new shapes, so nothing of the new art is missing" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( stage.bench.root );

}

void tests::hulls_are_a_setting ( check& report ) {

	play::timing set;
	play::timing back;
	stock::lines_writer written;
	stock::lines_document document;
	stock::text why;

	report.expect ( set.tight_sprites && play::timing_set ( set, stock::text ( "tight_sprites" ), stock::text ( "off" ), why ) && !set.tight_sprites, "tight sprites are on, and turned off by name" );
	play::timing_write ( set, written );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && play::timing_read ( document, 0, back, why ) && !back.tight_sprites && back.picture_pages, "which is kept in the file" );

}

void tests::hulls_tests ( suite& into ) {

	into.add ( "hulls_hold_all_that_is_seen", hulls_hold_all_that_is_seen );
	into.add ( "hulls_leave_clear_parts_out", hulls_leave_clear_parts_out );
	into.add ( "hulls_draw_the_same_picture", hulls_draw_the_same_picture );
	into.add ( "hulls_follow_changed_files", hulls_follow_changed_files );
	into.add ( "hulls_are_a_setting", hulls_are_a_setting );

}
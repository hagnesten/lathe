#include "tests/casting_tests/casting_tests.h"
#include "tests/silhouette_tests/silhouette_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/casting/casting.h"
#include "play/shadowing/shadowing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "world/store/store.h"

tests::casting_bench::~casting_bench ( ) {

	play::casting_close ( );
	animation::shelf_root ( stock::text ( ) );

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

bool tests::casting_bench_start ( check& report, casting_bench& bench, const char* const* lines, int32_t width, int32_t height ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-casting", bench.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	animation::shelf_root ( bench.root );
	world::world_start ( bench.game );
	bench.one = world::world_create ( bench.game );
	world::world_add ( bench.game, bench.one, bench.game.types.position );
	world::world_add ( bench.game, bench.one, bench.game.types.sprite_2d );
	world::world_add ( bench.game, bench.one, bench.game.types.shadow_2d );

	return report.expect ( casting_bench_save ( bench, lines, width, height ), "its picture is saved" );

}

bool tests::casting_bench_save ( const casting_bench& bench, const char* const* lines, int32_t width, int32_t height ) {

	image::picture made;
	stock::list < uint8_t > bytes;

	silhouette_picture ( lines, width, height, made );

	return image::png_write ( made, bytes ) && os::file_replace ( stock::path_join ( bench.root, stock::text ( "look.png" ) ), bytes.data ( ), bytes.count ( ) ) == os::file_error::NONE;

}

void tests::casting_bench_set ( casting_bench& bench, const lathe::sprite_2d& look, const lathe::shadow_2d& shadow ) {

	uint8_t* cell = world::world_write ( bench.game, bench.one, bench.game.types.sprite_2d );
	world::store_handle picture;

	stock::bytes_copy ( &picture, cell, sizeof ( picture ) );
	world::store_text_set ( bench.game.data, picture, "look.png" );
	stock::bytes_copy ( cell, &look, sizeof ( look ) );
	stock::bytes_copy ( cell, &picture, sizeof ( picture ) );
	stock::bytes_copy ( world::world_write ( bench.game, bench.one, bench.game.types.shadow_2d ), &shadow, sizeof ( shadow ) );

}

bool tests::casting_bench_outlines ( casting_bench& bench, stock::list < float >& points, stock::list < int32_t >& counts ) {

	play::drawing_frame frame;

	frame.scale = 1.0f;
	play::shadowing_outlines ( bench.game, frame, points, counts );

	return !counts.empty ( );

}

float tests::casting_area ( const stock::vector2* corners, int32_t count ) {

	float twice = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector2 from = corners [ i ];
		stock::vector2 to = corners [ ( i + 1 ) % count ];

		twice += from.x * to.y - from.y * to.x;

	}

	return twice * 0.5f;

}

bool tests::casting_inside ( const stock::list < stock::vector2 >& corners, const stock::list < int32_t >& counts, stock::vector2 point ) {

	for ( int32_t c = 0, first = 0; c < counts.count ( ); first += counts [ c ], c++ ) {

		bool held = true;

		for ( int32_t i = 0; i < counts [ c ]; i++ ) {

			stock::vector2 from = corners [ first + i ];
			stock::vector2 to = corners [ first + ( i + 1 ) % counts [ c ] ];

			held = held && ( to.x - from.x ) * ( point.y - from.y ) - ( to.y - from.y ) * ( point.x - from.x ) >= 0.0f;

		}

		if ( held )
			return true;

	}

	return false;

}

void tests::casting_follows_the_sprite ( check& report ) {

	const char* lines [ 4 ] = { "##..", "##..", "####", "####" };
	casting_bench bench;
	lathe::sprite_2d look;
	lathe::shadow_2d shadow;
	stock::list < stock::vector2 > corners;
	stock::list < int32_t > counts;
	float area = 0.0f;
	bool turned = true;

	if ( !casting_bench_start ( report, bench, lines, 4, 4 ) )
		return;

	look.size = { 4.0f, 4.0f };
	shadow.tolerance = 0.25f;
	casting_bench_set ( bench, look, shadow );

	if ( !report.expect ( play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts ), "an L of pixels casts a shadow" ) )
		return;

	for ( int32_t c = 0, first = 0; c < counts.count ( ); first += counts [ c ], c++ ) {

		float part = casting_area ( corners.data ( ) + first, counts [ c ] );

		area += part;
		turned = turned && part > 0.0f;

	}

	report.close ( area, 12.0, 0.001, "its parts cover the twelve full pixels and no more" );
	report.expect ( turned, "and each part turns the same way" );
	report.expect ( casting_inside ( corners, counts, { -1.0f, 1.0f } ) && casting_inside ( corners, counts, { 1.0f, -1.0f } ), "the tall side and the foot cast" );
	report.expect ( !casting_inside ( corners, counts, { 1.0f, 1.0f } ), "the clear corner lets light through" );

	stock::list < stock::vector3d > lines_shown;
	double around = 0.0;

	report.expect ( play::casting_lines ( bench.game, bench.one, lines_shown ), "the scene view has an outline to draw" );

	for ( int32_t i = 0; i + 1 < lines_shown.count ( ); i += 2 )
		around += stock::abs ( lines_shown [ i + 1 ].x - lines_shown [ i ].x ) + stock::abs ( lines_shown [ i + 1 ].y - lines_shown [ i ].y );

	report.close ( around, 16.0, 0.001, "which goes around the L once, with no line where its parts meet" );

}

void tests::casting_takes_every_island ( check& report ) {

	const char* lines [ 4 ] = { "##....", "##....", "....##", "....##" };
	casting_bench bench;
	lathe::sprite_2d look;
	lathe::shadow_2d shadow;
	stock::list < stock::vector2 > corners;
	stock::list < int32_t > counts;

	if ( !casting_bench_start ( report, bench, lines, 6, 4 ) )
		return;

	look.size = { 6.0f, 4.0f };
	casting_bench_set ( bench, look, shadow );
	report.expect ( play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts ), "two squares apart cast" );
	report.same ( counts.count ( ), 2, "as two outlines" );
	report.expect ( casting_inside ( corners, counts, { -2.0f, 1.0f } ) && casting_inside ( corners, counts, { 2.0f, -1.0f } ) && !casting_inside ( corners, counts, { 0.0f, 0.0f } ), "with light between them" );

}

void tests::casting_follows_the_frame ( check& report ) {

	const char* lines [ 2 ] = { "##..", "##.#" };
	casting_bench bench;
	lathe::sprite_2d look;
	lathe::shadow_2d shadow;
	stock::list < stock::vector2 > corners;
	stock::list < int32_t > counts;

	if ( !casting_bench_start ( report, bench, lines, 4, 2 ) )
		return;

	look.size = { 2.0f, 2.0f };
	look.columns = 2;
	shadow.tolerance = 0.25f;
	casting_bench_set ( bench, look, shadow );
	report.expect ( play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts ), "the first frame casts" );
	report.close ( casting_area ( corners.data ( ), corners.count ( ) ), 4.0, 0.001, "its whole square" );

	look.frame = 1;
	casting_bench_set ( bench, look, shadow );
	report.expect ( play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts ), "the second frame casts" );
	report.close ( casting_area ( corners.data ( ), corners.count ( ) ), 1.0, 0.001, "its one pixel" );
	report.expect ( casting_inside ( corners, counts, { 0.5f, -0.5f } ), "at the bottom right" );

}

void tests::casting_flips_with_the_sprite ( check& report ) {

	const char* lines [ 2 ] = { "..", ".#" };
	casting_bench bench;
	lathe::sprite_2d look;
	lathe::shadow_2d shadow;
	stock::list < stock::vector2 > corners;
	stock::list < int32_t > counts;

	if ( !casting_bench_start ( report, bench, lines, 2, 2 ) )
		return;

	look.size = { 2.0f, 2.0f };
	shadow.tolerance = 0.25f;

	for ( int32_t way = 0; way < 4; way++ ) {

		look.flip_x = ( way & 1 ) != 0;
		look.flip_y = ( way & 2 ) != 0;
		casting_bench_set ( bench, look, shadow );

		if ( !report.expect ( play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts ), "a flipped sprite casts" ) )
			return;

		report.expect ( casting_inside ( corners, counts, { look.flip_x ? -0.5f : 0.5f, look.flip_y ? 0.5f : -0.5f } ), "from the side its pixel is drawn on" );
		report.close ( casting_area ( corners.data ( ), corners.count ( ) ), 1.0, 0.001, "and its outline still turns the same way" );

	}

	look.flip_x = false;
	look.flip_y = false;
	look.pivot = { 1.0f, 0.0f };
	casting_bench_set ( bench, look, shadow );
	play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts );
	report.expect ( casting_inside ( corners, counts, { -0.5f, 0.5f } ), "and a pivot at the bottom right corner moves it up and left" );

}

void tests::casting_source_picks_the_caster ( check& report ) {

	const char* lines [ 2 ] = { "#.", "##" };
	casting_bench bench;
	lathe::sprite_2d look;
	lathe::shadow_2d shadow;
	lathe::collider_2d ball;
	stock::list < float > points;
	stock::list < int32_t > counts;

	if ( !casting_bench_start ( report, bench, lines, 2, 2 ) )
		return;

	ball.shape = 1;
	ball.radius = 1.0f;
	stock::bytes_copy ( world::world_add ( bench.game, bench.one, bench.game.types.collider_2d ), &ball, sizeof ( ball ) );
	shadow.tolerance = 0.25f;
	casting_bench_set ( bench, look, shadow );
	report.expect ( casting_bench_outlines ( bench, points, counts ) && counts.find ( SHADOWING_ROUND_SIDES ) < 0, "with the sprite chosen its collider casts nothing" );

	shadow.from = lathe::SHADOW_2D_COLLIDER;
	casting_bench_set ( bench, look, shadow );
	report.expect ( casting_bench_outlines ( bench, points, counts ) && counts.count ( ) == 1 && counts [ 0 ] == SHADOWING_ROUND_SIDES, "with the collider chosen only the circle casts" );

	shadow.from = lathe::SHADOW_2D_NONE;
	casting_bench_set ( bench, look, shadow );
	report.expect ( !casting_bench_outlines ( bench, points, counts ), "and with nothing chosen neither does" );

}

void tests::casting_reads_a_changed_picture_again ( check& report ) {

	const char* lines [ 2 ] = { "##", "##" };
	const char* later [ 2 ] = { "#.", ".." };
	casting_bench bench;
	lathe::sprite_2d look;
	lathe::shadow_2d shadow;
	stock::list < stock::vector2 > corners;
	stock::list < int32_t > counts;

	if ( !casting_bench_start ( report, bench, lines, 2, 2 ) )
		return;

	look.size = { 2.0f, 2.0f };
	shadow.tolerance = 0.25f;
	casting_bench_set ( bench, look, shadow );
	play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts );
	report.close ( casting_area ( corners.data ( ), corners.count ( ) ), 4.0, 0.001, "four pixels cast at first" );

	if ( !report.expect ( casting_bench_save ( bench, later, 2, 2 ), "the picture is saved again" ) )
		return;

	play::casting_forget ( animation::shelf_full ( "look.png" ) );
	play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts );
	report.close ( casting_area ( corners.data ( ), corners.count ( ) ), 1.0, 0.001, "and one once the new picture is read" );

}

void tests::casting_needs_a_picture ( check& report ) {

	const char* lines [ 2 ] = { "..", ".-" };
	casting_bench bench;
	lathe::sprite_2d look;
	lathe::shadow_2d shadow;
	stock::list < stock::vector2 > corners;
	stock::list < int32_t > counts;

	if ( !casting_bench_start ( report, bench, lines, 2, 2 ) )
		return;

	report.expect ( !play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts ), "a sprite with no picture casts nothing" );
	casting_bench_set ( bench, look, shadow );
	report.expect ( !play::casting_sprite ( bench.game, bench.one, play::drawing_place ( bench.game, bench.one ), corners, counts ), "and neither does one with no pixel at least half opaque" );
	report.expect ( !play::casting_shape ( "gone.png", 1, 1, 0, 1.0f, corners, counts ) && corners.empty ( ), "nor one whose file is missing" );

}

void tests::casting_tests ( suite& into ) {

	into.add ( "casting_follows_the_sprite", casting_follows_the_sprite );
	into.add ( "casting_takes_every_island", casting_takes_every_island );
	into.add ( "casting_follows_the_frame", casting_follows_the_frame );
	into.add ( "casting_flips_with_the_sprite", casting_flips_with_the_sprite );
	into.add ( "casting_source_picks_the_caster", casting_source_picks_the_caster );
	into.add ( "casting_reads_a_changed_picture_again", casting_reads_a_changed_picture_again );
	into.add ( "casting_needs_a_picture", casting_needs_a_picture );

}
#include "tests/silhouette_tests/silhouette_tests.h"
#include "image/silhouette/silhouette.h"

void tests::silhouette_picture ( const char* const* lines, int32_t width, int32_t height, image::picture& out ) {

	out.create ( width, height, image::layout::RGBA8 );

	for ( int32_t i = 0; i < width * height; i++ )
		out.pixels [ i * 4 + 3 ] = lines [ i / width ] [ i % width ] == '#' ? 255 : lines [ i / width ] [ i % width ] == '-' ? 127 : 0;

}

void tests::silhouette_follows_pixel_edges ( check& report ) {

	const char* lines [ 5 ] = { "......", ".###-.", ".#.#..", ".####.", "......" };
	const stock::vector2 wanted [ 6 ] = { { 1.0f, 1.0f }, { 4.0f, 1.0f }, { 4.0f, 3.0f }, { 5.0f, 3.0f }, { 5.0f, 4.0f }, { 1.0f, 4.0f } };
	image::picture made;
	stock::list < stock::vector2 > points;
	bool same = true;

	silhouette_picture ( lines, 6, 5, made );
	report.expect ( image::silhouette_trace ( made, { 0, 0, 6, 5 }, points ), "a ring with a foot has an edge" );

	if ( !report.same ( points.count ( ), 6, "which turns six times: its hole and the faint pixel beside it are left out" ) )
		return;

	for ( int32_t i = 0; i < 6; i++ )
		same = same && points [ i ].x == wanted [ i ].x && points [ i ].y == wanted [ i ].y;

	report.expect ( same, "at the corners of its pixels" );
	report.expect ( !image::silhouette_trace ( made, { 0, 0, 6, 1 }, points ), "an empty row has none" );

}

void tests::silhouette_takes_the_largest_piece_of_a_frame ( check& report ) {

	const char* lines [ 4 ] = { "####.#..", "####..##", "####..##", "####...." };
	image::picture made;
	stock::list < stock::vector2 > points;

	silhouette_picture ( lines, 8, 4, made );
	report.expect ( image::silhouette_trace ( made, { 4, 0, 4, 4 }, points ), "the second frame of two is traced alone" );
	report.expect ( points.count ( ) == 4 && points [ 0 ].x == 2.0f && points [ 0 ].y == 1.0f && points [ 2 ].x == 4.0f && points [ 2 ].y == 3.0f, "around its four pixels, not the lone one that only touches at a corner" );

}

void tests::silhouette_drops_points_within_reach ( check& report ) {

	stock::list < stock::vector2 > stairs;
	stock::list < stock::vector2 > out;

	for ( int32_t i = 0; i < 20; i++ ) {

		stairs.push ( { static_cast < float > ( i ), static_cast < float > ( i ) } );
		stairs.push ( { static_cast < float > ( i + 1 ), static_cast < float > ( i ) } );

	}

	stairs.push ( { 20.0f, 20.0f } );
	stairs.push ( { 0.0f, 20.0f } );
	image::silhouette_simplify ( stairs, 1.0f, out );
	report.same ( out.count ( ), 3, "stairs one high become a slope when a point may be one off" );
	image::silhouette_simplify ( stairs, 0.4f, out );
	report.same ( out.count ( ), 42, "and stay stairs when it may be less than half" );

}

void tests::silhouette_tests ( suite& into ) {

	into.add ( "silhouette_follows_pixel_edges", silhouette_follows_pixel_edges );
	into.add ( "silhouette_takes_the_largest_piece_of_a_frame", silhouette_takes_the_largest_piece_of_a_frame );
	into.add ( "silhouette_drops_points_within_reach", silhouette_drops_points_within_reach );

}
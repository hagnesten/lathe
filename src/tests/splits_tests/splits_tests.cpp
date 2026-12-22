#include "tests/splits_tests/splits_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

void tests::splits_blocks ( mesh_soup& into, const char* cells, int32_t wide, int32_t high, int32_t deep ) {

	auto solid = [ & ] ( int32_t x, int32_t y, int32_t z ) {

		return x >= 0 && y >= 0 && z >= 0 && x < wide && y < high && z < deep && cells [ ( y * deep + z ) * wide + x ] == '#';

	};

	for ( int32_t i = 0; i < wide * high * deep; i++ ) {

		int32_t x = i % wide;
		int32_t z = i / wide % deep;
		int32_t y = i / wide / deep;
		float a = static_cast < float > ( x );
		float b = static_cast < float > ( y );
		float c = static_cast < float > ( z );

		if ( !solid ( x, y, z ) )
			continue;

		if ( !solid ( x, y + 1, z ) )
			triangles_quad ( into, { a, b + 1.0f, c }, { a, b + 1.0f, c + 1.0f }, { a + 1.0f, b + 1.0f, c + 1.0f }, { a + 1.0f, b + 1.0f, c } );

		if ( !solid ( x, y - 1, z ) )
			triangles_quad ( into, { a, b, c }, { a + 1.0f, b, c }, { a + 1.0f, b, c + 1.0f }, { a, b, c + 1.0f } );

		if ( !solid ( x + 1, y, z ) )
			triangles_quad ( into, { a + 1.0f, b, c }, { a + 1.0f, b + 1.0f, c }, { a + 1.0f, b + 1.0f, c + 1.0f }, { a + 1.0f, b, c + 1.0f } );

		if ( !solid ( x - 1, y, z ) )
			triangles_quad ( into, { a, b, c }, { a, b, c + 1.0f }, { a, b + 1.0f, c + 1.0f }, { a, b + 1.0f, c } );

		if ( !solid ( x, y, z + 1 ) )
			triangles_quad ( into, { a, b, c + 1.0f }, { a + 1.0f, b, c + 1.0f }, { a + 1.0f, b + 1.0f, c + 1.0f }, { a, b + 1.0f, c + 1.0f } );

		if ( !solid ( x, y, z - 1 ) )
			triangles_quad ( into, { a, b, c }, { a, b + 1.0f, c }, { a + 1.0f, b + 1.0f, c }, { a + 1.0f, b, c } );

	}

}

void tests::splits_ring ( mesh_soup& into, float around, float thick, int32_t turns, int32_t sides ) {

	auto point = [ & ] ( int32_t turn, int32_t side ) {

		float a = static_cast < float > ( turn % turns ) * 6.2831853f / static_cast < float > ( turns );
		float b = static_cast < float > ( side % sides ) * 6.2831853f / static_cast < float > ( sides );
		float far = around + thick * stock::cos ( b );

		return stock::vector3 { far * stock::cos ( a ), thick * stock::sin ( b ), far * stock::sin ( a ) };

	};

	for ( int32_t t = 0; t < turns; t++ )
		for ( int32_t s = 0; s < sides; s++ )
			triangles_quad ( into, point ( t, s ), point ( t, s + 1 ), point ( t + 1, s + 1 ), point ( t + 1, s ) );

}

bool tests::splits_of ( const mesh_soup& from, const physics::split_settings& how, stock::list < physics::hull >& out ) {

	stock::text why;

	return physics::splits_build ( from.points.data ( ), from.points.count ( ), from.corners.data ( ), from.corners.count ( ) / 3, how, out, why );

}

float tests::splits_volume ( const stock::list < physics::hull >& pieces ) {

	float volume = 0.0f;

	for ( const physics::hull& piece : pieces )
		volume += piece.volume;

	return volume;

}

bool tests::splits_inside ( const stock::list < physics::hull >& pieces, stock::vector3 point, float grown ) {

	for ( const physics::hull& piece : pieces ) {

		bool inside = true;

		for ( const physics::hull_face& face : piece.faces )
			inside = inside && stock::dot ( face.normal, point ) <= face.offset + grown;

		if ( inside )
			return true;

	}

	return false;

}

void tests::splits_leave_what_is_convex_whole ( check& report ) {

	mesh_soup cube;
	mesh_soup bar;
	stock::list < physics::hull > pieces;

	triangles_cube ( cube, 1.0f );
	report.expect ( splits_of ( cube, { }, pieces ), "a cube is taken" );
	report.same ( pieces.count ( ), 1, "as one piece" );
	report.close ( static_cast < double > ( splits_volume ( pieces ) ), 8.0, 0.0001, "of its own size" );
	splits_blocks ( bar, "#####", 5, 1, 1 );
	splits_of ( bar, { }, pieces );
	report.same ( pieces.count ( ), 1, "a bar of five blocks is one piece as well" );

}

void tests::splits_cut_corners_where_they_turn_in ( check& report ) {

	mesh_soup corner;
	mesh_soup table;
	stock::list < physics::hull > pieces;

	splits_blocks ( corner, "####"
		"#...", 4, 2, 1 );
	report.expect ( splits_of ( corner, { }, pieces ), "a corner of blocks is taken" );
	report.same ( pieces.count ( ), 2, "it becomes two boxes" );
	report.close ( static_cast < double > ( splits_volume ( pieces ) ), 5.0, 0.0001, "that fill just what it filled" );
	splits_blocks ( table, "#..#"
		"...."
		"#..#"
		"#..#"
		"...."
		"#..#"
		"####"
		"####"
		"####", 4, 3, 3 );
	splits_of ( table, { }, pieces );
	report.same ( pieces.count ( ), 5, "a table becomes its top and four legs" );
	report.close ( static_cast < double > ( splits_volume ( pieces ) ), 20.0, 0.0001, "with nothing between the legs" );

}

void tests::splits_keep_hollows_open ( check& report ) {

	mesh_soup cup;
	mesh_soup ring;
	stock::list < physics::hull > pieces;
	bool covered = true;

	splits_blocks ( cup, "###"
		"###"
		"###"
		"###"
		"#.#"
		"###", 3, 2, 3 );
	splits_of ( cup, { }, pieces );
	report.expect ( pieces.count ( ) <= 6, "a cup becomes at most six pieces" );
	report.close ( static_cast < double > ( splits_volume ( pieces ) ), 17.0, 0.0001, "of its own volume" );
	report.expect ( !splits_inside ( pieces, { 1.5f, 1.5f, 1.5f }, 0.0f ) && splits_inside ( pieces, { 1.5f, 0.5f, 1.5f }, 0.0f ), "its hollow stays open over its bottom" );
	splits_ring ( ring, 1.0f, 0.3f, 32, 12 );
	splits_of ( ring, { 16, 0.02f }, pieces );

	for ( stock::vector3 point : ring.points )
		covered = covered && splits_inside ( pieces, point, 0.03f );

	report.expect ( covered, "every corner of a ring is within 3 cm of its pieces" );
	report.expect ( !splits_inside ( pieces, { }, 0.5f ), "and half a meter around its middle stays open" );
	report.close ( static_cast < double > ( splits_volume ( pieces ) ), 1.70, 0.17, stock::writer ( ).add ( "its " ).number ( pieces.count ( ) ).add ( " pieces hold a tenth more or less than it does" ).get ( ) );

}

void tests::splits_choose_alike_on_dense_models ( check& report ) {

	mesh_soup ring;
	stock::list < physics::hull > pieces;
	bool covered = true;

	splits_ring ( ring, 1.0f, 0.3f, 240, 60 );
	splits_of ( ring, { 16, 0.02f }, pieces );

	for ( stock::vector3 point : ring.points )
		covered = covered && splits_inside ( pieces, point, 0.04f );

	report.expect ( covered, "every corner of a ring of 28,800 triangles is within 4 cm of its pieces" );
	report.expect ( !splits_inside ( pieces, { }, 0.5f ), "and half a meter around its middle stays open" );
	report.close ( static_cast < double > ( splits_volume ( pieces ) ), 1.78, 0.18, "and they hold a tenth more or less than it does" );

}

void tests::splits_stop_at_the_number_asked_for ( check& report ) {

	mesh_soup ring;
	stock::list < physics::hull > pieces;

	splits_ring ( ring, 1.0f, 0.3f, 32, 12 );
	splits_of ( ring, { 4, 0.0f }, pieces );
	report.same ( pieces.count ( ), 4, "asked for four pieces of a ring it makes four" );
	splits_of ( ring, { 1, 0.0f }, pieces );
	report.same ( pieces.count ( ), 1, "asked for one it wraps it" );
	splits_of ( ring, { 16, 10.0f }, pieces );
	report.same ( pieces.count ( ), 1, "and so it does when any slack is allowed" );

}

void tests::splits_refuse_what_has_no_volume ( check& report ) {

	mesh_soup sheet;
	mesh_soup none;
	stock::list < physics::hull > pieces;

	triangles_quad ( sheet, { }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f } );
	report.expect ( !splits_of ( sheet, { }, pieces ), "a flat sheet has no pieces" );
	report.expect ( !splits_of ( none, { }, pieces ), "nor has nothing" );

}

void tests::splits_tests ( suite& into ) {

	into.add ( "splits_leave_what_is_convex_whole", splits_leave_what_is_convex_whole );
	into.add ( "splits_cut_corners_where_they_turn_in", splits_cut_corners_where_they_turn_in );
	into.add ( "splits_keep_hollows_open", splits_keep_hollows_open );
	into.add ( "splits_choose_alike_on_dense_models", splits_choose_alike_on_dense_models );
	into.add ( "splits_stop_at_the_number_asked_for", splits_stop_at_the_number_asked_for );
	into.add ( "splits_refuse_what_has_no_volume", splits_refuse_what_has_no_volume );

}
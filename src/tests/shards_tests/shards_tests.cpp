#include "tests/shards_tests/shards_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

void tests::shards_tube ( float outer, float inner, float height, int32_t sides, physics::fill_surface& out ) {

	out = physics::fill_surface ( );

	for ( int32_t i = 0; i < sides; i++ ) {

		float turn = 2.0f * stock::pi_float * static_cast < float > ( i ) / static_cast < float > ( sides );
		stock::vector3 way = { stock::cos ( turn ), 0.0f, stock::sin ( turn ) };
		stock::vector3 up = { 0.0f, height * 0.5f, 0.0f };

		out.points.push ( way * outer - up );
		out.points.push ( way * outer + up );
		out.points.push ( way * inner + up );
		out.points.push ( way * inner - up );

		for ( int32_t c = 0; c < 4; c++ ) {

			int32_t next = ( i + 1 ) % sides * 4;
			int32_t a = i * 4 + c;
			int32_t b = i * 4 + ( c + 1 ) % 4;
			int32_t d = next + c;
			int32_t e = next + ( c + 1 ) % 4;
			const int32_t corners [ 6 ] = { a, b, e, a, e, d };

			out.corners.add ( corners, 6 );

		}

	}

}

float tests::shards_open ( const physics::shard_piece& piece ) {

	stock::vector3 sum;
	float whole = 0.0f;

	for ( const physics::shard_face& face : piece.faces ) {

		stock::vector3 across = stock::cross ( face.corners [ 1 ].at - face.corners [ 0 ].at, face.corners [ 2 ].at - face.corners [ 0 ].at );

		sum = sum + across;
		whole += stock::length ( across );

	}

	return stock::length ( sum ) / whole;

}

void tests::shards_fill_a_box_exactly ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;
	physics::shard_rule how;
	stock::text why;
	float open = 0.0f;
	float solid = 0.0f;
	bool mutual = true;

	how.pieces = 40;
	physics::filling_box ( { 2.0f, 1.0f, 0.5f }, 1, surface );

	if ( !report.expect ( physics::shards_build ( surface, how, made, why ), why.get ( ) ) )
		return;

	for ( int32_t i = 0; i < made.pieces.count ( ); i++ ) {

		const physics::shard_piece& piece = made.pieces [ i ];

		open = stock::max ( open, shards_open ( piece ) );
		solid += piece.solids [ 0 ].volume;

		for ( int32_t next : piece.next )
			mutual = mutual && made.pieces [ next ].next.find ( i ) >= 0;

	}

	report.same ( made.pieces.count ( ), 40, "a box breaks into as many pieces as asked" );
	report.close ( made.volume, 1.0, 0.0001, "that fill it" );
	report.close ( solid, 1.0, 0.0005, "as solids, too" );
	report.expect ( open < 0.0001f, "each closed all round" );
	report.expect ( mutual, "and two that touch each know the other" );

}

void tests::shards_keep_the_hole_of_a_pipe ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;
	physics::shard_rule how;
	stock::text why;
	float open = 0.0f;

	shards_tube ( 1.0f, 0.8f, 2.0f, 32, surface );

	float ring = 16.0f * stock::sin ( 2.0f * stock::pi_float / 32.0f ) * ( 1.0f - 0.64f ) * 2.0f;

	for ( int32_t seed = 1; seed <= 6; seed++ ) {

		how.pieces = seed * 5;
		how.seed = static_cast < uint32_t > ( seed );

		if ( !report.expect ( physics::shards_build ( surface, how, made, why ), why.get ( ) ) )
			return;

		for ( const physics::shard_piece& piece : made.pieces )
			open = stock::max ( open, shards_open ( piece ) );

		report.close ( made.volume, ring, 0.001, "the pieces of a pipe hold as much as the pipe" );

	}

	report.expect ( open < 0.0005f, stock::writer ( ).add ( "their cuts are rings with the hole left open, " ).fixed ( static_cast < double > ( open ), 6 ).get ( ) );

}

void tests::shards_crowd_where_it_is_hit ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;
	physics::shard_rule how;
	stock::text why;
	float near = 0.0f;
	float far = 0.0f;
	int32_t nears = 0;

	how.pieces = 60;
	how.crowd = 0.9f;
	how.hit = { -1.5f, 0.0f, 0.0f };
	physics::filling_box ( { 4.0f, 2.0f, 0.1f }, 1, surface );
	physics::shards_build ( surface, how, made, why );

	for ( const physics::shard_piece& piece : made.pieces ) {

		bool close = stock::length ( piece.solids [ 0 ].centroid - how.hit ) < 0.7f;

		nears += close ? 1 : 0;
		( close ? near : far ) += piece.volume;

	}

	report.expect ( nears * 5 > made.pieces.count ( ) * 2, stock::writer ( ).number ( nears ).add ( " of 60 pieces lie within 70 cm of the hit" ).get ( ) );
	report.expect ( near < far * 0.4f, "and are the small ones" );
	report.close ( made.volume, 0.8, 0.0002, "of a pane that is still whole" );

}

void tests::shards_cut_alike_from_the_same_seed ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set first;
	physics::shard_set second;
	physics::shard_rule how;
	stock::text why;

	physics::filling_ball ( { 1.0f, 1.0f, 1.0f }, 8, surface );
	physics::shards_build ( surface, how, first, why );
	physics::shards_build ( surface, how, second, why );
	report.expect ( first.pieces [ 5 ].solids [ 0 ].centroid == second.pieces [ 5 ].solids [ 0 ].centroid, "one seed breaks one way" );
	how.seed = 2;
	physics::shards_build ( surface, how, second, why );
	report.expect ( !( first.pieces [ 5 ].solids [ 0 ].centroid == second.pieces [ 5 ].solids [ 0 ].centroid ), "another breaks another way" );

}

void tests::shards_say_why_they_cannot ( check& report ) {

	physics::fill_surface surface;
	physics::shard_set made;
	stock::text why;

	report.expect ( !physics::shards_build ( surface, { }, made, why ) && !why.empty ( ), "nothing cannot break" );

}

void tests::shards_tests ( suite& into ) {

	into.add ( "shards_fill_a_box_exactly", shards_fill_a_box_exactly );
	into.add ( "shards_keep_the_hole_of_a_pipe", shards_keep_the_hole_of_a_pipe );
	into.add ( "shards_crowd_where_it_is_hit", shards_crowd_where_it_is_hit );
	into.add ( "shards_cut_alike_from_the_same_seed", shards_cut_alike_from_the_same_seed );
	into.add ( "shards_say_why_they_cannot", shards_say_why_they_cannot );

}
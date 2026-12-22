#include "tests/thinning_tests/thinning_tests.h"
#include "models/fitting/fitting.h"
#include "models/joining/joining.h"
#include "models/thinning/thinning.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::thinning_ball ( models::model& out ) {

	const int32_t round = THINNING_TESTS_RINGS * 2;
	models::model_part part;

	for ( int32_t y = 0; y <= THINNING_TESTS_RINGS; y++ )
		for ( int32_t x = 0; x <= round; x++ ) {

			models::model_vertex one;
			float up = 0.0f;
			float out_by = 0.0f;
			float across = 0.0f;
			float along = 0.0f;

			stock::sin_cos ( stock::radians ( 180.0f * static_cast < float > ( y ) / THINNING_TESTS_RINGS ), out_by, up );
			stock::sin_cos ( stock::radians ( 360.0f * static_cast < float > ( x % round ) / static_cast < float > ( round ) ), across, along );

			if ( y == 0 || y == THINNING_TESTS_RINGS )
				out_by = 0.0f;

			models::fitting_write ( one.position, { along * out_by, up, across * out_by } );
			models::fitting_write ( one.normal, { along * out_by, up, across * out_by } );
			one.uv [ 0 ] = static_cast < float > ( x ) / static_cast < float > ( round );
			one.uv [ 1 ] = static_cast < float > ( y ) / THINNING_TESTS_RINGS;
			out.vertices.push ( one );

		}

	for ( int32_t y = 0; y < THINNING_TESTS_RINGS; y++ )
		for ( int32_t x = 0; x < round; x++ ) {

			uint32_t a = static_cast < uint32_t > ( y * ( round + 1 ) + x );
			uint32_t b = a + static_cast < uint32_t > ( round ) + 1;
			const uint32_t two [ 6 ] = { a, a + 1, b + 1, a, b + 1, b };

			if ( y > 0 )
				out.indices.add ( two, 3 );

			if ( y < THINNING_TESTS_RINGS - 1 )
				out.indices.add ( two + 3, 3 );

		}

	part.index_count = out.indices.count ( );
	out.parts.push ( part );

}

void tests::thinning_sheet ( models::model& out, int32_t side, bool split ) {

	models::model_part part;

	for ( int32_t y = 0; y <= side; y++ )
		for ( int32_t x = 0; x <= side; x++ ) {

			models::model_vertex one;

			models::fitting_write ( one.position, { static_cast < float > ( x ), 0.0f, static_cast < float > ( y ) } );
			one.uv [ 0 ] = static_cast < float > ( x ) / static_cast < float > ( side );
			one.uv [ 1 ] = static_cast < float > ( y ) / static_cast < float > ( side );
			out.vertices.push ( one );

		}

	for ( int32_t half = 0; half < 2; half++ ) {

		part.first_index = out.indices.count ( );

		for ( int32_t y = 0; y < side; y++ )
			for ( int32_t x = 0; x < side; x++ ) {

				uint32_t a = static_cast < uint32_t > ( y * ( side + 1 ) + x );
				uint32_t b = a + static_cast < uint32_t > ( side ) + 1;
				const uint32_t two [ 6 ] = { a, b, b + 1, a, b + 1, a + 1 };

				if ( ( x * 2 < side ? 0 : 1 ) == half )
					out.indices.add ( two, 6 );

			}

		part.index_count = out.indices.count ( ) - part.first_index;

		if ( split )
			out.parts.push ( part );

		part.rough = 0.9f;

	}

	if ( split )
		return;

	part.first_index = 0;
	part.index_count = out.indices.count ( );
	out.parts.push ( part );

}

bool tests::thinning_whole ( const models::model& made ) {

	stock::text why;
	int32_t next = 0;

	for ( const models::model_part& part : made.parts ) {

		if ( part.first_index != next || part.index_count % 3 != 0 )
			return false;

		next += part.index_count;

	}

	return next == made.indices.count ( ) && models::model_valid ( made, why );

}

void tests::thinning_keeps_a_ball_round ( check& report ) {

	const float shares [ 3 ] = { 0.5f, 0.1f, 0.02f };
	const float most [ 3 ] = { 0.01f, 0.03f, 0.12f };
	const float over [ 3 ] = { 0.005f, 0.02f, 0.08f };
	models::model ball;

	thinning_ball ( ball );

	int32_t all = ball.indices.count ( ) / 3;

	for ( int32_t i = 0; i < 3; i++ ) {

		models::model made = ball;
		models::model again = ball;
		float worst = 0.0f;
		float above = 0.0f;
		bool outward = true;

		models::thinning_apply ( made, shares [ i ] );
		models::thinning_apply ( again, shares [ i ] );

		int32_t left = made.indices.count ( ) / 3;

		for ( int32_t t = 0; t < left; t++ ) {

			stock::vector3 at [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				at [ k ] = models::fitting_read ( made.vertices [ static_cast < int32_t > ( made.indices [ t * 3 + k ] ) ].position );

			stock::vector3 facing = stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] );
			stock::vector3 middle = ( at [ 0 ] + at [ 1 ] + at [ 2 ] ) / 3.0f;

			worst = stock::max ( worst, 1.0f - stock::length ( middle ) );

			for ( const stock::vector3& corner : at )
				above = stock::max ( above, stock::length ( corner ) - 1.0f );

			outward = outward && stock::dot ( facing, middle ) > 0.0f;

		}

		stock::writer said;

		said.number ( left ).add ( " of " ).number ( all ).add ( " triangles stay, at most " ).real ( worst ).add ( " under the ball and " ).real ( above ).add ( " over it" );
		report.expect ( thinning_whole ( made ) && left <= static_cast < int32_t > ( static_cast < float > ( all ) * shares [ i ] + 1.0f ) && left > static_cast < int32_t > ( static_cast < float > ( all ) * shares [ i ] * 0.8f ), "the share asked for stays" );
		report.expect ( worst < most [ i ] && above < over [ i ], said.get ( ) );
		report.expect ( outward, "and every one still faces out" );
		report.expect ( again.indices.count ( ) == made.indices.count ( ) && stock::bytes_equal ( again.indices.data ( ), made.indices.data ( ), static_cast < int64_t > ( made.indices.count ( ) ) * 4 ), "the same each time" );

	}

}

void tests::thinning_keeps_edges_and_parts ( check& report ) {

	models::model flat;
	models::model split;
	float area = 0.0f;

	thinning_sheet ( flat, 16, false );
	thinning_sheet ( split, 16, true );
	models::thinning_apply ( flat, 0.02f );

	for ( int32_t t = 0; t + 2 < flat.indices.count ( ); t += 3 ) {

		stock::vector3 at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			at [ k ] = models::fitting_read ( flat.vertices [ static_cast < int32_t > ( flat.indices [ t + k ] ) ].position );

		area += stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] ).y * 0.5f;

	}

	stock::writer said;

	said.add ( "a flat sheet of 512 triangles is " ).number ( flat.indices.count ( ) / 3 ).add ( " and covers " ).real ( area ).add ( " of 256" );
	report.expect ( thinning_whole ( flat ) && flat.indices.count ( ) / 3 <= 16 && stock::abs ( area - 256.0f ) < 0.01f, said.get ( ) );

	models::thinning_apply ( split, 0.02f );

	int32_t between [ 2 ] = { };

	for ( int32_t p = 0; p < 2; p++ ) {

		stock::list < bool > seen;

		seen.fill ( 17, false );

		for ( int32_t i = split.parts [ p ].first_index; i < split.parts [ p ].first_index + split.parts [ p ].index_count; i++ ) {

			const models::model_vertex& one = split.vertices [ static_cast < int32_t > ( split.indices [ i ] ) ];

			if ( one.position [ 0 ] == 8.0f )
				seen [ static_cast < int32_t > ( one.position [ 2 ] ) ] = true;

		}

		for ( bool one : seen )
			between [ p ] += one ? 1 : 0;

	}

	report.expect ( thinning_whole ( split ) && split.parts.count ( ) == 2 && split.indices.count ( ) < 512 * 3 && split.parts [ 0 ].index_count > 0 && split.parts [ 1 ].index_count > 0, "two meshes that meet both stay" );
	report.expect ( between [ 0 ] == 17 && between [ 1 ] == 17, "and keep every corner on the line between them, so no gap opens" );

}

void tests::thinning_keeps_what_moves ( check& report ) {

	models::model made;
	models::model bent;
	models::model_morph morph;
	int32_t middles = 0;

	thinning_sheet ( made, 16, false );
	bent = made;
	morph.count = made.vertices.count ( );
	morph.positions.fill ( morph.count * 3, 0.0f );

	for ( int32_t y = 6; y <= 10; y++ )
		for ( int32_t x = 6; x <= 10; x++ )
			morph.positions [ ( y * 17 + x ) * 3 + 1 ] = 1.0f;

	made.morphs.push ( morph );
	models::thinning_apply ( made, 0.02f );

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ )
		middles += made.morphs [ 0 ].positions [ v * 3 + 1 ] == 1.0f ? 1 : 0;

	report.expect ( thinning_whole ( made ) && made.vertices.count ( ) < 17 * 17 && made.morphs [ 0 ].count == made.vertices.count ( ), "a blend shape follows the corners that stay" );
	report.same ( middles, 25, "and all it moves stay" );

	for ( int32_t v = 0; v < bent.vertices.count ( ); v++ ) {

		models::model_bind bind;

		bind.skin = 0;
		bind.joints [ 0 ] = v % 17 <= 8 ? 0 : 1;
		bind.weights [ 0 ] = 1.0f;

		for ( int32_t i = 0; i < 3; i++ )
			bind.position [ i ] = bent.vertices [ v ].position [ i ];

		bent.binds.push ( bind );

	}

	models::thinning_apply ( bent, 0.1f );

	int32_t crossing = 0;

	for ( int32_t t = 0; t + 2 < bent.indices.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t a = static_cast < int32_t > ( bent.indices [ t + k ] );
			int32_t b = static_cast < int32_t > ( bent.indices [ t + ( k + 1 ) % 3 ] );
			bool wide = stock::abs ( bent.vertices [ a ].position [ 0 ] - bent.vertices [ b ].position [ 0 ] ) > 4.0f;

			crossing += wide && bent.binds [ a ].joints [ 0 ] != bent.binds [ b ].joints [ 0 ] ? 1 : 0;

		}

	report.expect ( thinning_whole ( bent ) && bent.binds.count ( ) == bent.vertices.count ( ) && crossing == 0, "a skin keeps its corners where two joints meet" );

}

void tests::thinning_survives_strange_meshes ( check& report ) {

	stock::random_state luck = stock::random_seeded ( 77, 2 );
	bool fine = true;

	for ( int32_t turn = 0; turn < THINNING_TESTS_DAMAGE && fine; turn++ ) {

		models::model made;
		models::model_part part;
		int32_t corners = stock::random_range ( luck, 3, 60 );
		int32_t spread = stock::random_range ( luck, 1, 5 );

		for ( int32_t v = 0; v < corners; v++ ) {

			models::model_vertex one;

			for ( float& value : one.position )
				value = static_cast < float > ( stock::random_range ( luck, 0, spread ) ) * ( turn % 7 == 0 ? 1.0e30f : turn % 7 == 1 ? 1.0e-30f : 1.0f );

			made.vertices.push ( one );

		}

		for ( int32_t i = stock::random_range ( luck, 1, 120 ) * 3; i > 0; i-- )
			made.indices.push ( static_cast < uint32_t > ( stock::random_range ( luck, 0, corners - 1 ) ) );

		part.index_count = made.indices.count ( ) / 6 * 3;
		made.parts.push ( part );
		part.first_index = part.index_count;
		part.index_count = made.indices.count ( ) - part.first_index;
		made.parts.push ( part );
		models::thinning_apply ( made, 0.1f );

		for ( uint32_t index : made.indices )
			fine = fine && index < static_cast < uint32_t > ( made.vertices.count ( ) );

		fine = fine && made.parts [ 1 ].first_index + made.parts [ 1 ].index_count == made.indices.count ( );

	}

	report.expect ( fine, "corners shared by many sides, sides on top of each other and sides without size do no harm" );

}

void tests::joining_makes_one_of_what_looks_the_same ( check& report ) {

	models::model made;
	models::model_part part;
	models::model_clip clip;
	models::model_channel channel;

	for ( int32_t i = 0; i < 6; i++ ) {

		models::model_node node;

		node.parent = i == 4 ? 3 : -1;
		made.nodes.push ( node );

	}

	for ( int32_t i = 0; i < 6; i++ ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			made.vertices.push ( models::model_vertex ( ) );
			made.indices.push ( static_cast < uint32_t > ( i * 3 + k ) );

		}

		part.first_index = i * 3;
		part.index_count = 3;
		part.node = i;
		part.rough = i == 2 ? 0.9f : 0.5f;
		made.parts.push ( part );

	}

	channel.node = 3;
	clip.channels.push ( channel );
	made.clips.push ( clip );

	int32_t gone = models::joining_apply ( made );

	report.expect ( gone == 2 && thinning_whole ( made ) && made.parts.count ( ) == 4, "meshes that look the same become one" );
	report.expect ( made.parts [ 0 ].index_count == 9 && made.indices [ 3 ] == 3 && made.indices [ 6 ] == 15, "with their triangles in the order they came" );
	report.expect ( made.parts [ 1 ].node == 2 && made.parts [ 2 ].node == 3 && made.parts [ 3 ].node == 4, "but not one that looks different, one that an animation moves, or one below it" );
	report.expect ( models::joining_apply ( made ) == 0, "and a second time changes nothing" );

}

void tests::thinning_tests ( suite& into ) {

	into.add ( "thinning_keeps_a_ball_round", thinning_keeps_a_ball_round );
	into.add ( "thinning_keeps_edges_and_parts", thinning_keeps_edges_and_parts );
	into.add ( "thinning_keeps_what_moves", thinning_keeps_what_moves );
	into.add ( "thinning_survives_strange_meshes", thinning_survives_strange_meshes );
	into.add ( "joining_makes_one_of_what_looks_the_same", joining_makes_one_of_what_looks_the_same );

}
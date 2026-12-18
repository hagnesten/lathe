#include "models/model/model.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/writer/writer.h"

void models::model_bounds ( model& made ) {

	for ( int32_t a = 0; a < 3; a++ ) {

		made.low [ a ] = made.vertices.empty ( ) ? 0.0f : made.vertices [ 0 ].position [ a ];
		made.high [ a ] = made.low [ a ];

	}

	for ( const model_vertex& one : made.vertices ) {

		for ( int32_t a = 0; a < 3; a++ ) {

			made.low [ a ] = stock::min ( made.low [ a ], one.position [ a ] );
			made.high [ a ] = stock::max ( made.high [ a ], one.position [ a ] );

		}

	}

}

void models::model_normals ( model& made, int32_t first_vertex, int32_t first_index ) {

	for ( int32_t v = first_vertex; v < made.vertices.count ( ); v++ )
		for ( int32_t a = 0; a < 3; a++ )
			made.vertices [ v ].normal [ a ] = 0.0f;

	for ( int32_t i = first_index; i + 2 < made.indices.count ( ); i += 3 ) {

		uint32_t corner [ 3 ] = { made.indices [ i ], made.indices [ i + 1 ], made.indices [ i + 2 ] };

		if ( corner [ 0 ] >= static_cast < uint32_t > ( made.vertices.count ( ) ) || corner [ 1 ] >= static_cast < uint32_t > ( made.vertices.count ( ) ) || corner [ 2 ] >= static_cast < uint32_t > ( made.vertices.count ( ) ) )
			continue;

		const float* a = made.vertices [ static_cast < int32_t > ( corner [ 0 ] ) ].position;
		const float* b = made.vertices [ static_cast < int32_t > ( corner [ 1 ] ) ].position;
		const float* c = made.vertices [ static_cast < int32_t > ( corner [ 2 ] ) ].position;
		stock::vector3 side_one = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		stock::vector3 side_two = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		stock::vector3 facing = stock::cross ( side_one, side_two );

		for ( int32_t k = 0; k < 3; k++ ) {

			model_vertex& one = made.vertices [ static_cast < int32_t > ( corner [ k ] ) ];

			one.normal [ 0 ] += facing.x;
			one.normal [ 1 ] += facing.y;
			one.normal [ 2 ] += facing.z;

		}

	}

	for ( int32_t v = first_vertex; v < made.vertices.count ( ); v++ ) {

		model_vertex& one = made.vertices [ v ];
		float length = stock::sqrt ( one.normal [ 0 ] * one.normal [ 0 ] + one.normal [ 1 ] * one.normal [ 1 ] + one.normal [ 2 ] * one.normal [ 2 ] );

		if ( length < MODEL_FLAT_NORMAL ) {

			one.normal [ 0 ] = 0.0f;
			one.normal [ 1 ] = 1.0f;
			one.normal [ 2 ] = 0.0f;

			continue;

		}

		for ( int32_t a = 0; a < 3; a++ )
			one.normal [ a ] /= length;

	}

}

void models::model_place ( model& made, int32_t first_vertex, const stock::matrix4& world ) {

	stock::matrix3 turning;

	if ( !stock::normal_matrix ( world, turning ) )
		turning = stock::upper ( world );

	for ( int32_t v = first_vertex; v < made.vertices.count ( ); v++ ) {

		model_vertex& one = made.vertices [ v ];
		stock::vector3 placed = stock::transform_point ( world, { one.position [ 0 ], one.position [ 1 ], one.position [ 2 ] } );
		stock::vector3 facing = stock::normalize ( turning * stock::vector3 { one.normal [ 0 ], one.normal [ 1 ], one.normal [ 2 ] } );

		one.position [ 0 ] = placed.x;
		one.position [ 1 ] = placed.y;
		one.position [ 2 ] = placed.z;
		one.normal [ 0 ] = facing.x;
		one.normal [ 1 ] = facing.y;
		one.normal [ 2 ] = facing.z;

	}

}

bool models::model_valid ( const model& made, stock::text& why ) {

	if ( made.vertices.empty ( ) || made.indices.empty ( ) || made.indices.count ( ) % 3 != 0 ) {

		why = stock::text ( "the model has no whole triangles" );

		return false;

	}

	for ( uint32_t index : made.indices ) {

		if ( index >= static_cast < uint32_t > ( made.vertices.count ( ) ) ) {

			why = stock::text ( stock::writer ( ).add ( "an index names vertex " ).natural ( index ).add ( " of " ).number ( made.vertices.count ( ) ).get ( ) );

			return false;

		}

	}

	for ( const model_part& one : made.parts ) {

		if ( one.first_index < 0 || one.index_count < 0 || one.first_index + one.index_count > made.indices.count ( ) ) {

			why = stock::text ( "a part reaches past the indices" );

			return false;

		}

	}

	return true;

}
#include "graphics/baked/fitting/fitting.h"
#include "stock/math/half/half.h"
#include "stock/memory/bytes/bytes.h"

bool graphics::fitting_file ( const baked_shape& from, models::model& made ) {

	int32_t wanted = 0;

	for ( const models::model_part& part : made.parts )
		wanted += part.index_count;

	if ( from.vertices != made.vertices.count ( ) || from.indices.count ( ) != wanted || !made.binds.empty ( ) || !made.morphs.empty ( ) )
		return false;

	int32_t at = 0;

	for ( const models::model_part& part : made.parts ) {

		for ( int32_t i = 0; i < part.index_count; i++, at++ ) {

			int32_t point = static_cast < int32_t > ( from.indices [ at ] );
			int32_t first = point < from.vertices ? point : from.added [ point - from.vertices ];

			if ( static_cast < uint32_t > ( first ) != made.indices [ part.first_index + i ] )
				return false;

		}

	}

	for ( int32_t one : from.added ) {

		models::model_vertex twin = made.vertices [ one ];

		made.vertices.push ( twin );

	}

	made.indices.clear ( );
	made.indices.add ( from.indices.data ( ), from.indices.count ( ) );
	at = 0;

	for ( models::model_part& part : made.parts ) {

		part.first_index = at;
		part.level_count = 0;
		at += part.index_count;

	}

	fitting_pieces ( made );

	return true;

}

bool graphics::fitting_solid ( const baked_shape& from, const solid_set& solids, models::model& made ) {

	const solid_range& range = solids.ranges [ 0 ] [ static_cast < int32_t > ( from.shape ) ];

	if ( !from.file.empty ( ) || from.indices.count ( ) != range.index_count || static_cast < int64_t > ( from.base ) + from.vertices > solids.points.count ( ) )
		return false;

	made = { };

	for ( int32_t i = 0; i < from.vertices; i++ ) {

		models::model_vertex point;

		const solid_point& own = solids.points [ from.base + i ];

		stock::bytes_copy ( point.position, own.position, sizeof ( point.position ) );
		stock::bytes_copy ( point.normal, own.normal, sizeof ( point.normal ) );
		stock::bytes_copy ( point.uv, own.uv, sizeof ( point.uv ) );
		stock::bytes_copy ( point.tangent, own.tangent, sizeof ( point.tangent ) );

		for ( int32_t c = 0; c < 4; c++ )
			point.tint [ c ] = models::model_tint ( stock::half_to_float ( own.tint [ c ] ) );

		made.vertices.push ( point );

	}

	for ( int32_t i = 0; i < range.index_count; i++ )
		made.indices.push ( solids.indices [ range.first_index + i ] - static_cast < uint32_t > ( from.base ) );

	models::model_part whole;

	whole.index_count = range.index_count;
	whole.metal = 1.0f;
	whole.rough = 1.0f;
	made.parts.push ( stock::move ( whole ) );
	models::model_bounds ( made );

	return fitting_file ( from, made );

}

void graphics::fitting_pieces ( models::model& made ) {

	stock::list < int32_t > over;

	for ( int32_t i = 0; i < made.vertices.count ( ); i++ )
		over.push ( i );

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		int32_t root = fitting_root ( over, static_cast < int32_t > ( made.indices [ i ] ) );

		for ( int32_t k = 1; k < 3; k++ )
			over [ fitting_root ( over, static_cast < int32_t > ( made.indices [ i + k ] ) ) ] = root;

	}

	made.pieces.clear ( );

	for ( int32_t i = 0; i < over.count ( ); i++ )
		made.pieces.push ( fitting_root ( over, i ) );

}

int32_t graphics::fitting_root ( stock::list < int32_t >& over, int32_t at ) {

	while ( over [ at ] != at ) {

		over [ at ] = over [ over [ at ] ];
		at = over [ at ];

	}

	return at;

}
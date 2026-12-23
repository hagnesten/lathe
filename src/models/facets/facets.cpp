#include "models/facets/facets.h"

bool models::facets_whole ( const model_part& part ) {

	int64_t held = 0;

	for ( int32_t one : part.faces ) {

		if ( one <= 0 )
			return false;

		held += one;

	}

	return held > 0 && held * 3 == part.index_count;

}

void models::facets_settle ( model_part& part ) {

	bool larger = false;

	for ( int32_t one : part.faces )
		larger = larger || one > 1;

	if ( !larger || !facets_whole ( part ) )
		part.faces.clear ( );

}

void models::facets_join ( model_part& into, const model_part& from ) {

	const model_part* both [ 2 ] = { &into, &from };
	stock::list < int32_t > faces;

	for ( const model_part* one : both ) {

		if ( facets_whole ( *one ) )
			faces.add ( one->faces.data ( ), one->faces.count ( ) );
		else
			for ( int32_t i = 0; i < one->index_count / 3; i++ )
				faces.push ( 1 );

	}

	into.faces = stock::move ( faces );

}

bool models::facets_outline ( const uint32_t* corners, int32_t triangles, stock::list < uint32_t >& out ) {

	stock::list < uint32_t > edges;
	int32_t count = triangles * 3;

	out.clear ( );

	if ( triangles <= 0 || triangles > FACETS_TRIANGLES_MOST )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t from = corners [ i ];
		uint32_t to = corners [ i % 3 == 2 ? i - 2 : i + 1 ];
		bool inside = false;

		for ( int32_t k = 0; k < count && !inside; k++ )
			inside = corners [ k ] == to && corners [ k % 3 == 2 ? k - 2 : k + 1 ] == from;

		if ( inside )
			continue;

		if ( from == to || facets_after ( edges, from ) >= 0 )
			return false;

		edges.push ( from );
		edges.push ( to );

	}

	if ( edges.count ( ) != ( triangles + 2 ) * 2 )
		return false;

	uint32_t at = edges [ 0 ];

	for ( int32_t i = 0; i < triangles + 2; i++ ) {

		int32_t next = facets_after ( edges, at );

		if ( next < 0 || ( i > 0 && at == edges [ 0 ] ) ) {

			out.clear ( );

			return false;

		}

		out.push ( at );
		at = edges [ next ];

	}

	if ( at == edges [ 0 ] )
		return true;

	out.clear ( );

	return false;

}

int32_t models::facets_after ( const stock::list < uint32_t >& edges, uint32_t from ) {

	for ( int32_t i = 0; i < edges.count ( ); i += 2 )
		if ( edges [ i ] == from )
			return i + 1;

	return -1;

}
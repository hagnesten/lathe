#include "models/polygons/polygons.h"
#include "stock/math/scalar/scalar.h"

void models::polygon_facing ( const float* points, int32_t count, float* out ) {

	out [ 0 ] = 0.0f;
	out [ 1 ] = 0.0f;
	out [ 2 ] = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		const float* here = points + i * 3;
		const float* next = points + ( i + 1 ) % count * 3;

		out [ 0 ] += ( here [ 1 ] - next [ 1 ] ) * ( here [ 2 ] + next [ 2 ] );
		out [ 1 ] += ( here [ 2 ] - next [ 2 ] ) * ( here [ 0 ] + next [ 0 ] );
		out [ 2 ] += ( here [ 0 ] - next [ 0 ] ) * ( here [ 1 ] + next [ 1 ] );

	}

}

float models::polygon_turning ( const float* a, const float* b, const float* c ) {

	return ( b [ 0 ] - a [ 0 ] ) * ( c [ 1 ] - a [ 1 ] ) - ( b [ 1 ] - a [ 1 ] ) * ( c [ 0 ] - a [ 0 ] );

}

bool models::polygon_ear_blocked ( const polygon_cut& cut, int32_t a, int32_t b, int32_t c ) {

	const float* first = cut.flat.data ( ) + a * 2;
	const float* second = cut.flat.data ( ) + b * 2;
	const float* third = cut.flat.data ( ) + c * 2;

	for ( int32_t i : cut.ring ) {

		if ( i == a || i == b || i == c )
			continue;

		const float* p = cut.flat.data ( ) + i * 2;
		bool shared = ( p [ 0 ] == first [ 0 ] && p [ 1 ] == first [ 1 ] ) || ( p [ 0 ] == second [ 0 ] && p [ 1 ] == second [ 1 ] ) || ( p [ 0 ] == third [ 0 ] && p [ 1 ] == third [ 1 ] );

		if ( !shared && polygon_turning ( first, second, p ) >= 0.0f && polygon_turning ( second, third, p ) >= 0.0f && polygon_turning ( third, first, p ) >= 0.0f )
			return true;

	}

	return false;

}

void models::polygon_fan ( polygon_cut& cut, int32_t count ) {

	for ( int32_t i = 1; i + 1 < count; i++ ) {

		cut.triangles.push ( cut.ring.empty ( ) ? 0 : cut.ring [ 0 ] );
		cut.triangles.push ( cut.ring.empty ( ) ? i : cut.ring [ i ] );
		cut.triangles.push ( cut.ring.empty ( ) ? i + 1 : cut.ring [ i + 1 ] );

	}

}

void models::polygon_triangulate ( const float* points, int32_t count, polygon_cut& out ) {

	float facing [ 3 ] = { 0.0f, 0.0f, 0.0f };
	int32_t drop = 2;
	int32_t at = 1;

	out.triangles.clear ( );
	out.flat.clear ( );
	out.ring.clear ( );

	if ( count <= 3 || count > POLYGON_EARS_MOST )
		return polygon_fan ( out, count );

	polygon_facing ( points, count, facing );

	if ( stock::abs ( facing [ 0 ] ) >= stock::abs ( facing [ 1 ] ) && stock::abs ( facing [ 0 ] ) >= stock::abs ( facing [ 2 ] ) )
		drop = 0;
	else if ( stock::abs ( facing [ 1 ] ) >= stock::abs ( facing [ 2 ] ) )
		drop = 1;

	int32_t u = facing [ drop ] < 0.0f ? ( drop + 2 ) % 3 : ( drop + 1 ) % 3;
	int32_t v = facing [ drop ] < 0.0f ? ( drop + 1 ) % 3 : ( drop + 2 ) % 3;

	for ( int32_t i = 0; i < count; i++ ) {

		out.flat.push ( points [ i * 3 + u ] );
		out.flat.push ( points [ i * 3 + v ] );
		out.ring.push ( i );

	}

	while ( out.ring.count ( ) > 3 ) {

		int32_t size = out.ring.count ( );
		int32_t clipped = -1;

		for ( int32_t tries = 0; tries < size && clipped < 0; tries++ ) {

			int32_t i = ( at + tries ) % size;
			int32_t a = out.ring [ ( i + size - 1 ) % size ];
			int32_t b = out.ring [ i ];
			int32_t c = out.ring [ ( i + 1 ) % size ];

			if ( polygon_turning ( out.flat.data ( ) + a * 2, out.flat.data ( ) + b * 2, out.flat.data ( ) + c * 2 ) > 0.0f && !polygon_ear_blocked ( out, a, b, c ) )
				clipped = i;

		}

		if ( clipped < 0 )
			break;

		out.triangles.push ( out.ring [ ( clipped + size - 1 ) % size ] );
		out.triangles.push ( out.ring [ clipped ] );
		out.triangles.push ( out.ring [ ( clipped + 1 ) % size ] );
		out.ring.remove ( clipped );
		at = clipped % out.ring.count ( );

	}

	polygon_fan ( out, out.ring.count ( ) );

}
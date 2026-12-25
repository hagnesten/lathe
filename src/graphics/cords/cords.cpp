#include "graphics/cords/cords.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaped/shaped.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

uint64_t graphics::cords_version ( const cord_mesh& from ) {

	const float look [ 11 ] = { from.down.x, from.down.y, from.down.z, from.radius, from.sag, from.repeat, from.metal, from.rough, static_cast < float > ( from.sides ), from.closed ? 1.0f : 0.0f, from.smooth ? 1.0f : 0.0f };

	return stock::hash_bytes ( from.points.data ( ), from.points.count ( ) * 12, stock::hash_bytes ( look, sizeof ( look ), static_cast < uint64_t > ( from.points.count ( ) ) ) );

}

bool graphics::cords_path ( const cord_mesh& from, stock::list < stock::vector3 >& out ) {

	const stock::list < stock::vector3 >& points = from.points;
	int32_t count = points.count ( );
	bool closed = from.closed && count > 2;
	bool smooth = from.smooth && count > 2;
	int32_t spans = closed ? count : count - 1;

	out.clear ( );

	if ( spans < 1 )
		return false;

	int32_t pieces = smooth || from.sag != 0.0f ? stock::clamp ( CORDS_RINGS_MOST / spans, 1, CORDS_PIECES ) : 1;

	for ( int32_t i = 0; i < spans; i++ ) {

		stock::vector3 start = points [ i ];
		stock::vector3 end = points [ ( i + 1 ) % count ];
		stock::vector3 before = closed || i > 0 ? points [ ( i + count - 1 ) % count ] : start * 2.0f - end;
		stock::vector3 after = closed || i + 2 < count ? points [ ( i + 2 ) % count ] : end * 2.0f - start;

		for ( int32_t k = 0; k <= pieces; k++ ) {

			float t = static_cast < float > ( k ) / static_cast < float > ( pieces );
			stock::vector3 at = start + ( end - start ) * t;

			if ( k == pieces )
				at = end;
			else if ( smooth )
				at = ( start * 2.0f + ( end - before ) * t + ( before * 2.0f - start * 5.0f + end * 4.0f - after ) * ( t * t ) + ( start * 3.0f - before - end * 3.0f + after ) * ( t * t * t ) ) * 0.5f;

			at = at + from.down * ( from.sag * 4.0f * t * ( 1.0f - t ) );

			if ( out.empty ( ) || stock::length ( at - out.back ( ) ) > CORDS_NEAR )
				out.push ( at );

		}

	}

	if ( closed && out.count ( ) > 1 && stock::length ( out.back ( ) - out [ 0 ] ) <= CORDS_NEAR )
		out.pop ( );

	return out.count ( ) > 1;

}

void graphics::cords_ring ( const cord_mesh& from, const cord_end& end, int32_t sides, cord_model& out ) {

	float bend = end.joined ? stock::dot ( end.along, end.other ) : 1.0f;
	bool soft = end.joined && bend > CORDS_SOFT_BEND;
	stock::vector3 up = stock::cross ( end.along, end.side );
	stock::vector3 plane = end.joined ? stock::normalize ( end.along + end.other ) : end.along;
	stock::quaternion turned = soft ? stock::rotation_between ( end.along, end.other ) : stock::quaternion ( );
	float lean = stock::dot ( end.along, plane );

	for ( int32_t k = 0; k <= sides; k++ ) {

		float sine = 0.0f;
		float cosine = 1.0f;

		stock::sin_cos ( end.turn + stock::pi_float * 2.0f * static_cast < float > ( k % sides ) / static_cast < float > ( sides ), sine, cosine );

		stock::vector3 away = end.side * cosine + up * sine;

		out.points.push ( end.at + away * from.radius - end.along * ( stock::dot ( away, plane ) * from.radius / lean ) );
		out.normals.push ( soft ? stock::normalize ( away + stock::rotate ( turned, away ) ) : away );
		out.across.push ( { end.reach, static_cast < float > ( k ) / static_cast < float > ( sides ) } );

	}

}

void graphics::cords_cap ( const cord_mesh& from, const cord_end& end, int32_t sides, bool first, cord_model& out ) {

	uint32_t middle = static_cast < uint32_t > ( out.points.count ( ) );
	stock::vector3 up = stock::cross ( end.along, end.side );
	stock::vector3 faces = first ? end.along * -1.0f : end.along;

	out.points.push ( end.at );
	out.normals.push ( faces );
	out.across.push ( { 0.5f, 0.5f } );

	for ( int32_t k = 0; k < sides; k++ ) {

		float sine = 0.0f;
		float cosine = 1.0f;
		uint32_t here = middle + 1 + static_cast < uint32_t > ( k );
		uint32_t next = middle + 1 + static_cast < uint32_t > ( ( k + 1 ) % sides );

		stock::sin_cos ( end.turn + stock::pi_float * 2.0f * static_cast < float > ( k ) / static_cast < float > ( sides ), sine, cosine );
		out.points.push ( end.at + ( end.side * cosine + up * sine ) * from.radius );
		out.normals.push ( faces );
		out.across.push ( { 0.5f + cosine * 0.5f, 0.5f + sine * 0.5f } );
		out.corners.push ( middle );
		out.corners.push ( first ? next : here );
		out.corners.push ( first ? here : next );

	}

}

bool graphics::cords_model ( const cord_mesh& from, cord_model& out ) {

	stock::list < stock::vector3 > path;
	stock::list < stock::vector3 > ways;
	stock::list < stock::vector3 > side;

	if ( from.radius <= 0.0f || !cords_path ( from, path ) )
		return false;

	int32_t count = path.count ( );
	bool closed = from.closed && from.points.count ( ) > 2 && count > 2;
	int32_t spans = closed ? count : count - 1;
	int32_t sides = stock::clamp ( from.sides, CORDS_SIDES_LEAST, CORDS_SIDES_MOST );
	float repeat = from.repeat > 0.0f ? from.repeat : stock::pi_float * 2.0f * from.radius;
	float twist = 0.0f;
	float reach = 0.0f;

	for ( int32_t i = 0; i < spans; i++ )
		ways.push ( stock::normalize ( path [ ( i + 1 ) % count ] - path [ i ] ) );

	side.push ( stock::normalize ( stock::cross ( ways [ 0 ], stock::abs ( ways [ 0 ].y ) < 0.9f ? stock::vector3 { 0.0f, 1.0f, 0.0f } : stock::vector3 { 1.0f, 0.0f, 0.0f } ) ) );

	for ( int32_t i = 1; i < spans; i++ ) {

		stock::vector3 carried = stock::rotate ( stock::rotation_between ( ways [ i - 1 ], ways [ i ] ), side [ i - 1 ] );

		side.push ( stock::normalize ( carried - ways [ i ] * stock::dot ( carried, ways [ i ] ) ) );

	}

	if ( closed ) {

		stock::vector3 round = stock::rotate ( stock::rotation_between ( ways [ spans - 1 ], ways [ 0 ] ), side [ spans - 1 ] );

		twist = -stock::atan2 ( stock::dot ( stock::cross ( side [ 0 ], round ), ways [ 0 ] ), stock::dot ( side [ 0 ], round ) );

	}

	for ( int32_t i = 0; i < spans; i++ ) {

		cord_end ends [ 2 ];
		uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );
		uint32_t wide = static_cast < uint32_t > ( sides + 1 );

		for ( int32_t e = 0; e < 2; e++ ) {

			int32_t beside = e == 0 ? i - 1 : i + 1;
			bool met = closed || ( beside >= 0 && beside < spans );

			ends [ e ].at = path [ ( i + e ) % count ];
			ends [ e ].along = ways [ i ];
			ends [ e ].side = side [ i ];
			ends [ e ].other = met ? ways [ ( beside + spans ) % spans ] : ways [ i ];
			ends [ e ].joined = met && stock::dot ( ways [ i ], ends [ e ].other ) > CORDS_HARD_BEND;
			ends [ e ].turn = twist * static_cast < float > ( i + e ) / static_cast < float > ( spans );

		}

		ends [ 0 ].reach = reach / repeat;
		reach += stock::length ( ends [ 1 ].at - ends [ 0 ].at );
		ends [ 1 ].reach = reach / repeat;
		cords_ring ( from, ends [ 0 ], sides, out );
		cords_ring ( from, ends [ 1 ], sides, out );

		for ( uint32_t k = 0; k + 1 < wide; k++ ) {

			const uint32_t quad [ 6 ] = { first + k, first + k + 1, first + wide + k + 1, first + k, first + wide + k + 1, first + wide + k };

			for ( uint32_t corner : quad )
				out.corners.push ( corner );

		}

		for ( int32_t e = 0; e < 2; e++ )
			if ( !ends [ e ].joined )
				cords_cap ( from, ends [ e ], sides, e == 0, out );

	}

	return true;

}

void graphics::cords_take ( mesh_drawer& drawer, const cord_mesh& from ) {

	int32_t at = shaped_slot ( drawer, from.key );
	cord_model built;
	shaped_mesh made;

	if ( at < 0 )
		return;

	made.key = from.key;
	made.version = from.version;

	if ( !drawer.files [ at ].shaped || drawer.files [ at ].version != from.version ) {

		cords_model ( from, built );
		made.points = built.points.empty ( ) ? nullptr : &built.points [ 0 ].x;
		made.normals = built.normals.empty ( ) ? nullptr : &built.normals [ 0 ].x;
		made.across = built.across.empty ( ) ? nullptr : &built.across [ 0 ].x;
		made.corners = built.corners.data ( );
		made.point_count = built.points.count ( );
		made.corner_count = built.corners.count ( );
		made.metal = from.metal;
		made.rough = from.rough;

	}

	shaped_take ( drawer, made );

}
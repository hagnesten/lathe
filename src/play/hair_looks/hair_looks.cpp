#include "play/hair_looks/hair_looks.h"
#include "graphics/meshes/meshes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void play::hair_looks_sheet ( const physics::soft_form& form, const stock::list < stock::vector3 >& points, stock::vector3 from, stock::quaternion turned, bool strands, graphics::mesh_sheet& out ) {

	const physics::soft_hair& hair = form.hair;
	stock::list < stock::vector3 > line;
	stock::vector3 middle;
	int32_t roots = points.count ( ) / hair.points;

	for ( int32_t s = 0; s < roots; s++ )
		middle = middle + ( points [ s * hair.points ] - from ) / static_cast < float > ( roots );

	for ( int32_t i = 0; i < hair.locks.count ( ); i++ ) {

		const physics::soft_lock& lock = hair.locks [ i ];
		stock::vector3 aside = stock::rotate ( turned, lock.aside ) - from;

		line.clear ( );

		for ( int32_t k = 0; k < hair.points; k++ ) {

			stock::vector3 at = aside;

			for ( int32_t s = 0; s < 3; s++ )
				at = at + points [ lock.strands [ s ] * hair.points + k ] * lock.shares [ s ];

			line.push ( at );

		}

		hair_looks_lock ( line, hair.width, ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( hair.locks.count ( ) ), middle, strands, out );

	}

	graphics::sheets_seal ( out, !strands );

}

void play::hair_looks_lock ( const stock::list < stock::vector3 >& line, float width, float across, stock::vector3 middle, bool strands, graphics::mesh_sheet& out ) {

	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) / MESH_POINT_FLOATS );
	int32_t last = line.count ( ) - 1;
	stock::vector3 side = stock::any_perpendicular ( stock::normalize ( line [ 1 ] - line [ 0 ] ) );

	for ( int32_t k = 0; k <= last; k++ ) {

		float down = static_cast < float > ( k ) / static_cast < float > ( last );
		float wide = width * 0.5f * stock::sqrt ( 1.0f - down );
		stock::vector3 along = stock::normalize ( line [ stock::min ( k + 1, last ) ] - line [ stock::max ( k - 1, 0 ) ] );
		stock::vector2 picture = { across, down };

		side = stock::normalize ( side - along * stock::dot ( side, along ) );

		stock::vector3 other = stock::cross ( along, side );
		stock::vector3 out_of = stock::normalize ( line [ k ] - middle );

		for ( int32_t s = 0; s < HAIR_LOOKS_SIDES; s++ ) {

			float turn = 2.0f * stock::pi_float * static_cast < float > ( s ) / HAIR_LOOKS_SIDES;
			stock::vector3 ring = side * stock::cos ( turn ) + other * stock::sin ( turn );
			stock::vector3 at = line [ k ] + ring * wide;
			stock::vector3 normal = strands ? ring : stock::normalize ( out_of + ring * HAIR_LOOKS_ROUND );
			stock::vector3 aside = stock::cross ( ring, along );

			graphics::sheets_point ( out, &at.x, &normal.x, &picture.x );

			if ( strands )
				stock::bytes_copy ( out.points.data ( ) + out.points.count ( ) - SHEET_POINT_FLOATS + 8, &aside, 12 );

		}

	}

	for ( uint32_t k = 0; k < static_cast < uint32_t > ( last ); k++ ) {

		for ( uint32_t s = 0; s < HAIR_LOOKS_SIDES; s++ ) {

			uint32_t a = first + k * HAIR_LOOKS_SIDES + s;
			uint32_t b = first + k * HAIR_LOOKS_SIDES + ( s + 1 ) % HAIR_LOOKS_SIDES;
			const uint32_t corners [ 6 ] = { a, b, b + HAIR_LOOKS_SIDES, a, b + HAIR_LOOKS_SIDES, a + HAIR_LOOKS_SIDES };

			out.corners.add ( corners, 6 );

		}

	}

}

void play::hair_looks_lines ( const physics::soft_form& form, const stock::list < stock::vector3 >& points, stock::vector3 block, stock::list < stock::vector3d >& out ) {

	for ( const physics::soft_link& link : form.links ) {

		out.push ( physics::frames_whole ( points [ link.points [ 0 ] ], block ) );
		out.push ( physics::frames_whole ( points [ link.points [ 1 ] ], block ) );

	}

}
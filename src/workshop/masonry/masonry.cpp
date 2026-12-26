#include "workshop/masonry/masonry.h"
#include "workshop/tracks/tracks.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void workshop::masonry_add ( const mason_shape& from, stock::list < mason_block >& out ) {

	int32_t sides = stock::clamp ( from.sides, MASONRY_SIDES_LEAST, MASONRY_SIDES_MOST );
	int32_t count = from.shape == lathe::BLOCK_STAIRS ? sides : 1;
	stock::vector3 size = stock::abs ( from.size );

	if ( size.x < MASONRY_THIN || size.y < MASONRY_THIN || size.z < MASONRY_THIN )
		return;

	for ( int32_t step = 0; step < count; step++ ) {

		mason_block made;

		auto plane = [ & ] ( stock::vector3 normal, float far ) {

			stock::vector3 spot = normal * ( far / stock::max ( stock::length_squared ( normal ), 1.0e-12f ) );
			stock::vector3 way = stock::normalize ( stock::vector3 { normal.x / size.x, normal.y / size.y, normal.z / size.z } );
			mason_plane& one = made.planes.emplace ( );

			one.normal = stock::rotate ( from.turn, way );
			one.far = stock::dot ( one.normal, from.at + stock::rotate ( from.turn, spot * size ) );

		};

		made.look = from.look;
		made.cut = from.cut;
		plane ( { 0.0f, -1.0f, 0.0f }, 0.5f );

		if ( from.shape == lathe::BLOCK_CYLINDER || from.shape == lathe::BLOCK_CONE ) {

			for ( int32_t i = 0; i < sides; i++ ) {

				float turn = ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( sides ) * stock::pi_float * 2.0f;
				stock::vector3 way = { stock::cos ( turn ), 0.0f, stock::sin ( turn ) };
				float reach = 0.5f * stock::cos ( stock::pi_float / static_cast < float > ( sides ) );

				if ( from.shape == lathe::BLOCK_CONE )
					plane ( { way.x, reach, way.z }, reach * 0.5f );
				else
					plane ( way, reach );

			}

			if ( from.shape == lathe::BLOCK_CYLINDER )
				plane ( { 0.0f, 1.0f, 0.0f }, 0.5f );

		} else {

			float share = static_cast < float > ( step ) / static_cast < float > ( count );

			plane ( { 1.0f, 0.0f, 0.0f }, 0.5f );
			plane ( { 0.0f, 0.0f, 1.0f }, 0.5f );
			plane ( { 0.0f, 0.0f, -1.0f }, 0.5f );

			if ( from.shape == lathe::BLOCK_RAMP ) {

				plane ( { -1.0f, 1.0f, 0.0f }, 0.0f );

			} else {

				plane ( { -1.0f, 0.0f, 0.0f }, 0.5f - share );
				plane ( { 0.0f, 1.0f, 0.0f }, from.shape == lathe::BLOCK_STAIRS ? ( static_cast < float > ( step + 1 ) / static_cast < float > ( count ) ) - 0.5f : 0.5f );

			}

		}

		if ( masonry_close ( made, from.at, stock::length ( size ) * 2.0f ) )
			out.push ( stock::move ( made ) );

	}

}

bool workshop::masonry_close ( mason_block& block, stock::vector3 middle, float reach ) {

	bool first = true;

	for ( int32_t i = 0; i < block.planes.count ( ); i++ ) {

		const mason_plane& plane = block.planes [ i ];
		stock::vector3 spot = middle + plane.normal * ( plane.far - stock::dot ( plane.normal, middle ) );
		stock::vector3 across = stock::any_perpendicular ( plane.normal );
		stock::vector3 up = stock::cross ( plane.normal, across );
		mason_face face;

		face.plane = i;
		face.points.push ( spot - across * reach - up * reach );
		face.points.push ( spot + across * reach - up * reach );
		face.points.push ( spot + across * reach + up * reach );
		face.points.push ( spot - across * reach + up * reach );

		for ( int32_t j = 0; j < block.planes.count ( ) && face.points.count ( ) >= 3; j++ ) {

			stock::list < stock::vector3 > front;
			stock::list < stock::vector3 > behind;

			if ( j == i )
				continue;

			masonry_split ( face.points, block.planes [ j ], front, behind );
			face.points = stock::move ( behind );

		}

		if ( face.points.count ( ) < 3 )
			continue;

		for ( const stock::vector3& point : face.points ) {

			block.low = first ? point : stock::min ( block.low, point );
			block.high = first ? point : stock::max ( block.high, point );
			first = false;

		}

		block.faces.push ( stock::move ( face ) );

	}

	return block.faces.count ( ) >= 4;

}

void workshop::masonry_split ( const stock::list < stock::vector3 >& from, const mason_plane& by, stock::list < stock::vector3 >& front, stock::list < stock::vector3 >& behind ) {

	bool over = false;
	bool under = false;

	front.clear ( );
	behind.clear ( );

	for ( const stock::vector3& point : from ) {

		float gap = stock::dot ( by.normal, point ) - by.far;

		over = over || gap > MASONRY_THIN;
		under = under || gap < -MASONRY_THIN;

	}

	if ( !over || !under ) {

		( over ? front : behind ) = from;

		return;

	}

	for ( int32_t i = 0; i < from.count ( ); i++ ) {

		stock::vector3 a = from [ i ];
		stock::vector3 b = from [ ( i + 1 ) % from.count ( ) ];
		float here = stock::dot ( by.normal, a ) - by.far;
		float there = stock::dot ( by.normal, b ) - by.far;

		if ( here >= -MASONRY_THIN )
			front.push ( a );

		if ( here <= MASONRY_THIN )
			behind.push ( a );

		if ( ( here > MASONRY_THIN && there < -MASONRY_THIN ) || ( here < -MASONRY_THIN && there > MASONRY_THIN ) ) {

			stock::vector3 middle = a + ( b - a ) * ( here / ( here - there ) );

			front.push ( middle );
			behind.push ( middle );

		}

	}

}

bool workshop::masonry_holds ( const mason_block& block, stock::vector3 point ) {

	for ( const mason_plane& plane : block.planes )
		if ( stock::dot ( plane.normal, point ) > plane.far )
			return false;

	return true;

}

bool workshop::masonry_inside ( const stock::list < mason_block >& blocks, const stock::list < int32_t >& near, stock::vector3 point ) {

	bool inside = false;

	for ( int32_t index : near )
		if ( inside == blocks [ index ].cut && masonry_holds ( blocks [ index ], point ) )
			inside = !blocks [ index ].cut;

	return inside;

}

void workshop::masonry_face ( models::model& into, const stock::list < stock::vector3 >& points, stock::vector3 normal ) {

	int32_t first = into.vertices.count ( );
	stock::vector3 side = stock::abs ( normal );

	for ( const stock::vector3& point : points ) {

		float u = side.x > side.y && side.x > side.z ? point.z * ( normal.x > 0.0f ? -1.0f : 1.0f ) : point.x * ( side.z >= side.y && normal.z < 0.0f ? -1.0f : 1.0f );
		float v = side.y >= side.x && side.y > side.z ? point.z : -point.y;

		tracks_vertex ( into, point, normal, u, v );

	}

	for ( int32_t i = 1; i + 1 < points.count ( ); i++ ) {

		if ( stock::length ( stock::cross ( points [ i ] - points [ 0 ], points [ i + 1 ] - points [ 0 ] ) ) < MASONRY_SMALL )
			continue;

		into.indices.push ( static_cast < uint32_t > ( first ) );
		into.indices.push ( static_cast < uint32_t > ( first + i ) );
		into.indices.push ( static_cast < uint32_t > ( first + i + 1 ) );

	}

}

void workshop::masonry_build ( const stock::list < mason_block >& blocks, int32_t looks, stock::list < models::model >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < looks; i++ )
		out.emplace ( );

	for ( int32_t b = 0; b < blocks.count ( ); b++ ) {

		const mason_block& block = blocks [ b ];
		stock::list < int32_t > near;

		for ( int32_t i = 0; i < blocks.count ( ); i++ ) {

			const mason_block& other = blocks [ i ];
			float thin = MASONRY_THIN * 4.0f;

			if ( other.low.x <= block.high.x + thin && other.low.y <= block.high.y + thin && other.low.z <= block.high.z + thin && block.low.x <= other.high.x + thin && block.low.y <= other.high.y + thin && block.low.z <= other.high.z + thin )
				near.push ( i );

		}

		for ( const mason_face& face : block.faces ) {

			stock::vector3 normal = block.planes [ face.plane ].normal;
			float far = block.planes [ face.plane ].far;
			stock::list < stock::list < stock::vector3 > > pieces;

			pieces.push ( face.points );

			for ( int32_t index : near ) {

				if ( index == b )
					continue;

				stock::list < stock::list < stock::vector3 > > next;

				for ( const stock::list < stock::vector3 >& piece : pieces ) {

					stock::list < stock::vector3 > rest = piece;
					stock::list < stock::list < stock::vector3 > > parted;
					bool apart = false;

					for ( const mason_plane& plane : blocks [ index ].planes ) {

						stock::list < stock::vector3 > front;
						stock::list < stock::vector3 > behind;

						masonry_split ( rest, plane, front, behind );

						if ( front.count ( ) >= 3 )
							parted.push ( stock::move ( front ) );

						rest = stock::move ( behind );
						apart = rest.count ( ) < 3;

						if ( apart )
							break;

					}

					if ( apart ) {

						next.push ( piece );

						continue;

					}

					for ( stock::list < stock::vector3 >& each : parted )
						next.push ( stock::move ( each ) );

					next.push ( stock::move ( rest ) );

				}

				pieces = stock::move ( next );

			}

			for ( stock::list < stock::vector3 >& piece : pieces ) {

				stock::vector3 middle;
				bool taken = false;

				for ( const stock::vector3& point : piece )
					middle = middle + point;

				middle = middle * ( 1.0f / static_cast < float > ( piece.count ( ) ) );

				for ( int32_t index : near ) {

					if ( index <= b )
						continue;

					for ( const mason_face& other : blocks [ index ].faces ) {

						const mason_plane& plane = blocks [ index ].planes [ other.plane ];
						float along = stock::dot ( plane.normal, normal );
						bool level = ( along > 0.9999f && stock::abs ( plane.far - far ) < MASONRY_THIN * 2.0f ) || ( along < -0.9999f && stock::abs ( plane.far + far ) < MASONRY_THIN * 2.0f );

						taken = taken || ( level && masonry_holds ( blocks [ index ], middle - plane.normal * ( MASONRY_THIN * 4.0f ) ) );

					}

				}

				bool below = !taken && masonry_inside ( blocks, near, middle - normal * ( MASONRY_THIN * 4.0f ) );
				bool above = !taken && masonry_inside ( blocks, near, middle + normal * ( MASONRY_THIN * 4.0f ) );

				if ( taken || below == above )
					continue;

				if ( above )
					for ( int32_t i = 0, j = piece.count ( ) - 1; i < j; i++, j-- ) {

						stock::vector3 kept = piece [ i ];

						piece [ i ] = piece [ j ];
						piece [ j ] = kept;

					}

				masonry_face ( out [ stock::clamp ( block.look, 0, looks - 1 ) ], piece, above ? -normal : normal );

			}

		}

	}

	for ( models::model& made : out ) {

		models::model_part& part = made.parts.emplace ( );

		part.index_count = made.indices.count ( );
		part.color [ 0 ] = 0.62f;
		part.color [ 1 ] = 0.63f;
		part.color [ 2 ] = 0.65f;
		part.rough = 0.85f;
		models::model_tangents ( made, 0, 0 );
		models::model_bounds ( made );

	}

}
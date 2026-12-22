#include "net/replication/sight/sight.h"
#include "world/links/transforms/transforms.h"
#include "world/queries/queries.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void net::sight_walls ( sight_book& of, world::world& in ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	of.walls.clear ( );

	if ( in.types.net_wall < 0 )
		return;

	world::query_add ( all, in.types.net_wall, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			const uint8_t* cell = static_cast < const uint8_t* > ( chunk.arrays [ 0 ] ) + static_cast < int64_t > ( r ) * TYPES_NET_WALL_SIZE;
			const uint8_t* collider = in.types.collider_3d >= 0 ? world::world_read ( in, chunk.ids [ r ], in.types.collider_3d ) : nullptr;
			world::placed_transform placed = world::transforms_world ( in, chunk.ids [ r ] );
			sight_wall made;
			float values [ 6 ] = { };
			uint32_t shape = TYPES_COLLIDER_BOX;

			stock::bytes_copy ( values, cell, TYPES_NET_WALL_SIZE );

			bool own = values [ 0 ] > 0.0f && values [ 1 ] > 0.0f && values [ 2 ] > 0.0f;

			if ( !own && collider ) {

				stock::bytes_copy ( &shape, collider, 4 );
				stock::bytes_copy ( values, collider + 4, 12 );
				stock::bytes_copy ( values + 3, collider + 24, 12 );

			}

			if ( ( !own && !collider ) || shape != TYPES_COLLIDER_BOX )
				continue;

			stock::vector3 scale = placed.scale;
			stock::vector3 center = stock::rotate ( placed.rotation, stock::vector3 { values [ 3 ], values [ 4 ], values [ 5 ] } * scale );

			made.turn = stock::normalize ( placed.rotation );
			made.half [ 0 ] = stock::abs ( values [ 0 ] * scale.x ) * 0.5f;
			made.half [ 1 ] = stock::abs ( values [ 1 ] * scale.y ) * 0.5f;
			made.half [ 2 ] = stock::abs ( values [ 2 ] * scale.z ) * 0.5f;
			made.center [ 0 ] = placed.position.x + static_cast < double > ( center.x );
			made.center [ 1 ] = placed.position.y + static_cast < double > ( center.y );
			made.center [ 2 ] = placed.position.z + static_cast < double > ( center.z );
			of.walls.push ( made );

		}

	}

}

void net::sight_body_read ( sight_body& of, const world::world& in, world::entity who ) {

	const uint8_t* cell = in.types.net_sight >= 0 ? world::world_read ( in, who, in.types.net_sight ) : nullptr;

	of.used = cell != nullptr;

	if ( !cell )
		return;

	const uint8_t* collider = in.types.collider_3d >= 0 ? world::world_read ( in, who, in.types.collider_3d ) : nullptr;
	world::placed_transform placed = world::transforms_world ( in, who );
	stock::vector3 center;

	stock::bytes_copy ( &of.team, cell, 4 );
	stock::bytes_copy ( &of.speed, cell + 4, 4 );
	stock::bytes_copy ( &of.climb, cell + 8, 4 );

	for ( float& half : of.half )
		half = 0.0f;

	if ( collider ) {

		stock::bytes_copy ( &center, collider + 24, 12 );
		center = stock::rotate ( placed.rotation, center * placed.scale );
		sight_extent ( collider, placed.scale, of.half );

	}

	of.turn = stock::normalize ( placed.rotation );
	of.center [ 0 ] = placed.position.x + static_cast < double > ( center.x );
	of.center [ 1 ] = placed.position.y + static_cast < double > ( center.y );
	of.center [ 2 ] = placed.position.z + static_cast < double > ( center.z );

	for ( float& half : of.half )
		half += SIGHT_ROOM;

}

void net::sight_extent ( const uint8_t* collider, stock::vector3 scale, float* out ) {

	uint32_t shape = 0;
	float size [ 5 ] = { };
	stock::vector3 sizes = stock::abs ( scale );

	stock::bytes_copy ( &shape, collider, 4 );
	stock::bytes_copy ( size, collider + 4, 20 );

	if ( shape == TYPES_COLLIDER_BOX ) {

		out [ 0 ] = stock::abs ( size [ 0 ] ) * sizes.x * 0.5f;
		out [ 1 ] = stock::abs ( size [ 1 ] ) * sizes.y * 0.5f;
		out [ 2 ] = stock::abs ( size [ 2 ] ) * sizes.z * 0.5f;

		return;

	}

	float round = size [ 3 ] * stock::max ( sizes.x, stock::max ( sizes.y, sizes.z ) );

	out [ 0 ] = round;
	out [ 1 ] = shape == TYPES_COLLIDER_SPHERE ? round : stock::max ( round, size [ 4 ] * sizes.y * 0.5f );
	out [ 2 ] = round;

}

bool net::sight_hidden ( sight_book& of, int32_t a, int32_t b, uint32_t snapshot ) {

	if ( a < 0 || b < 0 || a >= of.bodies.count ( ) || b >= of.bodies.count ( ) )
		return false;

	const sight_body& one = of.bodies [ a ];
	const sight_body& other = of.bodies [ b ];

	if ( !one.used || !other.used || ( one.team >= 0 && one.team == other.team ) )
		return false;

	uint64_t key = static_cast < uint64_t > ( stock::min ( one.net, other.net ) ) << 32 | stock::max ( one.net, other.net );
	sight_pair& pair = of.pairs.at_or_add ( key );

	if ( pair.until > snapshot )
		return false;

	if ( pair.wall >= 0 && pair.wall < of.walls.count ( ) ) {

		of.tested++;

		if ( sight_between ( of.walls [ pair.wall ], one, other ) )
			return true;

	}

	for ( int32_t i = 0; i < of.walls.count ( ); i++ ) {

		of.tested++;

		if ( sight_between ( of.walls [ i ], one, other ) ) {

			pair.wall = i;

			return true;

		}

	}

	pair.wall = SIGHT_NONE;
	pair.until = snapshot + of.hold;

	return false;

}

bool net::sight_between ( const sight_wall& wall, const sight_body& a, const sight_body& b ) {

	sight_span spans [ 2 ];
	float lead = stock::max ( a.lead, b.lead );
	float middles [ 2 ] [ 3 ] = { };

	sight_place ( wall, a, lead, spans [ 0 ] );
	sight_place ( wall, b, lead, spans [ 1 ] );

	for ( int32_t s = 0; s < 2; s++ )
		for ( int32_t i = 0; i < 3; i++ )
			middles [ s ] [ i ] = ( spans [ s ].body [ 0 ] [ i ] + spans [ s ].body [ 1 ] [ i ] ) * 0.5f;

	if ( !sight_crosses ( wall.half, middles [ 0 ], middles [ 1 ] ) )
		return false;

	for ( int32_t from = 0; from < 8; from++ ) {

		for ( int32_t to = 0; to < 8; to++ ) {

			float ends [ 2 ] [ 3 ] = { };

			for ( int32_t i = 0; i < 3; i++ ) {

				ends [ 0 ] [ i ] = spans [ 0 ].reach [ ( from >> i ) & 1 ] [ i ];
				ends [ 1 ] [ i ] = spans [ 1 ].reach [ ( to >> i ) & 1 ] [ i ];

			}

			if ( !sight_crosses ( wall.half, ends [ 0 ], ends [ 1 ] ) )
				return false;

		}

	}

	return true;

}

void net::sight_place ( const sight_wall& wall, const sight_body& one, float lead, sight_span& out ) {

	stock::quaternion back = stock::conjugate ( wall.turn );
	stock::vector3 offset = { static_cast < float > ( one.center [ 0 ] - wall.center [ 0 ] ), static_cast < float > ( one.center [ 1 ] - wall.center [ 1 ] ), static_cast < float > ( one.center [ 2 ] - wall.center [ 2 ] ) };
	stock::vector3 middle = stock::rotate ( back, offset );
	const float centers [ 3 ] = { middle.x, middle.y, middle.z };
	const float moves [ 3 ] = { one.speed * lead, one.climb * lead, one.speed * lead };
	float halves [ 3 ] = { };
	float reaches [ 3 ] = { };

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		stock::vector3 unit = { axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f };
		stock::vector3 side = stock::abs ( stock::rotate ( back, stock::rotate ( one.turn, unit ) ) ) * one.half [ axis ];
		stock::vector3 move = stock::abs ( stock::rotate ( back, unit ) ) * moves [ axis ];

		halves [ 0 ] += side.x;
		halves [ 1 ] += side.y;
		halves [ 2 ] += side.z;
		reaches [ 0 ] += move.x;
		reaches [ 1 ] += move.y;
		reaches [ 2 ] += move.z;

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		out.body [ 0 ] [ i ] = centers [ i ] - halves [ i ];
		out.body [ 1 ] [ i ] = centers [ i ] + halves [ i ];
		out.reach [ 0 ] [ i ] = out.body [ 0 ] [ i ] - reaches [ i ];
		out.reach [ 1 ] [ i ] = out.body [ 1 ] [ i ] + reaches [ i ];

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t j = ( i + 1 ) % 3;
		int32_t k = ( i + 2 ) % 3;
		bool behind = out.reach [ 0 ] [ j ] >= -wall.half [ j ] && out.reach [ 1 ] [ j ] <= wall.half [ j ] && out.reach [ 0 ] [ k ] >= -wall.half [ k ] && out.reach [ 1 ] [ k ] <= wall.half [ k ];

		if ( behind && centers [ i ] >= wall.half [ i ] )
			out.reach [ 0 ] [ i ] = stock::max ( out.reach [ 0 ] [ i ], wall.half [ i ] );
		else if ( behind && centers [ i ] <= -wall.half [ i ] )
			out.reach [ 1 ] [ i ] = stock::min ( out.reach [ 1 ] [ i ], -wall.half [ i ] );

	}

}

bool net::sight_crosses ( const float* half, const float* from, const float* to ) {

	float enter = 0.0f;
	float leave = 1.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		float move = to [ i ] - from [ i ];

		if ( stock::abs ( move ) < 1.0e-6f ) {

			if ( stock::abs ( from [ i ] ) >= half [ i ] )
				return false;

			continue;

		}

		float first = ( -half [ i ] - from [ i ] ) / move;
		float second = ( half [ i ] - from [ i ] ) / move;

		enter = stock::max ( enter, stock::min ( first, second ) );
		leave = stock::min ( leave, stock::max ( first, second ) );

	}

	return enter < leave;

}
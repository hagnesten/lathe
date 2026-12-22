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
	of.floors.clear ( );

	if ( in.types.net_wall < 0 )
		return;

	world::query_add ( all, in.types.net_wall, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			const uint8_t* cell = static_cast < const uint8_t* > ( chunk.arrays [ 0 ] ) + static_cast < int64_t > ( r ) * TYPES_NET_WALL_SIZE;
			const uint8_t* collider = in.types.collider_3d >= 0 ? world::world_read ( in, chunk.ids [ r ], in.types.collider_3d ) : nullptr;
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

			of.walls.push ( sight_box ( in, chunk.ids [ r ], values ) );
			sight_floor ( of, of.walls.back ( ) );

		}

	}

	if ( !of.walls.empty ( ) && in.types.collider_3d >= 0 )
		sight_ground ( of, in );

}

void net::sight_ground ( sight_book& of, world::world& in ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.collider_3d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			const uint8_t* cell = static_cast < const uint8_t* > ( chunk.arrays [ 0 ] ) + static_cast < int64_t > ( r ) * TYPES_COLLIDER_3D_SIZE;
			const uint8_t* body = in.types.rigid_body_3d >= 0 ? world::world_read ( in, chunk.ids [ r ], in.types.rigid_body_3d ) : nullptr;
			uint32_t kind = TYPES_BODY_STATIC;
			uint32_t shape = 0;
			float values [ 6 ] = { };

			stock::bytes_copy ( &shape, cell, 4 );
			stock::bytes_copy ( values, cell + 4, 12 );
			stock::bytes_copy ( values + 3, cell + 24, 12 );

			if ( body )
				stock::bytes_copy ( &kind, body, 4 );

			bool solid = shape == TYPES_COLLIDER_BOX && cell [ 48 ] == 0;
			bool moves = kind != TYPES_BODY_STATIC || ( in.types.net_sight >= 0 && world::world_has ( in, chunk.ids [ r ], in.types.net_sight ) );

			if ( solid && !moves )
				sight_floor ( of, sight_box ( in, chunk.ids [ r ], values ) );

		}

	}

}

net::sight_wall net::sight_box ( const world::world& in, world::entity one, const float* values ) {

	world::placed_transform placed = world::transforms_world ( in, one );
	stock::vector3 center = stock::rotate ( placed.rotation, stock::vector3 { values [ 3 ], values [ 4 ], values [ 5 ] } * placed.scale );
	sight_wall made;

	made.who = one;
	made.turn = stock::normalize ( placed.rotation );
	made.half [ 0 ] = stock::abs ( values [ 0 ] * placed.scale.x ) * 0.5f;
	made.half [ 1 ] = stock::abs ( values [ 1 ] * placed.scale.y ) * 0.5f;
	made.half [ 2 ] = stock::abs ( values [ 2 ] * placed.scale.z ) * 0.5f;
	made.center [ 0 ] = placed.position.x + static_cast < double > ( center.x );
	made.center [ 1 ] = placed.position.y + static_cast < double > ( center.y );
	made.center [ 2 ] = placed.position.z + static_cast < double > ( center.z );

	return made;

}

void net::sight_floor ( sight_book& of, const sight_wall& box ) {

	if ( box.half [ 0 ] > SIGHT_ROOM && box.half [ 2 ] > SIGHT_ROOM && stock::rotate ( box.turn, stock::vector3 { 0.0f, 1.0f, 0.0f } ).y >= SIGHT_LEVEL )
		of.floors.push ( box );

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

void net::sight_stand ( const sight_book& of, sight_body& body ) {

	double raised = 0.0;

	body.drop = SIGHT_FAR;

	if ( stock::rotate ( body.turn, stock::vector3 { 0.0f, 1.0f, 0.0f } ).y < SIGHT_LEVEL )
		return;

	for ( const sight_wall& floor : of.floors ) {

		double above = body.center [ 1 ] - static_cast < double > ( body.half [ 1 ] ) - floor.center [ 1 ] - static_cast < double > ( floor.half [ 1 ] );
		sight_body tried = body;
		sight_span span;

		if ( above < -static_cast < double > ( SIGHT_ROOM + SIGHT_SINK ) )
			continue;

		sight_place ( floor, body, 0.0f, span );
		tried.edge = stock::min ( stock::min ( floor.half [ 0 ] + span.body [ 0 ] [ 0 ], floor.half [ 0 ] - span.body [ 1 ] [ 0 ] ), stock::min ( floor.half [ 2 ] + span.body [ 0 ] [ 2 ], floor.half [ 2 ] - span.body [ 1 ] [ 2 ] ) );
		tried.drop = stock::max ( 0.0f, static_cast < float > ( above ) - SIGHT_GAP );

		float fall = sight_fall ( tried, SIGHT_LEAD_MOST );
		float before = sight_fall ( body, SIGHT_LEAD_MOST );

		if ( tried.edge <= 0.0f || fall > before || ( fall == before && tried.drop >= body.drop ) )
			continue;

		body.drop = tried.drop;
		body.edge = tried.edge;
		raised = stock::max ( 0.0, static_cast < double > ( SIGHT_GAP ) - above );

	}

	body.center [ 1 ] += raised * 0.5;
	body.half [ 1 ] -= static_cast < float > ( raised * 0.5 );

}

float net::sight_fall ( const sight_body& of, float lead ) {

	float late = of.speed > 0.0f ? stock::max ( 0.0f, lead - of.edge / of.speed ) : 0.0f;

	return stock::min ( of.climb * lead, of.drop + of.climb * late );

}

uint64_t net::sight_key ( const sight_body& a, const sight_body& b ) {

	return static_cast < uint64_t > ( stock::min ( a.net, b.net ) ) << 32 | stock::max ( a.net, b.net );

}

bool net::sight_hidden ( sight_book& of, int32_t a, int32_t b, uint32_t snapshot ) {

	if ( a < 0 || b < 0 || a >= of.bodies.count ( ) || b >= of.bodies.count ( ) )
		return false;

	const sight_body& one = of.bodies [ a ];
	const sight_body& other = of.bodies [ b ];

	if ( !one.used || !other.used || ( one.team >= 0 && one.team == other.team ) )
		return false;

	sight_pair& pair = of.pairs.at_or_add ( sight_key ( one, other ) );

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
	const float returns [ 3 ] = { moves [ 0 ], sight_fall ( one, lead ), moves [ 2 ] };
	float halves [ 3 ] = { };
	float reaches [ 2 ] [ 3 ] = { };

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		stock::vector3 unit = { axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f };
		stock::vector3 side = stock::abs ( stock::rotate ( back, stock::rotate ( one.turn, unit ) ) ) * one.half [ axis ];
		stock::vector3 way = stock::rotate ( back, unit );
		const float parts [ 3 ] = { way.x, way.y, way.z };

		halves [ 0 ] += side.x;
		halves [ 1 ] += side.y;
		halves [ 2 ] += side.z;

		for ( int32_t i = 0; i < 3; i++ ) {

			reaches [ 0 ] [ i ] += stock::max ( parts [ i ] * returns [ axis ], -parts [ i ] * moves [ axis ] );
			reaches [ 1 ] [ i ] += stock::max ( parts [ i ] * moves [ axis ], -parts [ i ] * returns [ axis ] );

		}

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		out.body [ 0 ] [ i ] = centers [ i ] - halves [ i ];
		out.body [ 1 ] [ i ] = centers [ i ] + halves [ i ];
		out.reach [ 0 ] [ i ] = out.body [ 0 ] [ i ] - reaches [ 0 ] [ i ];
		out.reach [ 1 ] [ i ] = out.body [ 1 ] [ i ] + reaches [ 1 ] [ i ];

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
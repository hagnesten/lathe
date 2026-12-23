#include "play/outlining/outlining.h"
#include "play/attaching/attaching.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"

bool play::outlining_used ( const world::world& in, world::entity one ) {

	const uint8_t* cell = in.types.collider_2d >= 0 ? world::world_read ( in, one, in.types.collider_2d ) : nullptr;
	uint32_t shape = 0;

	if ( cell )
		stock::bytes_copy ( &shape, cell, 4 );

	return shape == lathe::COLLIDER_2D_OUTLINE;

}

uint64_t play::outlining_hash ( const world::world& in, world::entity one ) {

	const uint8_t* cell = outlining_used ( in, one ) && in.types.outline_2d >= 0 ? world::world_read ( in, one, in.types.outline_2d ) : nullptr;
	const uint8_t* rigid = attaching_rigid ( in, one, true );
	uint32_t kind = lathe::BODY_STATIC;

	if ( !cell )
		return 0;

	if ( rigid )
		stock::bytes_copy ( &kind, rigid, 4 );

	uint8_t moves = kind == lathe::BODY_DYNAMIC ? 1 : 0;

	return stock::hash_bytes ( cell, sizeof ( lathe::outline_2d ), stock::hash_bytes ( &moves, 1 ) );

}

bool play::outlining_points ( const world::world& in, world::entity one, stock::vector3 scale, stock::list < stock::vector2 >& out, bool& closed ) {

	const uint8_t* cell = in.types.outline_2d >= 0 ? world::world_read ( in, one, in.types.outline_2d ) : nullptr;
	lathe::outline_2d outline;
	lathe::collider_2d collider;

	out.clear ( );

	if ( !cell )
		return false;

	stock::bytes_copy ( &outline, cell, sizeof ( outline ) );
	world::cells_read ( in, one, in.types.collider_2d, collider );
	closed = outline.closed;

	for ( uint32_t i = 0; i < stock::min ( outline.count, static_cast < uint32_t > ( LATHE_OUTLINE_POINTS ) ); i++ )
		out.push ( { ( outline.points [ i ].x + collider.center.x ) * scale.x, ( outline.points [ i ].y + collider.center.y ) * scale.y } );

	if ( outline.round )
		outlining_round ( out, closed );

	physics::outlines_clean ( out, closed );

	if ( closed ? physics::outlines_area ( out ) < 0.0f : scale.x * scale.y < 0.0f )
		physics::outlines_reverse ( out );

	return closed ? out.count ( ) >= 3 && !physics::outlines_cross ( out ) : out.count ( ) >= 2;

}

void play::outlining_round ( stock::list < stock::vector2 >& points, bool closed ) {

	stock::list < stock::vector2 > made;
	int32_t count = points.count ( );

	if ( count < 3 )
		return;

	for ( int32_t i = 0; i < ( closed ? count : count - 1 ); i++ ) {

		stock::vector2 from = points [ i ];
		stock::vector2 to = points [ ( i + 1 ) % count ];
		stock::vector2 before = closed || i > 0 ? points [ ( i + count - 1 ) % count ] : from * 2.0f - to;
		stock::vector2 after = closed || i + 2 < count ? points [ ( i + 2 ) % count ] : to * 2.0f - from;

		for ( int32_t k = 0; k < OUTLINING_ROUND; k++ ) {

			float t = static_cast < float > ( k ) / static_cast < float > ( OUTLINING_ROUND );

			made.push ( ( from * 2.0f + ( to - before ) * t + ( before * 2.0f - from * 5.0f + to * 4.0f - after ) * ( t * t ) + ( from * 3.0f - before - to * 3.0f + after ) * ( t * t * t ) ) * 0.5f );

		}

	}

	if ( !closed )
		made.push ( points [ count - 1 ] );

	points = made;

}

bool play::outlining_shapes ( const world::world& in, world::entity one, const physics::shape& base, stock::vector3 scale, physics::space& into, stock::list < physics::shape >& out ) {

	const uint8_t* rigid = attaching_rigid ( in, one, true );
	stock::list < stock::vector2 > points;
	uint32_t kind = lathe::BODY_STATIC;
	bool closed = true;

	if ( rigid )
		stock::bytes_copy ( &kind, rigid, 4 );

	if ( !outlining_points ( in, one, scale, points, closed ) )
		return false;

	if ( kind != lathe::BODY_DYNAMIC && !base.sensor ) {

		stock::list < stock::vector3 > corners;
		stock::list < int32_t > faces;
		stock::text why;
		physics::shape form = base;

		if ( closed )
			physics::outlines_reverse ( points );

		physics::outlines_ground ( points, closed, BODIES_FLAT_DEPTH, corners, faces );

		if ( !physics::space_shape_mesh ( into, corners.data ( ), corners.count ( ), faces.data ( ), faces.count ( ) / 3, form, why ) )
			return false;

		out.push ( form );

		return true;

	}

	stock::list < physics::outline_loop > loops;

	if ( closed )
		physics::outlines_split ( points, loops );

	for ( const physics::outline_loop& loop : loops ) {

		physics::shape form = base;
		physics::hull solid;

		if ( !physics::outlines_solid ( points, loop, BODIES_FLAT_DEPTH, solid ) )
			continue;

		form.kind = physics::shape_kind::HULL;
		form.offset = physics::pose ( );
		form.hull = physics::space_keep_hull ( into, stock::move ( solid ) );
		out.push ( form );

	}

	return !out.empty ( );

}

bool play::outlining_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	world::placed_transform placed = drawing_place ( in, one );
	stock::list < stock::vector2 > points;
	physics::pose at;
	stock::vector3d origin = { placed.position.x, placed.position.y, 0.0 };
	bool closed = true;
	bool fine = outlining_points ( in, one, placed.scale, points, closed );
	int32_t count = points.count ( );

	at.rotation = stock::normalize ( placed.rotation );

	for ( int32_t i = 0; i < ( closed ? count : count - 1 ); i++ ) {

		stock::vector2 from = points [ i ];
		stock::vector2 to = points [ ( i + 1 ) % count ];
		stock::vector2 middle = ( from + to ) * 0.5f;

		bodies_segment ( at, stock::widen ( from, 0.0f ), stock::widen ( to, 0.0f ), origin, out );

		if ( !closed )
			bodies_segment ( at, stock::widen ( middle, 0.0f ), stock::widen ( middle + stock::normalize ( stock::perpendicular ( to - from ) ) * OUTLINING_TICK, 0.0f ), origin, out );

	}

	return fine;

}
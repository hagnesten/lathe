#include "play/rowing/rowing.h"
#include "gpu/formats/formats.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "play/marking/marking.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"

int32_t play::rowing_count ( const lathe::rows_3d& what ) {

	if ( what.kind != lathe::ROWS_GRID )
		return static_cast < int32_t > ( stock::min < uint32_t > ( what.count, ROWING_MOST ) );

	int64_t whole = 1;

	for ( uint32_t side : what.across )
		whole *= stock::clamp < uint32_t > ( side, 1u, 1024u );

	return static_cast < int32_t > ( stock::min < int64_t > ( whole, ROWING_MOST ) );

}

float play::rowing_chance ( uint32_t seed, uint32_t which, uint32_t what ) {

	const uint32_t from [ 3 ] = { seed, which, what };

	return static_cast < float > ( stock::hash_bytes ( from, sizeof ( from ) ) >> 40 ) / 16777216.0f;

}

stock::quaternion play::rowing_turn ( stock::vector3 degrees ) {

	return stock::from_euler ( stock::radians ( degrees.y ), stock::radians ( degrees.x ), stock::radians ( degrees.z ) );

}

bool play::rowing_path ( const world::world& in, world::entity one, const lathe::rows_3d& what, stock::list < stock::vector3d >& out ) {

	lathe::path_3d path;
	world::entity along = world::cells_link ( in, what.along );

	if ( !along.valid ( ) )
		along = one;

	if ( !world::entities_alive ( in.entities, along ) || !world::cells_read ( in, along, in.types.path_3d, path ) || lathe::path_parts ( path ) < 1 )
		return false;

	world::placed_transform placed = drawing_place ( in, along );
	int32_t steps = path.smooth ? ROWING_PATH_FINE : 1;

	for ( int32_t part = 0; part < lathe::path_parts ( path ); part++ ) {

		for ( int32_t i = part == 0 ? 0 : 1; i <= steps; i++ ) {

			lathe::vector3 spot = lathe::path_spot ( path, part, static_cast < float > ( i ) / static_cast < float > ( steps ) );
			stock::vector3 turned = stock::rotate ( placed.rotation, { spot.x * placed.scale.x, spot.y * placed.scale.y, spot.z * placed.scale.z } );

			out.push ( { placed.position.x + turned.x, placed.position.y + turned.y, placed.position.z + turned.z } );

		}

	}

	return true;

}

void play::rowing_along ( const stock::list < stock::vector3d >& line, int32_t count, bool face, stock::list < row_copy >& out ) {

	stock::list < float > fars;
	float whole = 0.0f;
	int32_t at = 1;

	fars.push ( 0.0f );

	for ( int32_t i = 1; i < line.count ( ); i++ ) {

		whole += stock::length ( stock::relative ( line [ i ], line [ i - 1 ] ) );
		fars.push ( whole );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		float far = count > 1 ? whole * static_cast < float > ( i ) / static_cast < float > ( count - 1 ) : 0.0f;
		row_copy& made = out.emplace ( );

		while ( at + 1 < line.count ( ) && fars [ at ] < far )
			at++;

		stock::vector3 way = stock::relative ( line [ at ], line [ at - 1 ] );
		float room = fars [ at ] - fars [ at - 1 ];
		float share = room > 0.0f ? stock::saturate ( ( far - fars [ at - 1 ] ) / room ) : 0.0f;

		made.position = { line [ at - 1 ].x + way.x * share, line [ at - 1 ].y + way.y * share, line [ at - 1 ].z + way.z * share };

		if ( face && way.x * way.x + way.z * way.z > 1.0e-10f )
			made.rotation = stock::look_rotation ( stock::normalize ( way ), { 0.0f, 1.0f, 0.0f } );

	}

}

void play::rowing_lay ( const world::world& in, world::entity one, const lathe::rows_3d& what, stock::list < row_copy >& out ) {

	world::placed_transform placed = drawing_place ( in, one );
	stock::list < stock::vector3d > line;
	int32_t count = rowing_count ( what );
	int32_t sides [ 3 ] = { };
	bool pathed = what.kind == lathe::ROWS_PATH;

	out.clear ( );

	if ( count < 1 || ( pathed && !rowing_path ( in, one, what, line ) ) )
		return;

	for ( int32_t i = 0; i < 3; i++ )
		sides [ i ] = static_cast < int32_t > ( stock::clamp < uint32_t > ( what.across [ i ], 1u, 1024u ) );

	if ( pathed )
		rowing_along ( line, count, what.face, out );

	float full = stock::abs ( what.arc ) >= 360.0f ? static_cast < float > ( count ) : static_cast < float > ( stock::max ( count - 1, 1 ) );
	float middle = what.middle ? static_cast < float > ( count - 1 ) * 0.5f : 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t which = static_cast < uint32_t > ( i );
		float along = static_cast < float > ( i );
		float share = count > 1 ? along / static_cast < float > ( count - 1 ) : 0.0f;
		stock::vector3 local;
		stock::quaternion turn;

		if ( what.kind == lathe::ROWS_LINE ) {

			local = stock::vector3 { what.step.x, what.step.y, what.step.z } * ( along - middle );

		} else if ( what.kind == lathe::ROWS_GRID ) {

			const int32_t places [ 3 ] = { i % sides [ 0 ], ( i / sides [ 0 ] ) / sides [ 2 ], ( i / sides [ 0 ] ) % sides [ 2 ] };
			float spots [ 3 ] = { };

			for ( int32_t axis = 0; axis < 3; axis++ )
				spots [ axis ] = static_cast < float > ( places [ axis ] ) - ( what.middle ? static_cast < float > ( sides [ axis ] - 1 ) * 0.5f : 0.0f );

			local = { spots [ 0 ] * what.step.x, spots [ 1 ] * what.step.y, spots [ 2 ] * what.step.z };

		} else if ( what.kind == lathe::ROWS_RING ) {

			float angle = stock::radians ( what.arc ) * along / full;

			local = { stock::sin ( angle ) * what.radius, 0.0f, -stock::cos ( angle ) * what.radius };

			if ( what.face )
				turn = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, -angle );

		}

		turn = turn * rowing_turn ( { what.turn_step.x * along, what.turn_step.y * along, what.turn_step.z * along } );

		float random [ 7 ] = { };

		for ( uint32_t k = 0; k < 7; k++ )
			random [ k ] = rowing_chance ( what.seed, which, k ) * 2.0f - 1.0f;

		local = local + stock::vector3 { what.mess.x * random [ 0 ], what.mess.y * random [ 1 ], what.mess.z * random [ 2 ] };
		turn = turn * rowing_turn ( { what.mess_turn.x * random [ 3 ], what.mess_turn.y * random [ 4 ], what.mess_turn.z * random [ 5 ] } );

		row_copy& made = pathed ? out [ i ] : out.emplace ( );
		float size = stock::pow ( stock::max ( what.grow, 0.01f ), along ) * stock::max ( 1.0f + stock::saturate ( what.mess_size ) * random [ 6 ], 0.0f );
		stock::vector3 moved = stock::rotate ( placed.rotation, { local.x * placed.scale.x, local.y * placed.scale.y, local.z * placed.scale.z } );
		const stock::vector3d from = pathed ? made.position : placed.position;

		made.position = { from.x + moved.x, from.y + moved.y, from.z + moved.z };
		made.rotation = stock::normalize ( ( pathed && what.face ? made.rotation : placed.rotation ) * turn );
		made.scale = placed.scale * stock::min ( size, 1.0e6f );
		made.chance = rowing_chance ( what.seed, which, 7u );

		for ( int32_t k = 0; k < 4; k++ )
			made.color [ k ] = stock::lerp ( ( &what.color.x ) [ k ], ( &what.color_end.x ) [ k ], share );

	}

}

void play::rowing_pushes ( world::world& in, stock::list < row_push >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.push_3d < 0 )
		return;

	while ( world::query_each ( in, in.types.push_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			row_push made;

			if ( !world::world_shown ( in, chunk.ids [ r ] ) || !world::cells_read ( in, chunk.ids [ r ], in.types.push_3d, made.what ) )
				continue;

			made.only = world::cells_link ( in, made.what.only );
			made.placed = drawing_place ( in, chunk.ids [ r ] );
			out.push ( made );

		}

	}

}

float play::rowing_share ( const row_push& push, stock::vector3 local, double seconds ) {

	const lathe::push_3d& what = push.what;
	float share = 1.0f;

	if ( what.shape != lathe::PUSH_ALL ) {

		stock::vector3 inside = { local.x * 2.0f / stock::max ( what.size.x, 0.01f ), local.y * 2.0f / stock::max ( what.size.y, 0.01f ), local.z * 2.0f / stock::max ( what.size.z, 0.01f ) };
		float far = what.shape == lathe::PUSH_BALL ? stock::length ( inside ) : stock::max ( stock::max ( stock::abs ( inside.x ), stock::abs ( inside.y ) ), stock::abs ( inside.z ) );
		float soft = stock::saturate ( what.soft );

		share = far >= 1.0f ? 0.0f : soft > 0.0f ? stock::smoothstep ( 0.0f, 1.0f, stock::saturate ( ( 1.0f - far ) / soft ) ) : 1.0f;

	}

	if ( what.wave > 0.0f && share > 0.0f ) {

		double turns = static_cast < double > ( local.x * what.wave ) - seconds * static_cast < double > ( what.speed );

		share *= 0.5f + 0.5f * stock::sin ( static_cast < float > ( ( turns - stock::floor ( turns ) ) * 6.283185307179586 ) );

	}

	return share;

}

void play::rowing_push ( const row_push& push, double seconds, row_copy& copy ) {

	const lathe::push_3d& what = push.what;
	stock::vector3 apart = stock::rotate ( stock::conjugate ( push.placed.rotation ), stock::relative ( copy.position, push.placed.position ) );
	stock::vector3 local = { apart.x / stock::max ( stock::abs ( push.placed.scale.x ), 0.0001f ), apart.y / stock::max ( stock::abs ( push.placed.scale.y ), 0.0001f ), apart.z / stock::max ( stock::abs ( push.placed.scale.z ), 0.0001f ) };
	float share = rowing_share ( push, local, seconds ) * ( 1.0f - stock::saturate ( what.mess ) * copy.chance );

	if ( share <= 0.0f )
		return;

	stock::vector3 moved = stock::vector3 { what.move.x, what.move.y, what.move.z } * share;

	if ( stock::length ( apart ) > 0.0001f )
		moved = moved + stock::normalize ( apart ) * ( what.away * share );

	moved = stock::rotate ( push.placed.rotation, moved );
	copy.position = { copy.position.x + moved.x, copy.position.y + moved.y, copy.position.z + moved.z };
	copy.rotation = stock::normalize ( push.placed.rotation * rowing_turn ( { what.turn.x * share, what.turn.y * share, what.turn.z * share } ) * stock::conjugate ( push.placed.rotation ) * copy.rotation );
	copy.scale = copy.scale * stock::lerp ( 1.0f, stock::max ( what.grow, 0.0f ), share );

	float much = stock::saturate ( what.tint.w ) * share;

	for ( int32_t i = 0; i < 3; i++ )
		copy.color [ i ] = stock::lerp ( copy.color [ i ], ( &what.tint.x ) [ i ], much );

}

void play::rowing_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	stock::list < row_push > pushes;
	stock::list < row_copy > copies;
	world::query_walk walk;
	world::query_chunk chunk;
	double seconds = drawing_seconds ( in, 0.0 );

	if ( in.types.rows_3d < 0 )
		return;

	rowing_pushes ( in, pushes );

	while ( world::query_each ( in, in.types.rows_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::rows_3d what;
			graphics::mesh_item item;

			if ( !framing_shown ( in, one, sees ) || !world::cells_read ( in, one, in.types.rows_3d, what ) )
				continue;

			rowing_lay ( in, one, what, copies );
			item.file = stock::name ( world::cells_text ( in, what.file ) );
			item.shape = drawing_shape ( what.shape );

			if ( drawing_material ( in, one, item ) && item.file.empty ( ) ) {

				item.metal = 1.0f;
				item.rough = 1.0f;

			}

			item.layers = drawing_layers ( in, one );
			item.mark = marking_number ( in, one );
			item.order = drawing_order ( in, one );

			for ( row_copy& copy : copies ) {

				for ( const row_push& push : pushes )
					if ( !push.only.valid ( ) || push.only == one )
						rowing_push ( push, seconds, copy );

				if ( !( copy.scale.x != 0.0f ) || !( copy.scale.y != 0.0f ) || !( copy.scale.z != 0.0f ) )
					continue;

				world::placed_transform placed;

				placed.position = copy.position;
				placed.rotation = copy.rotation;
				placed.scale = copy.scale;
				drawing_mover_place ( placed, origin, item.model );
				gpu::format_srgb_light ( copy.color, item.color );
				out.push ( item );

			}

		}

	}

}
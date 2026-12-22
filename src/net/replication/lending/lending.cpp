#include "net/replication/lending/lending.h"
#include "net/replication/messages/messages.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/queries/queries.h"

void net::lending_parts ( const world::type_registry& types, lent_part* out ) {

	out [ 0 ] = { types.position, 0, 3, true };
	out [ 1 ] = { types.position_2d, 0, 2, true };
	out [ 2 ] = { types.rotation, 0, 4, false };
	out [ 3 ] = { types.rotation_2d, 0, 1, false };
	out [ 4 ] = { types.rigid_body_3d, __builtin_offsetof ( lathe::rigid_body_3d, velocity ), 6, false };
	out [ 5 ] = { types.rigid_body_2d, __builtin_offsetof ( lathe::rigid_body_2d, velocity ), 3, false };

}

int32_t net::lending_slot ( const world::world& in, world::entity who ) {

	const uint8_t* cell = in.types.net_lent >= 0 ? world::world_read ( in, who, in.types.net_lent ) : nullptr;

	return cell ? reinterpret_cast < const lathe::net_lent* > ( cell )->slot : LENDING_NOBODY;

}

void net::lending_end ( world::world& in, world::entity who ) {

	uint8_t* cell = world::world_write ( in, who, in.types.net_lent );

	if ( cell )
		reinterpret_cast < lathe::net_lent* > ( cell )->slot = LENDING_NOBODY;

}

void net::lending_get ( const world::world& in, world::entity who, lent_state& out ) {

	lent_part parts [ LENDING_PARTS ];
	double* values = out.values;

	lending_parts ( in.types, parts );

	for ( int32_t p = 0; p < LENDING_PARTS; p++ ) {

		const uint8_t* cell = parts [ p ].type >= 0 ? world::world_read ( in, who, parts [ p ].type ) : nullptr;

		out.has [ p ] = cell != nullptr;

		for ( int32_t i = 0; i < parts [ p ].values && cell; i++ ) {

			float narrow = 0.0f;

			if ( parts [ p ].wide ) {

				stock::bytes_copy ( &values [ i ], cell + parts [ p ].offset + i * 8, 8 );

				continue;

			}

			stock::bytes_copy ( &narrow, cell + parts [ p ].offset + i * 4, 4 );
			values [ i ] = static_cast < double > ( narrow );

		}

		values += parts [ p ].values;

	}

}

bool net::lending_put ( world::world& in, world::entity who, const lent_state& from ) {

	lent_part parts [ LENDING_PARTS ];
	const double* values = from.values;

	lending_parts ( in.types, parts );

	for ( int32_t p = 0; p < LENDING_PARTS; p++ )
		if ( from.has [ p ] != ( parts [ p ].type >= 0 && world::world_has ( in, who, parts [ p ].type ) ) )
			return false;

	for ( int32_t p = 0; p < LENDING_PARTS; p++ ) {

		uint8_t* cell = from.has [ p ] ? world::world_write ( in, who, parts [ p ].type ) : nullptr;

		for ( int32_t i = 0; i < parts [ p ].values && cell; i++ ) {

			float narrow = static_cast < float > ( values [ i ] );

			if ( parts [ p ].wide )
				stock::bytes_copy ( cell + parts [ p ].offset + i * 8, &values [ i ], 8 );
			else
				stock::bytes_copy ( cell + parts [ p ].offset + i * 4, &narrow, 4 );

		}

		values += parts [ p ].values;

	}

	return true;

}

bool net::lending_near ( const world::world& in, world::entity who, const lent_state& to, double seconds ) {

	const lathe::net_lent* rule = reinterpret_cast < const lathe::net_lent* > ( world::world_read ( in, who, in.types.net_lent ) );
	lent_state now;
	double far = 0.0;

	if ( !rule )
		return false;

	if ( rule->speed <= 0.0f )
		return true;

	lending_get ( in, who, now );

	for ( int32_t i = 0; i < 5; i++ )
		far += ( to.values [ i ] - now.values [ i ] ) * ( to.values [ i ] - now.values [ i ] );

	return stock::sqrt ( far ) <= static_cast < double > ( rule->speed ) * seconds + LENDING_SLACK;

}

void net::lending_write ( stock::pack_writer& out, const lent_state& from ) {

	lent_part parts [ LENDING_PARTS ];
	const double* values = from.values;

	lending_parts ( world::type_registry ( ), parts );
	out.u8 ( MESSAGES_LENT );
	out.varint ( static_cast < uint64_t > ( from.tick ) );
	out.varint ( from.net );

	for ( int32_t p = 0; p < LENDING_PARTS; p++ ) {

		out.flag ( from.has [ p ] );

		for ( int32_t i = 0; i < parts [ p ].values && from.has [ p ]; i++ )
			if ( parts [ p ].wide )
				out.f64 ( values [ i ] );
			else
				out.f32 ( static_cast < float > ( values [ i ] ) );

		values += parts [ p ].values;

	}

	out.finish ( );

}

bool net::lending_read ( stock::pack_reader& in, lent_state& out ) {

	lent_part parts [ LENDING_PARTS ];
	double* values = out.values;
	double turn = 0.0;

	lending_parts ( world::type_registry ( ), parts );
	in.u8 ( );

	uint64_t tick = in.varint ( );
	uint64_t net = in.varint ( );

	if ( in.failed || tick > 0x7FFFFFFFFFFFFFFFull || net == 0 || net > 0xFFFFFFFFull )
		return false;

	out.tick = static_cast < int64_t > ( tick );
	out.net = static_cast < uint32_t > ( net );

	for ( int32_t p = 0; p < LENDING_PARTS; p++ ) {

		out.has [ p ] = in.flag ( );

		for ( int32_t i = 0; i < parts [ p ].values && out.has [ p ]; i++ ) {

			values [ i ] = parts [ p ].wide ? in.f64 ( ) : static_cast < double > ( in.f32 ( ) );

			if ( !stock::is_finite ( values [ i ] ) )
				return false;

		}

		values += parts [ p ].values;

	}

	for ( int32_t i = 5; i < 9; i++ )
		turn += out.values [ i ] * out.values [ i ];

	return !in.failed && ( !out.has [ 2 ] || stock::abs ( turn - 1.0 ) < LENDING_TURN_SLACK );

}

void net::lending_look ( stock::list < lent_entity >& of, world::world& in, int64_t tick ) {

	for ( lent_entity& one : of )
		one.lent = false;

	if ( in.types.net_lent < 0 )
		return;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	int32_t next = 0;

	world::query_add ( all, in.types.net_lent, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		const lathe::net_lent* rules = reinterpret_cast < const lathe::net_lent* > ( chunk.arrays [ 0 ] );

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			if ( rules [ r ].slot < 0 )
				continue;

			int32_t at = next < of.count ( ) && of [ next ].who == chunk.ids [ r ] ? next : 0;

			while ( at < of.count ( ) && !( of [ at ].who == chunk.ids [ r ] ) )
				at++;

			if ( at == of.count ( ) )
				of.push ( { chunk.ids [ r ], LENDING_NOBODY } );

			if ( of [ at ].slot != rules [ r ].slot )
				of [ at ].tick = tick;

			of [ at ].slot = rules [ r ].slot;
			of [ at ].lent = true;
			next = at + 1;

		}

	}

	for ( int32_t i = of.count ( ) - 1; i >= 0; i-- )
		if ( !of [ i ].lent )
			of.remove ( i );

}
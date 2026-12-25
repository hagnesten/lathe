#include "net/replication/folds/folds.h"
#include "net/replication/messages/messages.h"
#include "play/bodies/bodies.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"

void net::folds_read ( const world::world& in, fold_lists& out ) {

	play::draping_read ( in, out.cloths );
	play::pouring_read ( in, out.liquids );
	out.read = true;

}

bool net::folds_soft ( const world::world& in, world::entity one ) {

	return in.types.net_soft >= 0 && world::world_has ( in, one, in.types.net_soft ) && ( world::world_has ( in, one, in.types.cloth_3d ) || world::world_has ( in, one, in.types.drops_3d ) );

}

bool net::folds_find ( const world::world& in, const fold_lists& all, world::entity one, fold_spot& out ) {

	uint64_t key = play::bodies_key ( one );
	play::pour_liquid what;

	out = fold_spot ( );

	if ( world::world_has ( in, one, in.types.cloth_3d ) ) {

		for ( int32_t i = 0; i < all.cloths.count ( ) && out.index < 0; i++ )
			if ( all.cloths [ i ].head.key == key )
				out.index = i;

		if ( out.index < 0 )
			return false;

		const play::drape& held = all.cloths [ out.index ];

		out.held = { held.head.position - ( held.state.from - held.block ), held.head.rotation };

		return true;

	}

	if ( !play::pouring_look_up ( in, one, what ) )
		return false;

	for ( int32_t i = 0; i < all.liquids.count ( ) && out.index < 0; i++ )
		if ( all.liquids [ i ].head.key == key && all.liquids [ i ].head.box == what.box )
			out.index = i;

	if ( out.index < 0 )
		return false;

	out.liquid = true;
	out.held = physics::far_near ( what.place, all.liquids [ out.index ].state.from );
	out.grain = what.what.spacing * FOLDS_DROP_GRAIN;
	out.keep = what.what.keep;
	out.apart = what.what.spacing;

	return true;

}

void net::folds_shape ( const fold_lists& all, const fold_spot& at, fold_shape& out ) {

	const physics::soft_state& state = at.liquid ? all.liquids [ at.index ].state : all.cloths [ at.index ].state;

	out = fold_shape ( );
	out.flags = static_cast < uint8_t > ( ( state.quiet > 0.0f ? FOLDS_STILL : 0 ) | ( at.liquid ? FOLDS_LIQUID : 0 ) | ( at.liquid && at.keep > 0.0f ? FOLDS_AGES : 0 ) );
	out.points.resize ( state.points.count ( ) );
	out.speeds.resize ( state.points.count ( ) );

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		out.points [ i ] = physics::pose_point_back ( at.held, state.points [ i ] );
		out.speeds [ i ] = physics::pose_vector_back ( at.held, state.velocities [ i ] );

	}

	if ( at.liquid ) {

		out.born = all.liquids [ at.index ].head.born;
		out.serials = all.liquids [ at.index ].serials;
		out.ages = all.liquids [ at.index ].ages;

	} else {

		out.rips = all.cloths [ at.index ].rips;

	}

}

void net::folds_pack_points ( const stock::list < stock::vector3 >& from, float grain, bool straight, stock::pack_writer& out ) {

	int64_t last [ 3 ] = { };
	int64_t older [ 3 ] = { };

	for ( stock::vector3 point : from ) {

		const float values [ 3 ] = { point.x, point.y, point.z };

		for ( int32_t i = 0; i < 3; i++ ) {

			int64_t whole = stock::round_to_int32 ( stock::clamp ( values [ i ] / grain, -FOLDS_WHOLE_MOST, FOLDS_WHOLE_MOST ) );

			out.signed_varint ( whole - ( straight ? last [ i ] * 2 - older [ i ] : last [ i ] ) );
			older [ i ] = last [ i ];
			last [ i ] = whole;

		}

	}

}

bool net::folds_unpack_points ( stock::pack_reader& in, int32_t count, float grain, bool straight, stock::list < stock::vector3 >& out ) {

	int64_t last [ 3 ] = { };
	int64_t older [ 3 ] = { };
	int64_t most = static_cast < int64_t > ( FOLDS_WHOLE_MOST );

	out.resize ( count );

	for ( stock::vector3& point : out ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			int64_t whole = in.signed_varint ( );

			if ( in.failed || whole < -most * 4 || whole > most * 4 )
				return false;

			whole += straight ? last [ i ] * 2 - older [ i ] : last [ i ];

			if ( whole < -most || whole > most )
				return false;

			older [ i ] = last [ i ];
			last [ i ] = whole;

		}

		point = { static_cast < float > ( last [ 0 ] ) * grain, static_cast < float > ( last [ 1 ] ) * grain, static_cast < float > ( last [ 2 ] ) * grain };

	}

	return true;

}

void net::folds_pack ( const fold_shape& from, float grain, stock::pack_writer& out ) {

	bool liquid = ( from.flags & FOLDS_LIQUID ) != 0;
	int32_t count = from.points.count ( );

	out.varint ( static_cast < uint64_t > ( count ) );
	folds_pack_points ( from.points, grain, !liquid, out );
	folds_pack_points ( from.speeds, FOLDS_SPEED, false, out );

	if ( !liquid )
		return;

	int32_t next = 0;

	out.varint ( static_cast < uint32_t > ( from.born ) );

	for ( int32_t i = 0; i < count; ) {

		int32_t run = 1;

		while ( i + run < count && from.serials [ i + run ] == from.serials [ i ] + run )
			run++;

		out.varint ( static_cast < uint32_t > ( from.serials [ i ] - next ) );
		out.varint ( static_cast < uint64_t > ( run ) );
		next = from.serials [ i ] + run;
		i += run;

	}

}

void net::folds_pack_ages ( const fold_shape& from, stock::pack_writer& out ) {

	int64_t last = 0;

	if ( !( from.flags & FOLDS_AGES ) )
		return;

	for ( float age : from.ages ) {

		int64_t whole = stock::round_to_int32 ( stock::clamp ( age / FOLDS_AGE, 0.0f, FOLDS_WHOLE_MOST ) );

		out.signed_varint ( whole - last );
		last = whole;

	}

}

bool net::folds_unpack ( stock::pack_reader& in, float grain, fold_shape& out ) {

	bool liquid = ( out.flags & FOLDS_LIQUID ) != 0;
	uint64_t count = in.varint ( );

	if ( in.failed || count > FOLDS_COUNT_MOST || count * FOLDS_POINT_BITS > static_cast < uint64_t > ( in.left_bits ( ) ) )
		return false;

	if ( !folds_unpack_points ( in, static_cast < int32_t > ( count ), grain, !liquid, out.points ) || !folds_unpack_points ( in, static_cast < int32_t > ( count ), FOLDS_SPEED, false, out.speeds ) )
		return false;

	if ( !liquid )
		return true;

	uint64_t born = in.varint ( );
	uint64_t next = 0;

	while ( !in.failed && static_cast < uint64_t > ( out.serials.count ( ) ) < count ) {

		uint64_t gap = in.varint ( );
		uint64_t run = in.varint ( );

		if ( in.failed || run == 0 || run > count - static_cast < uint64_t > ( out.serials.count ( ) ) || gap > born || next + gap + run > born )
			return false;

		next += gap;

		for ( uint64_t i = 0; i < run; i++ )
			out.serials.push ( static_cast < int32_t > ( next++ ) );

	}

	if ( in.failed || born > 0x7FFFFFFFull )
		return false;

	out.born = static_cast < int32_t > ( born );
	out.ages.fill ( static_cast < int32_t > ( count ), 0.0f );

	if ( !( out.flags & FOLDS_AGES ) )
		return true;

	int64_t last = 0;

	for ( float& age : out.ages ) {

		last += in.signed_varint ( );

		if ( in.failed || last < 0 || last > static_cast < int64_t > ( FOLDS_WHOLE_MOST ) )
			return false;

		age = static_cast < float > ( last ) * FOLDS_AGE;

	}

	return true;

}

void net::folds_pack_rips ( const physics::soft_rips& from, stock::pack_writer& out ) {

	out.varint ( static_cast < uint64_t > ( from.splits.count ( ) ) );

	for ( int32_t split : from.splits )
		out.varint ( static_cast < uint32_t > ( split ) );

	out.varint ( static_cast < uint64_t > ( from.tears.count ( ) ) );

	for ( const physics::soft_tear& tear : from.tears ) {

		out.varint ( static_cast < uint32_t > ( tear.corner ) );
		out.varint ( static_cast < uint32_t > ( tear.point ) );

	}

}

bool net::folds_unpack_rips ( stock::pack_reader& in, physics::soft_rips& out ) {

	uint64_t splits = in.varint ( );

	if ( in.failed || splits > static_cast < uint64_t > ( in.left_bytes ( ) ) )
		return false;

	for ( uint64_t i = 0; i < splits; i++ )
		out.splits.push ( static_cast < int32_t > ( in.varint ( ) & 0x7FFFFFFFull ) );

	uint64_t tears = in.varint ( );

	if ( in.failed || tears > static_cast < uint64_t > ( in.left_bytes ( ) ) )
		return false;

	for ( uint64_t i = 0; i < tears; i++ ) {

		physics::soft_tear& made = out.tears.emplace ( );

		made.corner = static_cast < int32_t > ( in.varint ( ) & 0x7FFFFFFFull );
		made.point = static_cast < int32_t > ( in.varint ( ) & 0x7FFFFFFFull );

	}

	return !in.failed;

}

void net::folds_look ( fold_book& of, const publisher& from, const world::world& in ) {

	int32_t hint = 0;

	of.all.read = false;

	if ( in.types.net_soft < 0 )
		return;

	for ( fold_row& one : of.rows )
		one.seen = false;

	for ( int32_t row = 0; row < from.entities.count ( ); row++ ) {

		const published& what = from.entities [ row ];
		int32_t at = -1;

		if ( !what.alive || !world::entities_alive ( in.entities, what.local ) || !folds_soft ( in, what.local ) )
			continue;

		for ( int32_t i = 0; i < of.rows.count ( ) && at < 0; i++ )
			if ( of.rows [ ( hint + i ) % of.rows.count ( ) ].net == what.net )
				at = ( hint + i ) % of.rows.count ( );

		if ( at < 0 ) {

			at = of.rows.count ( );
			of.rows.emplace ( ).net = what.net;

		}

		fold_row& known = of.rows [ at ];

		hint = at + 1;
		known.seen = true;
		known.row = row;
		known.local = what.local;
		world::cells_read ( in, what.local, in.types.net_soft, known.rule );

	}

	for ( int32_t i = of.rows.count ( ) - 1; i >= 0; i-- )
		if ( !of.rows [ i ].seen )
			of.rows.remove ( i );

}

bool net::folds_make ( fold_book& of, fold_row& one, const world::world& in, int64_t tick ) {

	fold_spot at;
	fold_shape shape;

	if ( one.made == tick )
		return !one.body.bytes.empty ( );

	one.made = tick;
	one.body.clear ( );
	one.torn.clear ( );

	if ( !of.all.read )
		folds_read ( in, of.all );

	if ( !folds_find ( in, of.all, one.local, at ) )
		return false;

	folds_shape ( of.all, at, shape );
	folds_pack ( shape, at.grain, one.body );
	one.body.finish ( );
	one.mark = stock::hash_bytes ( one.body.bytes.data ( ), one.body.bytes.count ( ), shape.flags );
	folds_pack_ages ( shape, one.body );
	one.body.finish ( );
	folds_pack_rips ( shape.rips, one.torn );
	one.torn.finish ( );
	one.flags = shape.flags;
	one.rips = shape.rips.splits.empty ( ) && shape.rips.tears.empty ( ) ? 0 : stock::hash_bytes ( one.torn.bytes.data ( ), one.torn.bytes.count ( ), 1 );

	return true;

}

bool net::folds_due ( const fold_row& one, const fold_told& told, int64_t tick, double step ) {

	double wait = stock::max ( static_cast < double > ( one.rule.every ), 0.0 );

	if ( one.rule.most > 0.0f )
		wait = stock::max ( wait, static_cast < double > ( told.bytes ) / ( static_cast < double > ( one.rule.most ) * FOLDS_KILO ) );

	return static_cast < double > ( tick - told.tick ) * step >= wait - step * 0.5;

}

void net::folds_tell ( fold_book& of, const publisher& from, const world::world& in, int32_t slot, int64_t tick, double step, stock::list < stock::pack_writer >& out ) {

	out.clear ( );

	if ( slot < 0 || slot >= from.viewers.count ( ) )
		return;

	const viewer& seen = from.viewers [ slot ];

	for ( fold_row& one : of.rows ) {

		bool spawned = one.row < seen.entities.count ( ) && seen.entities [ one.row ].spawned;
		int32_t at = -1;

		for ( int32_t i = 0; i < one.told.count ( ); i++ )
			if ( one.told [ i ].slot == slot )
				at = i;

		if ( !spawned ) {

			if ( at >= 0 )
				one.told.remove ( at );

			continue;

		}

		if ( ( at >= 0 && !folds_due ( one, one.told [ at ], tick, step ) ) || !folds_make ( of, one, in, tick ) )
			continue;

		if ( at < 0 ) {

			at = one.told.count ( );
			one.told.emplace ( ).slot = slot;

		}

		fold_told& told = one.told [ at ];

		if ( told.bytes > 0 && told.mark == one.mark && told.rips == one.rips )
			continue;

		bool torn = told.rips != one.rips;
		stock::pack_writer& message = out.emplace ( );

		message.u8 ( MESSAGES_FOLDS );
		message.varint ( one.net );
		message.varint ( static_cast < uint64_t > ( tick ) );
		message.u8 ( static_cast < uint8_t > ( one.flags | ( torn ? FOLDS_TORN : 0 ) ) );

		if ( torn )
			message.raw ( one.torn.bytes.data ( ), one.torn.bytes.count ( ) );

		message.raw ( one.body.bytes.data ( ), one.body.bytes.count ( ) );
		message.finish ( );
		told.tick = tick;
		told.bytes = message.bytes.count ( );
		told.mark = one.mark;
		told.rips = one.rips;
		of.sent++;
		of.bytes += told.bytes;

	}

}
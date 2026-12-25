#include "net/prediction/mending/mending.h"
#include "net/replication/messages/messages.h"
#include "net/sessions/client_side/client_side.h"
#include "play/bodies/bodies.h"
#include "play/forming/forming.h"
#include "play/mixing/mixing.h"
#include "play/moving/moving.h"
#include "play/sharing/sharing.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"
#include "world/schedule/schedule.h"

void net::mending_look ( client_side& of ) {

	const world::world& in = *of.in;
	stock::list < world::entity > found;

	for ( mend_row& one : of.mends.rows )
		one.seen = false;

	if ( in.types.net_soft >= 0 )
		play::moving_gather ( in, in.types.net_soft, found );

	for ( world::entity one : found ) {

		uint32_t net = ids_net ( of.replicas.ids, one );
		lathe::net_soft rule;
		int32_t at = -1;

		if ( net == 0 || !folds_soft ( in, one ) || !world::cells_read ( in, one, in.types.net_soft, rule ) )
			continue;

		for ( int32_t i = 0; i < of.mends.rows.count ( ) && at < 0; i++ )
			if ( of.mends.rows [ i ].net == net && of.mends.rows [ i ].local == one )
				at = i;

		if ( at < 0 ) {

			at = of.mends.rows.count ( );
			of.mends.rows.emplace ( ).net = net;
			of.mends.rows [ at ].local = one;

		}

		of.mends.rows [ at ].seen = true;
		of.mends.rows [ at ].close = rule.close;

	}

	for ( int32_t i = of.mends.rows.count ( ) - 1; i >= 0; i-- )
		if ( !of.mends.rows [ i ].seen )
			of.mends.rows.remove ( i );

}

bool net::mending_rips_fit ( const world::world& in, world::entity one, const physics::soft_rips& rips, int32_t count ) {

	play::drape_soft what;
	play::forming_cloth cloth;

	play::draping_look_up ( in, one, what );

	if ( !play::forming_find_cloth ( what.model, what.want, cloth ) )
		return false;

	const physics::soft_form& whole = *cloth.form.get ( );
	int32_t corners = stock::min ( whole.faces.count ( ) * 3, whole.look.corners.count ( ) );

	if ( count != whole.rest.count ( ) + rips.splits.count ( ) )
		return false;

	for ( int32_t split : rips.splits )
		if ( split < 0 || split >= whole.rest.count ( ) )
			return false;

	for ( const physics::soft_tear& tear : rips.tears )
		if ( tear.corner < 0 || tear.corner >= corners || tear.point < 0 || tear.point >= count )
			return false;

	return true;

}

bool net::mending_take ( client_side& of, const uint8_t* bytes, int32_t size ) {

	world::world& in = *of.in;
	stock::pack_reader reader ( bytes, size );
	fold_shape told;
	fold_shape before;
	fold_shape now;
	fold_lists all;
	fold_spot at;
	mend_row* row = nullptr;

	if ( reader.u8 ( ) != MESSAGES_FOLDS )
		return false;

	uint64_t net = reader.varint ( );
	uint64_t tick = reader.varint ( );

	told.flags = reader.u8 ( );

	if ( reader.failed || net == 0 || net > 0xFFFFFFFFull || tick > 0x7FFFFFFFFFFFFFFFull )
		return false;

	told.tick = static_cast < int64_t > ( tick );

	if ( ( told.flags & FOLDS_TORN ) && !folds_unpack_rips ( reader, told.rips ) )
		return false;

	mending_look ( of );

	for ( mend_row& one : of.mends.rows )
		if ( one.net == net )
			row = &one;

	if ( !row )
		return false;

	folds_read ( in, all );

	if ( !folds_find ( in, all, row->local, at ) ) {

		row->waiting.clear ( );
		row->waiting.add ( bytes, size );

		return true;

	}

	if ( at.liquid != ( ( told.flags & FOLDS_LIQUID ) != 0 ) || !folds_unpack ( reader, at.grain, told ) )
		return false;

	folds_shape ( all, at, before );

	physics::soft_state& state = at.liquid ? all.liquids [ at.index ].state : all.cloths [ at.index ].state;
	float quiet = state.quiet;

	if ( at.liquid ) {

		play::pour& liquid = all.liquids [ at.index ];

		liquid.head.born = told.born;
		liquid.serials = told.serials;
		liquid.ages = told.ages;

	} else {

		play::drape& cloth = all.cloths [ at.index ];

		if ( told.flags & FOLDS_TORN )
			cloth.rips = told.rips;

		if ( !mending_rips_fit ( in, row->local, cloth.rips, told.points.count ( ) ) )
			return false;

		cloth.head.splits = cloth.rips.splits.count ( );
		cloth.head.tears = cloth.rips.tears.count ( );
		cloth.head.count = told.points.count ( );

	}

	mending_place ( told, at.held, state );

	if ( !( told.flags & FOLDS_STILL ) || !( quiet > 0.0f ) )
		mending_run ( of, *row, told, all );

	if ( !folds_find ( in, all, row->local, at ) )
		return false;

	folds_shape ( all, at, now );
	mending_offsets ( *row, before, now, at.apart, static_cast < float > ( mending_left ( of, *row, 1.0 ) ) );

	physics::soft_state& made = at.liquid ? all.liquids [ at.index ].state : all.cloths [ at.index ].state;

	made.quiet = row->apart > at.grain * MENDING_WAKES ? 0.0f : quiet;

	if ( at.liquid )
		play::pouring_save ( in, all.liquids );
	else
		play::draping_save ( in, all.cloths );

	row->rests = ( told.flags & FOLDS_STILL ) != 0;
	row->told = stock::move ( told );
	of.mends.taken++;
	of.mends.bytes += size;

	return true;

}

void net::mending_place ( const fold_shape& told, const physics::pose& held, physics::soft_state& into ) {

	into.points.resize ( told.points.count ( ) );
	into.velocities.resize ( told.points.count ( ) );

	for ( int32_t i = 0; i < told.points.count ( ); i++ ) {

		into.points [ i ] = physics::pose_point ( held, told.points [ i ] );
		into.velocities [ i ] = physics::pose_vector ( held, told.speeds [ i ] );

	}

	into.before = into.points;
	into.quiet = 0.0f;

}

void net::mending_run ( client_side& of, const mend_row& one, const fold_shape& told, fold_lists& truth ) {

	play::mix_again what;
	int64_t most = static_cast < int64_t > ( MENDING_AGAIN / client_side_interval ( of ) );

	what.key = play::bodies_key ( one.local );
	what.wet = ( told.flags & FOLDS_LIQUID ) != 0;
	what.ticks = static_cast < int32_t > ( stock::clamp < int64_t > ( world::schedule_tick_number ( *of.in ) - told.tick, 0, most ) );
	what.first = told.tick + 1;

	if ( what.ticks <= 0 )
		return;

	play::shared_reading shared ( *of.in, false );

	play::mixing_again ( *of.in, shared.of, static_cast < float > ( of.step ), of.jobs, what, truth.cloths, truth.liquids );
	of.mends.again += what.ticks;

}

void net::mending_offsets ( mend_row& of, const fold_shape& before, const fold_shape& now, float apart, float left ) {

	bool liquid = ( now.flags & FOLDS_LIQUID ) != 0;
	int32_t rest = before.points.count ( ) - before.rips.splits.count ( );
	stock::list < stock::vector3 > made;
	int32_t from = 0;
	int32_t past = 0;

	made.fill ( now.points.count ( ), stock::vector3 ( ) );
	of.apart = 0.0f;

	for ( int32_t i = 0; i < now.points.count ( ) && of.known; i++ ) {

		int32_t which = i;
		int32_t old = i;

		if ( liquid ) {

			while ( from < before.serials.count ( ) && before.serials [ from ] < now.serials [ i ] )
				from++;

			while ( past < of.serials.count ( ) && of.serials [ past ] < now.serials [ i ] )
				past++;

			which = from < before.serials.count ( ) && before.serials [ from ] == now.serials [ i ] ? from : before.points.count ( );
			old = past < of.serials.count ( ) && of.serials [ past ] == now.serials [ i ] ? past : of.offsets.count ( );

		} else if ( i >= before.points.count ( ) && i - rest < now.rips.splits.count ( ) ) {

			which = now.rips.splits [ i - rest ];
			old = which;

		}

		if ( which >= before.points.count ( ) )
			continue;

		stock::vector3 off = before.points [ which ] - now.points [ i ];

		of.apart = stock::max ( of.apart, stock::length ( off ) );

		if ( !( left > 0.0f ) )
			continue;

		off = off / left;

		if ( old < of.offsets.count ( ) )
			off = off + of.offsets [ old ];

		if ( !liquid || stock::length ( off ) <= apart * MENDING_SPACINGS )
			made [ i ] = off;

	}

	of.offsets = stock::move ( made );
	of.serials = now.serials;
	of.known = true;

}

bool net::mending_strays ( const mend_row& of, const fold_shape& now, float grain ) {

	bool liquid = ( now.flags & FOLDS_LIQUID ) != 0;

	if ( !of.rests || !( now.flags & FOLDS_STILL ) || of.told.points.count ( ) != now.points.count ( ) )
		return false;

	for ( int32_t i = 0; i < now.points.count ( ); i++ )
		if ( liquid && of.told.serials [ i ] != now.serials [ i ] )
			return false;

	for ( int32_t i = 0; i < now.points.count ( ); i++ )
		if ( stock::length ( now.points [ i ] - of.told.points [ i ] ) > grain * MENDING_NEAR )
			return true;

	return false;

}

void net::mending_tick ( client_side& of ) {

	world::world& in = *of.in;
	fold_lists all;
	bool cloths = false;
	bool liquids = false;

	mending_look ( of );

	if ( of.mends.rows.empty ( ) )
		return;

	folds_read ( in, all );

	for ( int32_t i = 0; i < of.mends.rows.count ( ); i++ ) {

		fold_spot at;

		if ( of.mends.rows [ i ].waiting.empty ( ) || !folds_find ( in, all, of.mends.rows [ i ].local, at ) )
			continue;

		stock::list < uint8_t > waiting = stock::move ( of.mends.rows [ i ].waiting );

		of.mends.rows [ i ].waiting.clear ( );
		mending_take ( of, waiting.data ( ), waiting.count ( ) );
		folds_read ( in, all );

	}

	for ( mend_row& one : of.mends.rows ) {

		fold_spot at;
		fold_shape now;
		fold_shape right;

		if ( !one.rests || !folds_find ( in, all, one.local, at ) )
			continue;

		folds_shape ( all, at, now );

		if ( !mending_strays ( one, now, at.grain ) )
			continue;

		physics::soft_state& state = at.liquid ? all.liquids [ at.index ].state : all.cloths [ at.index ].state;
		float quiet = state.quiet;

		mending_place ( one.told, at.held, state );
		state.quiet = quiet;
		folds_shape ( all, at, right );
		mending_offsets ( one, now, right, at.apart, static_cast < float > ( mending_left ( of, one, 1.0 ) ) );
		cloths = cloths || !at.liquid;
		liquids = liquids || at.liquid;

	}

	if ( cloths )
		play::draping_save ( in, all.cloths );

	if ( liquids )
		play::pouring_save ( in, all.liquids );

}

double net::mending_left ( const client_side& of, const mend_row& one, double ticks ) {

	return one.close > 0.0f ? stock::exp2 ( -ticks * client_side_interval ( of ) / static_cast < double > ( one.close ) ) : 0.0;

}

void net::mending_settle ( client_side& of ) {

	for ( mend_row& one : of.mends.rows ) {

		float left = static_cast < float > ( mending_left ( of, one, 1.0 ) );
		float most = 0.0f;

		for ( stock::vector3& off : one.offsets ) {

			off = off * left;
			most = stock::max ( most, stock::length ( off ) );

		}

		if ( most > MENDING_SEEN )
			continue;

		one.offsets.clear ( );
		one.serials.clear ( );

	}

}

void net::mending_draw ( client_side& of, double part ) {

	world::world& in = *of.in;
	fold_lists all;
	bool cloths = false;
	bool liquids = false;

	of.mends.drawn = false;

	for ( const mend_row& one : of.mends.rows ) {

		fold_spot at;
		int32_t from = 0;

		if ( one.offsets.empty ( ) || !world::entities_alive ( in.entities, one.local ) )
			continue;

		if ( !all.read )
			folds_read ( in, all );

		if ( !folds_find ( in, all, one.local, at ) )
			continue;

		physics::soft_state& state = at.liquid ? all.liquids [ at.index ].state : all.cloths [ at.index ].state;
		float left = static_cast < float > ( mending_left ( of, one, part ) );

		for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

			while ( at.liquid && from < one.serials.count ( ) && one.serials [ from ] < all.liquids [ at.index ].serials [ i ] )
				from++;

			int32_t which = at.liquid ? from : i;

			if ( which >= one.offsets.count ( ) || ( at.liquid && one.serials [ which ] != all.liquids [ at.index ].serials [ i ] ) )
				continue;

			stock::vector3 off = physics::pose_vector ( at.held, one.offsets [ which ] ) * left;

			state.points [ i ] = state.points [ i ] + off;
			state.before [ i ] = state.before [ i ] + off;

		}

		cloths = cloths || !at.liquid;
		liquids = liquids || at.liquid;

	}

	if ( !cloths && !liquids )
		return;

	auto keep = [ & ] ( int32_t slot, stock::list < uint8_t >& into ) {

		int32_t size = 0;
		const uint8_t* bytes = play::bodies_saved ( in, slot, size );

		into.clear ( );
		into.add ( bytes, size );

	};

	keep ( BODIES_CLOTHS, of.mends.cloths );
	keep ( BODIES_LIQUIDS, of.mends.liquids );
	of.mends.drawn = true;

	if ( cloths )
		play::draping_save ( in, all.cloths );

	if ( liquids )
		play::pouring_save ( in, all.liquids );

}

bool net::mending_lines ( const client_side& of, stock::list < stock::vector3d >& out ) {

	fold_lists all;

	out.clear ( );

	for ( const mend_row& one : of.mends.rows ) {

		fold_spot at;
		int32_t from = 0;

		if ( one.offsets.empty ( ) || !world::entities_alive ( of.in->entities, one.local ) )
			continue;

		if ( !all.read )
			folds_read ( *of.in, all );

		if ( !folds_find ( *of.in, all, one.local, at ) )
			continue;

		const physics::soft_state& state = at.liquid ? all.liquids [ at.index ].state : all.cloths [ at.index ].state;

		for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

			while ( at.liquid && from < one.serials.count ( ) && one.serials [ from ] < all.liquids [ at.index ].serials [ i ] )
				from++;

			int32_t which = at.liquid ? from : i;

			if ( which >= one.offsets.count ( ) || ( at.liquid && one.serials [ which ] != all.liquids [ at.index ].serials [ i ] ) )
				continue;

			stock::vector3d place = stock::precise ( state.from ) + stock::precise ( state.points [ i ] );

			out.push ( place );
			out.push ( place + stock::precise ( physics::pose_vector ( at.held, one.offsets [ which ] ) ) );

		}

	}

	return !out.empty ( );

}

void net::mending_draw_end ( client_side& of ) {

	if ( !of.mends.drawn )
		return;

	play::bodies_save ( *of.in, BODIES_CLOTHS, of.mends.cloths );
	play::bodies_save ( *of.in, BODIES_LIQUIDS, of.mends.liquids );
	of.mends.drawn = false;

}
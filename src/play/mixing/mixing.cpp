#include "play/mixing/mixing.h"
#include "play/draping/draping.h"
#include "play/pouring/pouring.h"
#include "world/schedule/schedule.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"

void play::mixing_run ( world::world& in, shared_space& of, float step, jobs::pool* workers ) {

	drape_tick drapes;
	pour_tick pours;
	stock::list < mix_item > items;
	stock::list < stock::list < physics::soft_mate > > groups;
	stock::list < drape > cloths;
	stock::list < pour > liquids;
	int64_t tick = world::schedule_tick_number ( in );
	jobs::gang gang;

	draping_read ( in, cloths );
	pouring_read ( in, liquids );
	draping_ready ( in, of, step, tick, cloths, drapes );
	pouring_ready ( in, of, step, tick, liquids, pours );
	draping_items ( drapes, step, items );
	pouring_items ( pours, step, items );
	mixing_group ( of, items, groups );

	auto wet = [ & ] ( const stock::list < physics::soft_mate >& group ) {

		return group.back ( ).flow != nullptr;

	};

	if ( !groups.empty ( ) ) {

		jobs::gang_add ( gang, groups.count ( ), 1 );
		jobs::gang_run ( gang, workers, [ & ] ( int32_t, int32_t g, int32_t ) {

			if ( !wet ( groups [ g ] ) )
				physics::mingling_solve ( of.space, of.zones, groups [ g ], step, nullptr );

		} );

	}

	for ( const stock::list < physics::soft_mate >& group : groups )
		if ( wet ( group ) )
			physics::mingling_solve ( of.space, of.zones, group, step, workers );

	draping_end ( in, of, step, workers, drapes );
	pouring_end ( in, of, step, pours );

}

void play::mixing_again ( world::world& in, shared_space& of, float step, jobs::pool* workers, const mix_again& what, stock::list < drape >& cloths, stock::list < pour >& liquids ) {

	for ( int32_t i = 0; i < what.ticks; i++ ) {

		drape_tick drapes;
		pour_tick pours;
		stock::list < mix_item > items;
		stock::list < stock::list < physics::soft_mate > > groups;
		const physics::soft_state* state = nullptr;

		draping_ready ( in, of, step, what.first + i, cloths, drapes );
		pouring_ready ( in, of, step, what.first + i, liquids, pours );
		draping_items ( drapes, step, items );
		pouring_items ( pours, step, items );
		mixing_group ( of, items, groups );

		for ( const mix_item& one : items )
			if ( one.key == what.key && ( one.mate.flow != nullptr ) == what.wet )
				state = one.mate.state;

		for ( const stock::list < physics::soft_mate >& group : groups ) {

			bool meant = false;

			for ( const physics::soft_mate& mate : group )
				meant = meant || mate.state == state;

			if ( meant )
				physics::mingling_solve ( of.space, of.zones, group, step, workers );

		}

		cloths = stock::move ( drapes.now );
		liquids = stock::move ( pours.now );

	}

}

void play::mixing_add ( const physics::soft_mate& mate, uint64_t key, uint64_t mark, uint64_t& set, float step, stock::list < mix_item >& out ) {

	mix_item& made = out.emplace ( );

	made.mate = mate;
	made.mate.box = physics::bounds_grow ( physics::softness_box ( *mate.state, step ), mate.rule->thickness );
	made.key = key;
	made.mark = mark;
	made.set = &set;

}

uint64_t play::mixing_set ( const mix_item& one, const shared_space& of ) {

	const physics::soft_rule& rule = *one.mate.rule;
	stock::vector3 gravity = physics::space_pull ( of.space, rule.frame, { }, 1.0f );
	physics::bounds box = physics::softness_box ( *one.mate.state, 0.0f );
	uint64_t hash = stock::hash_bytes ( &gravity, sizeof ( gravity ), one.mark );

	for ( int32_t i = 0; i < of.zones.count ( ); i++ )
		if ( of.zones [ i ].frame == rule.frame && ( of.zones [ i ].layers >> rule.layer & 1u ) && physics::bounds_overlap ( box, physics::zones_box ( of.space, of.zones [ i ] ) ) )
			hash = stock::hash_bytes ( &of.zone_marks [ i ], 8, hash );

	return hash;

}

void play::mixing_group ( const shared_space& of, const stock::list < mix_item >& items, stock::list < stock::list < physics::soft_mate > >& out ) {

	stock::list < int32_t > group;
	stock::list < int32_t > places;
	stock::list < uint64_t > sets;

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		group.push ( i );
		sets.push ( mixing_set ( items [ i ], of ) );

	}

	for ( int32_t a = 0; a < items.count ( ); a++ ) {

		for ( int32_t b = a + 1; b < items.count ( ); b++ ) {

			if ( !physics::mingling_meets ( of.space.settings, items [ a ].mate, items [ b ].mate ) )
				continue;

			int32_t kept = stock::min ( group [ a ], group [ b ] );
			int32_t gone = stock::max ( group [ a ], group [ b ] );

			sets [ a ] = stock::hash_bytes ( &items [ b ].key, 8, sets [ a ] );
			sets [ b ] = stock::hash_bytes ( &items [ a ].key, 8, sets [ b ] );

			for ( int32_t& one : group )
				one = one == gone ? kept : one;

		}

	}

	places.resize ( items.count ( ) );

	for ( int32_t i = 0; i < items.count ( ); i++ ) {

		if ( *items [ i ].set != sets [ i ] )
			items [ i ].mate.state->quiet = 0.0f;

		*items [ i ].set = sets [ i ];

		if ( group [ i ] == i ) {

			places [ i ] = out.count ( );
			out.emplace ( );

		}

		out [ places [ group [ i ] ] ].push ( items [ i ].mate );

	}

}
#include "graphics/grounds/grounds.h"
#include "graphics/meshes/meshes.h"
#include "graphics/wind/wind.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

uint64_t graphics::grounds_key ( const solid_batch& of, int32_t block, int32_t row ) {

	const solid_spot& spot = of.blocks [ block ].spots [ row ];
	const solid_look& look = of.blocks [ block ].looks [ row ];
	const uint64_t kinds [ 3 ] = { static_cast < uint64_t > ( spot.shape ), static_cast < uint64_t > ( spot.material ) << 8 | spot.layer, look.layers };

	return stock::hash_bytes ( spot.place, 24, stock::hash_bytes ( look.turn, 36, stock::hash_bytes ( look.color, 16, stock::hash_bytes ( look.own, 16, stock::hash_bytes ( kinds, sizeof ( kinds ) ) ) ) ) );

}

void graphics::grounds_tell ( ground_state& state, const ground_row& row ) {

	if ( state.events.count ( ) >= GROUNDS_EVENTS_MOST ) {

		state.passed += static_cast < uint64_t > ( state.events.count ( ) ) + 1;
		state.events.clear ( );

	}

	ground_event made;

	stock::bytes_copy ( made.place, row.place, 24 );
	made.radius = row.radius + grounds_reach ( state, row.material );
	state.events.push ( made );

}

bool graphics::grounds_block ( ground_state& state, const solid_batch& of, int32_t block, bool fresh ) {

	ground_block& kept = state.blocks [ block ];
	const solid_block* from = block < of.used ? &of.blocks [ block ] : nullptr;
	int32_t count = from ? from->spots.count ( ) : 0;
	int32_t before = kept.rows.count ( );
	uint64_t change = from ? from->change : 0;
	bool changed = false;

	if ( kept.change == change && before == count && kept.movers == 0 )
		return false;

	bool same = kept.change == change && before == count;

	for ( int32_t r = count; r < before; r++ ) {

		if ( kept.rows [ r ].settled )
			grounds_tell ( state, kept.rows [ r ] );

		changed = true;

	}

	kept.rows.resize ( count );
	kept.change = change;

	for ( int32_t r = 0; r < count; r++ ) {

		ground_row& row = kept.rows [ r ];
		uint64_t key = same ? row.key : grounds_key ( of, block, r );

		if ( r >= before || row.key != key ) {

			const solid_spot& spot = from->spots [ r ];

			if ( r < before && row.settled )
				grounds_tell ( state, row );

			stock::bytes_copy ( row.place, spot.place, 24 );
			row.radius = spot.radius;
			row.material = spot.material;
			row.layers = from->looks [ r ].layers;
			row.key = key;
			row.since = state.turn;
			row.settled = fresh;
			changed = true;

		} else if ( !row.settled && state.turn - row.since >= STAYS_SETTLED ) {

			row.settled = true;
			changed = true;
			grounds_tell ( state, row );

		}

	}

	return changed;

}

void graphics::grounds_sort ( ground_state& state ) {

	state.movers.clear ( );
	state.swayers.clear ( );
	state.settled = false;

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ ) {

		ground_block& block = state.blocks [ b ];

		block.movers = 0;
		block.swayers = 0;

		for ( int32_t r = 0; r < block.rows.count ( ); r++ ) {

			const ground_row& row = block.rows [ r ];
			bool sways = grounds_reach ( state, row.material ) > 0.0f;

			state.settled = state.settled || row.settled;

			if ( !row.settled ) {

				state.movers.push ( { b, r } );
				block.movers++;

			} else if ( sways ) {

				state.swayers.push ( { b, r } );
				block.swayers++;

			}

		}

	}

}

graphics::ground_state* graphics::grounds_turn ( mesh_drawer& drawer, const solid_batch* of ) {

	if ( !of )
		return nullptr;

	ground_state* found = nullptr;
	ground_state* oldest = &drawer.grounds [ 0 ];

	for ( ground_state& one : drawer.grounds ) {

		found = one.batch == of->serial && one.turn >= 0 ? &one : found;
		oldest = one.turn < oldest->turn ? &one : oldest;

	}

	bool fresh = !found;

	if ( fresh ) {

		found = oldest;
		*found = ground_state ( );
		found->batch = of->serial;

	}

	ground_state& state = *found;

	if ( state.turn == drawer.turn && state.change == of->change )
		return found;

	state.turn = drawer.turn;
	state.change = of->change;

	bool changed = fresh || state.reaches.count ( ) != of->materials.count ( );

	state.reaches.resize ( of->materials.count ( ) );

	for ( int32_t m = 0; m < of->materials.count ( ); m++ ) {

		const material_slot* look = materials_find ( drawer, of->materials [ m ] );
		float reach = look ? wind_reach ( drawer.wind, *look ) : 0.0f;

		changed = changed || state.reaches [ m ] != reach;
		state.reaches [ m ] = reach;

	}

	state.looks = stock::hash_bytes ( state.reaches.data ( ), static_cast < int64_t > ( state.reaches.count ( ) ) * 4, state.batch );

	while ( state.blocks.count ( ) < of->used )
		state.blocks.push ( ground_block ( ) );

	for ( int32_t b = 0; b < state.blocks.count ( ); b++ )
		changed = grounds_block ( state, *of, b, fresh ) || changed;

	if ( changed )
		grounds_sort ( state );

	return found;

}

float graphics::grounds_reach ( const ground_state& state, int32_t material ) {

	return material < state.reaches.count ( ) ? state.reaches [ material ] : 0.0f;

}

bool graphics::grounds_here ( const ground_part& part, int32_t block, int32_t row ) {

	const ground_row& one = part.of->blocks [ block ].rows [ row ];

	return one.radius >= part.least && ( part.whole || ( !one.settled || grounds_reach ( *part.of, one.material ) > part.texel ) == part.moving );

}

bool graphics::grounds_block_here ( const ground_part& part, int32_t block ) {

	return !part.moving || part.whole || part.of->blocks [ block ].movers + part.of->blocks [ block ].swayers > 0;

}

uint64_t graphics::grounds_touched ( const ground_state& state, const solid_cut& cut, const double* origin, shadow_kept& held ) {

	uint64_t last = state.passed + static_cast < uint64_t > ( state.events.count ( ) );

	if ( held.batch != state.batch || held.seen < state.passed || held.seen > last ) {

		held.touched = last;

	} else {

		for ( int32_t e = static_cast < int32_t > ( held.seen - state.passed ); e < state.events.count ( ); e++ ) {

			const ground_event& one = state.events [ e ];
			const float middle [ 3 ] = { static_cast < float > ( one.place [ 0 ] - origin [ 0 ] ), static_cast < float > ( one.place [ 1 ] - origin [ 1 ] ), static_cast < float > ( one.place [ 2 ] - origin [ 2 ] ) };

			if ( batches_seen ( cut, middle, one.radius ) )
				held.touched = state.passed + static_cast < uint64_t > ( e ) + 1;

		}

	}

	held.batch = state.batch;
	held.seen = last;

	return held.touched;

}

void graphics::grounds_moving ( const ground_state& state, const solid_cut& cut, const double* origin, uint32_t casters, float texel, float least, uint64_t blowing, stay_sum& sum ) {

	const stock::list < ground_spot >* const lists [ 2 ] = { &state.movers, &state.swayers };

	for ( const stock::list < ground_spot >* list : lists ) {

		for ( const ground_spot& at : *list ) {

			const ground_row& one = state.blocks [ at.block ].rows [ at.row ];
			float reach = grounds_reach ( state, one.material );
			bool blows = reach > texel;

			if ( ( one.settled && !blows ) || ( one.layers & casters ) == 0 || one.radius < least )
				continue;

			const float middle [ 3 ] = { static_cast < float > ( one.place [ 0 ] - origin [ 0 ] ), static_cast < float > ( one.place [ 1 ] - origin [ 1 ] ), static_cast < float > ( one.place [ 2 ] - origin [ 2 ] ) };

			if ( !batches_seen ( cut, middle, one.radius + reach ) )
				continue;

			sum.moving += blows ? stock::hash_bytes ( &blowing, 8, one.key ) : one.key;
			sum.movers++;

		}

	}

}
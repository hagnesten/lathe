#include "play/staying/staying.h"
#include "play/solids/solids.h"
#include "world/entities/entities.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void play::staying_above ( const world::world& in, const world::table& rows, int32_t chunk, uint32_t& stamp, bool& recent ) {

	int32_t column = world::table_column_of ( rows, in.types.parent );
	const world::table_chunk* last = nullptr;
	world::entity before;

	if ( column == TABLE_NO_COLUMN )
		return;

	const world::entity* ids = world::table_entities ( rows, chunk );

	for ( int32_t r = 0; r < rows.chunks [ chunk ].rows; r++ ) {

		world::entity parent = world::hierarchy_parent ( in, ids [ r ] );

		if ( parent == before )
			continue;

		before = parent;

		for ( int32_t deep = 0; parent.valid ( ) && deep < TRANSFORMS_DEPTH; deep++, parent = world::hierarchy_parent ( in, parent ) ) {

			const world::entity_slot* slot = world::entities_slot ( in.entities, parent );

			if ( !slot )
				break;

			const world::table& above = in.tables [ slot->table ];
			const world::table_chunk& held = above.chunks [ slot->chunk ];

			if ( &held == last )
				continue;

			last = &held;
			stamp += static_cast < uint32_t > ( held.serial ) * 2654435761u;
			solids_placed ( in, above, held, stamp, recent );

		}

	}

}

bool play::staying_moves ( const world::world& in, world::entity one, int32_t& type ) {

	const int32_t bodies [ 2 ] = { in.types.rigid_body_3d, in.types.rigid_body_2d };
	const int32_t movers [ 7 ] = { in.types.walker, in.types.thrown, in.types.nav_agent_3d, in.types.nav_agent_2d, in.types.nav_flyer_3d, in.types.follow, in.types.vehicle };

	for ( int32_t body : bodies ) {

		const uint8_t* cell = body >= 0 ? world::world_read ( in, one, body ) : nullptr;
		uint32_t kind = TYPES_BODY_STATIC;

		if ( cell )
			stock::bytes_copy ( &kind, cell, 4 );

		if ( kind == TYPES_BODY_STATIC )
			continue;

		type = body;

		return true;

	}

	for ( int32_t mover : movers ) {

		if ( mover < 0 || !world::world_has ( in, one, mover ) )
			continue;

		type = mover;

		return true;

	}

	return false;

}

bool play::staying_pushed ( const world::world& in, world::entity one, staying_push& out ) {

	world::entity at = one;

	for ( int32_t deep = 0; at.valid ( ) && deep < TRANSFORMS_DEPTH; deep++, at = world::hierarchy_parent ( in, at ) ) {

		if ( !staying_moves ( in, at, out.type ) )
			continue;

		out.by = at;

		return true;

	}

	return false;

}

stock::text play::staying_why ( const world::world& in, world::entity one, const staying_push& push ) {

	stock::writer made;

	if ( push.type < 0 )
		return stock::text ( );

	made.add ( "the " ).add ( in.types.types [ push.type ].name );

	if ( push.by == one )
		return made.add ( " on it moves it" ).take ( );

	made.add ( " on " );
	telling_write_entity ( in, push.by, made );

	return made.add ( ", which it is under, moves it" ).take ( );

}

bool play::staying_same ( const world::placed_transform& a, const world::placed_transform& b ) {

	const double away [ 3 ] = { a.position.x - b.position.x, a.position.y - b.position.y, a.position.z - b.position.z };
	const float turned [ 4 ] = { a.rotation.x - b.rotation.x, a.rotation.y - b.rotation.y, a.rotation.z - b.rotation.z, a.rotation.w - b.rotation.w };
	const float sized [ 3 ] = { a.scale.x - b.scale.x, a.scale.y - b.scale.y, a.scale.z - b.scale.z };

	for ( double one : away )
		if ( stock::abs ( one ) > STAYING_SLACK )
			return false;

	for ( float one : turned )
		if ( stock::abs ( one ) > static_cast < float > ( STAYING_SLACK ) )
			return false;

	for ( float one : sized )
		if ( stock::abs ( one ) > static_cast < float > ( STAYING_SLACK ) )
			return false;

	return true;

}

void play::staying_check ( staying_state& state, telling_state& telling, const world::world& in, int64_t tick ) {

	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < world::entity > moved;
	int32_t seen = 0;
	int32_t live = 0;

	if ( in.types.still < 0 )
		return;

	while ( world::query_each ( const_cast < world::world& > ( in ), in.types.still, walk, chunk ) ) {

		const world::table& rows = in.tables [ chunk.table_index ];
		const world::table_chunk& place = rows.chunks [ chunk.chunk ];
		staying_stamp now;
		bool recent = false;

		now.source = place.serial;
		live += chunk.count;
		solids_placed ( in, rows, place, now.stamp, recent );
		staying_above ( in, rows, chunk.chunk, now.stamp, recent );

		if ( seen == state.stamps.count ( ) )
			state.stamps.push ( staying_stamp ( ) );

		staying_stamp& held = state.stamps [ seen++ ];

		if ( held.source == now.source && held.stamp == now.stamp )
			continue;

		held = now;

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::entity_bits ( one );
			world::placed_transform at = world::transforms_world ( in, one );
			staying_one* known = state.known.find ( key );

			if ( !known ) {

				staying_one made;

				made.place = at;
				made.since = tick;
				state.known.set ( key, made );

				continue;

			}

			if ( known->told || staying_same ( known->place, at ) )
				continue;

			known->told = tick;
			moved.push ( one );

		}

	}

	while ( state.stamps.count ( ) > seen )
		state.stamps.pop ( );

	if ( !moved.empty ( ) )
		staying_tell ( telling, in, moved );

	staying_prune ( state, in, live );

}

void play::staying_tell ( telling_state& telling, const world::world& in, const stock::list < world::entity >& moved ) {

	stock::writer made;
	staying_push push;
	int32_t others = moved.count ( ) - 1;

	telling_write_entity ( in, moved [ 0 ], made );

	if ( others > 0 )
		made.add ( " and " ).number ( others ).add ( others == 1 ? " other are still" : " others are still" );
	else
		made.add ( " is still" );

	made.add ( " but moved" );

	if ( staying_pushed ( in, moved [ 0 ], push ) )
		made.add ( ": " ).add ( staying_why ( in, moved [ 0 ], push ) );

	made.add ( ". Baked light and what else was made for its place no longer fit; take still off " ).add ( others > 0 ? "them" : "it" ).add ( " or leave " ).add ( others > 0 ? "them" : "it" ).add ( " in place" );
	telling_warn ( telling, in, made.take ( ) );

}

void play::staying_prune ( staying_state& state, const world::world& in, int32_t live ) {

	if ( state.known.count ( ) <= live * 2 + STAYING_SPARE )
		return;

	stock::table < uint64_t, staying_one > kept;

	for ( int32_t i = 0; i < state.known.count ( ); i++ ) {

		world::entity one = world::entity_from_bits ( state.known.keys [ i ] );

		if ( world::entities_alive ( in.entities, one ) && world::world_has ( in, one, in.types.still ) )
			kept.set ( state.known.keys [ i ], state.known.values [ i ] );

	}

	state.known = stock::move ( kept );

}

void play::staying_forget_after ( staying_state& state, int64_t tick ) {

	stock::table < uint64_t, staying_one > kept;

	for ( int32_t i = 0; i < state.known.count ( ); i++ ) {

		staying_one one = state.known.values [ i ];

		if ( one.since > tick )
			continue;

		if ( one.told > tick )
			one.told = 0;

		kept.set ( state.known.keys [ i ], one );

	}

	state.known = stock::move ( kept );
	state.stamps.clear ( );

}

void play::staying_clear ( staying_state& state ) {

	state = staying_state ( );

}
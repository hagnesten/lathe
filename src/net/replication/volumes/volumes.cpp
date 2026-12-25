#include "net/replication/volumes/volumes.h"
#include "net/replication/messages/messages.h"
#include "play/carving/carving.h"
#include "sim/voxels/skinning/skinning.h"
#include "world/cells/cells.h"
#include "world/store/store.h"

bool net::volumes_first ( const world::world& in, world::entity one, stock::list < uint64_t >& marks ) {

	play::carving_volume what;

	if ( !play::carving_open ( in, one, what, true ) )
		return false;

	if ( world::store_size ( in.data, world::cells_handle ( what.rule.start ) ) > MESSAGES_HANDLE_MOST && ( !sim::carving_block ( what.bytes, what.cells, what.rule.kind < CHUNKS_STORED ? what.rule.kind : 0 ) || !sim::chunks_open ( what.bytes.data ( ), what.bytes.count ( ), what.grid ) ) )
		return false;

	sim::skinning_marks ( what.grid, marks );

	return true;

}

void net::volumes_look ( volume_book& of, const publisher& from, const world::world& in ) {

	int32_t hint = 0;

	if ( in.types.voxels_3d < 0 )
		return;

	for ( volume_row& one : of.rows )
		one.seen = false;

	for ( int32_t row = 0; row < from.entities.count ( ); row++ ) {

		const published& what = from.entities [ row ];
		play::carving_volume opened;
		int32_t at = -1;

		if ( !what.alive || !world::entities_alive ( in.entities, what.local ) || !world::world_has ( in, what.local, in.types.voxels_3d ) || !play::carving_look_up ( in, what.local, opened ) )
			continue;

		for ( int32_t i = 0; i < of.rows.count ( ) && at < 0; i++ )
			if ( of.rows [ ( hint + i ) % of.rows.count ( ) ].net == what.net )
				at = ( hint + i ) % of.rows.count ( );

		if ( at < 0 ) {

			at = of.rows.count ( );
			of.rows.emplace ( ).net = what.net;

			if ( !volumes_first ( in, what.local, of.rows [ at ].first ) )
				of.rows [ at ].first.clear ( );

		}

		volume_row& known = of.rows [ at ];
		uint64_t mark = play::carving_mark ( in, opened );

		hint = at + 1;
		known.seen = true;
		known.row = row;
		known.local = what.local;

		if ( known.mark == mark && !known.marks.empty ( ) )
			continue;

		known.mark = mark;

		if ( play::carving_open ( in, what.local, opened ) )
			sim::skinning_marks ( opened.grid, known.marks );

	}

	for ( int32_t i = of.rows.count ( ) - 1; i >= 0; i-- )
		if ( !of.rows [ i ].seen )
			of.rows.remove ( i );

}

void net::volumes_tell ( volume_book& of, const publisher& from, const world::world& in, int32_t slot, int32_t most, stock::list < stock::pack_writer >& out ) {

	int32_t left = most;

	out.clear ( );

	if ( slot < 0 || slot >= from.viewers.count ( ) )
		return;

	const viewer& seen = from.viewers [ slot ];

	for ( volume_row& one : of.rows ) {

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

		bool fresh = at < 0;
		stock::list < int32_t > slots;

		sim::skinning_changed ( fresh ? one.first : one.told [ at ].marks, one.marks, slots );

		if ( slots.empty ( ) || left <= 0 )
			continue;

		if ( fresh ) {

			at = one.told.count ( );
			one.told.emplace ( ).slot = slot;
			one.told [ at ].marks = one.first;
			one.told [ at ].marks.resize ( one.marks.count ( ) );

		}

		play::carving_volume opened;
		volume_told& told = one.told [ at ];
		stock::pack_writer message;
		stock::list < uint8_t > runs;
		int32_t start = 0;

		if ( !play::carving_open ( in, one.local, opened ) )
			continue;

		while ( start < slots.count ( ) && slots [ start ] < told.next )
			start++;

		message.u8 ( MESSAGES_CELLS );
		message.varint ( one.net );
		message.u8 ( fresh ? 1 : 0 );

		for ( int32_t i = 0; i < slots.count ( ) && left > 0; i++ ) {

			int32_t which = slots [ ( start + i ) % slots.count ( ) ];

			sim::chunks_pack ( opened.grid, which, runs );
			message.varint ( static_cast < uint64_t > ( which ) + 1 );
			message.varint ( static_cast < uint64_t > ( runs.count ( ) ) );
			message.raw ( runs.data ( ), runs.count ( ) );
			told.marks [ which ] = one.marks [ which ];
			told.next = which + 1;
			left -= runs.count ( ) + 4;
			of.sent++;
			of.bytes += runs.count ( ) + 4;

		}

		message.varint ( 0 );
		message.finish ( );
		out.push ( stock::move ( message ) );

	}

}

bool net::volumes_take ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size ) {

	stock::pack_reader reader ( bytes, size );
	play::carving_volume what;
	stock::list < uint8_t > runs;
	stock::list < int32_t > slots;
	uint8_t kinds [ CHUNKS_CELLS ];

	if ( reader.u8 ( ) != MESSAGES_CELLS )
		return false;

	uint64_t net = reader.varint ( );
	uint8_t fresh = reader.u8 ( );
	mirrored* known = reader.failed || net > 0xFFFFFFFFull ? nullptr : mirror_find ( of, static_cast < uint32_t > ( net ), false );

	if ( !known || !known->spawned || !world::entities_alive ( in.entities, known->local ) || !play::carving_open ( in, known->local, what, fresh != 0 ) )
		return false;

	for ( ;; ) {

		uint64_t slot = reader.varint ( );

		if ( reader.failed || slot > static_cast < uint64_t > ( sim::chunks_count ( what.grid ) ) )
			return false;

		if ( slot == 0 )
			break;

		uint64_t length = reader.varint ( );

		if ( reader.failed || length > CHUNKS_CELLS * 2 )
			return false;

		runs.resize ( static_cast < int32_t > ( length ) );

		if ( !reader.raw ( runs.data ( ), runs.count ( ) ) || !sim::chunks_unwrap ( runs.data ( ), runs.count ( ), kinds ) )
			return false;

		if ( sim::chunks_left ( what.grid ) == 0 && ( !sim::chunks_grow ( what.bytes, what.grid.head->used + CHUNKS_SIDE ) || !sim::chunks_open ( what.bytes.data ( ), what.bytes.count ( ), what.grid ) ) )
			return false;

		if ( !sim::chunks_replace ( what.grid, static_cast < int32_t > ( slot ) - 1, kinds ) )
			return false;

		slots.push ( static_cast < int32_t > ( slot ) - 1 );

	}

	sim::chunks_mark ( what.grid, slots.data ( ), slots.count ( ) );

	return play::carving_keep ( in, known->local, what );

}
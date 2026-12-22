#include "net/peers/worlds/worlds.h"
#include "net/replication/messages/messages.h"
#include "world/binary/binary.h"
#include "world/reels/reels.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void net::worlds_copy ( const world::world& from, peer_world& out ) {

	out.tables.clear ( );
	out.bytes.clear ( );
	out.looks = from.looks;

	for ( const world::table& rows : from.tables ) {

		peer_table made;

		made.types = rows.types;

		for ( const world::table_chunk& chunk : rows.chunks )
			made.chunks.push ( { chunk.rows, chunk.written } );

		out.tables.push ( stock::move ( made ) );

	}

	world::binary_write ( from, out.bytes );

}

bool net::worlds_write ( const peer_world& of, stock::pack_writer& out ) {

	stock::pack_writer body;
	stock::list < uint8_t > packed;

	body.varint ( static_cast < uint64_t > ( of.tables.count ( ) ) );

	for ( const peer_table& rows : of.tables ) {

		body.varint ( static_cast < uint64_t > ( rows.types.count ( ) ) );

		for ( int32_t type : rows.types )
			body.varint ( static_cast < uint64_t > ( type ) );

		body.varint ( static_cast < uint64_t > ( rows.chunks.count ( ) ) );

		for ( const peer_chunk& chunk : rows.chunks ) {

			body.varint ( static_cast < uint64_t > ( chunk.rows ) );

			for ( uint64_t written : chunk.written )
				body.varint ( written );

		}

	}

	body.varint ( static_cast < uint64_t > ( of.looks.count ( ) ) );

	for ( const world::look& one : of.looks ) {

		body.u64 ( one.key );
		body.varint ( one.tick );

	}

	body.raw ( of.bytes.data ( ), of.bytes.count ( ) );
	body.finish ( );

	if ( !stock::deflate ( body.bytes.data ( ), body.bytes.count ( ), packed, stock::deflate_level::FAST ) )
		return false;

	out.u8 ( MESSAGES_PEER_WORLD );
	out.varint ( static_cast < uint64_t > ( of.last.tick ) );
	frames_put ( of.last, nullptr, out );
	out.varint ( static_cast < uint64_t > ( body.bytes.count ( ) ) );
	out.varint ( static_cast < uint64_t > ( packed.count ( ) ) );
	out.raw ( packed.data ( ), packed.count ( ) );
	out.finish ( );

	return true;

}

bool net::worlds_read ( stock::pack_reader& in, const net_catalog& catalog, peer_world& out ) {

	bool given = in.u8 ( ) == MESSAGES_PEER_WORLD;
	stock::list < uint8_t > packed;
	stock::list < uint8_t > body;

	out = peer_world ( );
	out.last.tick = static_cast < int64_t > ( in.varint ( ) );

	if ( !given || in.failed || out.last.tick < 0 || out.last.tick > FRAMES_TICK_MOST || !frames_take ( in, catalog, nullptr, out.last ) )
		return false;

	uint64_t size = in.varint ( );
	uint64_t squeezed = in.varint ( );

	if ( in.failed || size == 0 || size > REELS_STATE_MOST || squeezed > static_cast < uint64_t > ( in.left_bytes ( ) ) )
		return false;

	packed.resize ( static_cast < int32_t > ( squeezed ) );
	in.raw ( packed.data ( ), packed.count ( ) );

	if ( stock::inflate ( packed.data ( ), packed.count ( ), body, static_cast < int64_t > ( size ) ) != stock::inflate_error::NONE || body.count ( ) != static_cast < int32_t > ( size ) )
		return false;

	stock::pack_reader reader ( body.data ( ), body.count ( ) );
	uint64_t tables = reader.varint ( );
	uint64_t chunks_left = WORLDS_CHUNKS_MOST;

	if ( reader.failed || tables > WORLDS_TABLES_MOST )
		return false;

	for ( uint64_t t = 0; t < tables; t++ ) {

		peer_table made;
		uint64_t types = reader.varint ( );

		if ( reader.failed || types > WORLD_TYPES_MOST )
			return false;

		for ( uint64_t i = 0; i < types; i++ )
			made.types.push ( static_cast < int32_t > ( reader.varint ( ) & 0x7FFFFFFF ) );

		uint64_t chunks = reader.varint ( );

		if ( reader.failed || chunks > chunks_left )
			return false;

		chunks_left -= chunks;

		for ( uint64_t c = 0; c < chunks; c++ ) {

			peer_chunk chunk;

			chunk.rows = static_cast < int32_t > ( reader.varint ( ) & 0x7FFFFFFF );

			for ( uint64_t i = 0; i < types; i++ )
				chunk.written.push ( reader.varint ( ) );

			if ( reader.failed )
				return false;

			made.chunks.push ( stock::move ( chunk ) );

		}

		out.tables.push ( stock::move ( made ) );

	}

	uint64_t looks = reader.varint ( );

	if ( reader.failed || looks > WORLDS_LOOKS_MOST )
		return false;

	for ( uint64_t i = 0; i < looks; i++ ) {

		world::look one;

		one.key = reader.u64 ( );
		one.tick = reader.varint ( );
		out.looks.push ( one );

	}

	out.bytes.resize ( reader.left_bytes ( ) );

	return reader.raw ( out.bytes.data ( ), out.bytes.count ( ) );

}

bool net::worlds_load ( const peer_world& from, world::world& into, stock::text& why ) {

	for ( world::table& rows : into.tables )
		world::table_release ( rows );

	world::world_tables_cut ( into, 0 );
	world::world_replaced ( into );

	for ( const peer_table& rows : from.tables ) {

		for ( int32_t i = 0; i < rows.types.count ( ); i++ ) {

			if ( world::types_at ( into.types, rows.types [ i ] ) && ( i == 0 || rows.types [ i ] > rows.types [ i - 1 ] ) )
				continue;

			why = stock::text ( "the server's world has parts this game does not know" );

			return false;

		}

		if ( world::world_table_for ( into, rows.types.data ( ), rows.types.count ( ) ) != into.tables.count ( ) - 1 ) {

			why = stock::text ( "the server's world is damaged" );

			return false;

		}

	}

	if ( !world::binary_read ( into, from.bytes.data ( ), from.bytes.count ( ), why ) )
		return false;

	for ( int32_t t = 0; t < from.tables.count ( ); t++ ) {

		if ( into.tables.count ( ) == from.tables.count ( ) && worlds_place ( from.tables [ t ], t, into ) )
			continue;

		why = stock::text ( "the server's world is damaged" );

		return false;

	}

	world::world_looks_take ( into, from.looks );

	return true;

}

bool net::worlds_place ( const peer_table& from, int32_t index, world::world& into ) {

	world::table& rows = into.tables [ index ];
	stock::list < world::table_chunk > read = stock::move ( rows.chunks );
	int32_t chunk = 0;
	int32_t row = 0;
	int64_t wanted = 0;
	bool fits = true;

	for ( const peer_chunk& one : from.chunks ) {

		wanted += one.rows;
		fits = fits && one.rows <= rows.capacity;

	}

	fits = fits && wanted == rows.rows;
	rows.chunks.clear ( );

	for ( int32_t c = 0; c < from.chunks.count ( ) && fits; c++ ) {

		int32_t made = world::table_chunk_make ( rows, into.tick );

		if ( made < 0 ) {

			fits = false;

			break;

		}

		world::table_chunk& place = rows.chunks [ made ];

		place.rows = from.chunks [ c ].rows;
		place.written = from.chunks [ c ].written;

		for ( int32_t r = 0; r < place.rows; r++, row++ ) {

			for ( ; row >= read [ chunk ].rows; chunk++ )
				row = 0;

			const uint8_t* source = read [ chunk ].memory;
			world::entity who = reinterpret_cast < const world::entity* > ( source ) [ row ];
			world::entity_slot* slot = world::entities_slot ( into.entities, who );

			world::table_entities ( rows, made ) [ r ] = who;
			slot->chunk = made;
			slot->row = r;

			for ( const world::table_column& column : rows.columns )
				stock::bytes_copy ( place.memory + column.offset + static_cast < int64_t > ( column.size ) * r, source + column.offset + static_cast < int64_t > ( column.size ) * row, column.size );

		}

	}

	for ( world::table_chunk& one : read )
		stock::release ( one.block );

	return fits;

}

stock::text net::worlds_differ ( const world::world& in, const peer_world& mine, const peer_world& theirs ) {

	world::world a;
	world::world b;
	stock::text why;

	a.types = in.types;
	b.types = in.types;

	if ( !worlds_load ( mine, a, why ) || !worlds_load ( theirs, b, why ) )
		return why;

	return worlds_name ( a, b );

}

stock::text net::worlds_name ( const world::world& a, const world::world& b ) {

	stock::writer said;
	int32_t named = 0;

	if ( a.entities.alive != b.entities.alive )
		said.number ( a.entities.alive ).add ( " entities instead of " ).number ( b.entities.alive );

	for ( int32_t type = 0; type < a.types.types.count ( ); type++ ) {

		const world::type_record& record = a.types.types [ type ];
		int32_t cells = 0;

		if ( record.clock != world::type_clock::TICK || type == a.types.network || type == a.types.input )
			continue;

		if ( record.role == world::type_role::RESOURCE ) {

			const uint8_t* x = world::resource_read ( a, type );
			const uint8_t* y = world::resource_read ( b, type );

			cells = !x != !y || ( x && !world::snapshot_same_cell ( record, x, y ) ) ? 1 : 0;

		} else if ( record.role == world::type_role::COMPONENT ) {

			for ( int32_t i = 0; i < a.entities.slots.count ( ); i++ ) {

				world::entity one = { static_cast < uint32_t > ( i ), a.entities.slots [ i ].generation };
				const uint8_t* x = a.entities.slots [ i ].alive ? world::world_read ( a, one, type ) : nullptr;
				const uint8_t* y = x && world::entities_alive ( b.entities, one ) ? world::world_read ( b, one, type ) : nullptr;

				cells += x && ( !y || !world::snapshot_same_cell ( record, x, y ) ) ? 1 : 0;

			}

		}

		if ( cells == 0 || ++named > WORLDS_NAMED_MOST )
			continue;

		said.add ( said.size ( ) > 0 ? ", " : "" ).add ( record.name );

		if ( record.role == world::type_role::COMPONENT )
			said.add ( " of " ).number ( cells ).add ( cells == 1 ? " entity" : " entities" );

	}

	if ( named > WORLDS_NAMED_MOST )
		said.add ( " and " ).number ( named - WORLDS_NAMED_MOST ).add ( " more" );

	return said.size ( ) > 0 ? said.take ( ) : stock::text ( "the order things are kept in" );

}
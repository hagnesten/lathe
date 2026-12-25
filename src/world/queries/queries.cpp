#include "world/queries/queries.h"

bool world::query_add ( query& into, int32_t type, query_access access ) {

	if ( into.terms.count ( ) >= QUERY_TERMS_MOST || type < 0 )
		return false;

	for ( const query_term& term : into.terms )
		if ( term.type == type )
			return false;

	into.terms.push ( query_term { type, access } );
	into.tables.clear ( );
	into.tables_seen = 0;

	return true;

}

void world::query_keep ( world& in, query& of, uint64_t key ) {

	for ( const query_term& term : of.terms ) {

		if ( term.access != query_access::CHANGED )
			continue;

		of.look = 0;

		while ( of.look < in.looks.count ( ) && in.looks [ of.look ].key != key )
			of.look++;

		if ( of.look == in.looks.count ( ) )
			in.looks.push ( { key, 0 } );

		return;

	}

}

bool world::query_matches ( const world& in, const table& rows, const query& of ) {

	bool resting = of.resting;

	for ( const query_term& term : of.terms ) {

		bool held = table_column_of ( rows, term.type ) != TABLE_NO_COLUMN;

		if ( held == ( term.access == query_access::WITHOUT ) )
			return false;

		resting = resting || term.type == in.types.resting || term.type == in.types.switched_off;

	}

	return resting || !world_rests ( in, rows );

}

void world::query_update ( const world& in, query& of ) {

	if ( of.edition != in.edition ) {

		of.tables.clear ( );
		of.tables_seen = 0;
		of.edition = in.edition;

	}

	for ( ; of.tables_seen < in.tables.count ( ); of.tables_seen++ )
		if ( query_matches ( in, in.tables [ of.tables_seen ], of ) )
			of.tables.push ( of.tables_seen );

}

bool world::query_fresh ( const world& in, const query& of, const table& rows, const table_chunk& place ) {

	uint64_t since = stock::min ( of.look != QUERY_LOOK_NONE ? in.looks [ of.look ].tick : of.last_run, in.tick );

	for ( const query_term& term : of.terms )
		if ( term.access == query_access::CHANGED && place.written [ table_column_of ( rows, term.type ) ] <= since )
			return false;

	return true;

}

void world::query_fill ( world& in, const query& of, int32_t index, int32_t chunk, query_chunk& out ) {

	table& rows = in.tables [ index ];
	table_chunk& place = rows.chunks [ chunk ];

	out = query_chunk ( );
	out.table_index = index;
	out.chunk = chunk;
	out.count = place.rows;
	out.ids = table_entities ( rows, chunk );

	for ( int32_t t = 0; t < of.terms.count ( ); t++ ) {

		const query_term& term = of.terms [ t ];

		if ( term.access == query_access::WITHOUT )
			continue;

		int32_t column = table_column_of ( rows, term.type );

		if ( rows.columns [ column ].size > 0 )
			out.arrays [ t ] = place.memory + rows.columns [ column ].offset;

		if ( term.access == query_access::WRITE ) {

			table_mark ( place, column, in.tick );
			place.touched [ column ] = stamps_touch ( in.stamps, term.type );

		}

	}

}

void world::query_cut ( const world& in, const query& of, query_chunk& block, int32_t first, int32_t count ) {

	const table& rows = in.tables [ block.table_index ];

	for ( int32_t t = 0; t < of.terms.count ( ); t++ )
		if ( block.arrays [ t ] )
			block.arrays [ t ] += static_cast < int64_t > ( first ) * rows.columns [ table_column_of ( rows, of.terms [ t ].type ) ].size;

	block.ids += first;
	block.first += first;
	block.count = count;

}

bool world::query_next ( world& in, query& of, query_walk& walk, query_chunk& out ) {

	if ( walk.table_at == 0 && walk.chunk_at == 0 )
		query_update ( in, of );

	while ( walk.table_at < of.tables.count ( ) ) {

		int32_t index = of.tables [ walk.table_at ];
		table& rows = in.tables [ index ];

		if ( walk.chunk_at >= rows.chunks.count ( ) ) {

			walk.table_at++;
			walk.chunk_at = 0;

			continue;

		}

		int32_t chunk = walk.chunk_at++;
		table_chunk& place = rows.chunks [ chunk ];

		if ( place.rows == 0 )
			continue;

		if ( !query_fresh ( in, of, rows, place ) )
			continue;

		query_fill ( in, of, index, chunk, out );

		return true;

	}

	return false;

}

int32_t world::query_find ( world& in, const query& of, entity which, query_chunk& out ) {

	const entity_slot* slot = entities_slot ( in.entities, which );

	if ( !slot || slot->table < 0 )
		return -1;

	const table& rows = in.tables [ slot->table ];

	if ( !query_matches ( in, rows, of ) || !query_fresh ( in, of, rows, rows.chunks [ slot->chunk ] ) )
		return -1;

	query_fill ( in, of, slot->table, slot->chunk, out );

	return slot->row;

}

bool world::query_each ( world& in, int32_t type, query_walk& walk, query_chunk& out ) {

	for ( ; walk.table_at < in.tables.count ( ); walk.table_at++, walk.chunk_at = 0 ) {

		table& rows = in.tables [ walk.table_at ];

		if ( rows.rows == 0 || table_column_of ( rows, type ) == TABLE_NO_COLUMN || world_rests ( in, rows ) )
			continue;

		while ( walk.chunk_at < rows.chunks.count ( ) ) {

			int32_t chunk = walk.chunk_at++;

			if ( rows.chunks [ chunk ].rows == 0 )
				continue;

			out = query_chunk ( );
			out.table_index = walk.table_at;
			out.chunk = chunk;
			out.count = rows.chunks [ chunk ].rows;
			out.ids = table_entities ( rows, chunk );

			return true;

		}

	}

	return false;

}

void world::query_finish ( world& in, query& of ) {

	of.last_run = in.tick;

	if ( of.look != QUERY_LOOK_NONE )
		in.looks [ of.look ].tick = in.tick;

}

int32_t world::query_count ( world& in, query& of ) {

	int32_t total = 0;

	query_update ( in, of );

	for ( int32_t index : of.tables )
		total += in.tables [ index ].rows;

	return total;

}
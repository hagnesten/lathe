#include "sim/voxels/chunks/chunks.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

int64_t sim::chunks_bytes ( int32_t across, int32_t up, int32_t deep, int32_t room ) {

	return static_cast < int64_t > ( sizeof ( chunk_head ) ) + static_cast < int64_t > ( across ) * up * deep * 4 + static_cast < int64_t > ( room ) * static_cast < int64_t > ( sizeof ( chunk ) );

}

bool sim::chunks_fits ( int32_t across, int32_t up, int32_t deep ) {

	return across > 0 && up > 0 && deep > 0 && across <= CHUNKS_MOST && up <= CHUNKS_MOST && deep <= CHUNKS_MOST;

}

bool sim::chunks_clear ( stock::list < uint8_t >& bytes, int32_t across, int32_t up, int32_t deep, int32_t room ) {

	chunk_head head;

	bytes.clear ( );

	if ( !chunks_fits ( across, up, deep ) || room < 0 || room > across * up * deep )
		return false;

	head.across = across;
	head.up = up;
	head.deep = deep;
	head.room = room;
	head.mark = stock::hash_bytes ( &head, 3 * sizeof ( int32_t ) );
	bytes.resize ( static_cast < int32_t > ( chunks_bytes ( across, up, deep, room ) ) );
	stock::bytes_zero ( bytes.data ( ), bytes.count ( ) );
	stock::bytes_copy ( bytes.data ( ), &head, sizeof ( head ) );

	return true;

}

bool sim::chunks_open ( uint8_t* bytes, int64_t size, chunk_grid& out ) {

	static_assert ( sizeof ( chunk_head ) == 40 && sizeof ( chunk ) == 4616, "a saved volume has no padding" );

	out = chunk_grid ( );

	if ( !bytes || size < static_cast < int64_t > ( sizeof ( chunk_head ) ) )
		return false;

	chunk_head* head = reinterpret_cast < chunk_head* > ( bytes );

	if ( !chunks_fits ( head->across, head->up, head->deep ) || head->room < 0 || head->room > head->across * head->up * head->deep || head->used < 0 || head->used > head->room )
		return false;

	if ( size != chunks_bytes ( head->across, head->up, head->deep, head->room ) )
		return false;

	out.head = head;
	out.table = reinterpret_cast < uint32_t* > ( bytes + sizeof ( chunk_head ) );
	out.chunks = reinterpret_cast < chunk* > ( out.table + chunks_count ( out ) );

	return true;

}

bool sim::chunks_grow ( stock::list < uint8_t >& bytes, int32_t more ) {

	chunk_grid grid;

	if ( !chunks_open ( bytes.data ( ), bytes.count ( ), grid ) )
		return false;

	int32_t lacks = more - chunks_left ( grid );

	if ( lacks <= 0 )
		return true;

	int32_t room = stock::min ( grid.head->room + lacks, chunks_count ( grid ) );
	int32_t before = bytes.count ( );

	grid.head->room = room;
	bytes.resize ( static_cast < int32_t > ( chunks_bytes ( grid.head->across, grid.head->up, grid.head->deep, room ) ) );
	stock::bytes_zero ( bytes.data ( ) + before, bytes.count ( ) - before );

	return true;

}

int32_t sim::chunks_count ( const chunk_grid& of ) {

	return of.head->across * of.head->up * of.head->deep;

}

int32_t sim::chunks_left ( const chunk_grid& of ) {

	int32_t left = of.head->room - of.head->used;

	for ( int32_t at = of.head->free; at != CHUNKS_NONE; at = of.chunks [ at ].next )
		left++;

	return left;

}

int32_t sim::chunks_slot ( const chunk_grid& of, int32_t x, int32_t y, int32_t z ) {

	return ( y * of.head->deep + z ) * of.head->across + x;

}

bool sim::chunks_inside ( const chunk_grid& of, int32_t x, int32_t y, int32_t z ) {

	return x >= 0 && y >= 0 && z >= 0 && x < of.head->across * CHUNKS_SIDE && y < of.head->up * CHUNKS_SIDE && z < of.head->deep * CHUNKS_SIDE;

}

int32_t sim::chunks_need ( const chunk_grid& of, chunk_place low, chunk_place high ) {

	int32_t need = 0;

	low = { stock::max ( low.x, 0 ) / CHUNKS_SIDE, stock::max ( low.y, 0 ) / CHUNKS_SIDE, stock::max ( low.z, 0 ) / CHUNKS_SIDE };
	high = { high.x < 0 ? -1 : stock::min ( high.x / CHUNKS_SIDE, of.head->across - 1 ), high.y < 0 ? -1 : stock::min ( high.y / CHUNKS_SIDE, of.head->up - 1 ), high.z < 0 ? -1 : stock::min ( high.z / CHUNKS_SIDE, of.head->deep - 1 ) };

	for ( int32_t y = low.y; y <= high.y; y++ )
		for ( int32_t z = low.z; z <= high.z; z++ )
			for ( int32_t x = low.x; x <= high.x; x++ )
				need += of.table [ chunks_slot ( of, x, y, z ) ] < CHUNKS_STORED ? 1 : 0;

	return need;

}

const sim::chunk* sim::chunks_stored ( const chunk_grid& of, int32_t slot ) {

	return of.table [ slot ] < CHUNKS_STORED ? nullptr : of.chunks + ( of.table [ slot ] - CHUNKS_STORED );

}

uint32_t sim::chunks_kind ( const chunk_grid& of, int32_t x, int32_t y, int32_t z ) {

	if ( !chunks_inside ( of, x, y, z ) )
		return 0;

	int32_t slot = chunks_slot ( of, x / CHUNKS_SIDE, y / CHUNKS_SIDE, z / CHUNKS_SIDE );
	const chunk* held = chunks_stored ( of, slot );

	if ( !held )
		return of.table [ slot ];

	return held->kinds [ ( ( y % CHUNKS_SIDE ) * CHUNKS_SIDE + z % CHUNKS_SIDE ) * CHUNKS_SIDE + x % CHUNKS_SIDE ];

}

uint32_t sim::chunks_row ( const chunk_grid& of, int32_t slot, int32_t row ) {

	const chunk* held = chunks_stored ( of, slot );

	if ( held )
		return held->rows [ row ];

	return of.table [ slot ] ? CHUNKS_ROW_FULL : 0;

}

int32_t sim::chunks_solid ( const chunk_grid& of, int32_t slot ) {

	const chunk* held = chunks_stored ( of, slot );

	if ( held )
		return held->solid;

	return of.table [ slot ] ? CHUNKS_CELLS : 0;

}

sim::chunk* sim::chunks_unpack ( chunk_grid& of, int32_t slot ) {

	uint32_t kind = of.table [ slot ];
	int32_t at = of.head->free;

	if ( kind >= CHUNKS_STORED )
		return of.chunks + ( kind - CHUNKS_STORED );

	if ( at != CHUNKS_NONE )
		of.head->free = of.chunks [ at ].next;
	else if ( of.head->used < of.head->room )
		at = of.head->used++;
	else
		return nullptr;

	chunk& made = of.chunks [ at ];

	for ( uint16_t& row : made.rows )
		row = kind ? static_cast < uint16_t > ( CHUNKS_ROW_FULL ) : 0;

	for ( uint8_t& cell : made.kinds )
		cell = static_cast < uint8_t > ( kind );

	made.solid = kind ? CHUNKS_CELLS : 0;
	made.next = CHUNKS_NONE;
	of.table [ slot ] = CHUNKS_STORED + static_cast < uint32_t > ( at );

	return &made;

}

void sim::chunks_put ( chunk_grid& of, chunk& into, int32_t cell, uint32_t kind ) {

	uint32_t bit = 1u << ( cell % CHUNKS_SIDE );
	uint16_t& row = into.rows [ cell / CHUNKS_SIDE ];
	int32_t more = ( kind ? 1 : 0 ) - ( row & bit ? 1 : 0 );

	into.kinds [ cell ] = static_cast < uint8_t > ( kind );
	row = static_cast < uint16_t > ( kind ? row | bit : row & ~bit );
	into.solid += more;
	of.head->solid += more;

}

void sim::chunks_settle ( chunk_grid& of, int32_t slot ) {

	const chunk* held = chunks_stored ( of, slot );

	if ( !held || ( held->solid > 0 && held->solid < CHUNKS_CELLS ) )
		return;

	for ( uint8_t cell : held->kinds )
		if ( cell != held->kinds [ 0 ] )
			return;

	int32_t at = static_cast < int32_t > ( of.table [ slot ] - CHUNKS_STORED );
	chunk& gone = of.chunks [ at ];

	of.table [ slot ] = gone.kinds [ 0 ];
	stock::bytes_zero ( &gone, sizeof ( gone ) );
	gone.next = of.head->free;
	of.head->free = at;

}

bool sim::chunks_set ( chunk_grid& of, int32_t x, int32_t y, int32_t z, uint32_t kind ) {

	if ( !chunks_inside ( of, x, y, z ) || kind >= CHUNKS_STORED )
		return false;

	if ( chunks_kind ( of, x, y, z ) == kind )
		return true;

	int32_t slot = chunks_slot ( of, x / CHUNKS_SIDE, y / CHUNKS_SIDE, z / CHUNKS_SIDE );
	bool whole = !chunks_stored ( of, slot );
	chunk* held = chunks_unpack ( of, slot );

	if ( !held )
		return false;

	chunks_put ( of, *held, ( ( y % CHUNKS_SIDE ) * CHUNKS_SIDE + z % CHUNKS_SIDE ) * CHUNKS_SIDE + x % CHUNKS_SIDE, kind );

	const int32_t said [ 4 ] = { x, y, z, static_cast < int32_t > ( kind ) };

	of.head->mark = stock::hash_bytes ( said, sizeof ( said ), of.head->mark );

	if ( !whole )
		chunks_settle ( of, slot );

	return true;

}

void sim::chunks_mark ( chunk_grid& of, const int32_t* slots, int32_t count ) {

	uint64_t made = of.head->mark;

	for ( int32_t i = 0; i < count; i++ ) {

		const chunk* held = chunks_stored ( of, slots [ i ] );

		made = stock::hash_bytes ( slots + i, sizeof ( int32_t ), made );
		made = held ? stock::hash_bytes ( held->kinds, CHUNKS_CELLS, made ) : stock::hash_bytes ( of.table + slots [ i ], sizeof ( uint32_t ), made );

	}

	of.head->mark = made;

}

void sim::chunks_tally ( const chunk_grid& of, int32_t* out ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( CHUNKS_STORED ); i++ )
		out [ i ] = 0;

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ ) {

		const chunk* held = chunks_stored ( of, slot );

		if ( !held ) {

			out [ of.table [ slot ] ] += CHUNKS_CELLS;

			continue;

		}

		for ( uint8_t cell : held->kinds )
			out [ cell ]++;

	}

}

uint64_t sim::chunks_hash ( const chunk_grid& of ) {

	uint64_t made = stock::hash_bytes ( of.head, 3 * sizeof ( int32_t ) );

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ ) {

		const chunk* held = chunks_stored ( of, slot );

		made = held ? stock::hash_bytes ( held->kinds, CHUNKS_CELLS, made ) : stock::hash_bytes ( of.table + slot, sizeof ( uint32_t ), made );

	}

	return made;

}

void sim::chunks_run ( uint32_t kind, uint32_t count, stock::list < uint8_t >& out ) {

	if ( !count )
		return;

	out.push ( static_cast < uint8_t > ( kind ) );

	for ( ; count > 0x7Fu; count >>= 7 )
		out.push ( static_cast < uint8_t > ( 0x80u | ( count & 0x7Fu ) ) );

	out.push ( static_cast < uint8_t > ( count ) );

}

bool sim::chunks_replace ( chunk_grid& of, int32_t slot, const uint8_t* kinds ) {

	chunk* held = slot >= 0 && slot < chunks_count ( of ) ? chunks_unpack ( of, slot ) : nullptr;

	if ( !held )
		return false;

	for ( int32_t cell = 0; cell < CHUNKS_CELLS; cell++ )
		chunks_put ( of, *held, cell, kinds [ cell ] );

	chunks_settle ( of, slot );

	return true;

}

void sim::chunks_pack ( const chunk_grid& of, int32_t slot, stock::list < uint8_t >& out ) {

	const chunk* held = chunks_stored ( of, slot );
	uint32_t count = 0;

	out.clear ( );

	if ( !held ) {

		chunks_run ( of.table [ slot ], CHUNKS_CELLS, out );

		return;

	}

	for ( int32_t cell = 0; cell < CHUNKS_CELLS; cell++ ) {

		count++;

		if ( cell + 1 < CHUNKS_CELLS && held->kinds [ cell + 1 ] == held->kinds [ cell ] )
			continue;

		chunks_run ( held->kinds [ cell ], count, out );
		count = 0;

	}

}

bool sim::chunks_unwrap ( const uint8_t* from, int32_t size, uint8_t* kinds ) {

	int32_t cell = 0;

	for ( int32_t at = 0; at < size; ) {

		uint8_t kind = from [ at++ ];
		uint32_t count = 0;
		uint8_t part = 0x80u;

		for ( uint32_t shift = 0; part & 0x80u; shift += 7 ) {

			if ( at >= size || shift > 14 )
				return false;

			part = from [ at++ ];
			count |= static_cast < uint32_t > ( part & 0x7Fu ) << shift;

		}

		if ( count == 0 || count > static_cast < uint32_t > ( CHUNKS_CELLS - cell ) )
			return false;

		for ( uint32_t i = 0; i < count; i++ )
			kinds [ cell++ ] = kind;

	}

	return cell == CHUNKS_CELLS;

}

void sim::chunks_write ( const chunk_grid& of, stock::list < uint8_t >& out ) {

	uint32_t kind = 0;
	uint32_t count = 0;

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( of.head ), CHUNKS_RUNS_HEAD );

	auto add = [ & ] ( uint32_t which, uint32_t more ) {

		if ( which != kind ) {

			chunks_run ( kind, count, out );
			kind = which;
			count = 0;

		}

		count += more;

	};

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ ) {

		const chunk* held = chunks_stored ( of, slot );

		if ( !held ) {

			add ( of.table [ slot ], CHUNKS_CELLS );

			continue;

		}

		for ( uint8_t cell : held->kinds )
			add ( cell, 1 );

	}

	chunks_run ( kind, count, out );

}

bool sim::chunks_read ( const uint8_t* from, int32_t size, stock::list < uint8_t >& bytes ) {

	int32_t sides [ 3 ] = { };
	chunk_grid grid;
	uint32_t kind = 0;
	uint32_t count = 0;
	int32_t at = CHUNKS_RUNS_HEAD;

	bytes.clear ( );

	if ( !from || size < CHUNKS_RUNS_HEAD )
		return false;

	stock::bytes_copy ( sides, from, CHUNKS_RUNS_HEAD );

	if ( !chunks_clear ( bytes, sides [ 0 ], sides [ 1 ], sides [ 2 ], 0 ) )
		return false;

	auto next = [ & ] ( ) {

		uint32_t shift = 0;

		if ( at >= size )
			return false;

		kind = from [ at++ ];

		while ( at < size && shift < 35 ) {

			uint8_t part = from [ at++ ];

			count |= static_cast < uint32_t > ( part & 0x7Fu ) << shift;
			shift += 7;

			if ( !( part & 0x80u ) )
				return count > 0;

		}

		return false;

	};

	int32_t slots = sides [ 0 ] * sides [ 1 ] * sides [ 2 ];
	int32_t mixed = 0;

	for ( int32_t slot = 0; slot < slots; slot++ ) {

		if ( !count && !next ( ) )
			return false;

		if ( count >= CHUNKS_CELLS ) {

			count -= CHUNKS_CELLS;

			continue;

		}

		mixed++;

		for ( uint32_t left = CHUNKS_CELLS; left; ) {

			if ( !count && !next ( ) )
				return false;

			uint32_t part = stock::min ( left, count );

			left -= part;
			count -= part;

		}

	}

	if ( count || at != size || !chunks_grow ( bytes, mixed ) || !chunks_open ( bytes.data ( ), bytes.count ( ), grid ) )
		return false;

	at = CHUNKS_RUNS_HEAD;

	for ( int32_t slot = 0; slot < slots; slot++ ) {

		if ( !count && !next ( ) )
			return false;

		if ( count >= CHUNKS_CELLS ) {

			grid.table [ slot ] = kind;
			grid.head->solid += kind ? CHUNKS_CELLS : 0;
			count -= CHUNKS_CELLS;

			continue;

		}

		chunk* held = chunks_unpack ( grid, slot );

		for ( int32_t cell = 0; cell < CHUNKS_CELLS; cell++ ) {

			if ( !count && !next ( ) )
				return false;

			if ( kind )
				chunks_put ( grid, *held, cell, kind );

			count--;

		}

		chunks_settle ( grid, slot );

	}

	grid.head->mark = stock::hash_bytes ( from, size );

	return true;

}
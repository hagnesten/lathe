#include "code/compile/link/pdb/hashes/hashes.h"
#include "stock/codecs/crc/crc.h"
#include "stock/containers/sorting/sorting.h"

uint32_t code::hashes_text ( const char* letters, int32_t size ) {

	const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( letters );
	uint32_t hash = 0;

	for ( ; size >= 4; size -= 4, bytes += 4 )
		hash ^= coff_get32 ( bytes );

	if ( size >= 2 ) {

		hash ^= coff_get16 ( bytes );
		bytes += 2;
		size -= 2;

	}

	if ( size == 1 )
		hash ^= *bytes;

	hash |= 0x20202020u;
	hash ^= hash >> 11;
	return hash ^ hash >> 16;

}

uint32_t code::hashes_record ( const uint8_t* bytes, int32_t size ) {

	return ~stock::crc32 ( bytes, size, 0xFFFFFFFFu );

}

uint32_t code::hashes_name ( hashes_names& names, const stock::text& name ) {

	const uint32_t* found = names.known.find ( name );

	if ( names.letters.empty ( ) )
		names.letters.push ( 0 );

	if ( name.empty ( ) || found )
		return found ? *found : 0;

	uint32_t made = static_cast < uint32_t > ( names.letters.count ( ) );

	names.known.set ( name, made );
	names.starts.push ( made );
	names.letters.add ( reinterpret_cast < const uint8_t* > ( name.get ( ) ), name.size ( ) + 1 );
	return made;

}

void code::hashes_write_names ( const hashes_names& names, stock::list < uint8_t >& out ) {

	stock::list < uint32_t > slots;
	uint32_t count = static_cast < uint32_t > ( names.starts.count ( ) + names.starts.count ( ) / 2 + 1 );

	slots.fill ( static_cast < int32_t > ( count ), 0 );

	for ( uint32_t start : names.starts ) {

		const char* name = reinterpret_cast < const char* > ( names.letters.data ( ) ) + start;
		uint32_t at = hashes_text ( name, stock::length ( name ) ) % count;

		while ( slots [ static_cast < int32_t > ( at ) ] != 0 )
			at = ( at + 1 ) % count;

		slots [ static_cast < int32_t > ( at ) ] = start;

	}

	coff_push32 ( out, HASHES_NAMES_MARK );
	coff_push32 ( out, 1 );
	coff_push32 ( out, static_cast < uint32_t > ( names.letters.count ( ) ) );
	out.add ( names.letters.data ( ), names.letters.count ( ) );
	coff_push32 ( out, count );

	for ( uint32_t slot : slots )
		coff_push32 ( out, slot );

	coff_push32 ( out, static_cast < uint32_t > ( names.starts.count ( ) ) );

}

bool code::hashes_before ( const hashes_symbol& a, const hashes_symbol& b ) {

	int32_t a_size = stock::length ( a.name );
	int32_t b_size = stock::length ( b.name );
	bool plain = true;

	if ( a_size != b_size )
		return a_size < b_size;

	for ( int32_t i = 0; i < a_size; i++ )
		plain = plain && ( ( a.name [ i ] | b.name [ i ] ) & 0x80 ) == 0;

	for ( int32_t i = 0; i < a_size; i++ ) {

		uint8_t x = static_cast < uint8_t > ( plain ? stock::lower ( a.name [ i ] ) : a.name [ i ] );
		uint8_t y = static_cast < uint8_t > ( plain ? stock::lower ( b.name [ i ] ) : b.name [ i ] );

		if ( x != y )
			return x < y;

	}

	return a.at < b.at;

}

void code::hashes_write_symbols ( const stock::list < hashes_symbol >& symbols, stock::list < uint8_t >& out ) {

	stock::list < stock::list < hashes_symbol > > buckets;
	stock::list < uint8_t > starts;
	stock::list < uint32_t > present;
	int32_t written = 0;

	buckets.resize ( HASHES_SYMBOL_BUCKETS );
	present.fill ( HASHES_SYMBOL_BUCKETS / 32 + 1, 0 );

	for ( const hashes_symbol& one : symbols )
		buckets [ static_cast < int32_t > ( hashes_text ( one.name, stock::length ( one.name ) ) % HASHES_SYMBOL_BUCKETS ) ].push ( one );

	coff_push32 ( out, 0xFFFFFFFFu );
	coff_push32 ( out, HASHES_SYMBOLS_VERSION );
	coff_push32 ( out, static_cast < uint32_t > ( symbols.count ( ) * 8 ) );

	int32_t size_at = out.count ( );

	coff_push32 ( out, 0 );

	for ( int32_t i = 0; i < HASHES_SYMBOL_BUCKETS; i++ ) {

		if ( buckets [ i ].empty ( ) )
			continue;

		stock::sort_stable ( buckets [ i ], hashes_before );
		present [ i / 32 ] |= 1u << i % 32;
		coff_push32 ( starts, static_cast < uint32_t > ( written * HASHES_SYMBOL_ENTRY ) );

		for ( const hashes_symbol& one : buckets [ i ] ) {

			coff_push32 ( out, one.at + 1 );
			coff_push32 ( out, 1 );
			written++;

		}

	}

	for ( uint32_t word : present )
		coff_push32 ( out, word );

	out.add ( starts.data ( ), starts.count ( ) );
	coff_put32 ( out.data ( ) + size_at, static_cast < uint32_t > ( present.count ( ) * 4 + starts.count ( ) ) );

}
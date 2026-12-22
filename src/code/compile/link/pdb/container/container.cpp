#include "code/compile/link/pdb/container/container.h"
#include "stock/memory/bytes/bytes.h"

int32_t code::container_blocks ( int64_t size ) {

	return static_cast < int32_t > ( ( size + CONTAINER_BLOCK - 1 ) / CONTAINER_BLOCK );

}

int32_t code::container_place ( const uint8_t* bytes, int64_t size, stock::list < uint8_t >& out, stock::list < uint32_t >& blocks ) {

	int32_t first = blocks.count ( );

	for ( int64_t done = 0; done < size; done += CONTAINER_BLOCK ) {

		int32_t block = out.count ( ) / CONTAINER_BLOCK;

		if ( block % CONTAINER_BLOCK == 1 ) {

			coff_push_zeros ( out, 2 * CONTAINER_BLOCK );
			block += 2;

		}

		int32_t part = static_cast < int32_t > ( stock::min ( size - done, static_cast < int64_t > ( CONTAINER_BLOCK ) ) );

		blocks.push ( static_cast < uint32_t > ( block ) );
		out.add ( bytes + done, part );
		coff_push_zeros ( out, CONTAINER_BLOCK - part );

	}

	return first;

}

void code::container_mark_used ( stock::list < uint8_t >& out ) {

	int32_t count = out.count ( ) / CONTAINER_BLOCK;

	for ( int32_t start = 1; start < count; start += CONTAINER_BLOCK )
		stock::bytes_fill ( out.data ( ) + static_cast < int64_t > ( start ) * CONTAINER_BLOCK, 0xFF, 2 * CONTAINER_BLOCK );

	for ( int32_t block = 0; block < count; block++ ) {

		int64_t byte = block / 8;
		int64_t part = byte / CONTAINER_BLOCK * CONTAINER_BLOCK + 1;

		out [ static_cast < int32_t > ( part * CONTAINER_BLOCK + byte % CONTAINER_BLOCK ) ] &= static_cast < uint8_t > ( ~( 1 << block % 8 ) );

	}

}

void code::container_write ( const stock::list < stock::list < uint8_t > >& streams, stock::list < uint8_t >& out ) {

	const char* magic = "Microsoft C/C++ MSF 7.00\r\n\x1A" "DS";
	stock::list < uint32_t > blocks;
	stock::list < uint32_t > held;
	stock::list < uint8_t > directory;
	stock::list < uint8_t > map;

	out.clear ( );
	coff_push_zeros ( out, CONTAINER_FIRST_BLOCK * CONTAINER_BLOCK );
	coff_push32 ( directory, static_cast < uint32_t > ( streams.count ( ) ) );

	for ( const stock::list < uint8_t >& one : streams ) {

		coff_push32 ( directory, static_cast < uint32_t > ( one.count ( ) ) );
		container_place ( one.data ( ), one.count ( ), out, blocks );

	}

	for ( uint32_t block : blocks )
		coff_push32 ( directory, block );

	container_place ( directory.data ( ), directory.count ( ), out, held );

	for ( uint32_t block : held )
		coff_push32 ( map, block );

	int32_t map_at = container_place ( map.data ( ), map.count ( ), out, held );

	container_mark_used ( out );
	stock::bytes_copy ( out.data ( ), magic, stock::length ( magic ) );
	coff_put32 ( out.data ( ) + 32, CONTAINER_BLOCK );
	coff_put32 ( out.data ( ) + 36, 1 );
	coff_put32 ( out.data ( ) + 40, static_cast < uint32_t > ( out.count ( ) / CONTAINER_BLOCK ) );
	coff_put32 ( out.data ( ) + 44, static_cast < uint32_t > ( directory.count ( ) ) );
	coff_put32 ( out.data ( ) + 52, held [ map_at ] );

}
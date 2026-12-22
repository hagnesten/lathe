#include "content/packs/listing/listing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/codecs/packing/packing.h"
#include "stock/codecs/pressing/pressing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/writer/writer.h"

void content::billet_turns ( uint64_t* out ) {

	for ( uint64_t i = 0; i < 256; i++ )
		out [ i ] = stock::hash_of ( i + 1 );

}

int32_t content::billet_cut ( const uint8_t* bytes, int32_t size, const uint64_t* turns ) {

	int32_t most = stock::min ( size, BILLET_BLOCK_MOST );
	uint64_t rolled = 0;

	for ( int32_t i = BILLET_BLOCK_LEAST - 64; i < most; i++ ) {

		rolled = ( rolled << 1 ) + turns [ bytes [ i ] ];

		if ( i >= BILLET_BLOCK_LEAST && rolled >> ( 64 - BILLET_CUT_BITS ) == 0 )
			return i + 1;

	}

	return most;

}

uint64_t content::billet_hash ( const uint8_t* bytes, int64_t size, uint64_t& second ) {

	second = stock::hash_bytes ( bytes, size, 1 );

	return stock::hash_bytes ( bytes, size );

}

stock::text content::billet_key ( const stock::text& path ) {

	stock::writer out;

	for ( int32_t i = 0; i < path.size ( ); i++ ) {

		char letter = path [ i ];

		out.letter ( letter == '\\' ? '/' : letter >= 'A' && letter <= 'Z' ? static_cast < char > ( letter + 32 ) : letter );

	}

	return out.take ( );

}

bool content::billet_path_fits ( const stock::text& path ) {

	return !path.empty ( ) && !path.starts ( "/" ) && !path.starts ( "../" ) && !path.ends ( "/.." ) && !( path == ".." ) && path.find ( "/../" ) < 0 && path.find ( ":" ) < 0 && path.find ( "\\" ) < 0;

}

void content::billet_list_write ( billet_list& list, int64_t at, stock::list < uint8_t >& out, uint8_t* head ) {

	stock::pack_writer raw;

	raw.u64 ( list.below );

	for ( const billet_block& block : list.blocks ) {

		raw.u64 ( block.first );
		raw.u64 ( block.second );
		raw.u64 ( static_cast < uint64_t > ( block.from ) );
		raw.u32 ( block.packed );
		raw.u32 ( block.raw );

	}

	for ( const billet_entry& entry : list.entries ) {

		raw.varint ( static_cast < uint64_t > ( entry.path.size ( ) ) );
		raw.raw ( entry.path.get ( ), entry.path.size ( ) );
		raw.u8 ( entry.gone ? 1 : 0 );

		if ( entry.gone )
			continue;

		raw.u64 ( entry.id.high );
		raw.u64 ( entry.id.low );
		raw.u64 ( entry.hash );
		raw.varint ( static_cast < uint64_t > ( entry.size ) );
		raw.varint ( static_cast < uint64_t > ( entry.first ) );
		raw.varint ( static_cast < uint64_t > ( entry.count ) );

	}

	stock::press_all ( raw.bytes.data ( ), raw.bytes.count ( ), out );
	list.hash = stock::hash_bytes ( raw.bytes.data ( ), raw.bytes.count ( ) );
	stock::write_le64 ( head, BILLET_MARK );
	stock::write_le64 ( head + 8, static_cast < uint64_t > ( at ) );
	stock::write_le64 ( head + 16, static_cast < uint64_t > ( out.count ( ) ) );
	stock::write_le64 ( head + 24, static_cast < uint64_t > ( raw.bytes.count ( ) ) );
	stock::write_le64 ( head + 32, list.hash );
	stock::write_le32 ( head + 40, static_cast < uint32_t > ( list.blocks.count ( ) ) );
	stock::write_le32 ( head + 44, static_cast < uint32_t > ( list.entries.count ( ) ) );

}

bool content::billet_list_read ( const uint8_t* bytes, int64_t size, billet_list& out ) {

	if ( size < BILLET_HEAD || stock::read_le64 ( bytes ) != BILLET_MARK )
		return false;

	uint64_t at = stock::read_le64 ( bytes + 8 );
	uint64_t packed = stock::read_le64 ( bytes + 16 );
	uint64_t wanted = stock::read_le64 ( bytes + 24 );
	uint32_t blocks = stock::read_le32 ( bytes + 40 );
	uint32_t entries = stock::read_le32 ( bytes + 44 );
	stock::list < uint8_t > raw;

	if ( at < BILLET_HEAD || at > static_cast < uint64_t > ( size ) || packed != static_cast < uint64_t > ( size ) - at || wanted > BILLET_LIST_MOST || wanted < 8 || blocks > ( wanted - 8 ) / BILLET_BLOCK_BYTES || entries > wanted / 3 )
		return false;

	out.hash = stock::read_le64 ( bytes + 32 );

	if ( !stock::unpress_all ( bytes + at, static_cast < int64_t > ( packed ), static_cast < int64_t > ( wanted ), raw ) || stock::hash_bytes ( raw.data ( ), raw.count ( ) ) != out.hash )
		return false;

	stock::pack_reader from ( raw.data ( ), raw.count ( ) );

	out.below = from.u64 ( );

	for ( uint32_t i = 0; i < blocks; i++ ) {

		billet_block block;

		block.first = from.u64 ( );
		block.second = from.u64 ( );

		uint64_t place = from.u64 ( );

		block.packed = from.u32 ( );
		block.raw = from.u32 ( );

		if ( block.raw == 0 || block.raw > BILLET_BLOCK_MOST || block.packed > block.raw || ( block.packed == 0 && out.below == 0 ) || place > at || block.packed > at - place )
			return false;

		block.from = static_cast < int64_t > ( place );
		out.blocks.push ( block );

	}

	for ( uint32_t i = 0; i < entries; i++ ) {

		billet_entry entry;
		uint64_t letters = from.varint ( );

		if ( letters > static_cast < uint64_t > ( from.left_bytes ( ) ) )
			return false;

		entry.path = stock::text ( reinterpret_cast < const char* > ( raw.data ( ) ) + from.at, static_cast < int32_t > ( letters ) );
		from.skip ( static_cast < int32_t > ( letters ) );
		entry.gone = from.u8 ( ) != 0;

		if ( !entry.gone ) {

			entry.id.high = from.u64 ( );
			entry.id.low = from.u64 ( );
			entry.hash = from.u64 ( );

			uint64_t held = from.varint ( );
			uint64_t first = from.varint ( );
			uint64_t count = from.varint ( );
			uint64_t sum = 0;

			if ( held > BILLET_FILE_MOST || first > blocks || count > blocks - first )
				return false;

			for ( uint64_t k = first; k < first + count; k++ )
				sum += out.blocks [ static_cast < int32_t > ( k ) ].raw;

			if ( sum != held )
				return false;

			entry.size = static_cast < int64_t > ( held );
			entry.first = static_cast < int32_t > ( first );
			entry.count = static_cast < int32_t > ( count );

		}

		if ( from.failed || !billet_path_fits ( entry.path ) )
			return false;

		out.entries.push ( stock::move ( entry ) );

	}

	return !from.failed && from.left_bytes ( ) == 0;

}
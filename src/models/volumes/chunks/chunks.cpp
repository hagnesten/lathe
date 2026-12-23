#include "models/volumes/chunks/chunks.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/codecs/lz4/lz4.h"
#include "stock/codecs/zstd/unpacking/unpacking.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool models::chunk_open ( const uint8_t* bytes, int64_t size, int64_t wanted, stock::list < uint8_t >& out ) {

	out.clear ( );

	if ( size < CHUNK_HEAD || stock::read_le32 ( bytes + 4 ) != static_cast < uint64_t > ( wanted ) )
		return false;

	int32_t marks = bytes [ 2 ];
	int32_t width = bytes [ 3 ];
	int64_t step = stock::read_le32 ( bytes + 8 );

	if ( ( marks & CHUNK_PLAIN ) != 0 ) {

		if ( size - CHUNK_HEAD < wanted )
			return false;

		out.add ( bytes + CHUNK_HEAD, static_cast < int32_t > ( wanted ) );

		return true;

	}

	int64_t blocks = step > 0 ? ( wanted + step - 1 ) / step : 0;

	if ( step <= 0 || step > wanted || width == 0 || ( marks & CHUNK_BITS ) != 0 || blocks > ( size - CHUNK_HEAD ) / 4 )
		return false;

	stock::list < uint8_t > block;

	for ( int64_t i = 0; i < blocks; i++ ) {

		int64_t from = stock::read_le32 ( bytes + CHUNK_HEAD + i * 4 );
		int32_t part = static_cast < int32_t > ( stock::min ( step, wanted - i * step ) );
		bool split = ( marks & CHUNK_WHOLE ) == 0 && part == step && width <= CHUNK_STREAMS_MOST && part / width >= CHUNK_STREAM_LEAST;

		if ( from > size || !chunk_block ( bytes + from, size - from, split ? width : 1, part, marks >> 5, block ) )
			return false;

		int32_t at = out.count ( );

		out.add ( block.data ( ), part );

		if ( ( marks & CHUNK_SHUFFLED ) != 0 && width > 1 )
			chunk_gather ( block.data ( ), part, width, out.data ( ) + at );

	}

	return true;

}

bool models::chunk_block ( const uint8_t* bytes, int64_t size, int32_t streams, int32_t wanted, int32_t codec, stock::list < uint8_t >& out ) {

	int32_t each = wanted / streams;
	int64_t at = 0;

	out.clear ( );

	if ( each * streams != wanted )
		return false;

	for ( int32_t i = 0; i < streams; i++ ) {

		if ( size - at < 4 )
			return false;

		int64_t packed = stock::read_le32 ( bytes + at );

		at += 4;

		if ( packed > size - at || !chunk_stream ( bytes + at, packed, each, codec, out ) )
			return false;

		at += packed;

	}

	return true;

}

bool models::chunk_stream ( const uint8_t* bytes, int64_t size, int32_t wanted, int32_t codec, stock::list < uint8_t >& out ) {

	if ( size == wanted ) {

		out.add ( bytes, wanted );

		return true;

	}

	stock::list < uint8_t > made;
	bool fine = false;

	switch ( codec ) {

		case CHUNK_CODEC_LZ4: fine = stock::lz4_open ( bytes, size, wanted, made ); break;
		case CHUNK_CODEC_ZLIB: fine = stock::inflate_zlib ( bytes, size, made, wanted ) == stock::inflate_error::NONE; break;
		case CHUNK_CODEC_ZSTD: fine = stock::zstd_unpack ( bytes, size, wanted, made ); break;
		default: break;

	}

	if ( !fine || made.count ( ) != wanted )
		return false;

	out.add ( made.data ( ), wanted );

	return true;

}

void models::chunk_gather ( const uint8_t* from, int32_t size, int32_t width, uint8_t* to ) {

	int32_t count = size / width;

	for ( int32_t k = 0; k < width; k++ )
		for ( int32_t i = 0; i < count; i++ )
			to [ i * width + k ] = from [ k * count + i ];

}
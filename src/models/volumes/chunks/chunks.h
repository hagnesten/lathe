#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define CHUNK_HEAD 16
#define CHUNK_SHUFFLED 0x01
#define CHUNK_PLAIN 0x02
#define CHUNK_BITS 0x04
#define CHUNK_WHOLE 0x10
#define CHUNK_CODEC_LZ4 1
#define CHUNK_CODEC_ZLIB 3
#define CHUNK_CODEC_ZSTD 4
#define CHUNK_STREAMS_MOST 16
#define CHUNK_STREAM_LEAST 128

namespace models {

	bool chunk_open ( const uint8_t* bytes, int64_t size, int64_t wanted, stock::list < uint8_t >& out );

	bool chunk_block ( const uint8_t* bytes, int64_t size, int32_t streams, int32_t wanted, int32_t codec, stock::list < uint8_t >& out );

	bool chunk_stream ( const uint8_t* bytes, int64_t size, int32_t wanted, int32_t codec, stock::list < uint8_t >& out );

	void chunk_gather ( const uint8_t* from, int32_t size, int32_t width, uint8_t* to );

}
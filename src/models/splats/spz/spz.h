#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/splats/cloud/cloud.h"

#define SPZ_MAGIC 0x5053474eu
#define SPZ_OLD_HEAD 16
#define SPZ_HEAD 32
#define SPZ_STREAMS 6
#define SPZ_STREAMS_MOST 64
#define SPZ_ENTRY 16
#define SPZ_NOTED 2u
#define SPZ_AXES 0xADBE0003u
#define SPZ_AXES_MOST 16
#define SPZ_AXES_PLAIN 4
#define SPZ_BYTES_MOST 1073741824ll
#define SPZ_COLOR 0.15f

namespace models {

	struct spz_reading {

		uint32_t version = 0;
		int64_t count = 0;
		int32_t degree = 0;
		int32_t fraction = 0;
		uint32_t axes = SPZ_AXES_PLAIN;
		stock::list < uint8_t > bytes;
		int64_t firsts [ SPZ_STREAMS ] = { };

	};

	bool spz_is ( const uint8_t* bytes, int64_t size );

	bool spz_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why );

	int64_t spz_stream_bytes ( const spz_reading& state, int32_t stream );

	bool spz_head ( spz_reading& state, const uint8_t* bytes, stock::text& why );

	bool spz_whole ( spz_reading& state, const uint8_t* bytes, int64_t size, stock::text& why );

	bool spz_parts ( spz_reading& state, const uint8_t* bytes, int64_t size, stock::text& why );

	void spz_notes ( spz_reading& state, const uint8_t* bytes, int64_t size );

	cloud_frame spz_frame ( uint32_t axes );

	stock::quaternion spz_turn ( const uint8_t* at, uint32_t version );

	void spz_open ( const spz_reading& state, splat_cloud& out );

}
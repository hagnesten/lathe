#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/listing/sides/sides.h"

#define M3U8_MARK "#EXTM3U"

namespace films {

	bool m3u8_is ( const char* letters, int32_t size );

	bool m3u8_line ( const char* letters, int32_t size, int32_t& at, stock::text& out );

	bool m3u8_value ( const stock::text& line, const char* name, stock::text& out );

	int64_t m3u8_whole ( const stock::text& line, const char* name );

	bool m3u8_part ( const stock::text& from, int64_t& at, int64_t& size );

	bool m3u8_read ( const char* letters, int32_t size, const stock::text& base, listing& out, stock::text& why );

	bool m3u8_stream ( const stock::text& line, listing_side& to );

	void m3u8_sound ( const stock::text& line, const stock::text& base, listing& out );

	bool m3u8_pieces ( const char* letters, int32_t size, const stock::text& base, listing_side& to, stock::text& why );

}
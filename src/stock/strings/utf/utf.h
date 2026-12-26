#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define UTF_REPLACEMENT 0xFFFDu
#define UTF_LONGEST 4

namespace stock {

	int32_t utf8_read ( const char* letters, int32_t left, uint32_t& code );

	int32_t utf8_write ( uint32_t code, char* out );

	int32_t utf8_count ( const char* letters, int32_t amount );

	bool utf8_valid ( const char* letters, int32_t amount );

	bool utf8_from_wide ( const char* letters, int32_t amount, list < char >& out );

	uint32_t utf8_western ( uint8_t letter );

	void utf8_from_western ( const char* letters, int32_t amount, list < char >& out );

	text utf8_mended ( const char* letters, int32_t amount );

	void widen ( const char* letters, int32_t amount, list < wchar_t >& out );

	text narrow ( const wchar_t* letters, int32_t amount );

	int32_t wide_length ( const wchar_t* letters );

}
#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

#define UTF_REPLACEMENT 0xFFFDu

namespace base {

	int32_t utf8_read ( const char* letters, int32_t left, uint32_t& code );

	int32_t utf8_write ( uint32_t code, char* out );

	int32_t utf8_count ( const char* letters, int32_t amount );

	bool utf8_valid ( const char* letters, int32_t amount );

	void widen ( const char* letters, int32_t amount, list < wchar_t >& out );

	text narrow ( const wchar_t* letters, int32_t amount );

	int32_t wide_length ( const wchar_t* letters );

}
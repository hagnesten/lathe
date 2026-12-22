#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sdk/lathe/lathe.h"

#define OSC_DEPTH_MOST 8
#define OSC_BUNDLE_HEAD 16

namespace sound {

	bool osc_write ( const lathe::osc_message& one, stock::list < uint8_t >& out );

	bool osc_read ( const uint8_t* bytes, int32_t size, stock::list < lathe::osc_message >& out, int32_t depth = 0 );

	bool osc_read_one ( const uint8_t* bytes, int32_t size, lathe::osc_message& out );

	void osc_words ( stock::list < uint8_t >& out, const char* words );

	int32_t osc_words_end ( const uint8_t* bytes, int32_t size, int32_t at );

}
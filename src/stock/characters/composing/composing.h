#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace stock {

	void composing_split ( uint32_t code, list < uint32_t >& out );

	uint32_t composing_join ( uint32_t first, uint32_t second );

	void composing_apart ( const uint32_t* codes, int32_t count, list < uint32_t >& out );

	void composing_together ( const uint32_t* codes, int32_t count, list < uint32_t >& out );

	bool text_is_plain ( const char* letters );

	text text_composed ( const text& words );

}
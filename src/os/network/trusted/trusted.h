#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace os {

	struct trusted_piece {

		const uint8_t* bytes = nullptr;
		int32_t size = 0;

	};

	bool trusted_for ( const trusted_piece* chain, int32_t count, stock::list < uint8_t >& letters );

}
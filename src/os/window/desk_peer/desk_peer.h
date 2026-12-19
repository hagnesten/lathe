#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define DESK_PEER_DROP_HEADER 20

namespace os {

	struct desk_pasted {

		bool wide = false;
		bool narrow = false;
		stock::list < uint16_t > units;
		stock::list < char > bytes;
		uint32_t locale = 0;
		uint32_t page = 0;
		uint32_t owner = 0;
		int32_t formats = 0;

	};

	bool desk_peer_paste ( desk_pasted& out );

	bool desk_peer_copy ( const uint16_t* units, int32_t count, const char* bytes, int32_t size, uint32_t locale );

	bool desk_peer_clear ( );

	void* desk_peer_drop_block ( int32_t x, int32_t y, bool non_client, const stock::list < stock::text >& paths, bool wide );

	bool desk_peer_drop ( void* window, int32_t x, int32_t y, const stock::list < stock::text >& paths, bool wide );

	void* desk_peer_window ( );

	void desk_peer_window_close ( void* window );

	void* desk_peer_global ( const void* data, int64_t size );

}
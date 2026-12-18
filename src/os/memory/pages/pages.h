#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	int64_t page_size ( );

	void* pages_take ( int64_t size );

	void pages_give ( void* at, int64_t size );

	void* pages_reserve ( int64_t size );

	bool pages_commit ( void* at, int64_t size );

	void pages_drop ( void* at, int64_t size );

}
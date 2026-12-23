#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/schedule/schedule.h"

namespace world {

	enum class wait_reason : uint8_t {

		NAMED,
		WRITTEN,
		READ,
		BUFFERS,
		OUTSIDE,
		ALONE

	};

	struct order_wait {

		int32_t on = -1;
		wait_reason why = wait_reason::NAMED;
		stock::list < int32_t > types;

	};

	struct order_row {

		int32_t system = -1;
		int32_t step = 0;
		stock::list < order_wait > waits;

	};

	void ordering_read ( const schedule& of, const world& in, phase which, stock::list < order_row >& out );

	bool ordering_named ( const system_record& first, const system_record& second );

	void ordering_clash ( const world& in, const system_record& first, const system_record& second, stock::list < order_wait >& out, int32_t on );

	void ordering_shared ( const stock::list < uint32_t >& first, const stock::list < uint32_t >& second, stock::list < uint32_t >& out );

	const char* ordering_reason ( wait_reason why );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/threading/atomic/atomic.h"

namespace world {

	struct world_stamps {

		stock::atomic < uint64_t > moment;
		stock::atomic < uint64_t > settled;
		stock::spin guard;
		stock::list < uint64_t > running;
		stock::list < uint64_t > touched;
		uint64_t everything = 0;

	};

	void stamps_reset ( world_stamps& of );

	void stamps_fit ( world_stamps& of, int32_t types );

	uint64_t stamps_begin ( world_stamps& of );

	void stamps_end ( world_stamps& of, uint64_t began );

	uint64_t stamps_touch ( world_stamps& of, int32_t type );

	void stamps_touch_all ( world_stamps& of );

	bool stamps_open ( const world_stamps& of, int32_t type, uint64_t seen );

}
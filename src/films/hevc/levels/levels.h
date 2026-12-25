#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

#define HEVC_GROUP_SIDE 9
#define HEVC_GROUP_FULL 16
#define HEVC_LEVEL_ASKED 8
#define HEVC_LEVEL_STILL 42
#define HEVC_LEVEL_CHROMA 27
#define HEVC_LEVEL_STILL_CHROMA 16
#define HEVC_RUN_MOST 32

namespace films {

	struct hevc_block {

		int32_t size = 0;
		int32_t plane = 0;
		int32_t order = 0;
		bool still = false;
		bool loose = false;
		bool hide = false;
		int32_t rest = 1;
		uint8_t groups [ HEVC_GROUP_SIDE ] [ HEVC_GROUP_SIDE ] = { };
		const uint8_t* outer = nullptr;
		const uint8_t* inner = nullptr;

	};

	struct hevc_group {

		int32_t x = 0;
		int32_t y = 0;
		int32_t which = 0;
		int32_t count = 0;
		uint8_t places [ HEVC_GROUP_FULL ] = { };
		int32_t levels [ HEVC_GROUP_FULL ] = { };

	};

	void hevc_levels_read ( hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, int32_t size, int32_t plane, int32_t mode, int32_t scale );

	int32_t hevc_order_pick ( const hevc_decoder& of, int32_t size, int32_t plane, int32_t mode );

	int32_t hevc_last_ask ( hevc_walk& in, int32_t first, const hevc_block& block );

	int32_t hevc_last_more ( hevc_walk& in, int32_t prefix );

	void hevc_group_places ( hevc_walk& in, const hevc_block& block, hevc_group& group, int32_t from, bool given );

	void hevc_group_levels ( const hevc_decoder& of, hevc_walk& in, hevc_block& block, hevc_group& group );

	int32_t hevc_level_rest ( hevc_walk& in, int32_t rice );

}
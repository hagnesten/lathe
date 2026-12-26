#pragma once

#include "graphics/solids/solids.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"

namespace graphics {

	struct baked_shape {

		stock::name file;
		solid shape = solid::CUBE;
		int32_t base = 0;
		int32_t vertices = 0;
		stock::list < int32_t > added;
		stock::list < uint32_t > indices;

	};

	struct baked_item {

		uint64_t key = 0;
		int32_t shape = 0;
		int32_t first = 0;

	};

	struct kept_light {

		int32_t width = 0;
		int32_t height = 0;
		int32_t pages = 1;
		float fine = 0.0f;
		stock::list < baked_shape > shapes;
		stock::list < baked_item > items;
		stock::list < uint32_t > corners;
		stock::list < uint8_t > leaves;
		stock::list < uint64_t > lamps;
		stock::list < uint8_t > texels;

	};

}
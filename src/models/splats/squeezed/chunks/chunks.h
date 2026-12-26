#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/splats/squeezed/newer/newer.h"
#include "models/splats/squeezed/older/older.h"

#define SQUEEZED_NOTE 54
#define SQUEEZED_NOTE_ID 22204
#define SQUEEZED_HEAD 34
#define SQUEEZED_PARTS_MOST 16
#define SQUEEZED_WHOLE 1
#define SQUEEZED_CHUNKED 2
#define SQUEEZED_LAYERED 3
#define SQUEEZED_VARIED 0xFFFFFFFFu
#define SQUEEZED_DOT 26
#define SQUEEZED_POINTS_A_BYTE 4096

namespace models {

	enum class squeezed_kind : int32_t {

		BYTES = 0,
		POINT = 6,
		TIME = 7,
		COLOR = 8,
		WAVE = 9,
		LONG_POINT = 10,
		LONG_COLOR = 11,
		LONG_COLOR_NEAR = 12,
		LONG_WAVE = 13,
		LONG_BYTES = 14

	};

	struct squeezed_part {

		squeezed_kind kind = squeezed_kind::BYTES;
		int32_t size = 0;

	};

	struct squeezed_chunk {

		int64_t from = 0;
		int64_t first = 0;
		int64_t count = 0;

	};

	struct squeezed_cloud {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t start = 0;
		int64_t count = 0;
		int64_t step = 1;
		int32_t length = 0;
		int32_t way = 0;
		uint32_t chunk = 0;
		bool mended = false;
		stock::list < squeezed_part > parts;
		stock::list < squeezed_chunk > chunks;
		stock::list < uint8_t > dots;

	};

	bool squeezed_head ( squeezed_cloud& state, stock::text& why );

	bool squeezed_table ( squeezed_cloud& state );

	void squeezed_keep ( squeezed_cloud& state, int64_t index, const int32_t* place, int32_t bright, bool withheld, const uint16_t* color );

	int64_t squeezed_older ( squeezed_cloud& state, const squeezed_chunk& chunk );

	int64_t squeezed_newer ( squeezed_cloud& state, const squeezed_chunk& chunk );

	int64_t squeezed_one ( squeezed_cloud& state, const squeezed_chunk& chunk );

	bool squeezed_open ( squeezed_cloud& state, stock::text& why );

}
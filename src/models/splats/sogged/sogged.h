#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/json/json.h"
#include "stock/formats/zip/zip.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "models/splats/cloud/cloud.h"

#define SOGGED_META "meta.json"
#define SOGGED_META_MOST 16777216
#define SOGGED_FILE_MOST 536870912ll
#define SOGGED_BOOK 256
#define SOGGED_ROW 64
#define SOGGED_SHADES_MOST 16777216
#define SOGGED_MODE 252
#define SOGGED_CLEAR 204.0f
#define SOGGED_REACH 100.0

namespace models {

	enum class sogged_part : int32_t {

		PLACE_LOW,
		PLACE_HIGH,
		SIZE,
		TURN,
		COLOR,
		SHADES,
		LABELS,
		COUNT

	};

	struct sogged_reading {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		stock::list < stock::zip_entry > entries;
		stock::json_document meta;
		int32_t version = 0;
		int64_t count = 0;
		double low [ 3 ] = { };
		double high [ 3 ] = { };
		float sizes [ SOGGED_BOOK ] = { };
		float colors [ SOGGED_BOOK ] = { };
		float shades [ SOGGED_BOOK ] = { };
		int32_t bands = 0;
		int64_t shade_count = 0;
		image::picture parts [ static_cast < int32_t > ( sogged_part::COUNT ) ];

	};

	bool sogged_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why );

	bool sogged_meta ( sogged_reading& state, stock::text& why );

	bool sogged_book ( const sogged_reading& state, int32_t from, float* out );

	bool sogged_picture ( sogged_reading& state, int32_t from, int32_t index, sogged_part which, stock::text& why );

	bool sogged_pictures ( sogged_reading& state, stock::text& why );

	void sogged_pixel ( const sogged_reading& state, sogged_part which, int64_t index, uint8_t* out );

	stock::quaternion sogged_turn ( const uint8_t* pixel, int32_t version );

	void sogged_open ( const sogged_reading& state, splat_cloud& out );

}
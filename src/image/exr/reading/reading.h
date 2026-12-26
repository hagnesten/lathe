#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"

#define EXR_MAGIC 0x01312F76u
#define EXR_HEAD 8
#define EXR_TILED 0x200u
#define EXR_DEEP 0x800u
#define EXR_PARTS 0x1000u
#define EXR_NAME_MOST 255
#define EXR_CHANNELS_MOST 1024
#define EXR_PARTS_MOST 256
#define EXR_SPAN_MOST 0x20000000
#define EXR_BLOCK_MOST 0x10000000ll
#define EXR_PIXELS_A_BYTE 1024
#define EXR_PIXELS_A_BYTE_WAVES 16384
#define EXR_LEVELS_ONE 0
#define EXR_LEVELS_SHRINKING 1
#define EXR_LEVELS_BOTH_WAYS 2

namespace image {

	enum class exr_sample : int32_t {

		UINT32,
		HALF,
		FLOAT32

	};

	enum class exr_packing : int32_t {

		NONE,
		RUNS,
		ZIP_LINE,
		ZIP,
		PIZ,
		PXR24,
		B44,
		B44A,
		DWAA,
		DWAB

	};

	struct exr_channel {

		stock::text name;
		exr_sample kind = exr_sample::HALF;
		bool logarithmic = false;
		int32_t x_step = 1;
		int32_t y_step = 1;

	};

	struct exr_box {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct exr_part {

		stock::list < exr_channel > channels;
		exr_box data;
		exr_box shown;
		int32_t packing = -1;
		int32_t tile_width = 0;
		int32_t tile_height = 0;
		int32_t levels = EXR_LEVELS_ONE;
		bool rounds_up = false;
		bool tiled = false;
		bool deep = false;
		int32_t chunks = 0;
		float primaries [ 8 ] = { 0.64f, 0.33f, 0.3f, 0.6f, 0.15f, 0.06f, 0.3127f, 0.329f };

	};

	struct exr_reader {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t flags = 0;
		stock::list < exr_part > parts;

	};

	bool exr_is ( const uint8_t* bytes, int64_t size );

	status exr_read ( const uint8_t* bytes, int64_t size, picture& into );

	bool exr_word ( exr_reader& in, stock::text& out );

	status exr_header ( exr_reader& in, exr_part& out );

	status exr_channels ( const uint8_t* bytes, int32_t size, exr_part& out );

	bool exr_box_read ( const uint8_t* bytes, exr_box& out );

	int32_t exr_lines ( int32_t packing );

	int64_t exr_chunk_count ( const exr_part& part );

	int32_t exr_level_side ( int32_t side, int32_t level, bool rounds_up );

	int32_t exr_level_count ( int32_t side, bool rounds_up );

	status exr_pixels ( exr_reader& in, int32_t which, int64_t table, picture& into );

	bool exr_chunk_box ( const exr_part& part, const uint8_t* place, exr_box& out, bool& wanted );

	int32_t exr_pick ( const exr_part& part, int32_t* chosen );

	void exr_place ( const exr_part& part, const exr_box& box, const int32_t* chosen, int32_t shown, const uint8_t* from, picture& into );

	int32_t exr_samples ( int32_t from, int32_t count, int32_t step );

	int32_t exr_sample_bytes ( exr_sample kind );

	int64_t exr_box_bytes ( const exr_part& part, const exr_box& box );

}
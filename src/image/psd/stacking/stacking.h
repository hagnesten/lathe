#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "image/psd/reading/reading.h"

#define PSD_DEPTH_MOST 32

namespace image {

	struct psd_box {

		int32_t left = 0;
		int32_t top = 0;
		int32_t right = 0;
		int32_t bottom = 0;

	};

	bool psd_inside ( const psd_file& file, int32_t layer, int32_t group );

	bool psd_bounds ( const psd_file& file, int32_t group, psd_box& out );

	void psd_cut ( picture& of, int32_t left, int32_t top, const picture& by, int32_t by_left, int32_t by_top );

	void psd_onto ( picture& base, int32_t base_left, int32_t base_top, const picture& from, int32_t left, int32_t top, blend_mode mode, float opacity );

	void psd_between ( picture& after, const picture& before, const picture& share, float opacity );

	bool psd_unit ( const psd_file& file, const uint8_t* bytes, int32_t layer, int32_t depth, picture& out, int32_t& left, int32_t& top, stock::text& why );

	bool psd_through ( const psd_file& file, const uint8_t* bytes, int32_t group, int32_t depth, picture& canvas, int32_t left, int32_t top, stock::text& why );

	bool psd_stack ( const psd_file& file, const uint8_t* bytes, int32_t group, int32_t depth, picture& canvas, int32_t left, int32_t top, stock::text& why );

	bool psd_compose ( const psd_file& file, const uint8_t* bytes, picture& out, stock::text& why );

	bool psd_part_picture ( const psd_file& file, const uint8_t* bytes, int32_t layer, picture& out, stock::text& why );

	bool psd_picture ( const uint8_t* bytes, int64_t size, const char* layer, picture& out, stock::text& why );

}
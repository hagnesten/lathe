#pragma once

#include "stock/essentials/integers/integers.h"

#define AVC_SHIFT_SIDE 21

namespace films {

	struct avc_sheet {

		const uint16_t* at = nullptr;
		int32_t stride = 0;
		int32_t wide = 0;
		int32_t high = 0;

	};

	struct avc_blend {

		int32_t weights [ 2 ] = { };
		int32_t offsets [ 2 ] = { };
		int32_t bits = 0;
		bool weighted = false;

	};

	const uint16_t* avc_sheet_part ( const avc_sheet& from, int32_t x, int32_t y, int32_t wide, int32_t high, uint16_t* room, int32_t& stride );

	void avc_shift_luma ( const avc_sheet& from, int32_t x, int32_t y, int32_t wide, int32_t high, int32_t most, uint16_t* out );

	void avc_shift_line ( const uint16_t* from, int32_t stride, int32_t step, int32_t wide, int32_t high, int32_t most, uint16_t* out );

	void avc_shift_center ( const uint16_t* from, int32_t stride, int32_t wide, int32_t high, int32_t most, uint16_t* out );

	void avc_shift_average ( uint16_t* to, const uint16_t* with, int32_t stride, int32_t wide, int32_t high );

	void avc_shift_chroma ( const avc_sheet& from, int32_t x, int32_t y, int32_t across, int32_t down, int32_t wide, int32_t high, uint16_t* out );

	void avc_blend_one ( uint16_t* to, int32_t stride, const uint16_t* from, int32_t wide, int32_t high, const avc_blend& with, int32_t list, int32_t most );

	void avc_blend_two ( uint16_t* to, int32_t stride, const uint16_t* first, const uint16_t* second, int32_t wide, int32_t high, const avc_blend& with, int32_t most );

}
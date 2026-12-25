#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"
#include "fonts/text/shaping/shaping.h"

#define PLACING_EXTENSION 9
#define PLACING_MOVES_X 0x0001
#define PLACING_MOVES_Y 0x0002
#define PLACING_WIDENS 0x0004
#define PLACING_RIGHT_TO_LEFT 0x0001

namespace fonts {

	struct glyph_place {

		int32_t x = 0;
		int32_t y = 0;
		int32_t advance = 0;
		int32_t held_by = -1;
		int32_t tied_to = -1;

	};

	struct placing_anchor {

		int32_t x = 0;
		int32_t y = 0;
		bool any = false;

	};

	struct placing_run {

		shaping_run* shaped = nullptr;
		stock::list < glyph_place > places;
		bool turned = false;

	};

	int32_t placing_bits ( uint32_t form );

	void placing_value ( const view& part, int64_t at, uint32_t form, glyph_place& out );

	placing_anchor placing_anchor_at ( const view& part, int32_t offset );

	bool placing_apply ( placing_run& run, int32_t index, int32_t at, int32_t depth, int32_t& next );

	bool placing_single ( placing_run& run, const view& part, int32_t at );

	bool placing_pair ( placing_run& run, const view& lookup, const view& part, int32_t at, int32_t& next );

	bool placing_tied ( placing_run& run, const view& lookup, const view& part, int32_t at );

	int32_t placing_holder ( const placing_run& run, const view& lookup, int32_t kind, int32_t at );

	bool placing_mark ( placing_run& run, const view& lookup, const view& part, int32_t kind, int32_t at );

	void placing_act ( placing_run& run, const view& part, const shaping_fit& fit, int32_t depth, int32_t& next );

	bool placing_feature ( placing_run& run, uint32_t script, uint32_t feature );

	void placing_settle ( placing_run& run );

	void placing_glyphs ( shaping_run& shaped, uint32_t script, bool turned, placing_run& out );

}
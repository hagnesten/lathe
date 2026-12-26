#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"
#include "fonts/file/view/view.h"

#define TINTS_TEXT 0xFFFF
#define TINTS_DEPTH_MOST 24
#define TINTS_PARTS_MOST 8192
#define TINTS_STRIKES_MOST 256
#define TINTS_GROUPS_MOST 65536
#define TINTS_STRIKE_BYTES 48
#define TINTS_FOLLOWS_MOST 4

namespace fonts {

	enum class tint_kind : uint8_t {

		NONE,
		LAYERS,
		PAINTS,
		PICTURE

	};

	enum class tint_paint : uint8_t {

		LAYERS = 1,
		FLAT = 2,
		LINE = 4,
		ROUND = 6,
		TURN = 8,
		GLYPH = 10,
		LETTER = 11,
		MATRIX = 12,
		MOVE = 14,
		SCALE = 16,
		SCALE_ABOUT = 18,
		EVEN = 20,
		EVEN_ABOUT = 22,
		SPIN = 24,
		SPIN_ABOUT = 26,
		LEAN = 28,
		LEAN_ABOUT = 30,
		MIX = 32

	};

	struct tint_picture {

		view bytes;
		float per_em = 0.0f;
		int32_t left = 0;
		int32_t up = 0;
		int32_t advance = 0;
		bool from_bottom = false;

	};

	bool tints_any ( const face& font );

	tint_kind tints_kind ( const face& font, uint32_t glyph );

	int64_t tints_paint ( const face& font, uint32_t glyph );

	int64_t tints_record ( const face& font, uint32_t glyph );

	int32_t tints_strikes ( const face& font );

	bool tints_strike_picture ( const face& font, int32_t strike, uint32_t glyph, tint_picture& out );

	bool tints_apple_picture ( const view& strike, int32_t glyphs, uint32_t glyph, tint_picture& out );

	bool tints_google_picture ( const face& font, int32_t strike, uint32_t glyph, tint_picture& out );

	bool tints_picture ( const face& font, uint32_t glyph, float pixels_per_em, tint_picture& out );

	void tints_color ( const face& font, uint32_t index, const float* ink, float* out );

	tint_paint tints_paint_kind ( int32_t form );

	void tints_walk ( const face& font, int64_t at, int32_t depth, stock::list < uint32_t >& out );

	void tints_parts ( const face& font, uint32_t glyph, stock::list < uint32_t >& out );

}
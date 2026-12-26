#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "fonts/file/face/face.h"
#include "fonts/file/tints/tints.h"
#include "fonts/outline/path/path.h"
#include "ink/drawing/drawing.h"

#define LETTERS_ITEMS_MOST 4096
#define LETTERS_SIDE_MOST 2048
#define LETTERS_BYTES_MOST 33554432
#define LETTERS_REACH 4.0f
#define LETTERS_EVEN 0.001f

namespace ink {

	enum class letter_mix : uint8_t {

		CLEAR,
		ABOVE,
		UNDER,
		OVER,
		BEHIND,
		ABOVE_IN,
		UNDER_IN,
		ABOVE_OUT,
		UNDER_OUT,
		ON_TOP,
		BEHIND_TOP

	};

	struct letter_walk {

		const fonts::face* font = nullptr;
		const float* ink = nullptr;
		drawing* out = nullptr;
		fonts::extent box;
		int32_t steps = 0;
		bool inked = false;

	};

	struct letter_picture {

		stock::text name;
		int32_t width = 0;
		int32_t height = 0;
		int32_t left = 0;
		int32_t top = 0;
		float ink [ 3 ] = { 0.0f, 0.0f, 0.0f };
		bool inked = false;
		stock::list < uint8_t > rgba;

	};

	struct letter_shelf {

		stock::list < letter_picture > pictures;
		stock::lookup found;
		int64_t bytes = 0;

	};

	fonts::placement letters_move ( const fonts::view& table, int64_t at, fonts::tint_paint kind );

	void letters_stops ( letter_walk& walk, int64_t at, bool varied, paint& out );

	bool letters_fill ( letter_walk& walk, int64_t at, const fonts::placement& where, int32_t depth, paint& out );

	void letters_round ( const fonts::view& table, int64_t at, paint& out );

	bool letters_shape ( letter_walk& walk, uint32_t glyph, const fonts::placement& where, path& out );

	void letters_cut ( letter_walk& walk, int64_t at, const fonts::placement& where, int32_t depth, cutout& out );

	void letters_inside ( letter_walk& walk, int64_t at, int64_t within, const fonts::placement& where, int32_t depth );

	void letters_mix ( letter_walk& walk, int64_t at, const fonts::placement& where, int32_t depth );

	void letters_walk ( letter_walk& walk, int64_t at, const fonts::placement& where, int32_t depth );

	bool letters_drawing ( letter_walk& walk, uint32_t glyph, drawing& out );

	void letters_place ( drawing& of, const fonts::placement& by );

	bool letters_drawn ( const fonts::face& font, uint32_t glyph, float pixels_per_em, const float* ink, letter_picture& out );

	bool letters_opened ( const fonts::face& font, uint32_t glyph, float pixels_per_em, letter_picture& out );

	bool letters_paint ( const fonts::face& font, uint32_t glyph, float pixels_per_em, const float* ink, letter_picture& out );

	const letter_picture* letters_find ( letter_shelf& shelf, const fonts::face& font, uint32_t face_id, uint32_t glyph, float pixels_per_em, const float* ink );

}
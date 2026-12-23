#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define PICT_PATTERN 8
#define PICT_REGION_END 32767
#define PICT_REGION_EDGES_MOST 1048576
#define PICT_COLORS_OLD 8

namespace image {

	enum class pict_kind : int32_t {

		LINE,
		BOX,
		ROUND,
		OVAL,
		ARC,
		POLYGON,
		REGION

	};

	enum class pict_verb : int32_t {

		FRAME,
		PAINT,
		ERASE,
		INVERT,
		FILL

	};

	enum class pict_mode : int32_t {

		COPY,
		INK,
		INVERT,
		CLEAR

	};

	struct pict_box {

		int32_t top = 0;
		int32_t left = 0;
		int32_t bottom = 0;
		int32_t right = 0;

		int32_t wide ( ) const;

		int32_t high ( ) const;

	};

	struct pict_band {

		int32_t top = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct pict_region {

		pict_box box;
		stock::list < pict_band > bands;
		stock::list < int32_t > edges;

		bool has ( double x, double y ) const;

	};

	struct pict_pattern {

		uint8_t bits [ PICT_PATTERN ] = { };
		int32_t wide = 0;
		int32_t high = 0;
		stock::list < uint8_t > colors;

	};

	struct pict_pen {

		int32_t x = 0;
		int32_t y = 0;
		int32_t wide = 1;
		int32_t high = 1;
		int32_t mode = 8;
		int32_t oval_wide = 0;
		int32_t oval_high = 0;
		uint8_t front [ 3 ] = { 0, 0, 0 };
		uint8_t back [ 3 ] = { 255, 255, 255 };
		bool clipped = false;
		pict_region clip;
		pict_pattern drawn;
		pict_pattern filled;
		pict_pattern behind;

		pict_pen ( );

	};

	struct pict_shape {

		pict_kind kind = pict_kind::BOX;
		pict_box box;
		pict_box outline;
		int32_t oval_wide = 0;
		int32_t oval_high = 0;
		int32_t start = 0;
		int32_t turn = 0;
		stock::list < int32_t > points;
		pict_region region;

		const pict_box& room ( ) const;

		pict_shape inset ( int32_t wide, int32_t high ) const;

		bool has ( double x, double y ) const;

		bool has_corner ( double x, double y ) const;

		bool has_oval ( double x, double y ) const;

		bool has_turn ( double x, double y ) const;

		bool has_inside ( double x, double y ) const;

		bool has_line ( double x, double y, const pict_pen& pen ) const;

	};

	bool pict_region_read ( const uint8_t* from, int64_t size, pict_region& out );

	void pict_color_old ( int32_t number, uint8_t out [ 3 ] );

	void pict_ink ( const pict_pen& pen, const pict_pattern& pattern, pict_mode mode, bool turned, int32_t x, int32_t y, uint8_t* pixel );

	int64_t pict_paint ( picture& work, const pict_box& frame, const pict_pen& pen, const pict_shape& shape, pict_verb verb, int64_t room );

	int64_t pict_paint_outline ( picture& work, const pict_box& frame, const pict_pen& pen, const pict_shape& shape, int64_t room );

}
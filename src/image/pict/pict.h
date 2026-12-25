#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "image/pict_shapes/pict_shapes.h"
#include "image/pict_words/pict_words.h"

#define PICT_LEAD 512
#define PICT_HEAD 14
#define PICT_FIXED 160
#define PICT_WORDS 0x10000
#define PICT_LONGS 0x10001
#define PICT_SHAPE 0x10002
#define PICT_LETTERS 0x10003
#define PICT_SHORT_ROW 250
#define PICT_COLORS_MOST 256
#define PICT_THIN 8
#define PICT_MOST_PIXELS 67108864ll
#define PICT_MOST_DRAWN 1073741824ll
#define PICT_CODED 0x8200
#define PICT_CODED_HEAD 68
#define PICT_CODED_LINE 86
#define PICT_FAR 1000000.0
#define PICT_TILE_MOST 256

namespace image {


	struct pict_file {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool second = false;
		bool broken = false;
		bool looking = false;
		bool found = false;
		bool coded = false;
		int64_t drawn = 0;
		pict_box frame;
		pict_pen pen;
		pict_type type;
		pict_shape line;
		pict_shape last;
		picture work;

		const uint8_t* take ( int64_t bytes );

		int32_t word ( );

		int64_t length ( );

		int32_t small ( );

		pict_box box ( );

	};

	struct pict_pixels {

		int32_t line = 0;
		int32_t bits = 1;
		int32_t packing = 0;
		int32_t parts = 1;
		bool direct = false;
		bool packed = false;
		pict_box bounds;
		pict_box from;
		pict_box to;
		uint8_t colors [ PICT_COLORS_MOST * 3 ] = { };
		stock::list < uint8_t > row;

	};

	int64_t pict_place ( const uint8_t* bytes, int64_t size );

	bool pict_is ( const uint8_t* bytes, int64_t size );

	status pict_read ( const uint8_t* bytes, int64_t size, picture& into );

	status pict_run ( pict_file& file );

	int32_t pict_room ( int32_t code, bool second );

	bool pict_skip ( pict_file& file, int32_t code );

	status pict_draw ( pict_file& file, int32_t code );

	status pict_head ( pict_file& file, int32_t code, pict_pixels& out );

	bool pict_map ( pict_file& file, bool colored, pict_pixels& out );

	void pict_colors ( pict_file& file, pict_pixels& out );

	status pict_canvas ( pict_file& file, const pict_pixels& pixels );

	bool pict_row ( pict_file& file, pict_pixels& pixels );

	void pict_color ( const pict_pixels& pixels, int32_t x, uint8_t out [ 4 ] );

	void pict_put ( pict_file& file, const pict_pixels& pixels, int32_t y );

	bool pict_state ( pict_file& file, int32_t code );

	bool pict_type_state ( pict_file& file, int32_t code );

	status pict_words_draw ( pict_file& file, int32_t code );

	bool pict_pattern_read ( pict_file& file, pict_pattern& out );

	bool pict_shape_is ( int32_t code );

	status pict_shape_draw ( pict_file& file, int32_t code );

	void pict_line ( pict_file& file, int32_t code );

	void pict_figure ( pict_file& file, int32_t code );

	status pict_coded ( pict_file& file );

	int32_t pict_near ( double value );

}
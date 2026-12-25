#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/outline/path/path.h"
#include "image/picture/picture.h"
#include "image/pict_shapes/pict_shapes.h"

#define PICT_ROMAN 128
#define PICT_FONT_MONACO 4
#define PICT_FONT_COURIER 22
#define PICT_FONT_FOREIGN 16384
#define PICT_WORDS_SIZE 12
#define PICT_WORDS_MOST_SIZE 4096
#define PICT_WORDS_MONO 0.6f
#define PICT_WORDS_THIN 0.085
#define PICT_WORDS_THICK 0.15
#define PICT_WORDS_LEAN 0.2f
#define PICT_WORDS_ASCENT 0.95
#define PICT_WORDS_DESCENT 0.25
#define PICT_WORDS_UNDER 0.14
#define PICT_WORDS_LEAST 0.45
#define PICT_WORDS_FAR 1.0e6
#define PICT_WORDS_GRAY 49
#define PICT_WORDS_EVEN_NAMES 5
#define PICT_WORDS_NARROW 0.85f
#define PICT_WORDS_BROAD 1.15f
#define PICT_FACE_BOLD 1
#define PICT_FACE_LEANING 2
#define PICT_FACE_LINED 4
#define PICT_FACE_OUTLINED 8
#define PICT_FACE_SHADED 16
#define PICT_FACE_NARROW 32
#define PICT_FACE_BROAD 64

namespace image {

	struct pict_type {

		int32_t font = 0;
		int32_t face = 0;
		int32_t mode = 1;
		int32_t size = 0;
		int32_t x = 0;
		int32_t y = 0;
		double more = 0.0;
		double gap = 0.0;
		double spread = 0.0;
		double across = 1.0;
		double down = 1.0;
		stock::list < int32_t > even;

		bool mono ( ) const;

		void place ( const uint8_t* ratio );

		void named ( const uint8_t* from, int64_t size );

	};

	extern const uint16_t pict_roman [ PICT_ROMAN ];

	bool pict_words_excuse ( const uint8_t* letters, int32_t count );

	double pict_letter ( const pict_type& type, uint8_t letter, double x, fonts::flat& work, fonts::flat& out );

	double pict_letter_apart ( const fonts::flat& lines, double x, double y );

	double pict_letter_cover ( const pict_type& type, const fonts::flat& lines, double x, double y, double half, double fine );

	void pict_letter_ink ( const pict_pen& pen, int32_t mode, double cover, uint8_t* pixel );

	int64_t pict_words_put ( picture& work, const pict_box& frame, const pict_pen& pen, const pict_type& type, const uint8_t* letters, int32_t count, int64_t room );

}
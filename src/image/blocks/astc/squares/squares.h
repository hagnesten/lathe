#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/blocks/astc/integers/integers.h"
#include "image/blocks/fitting/fitting.h"
#include "image/blocks/laying/laying.h"
#include "image/blocks/modes/modes.h"

#define SQUARES_SHAPES 1024
#define SQUARES_FORMS 16
#define SQUARES_NEAR 24

namespace image {

	struct square_shapes {

		uint16_t halves [ SQUARES_SHAPES ] = { };

		explicit square_shapes ( bool wanted );

	};

	struct square_form {

		int32_t parts = 1;
		int32_t planes = 1;
		int32_t channels = 3;
		int32_t weights = 0;

	};

	struct square_block {

		square_form form;
		int32_t shape = 0;
		int32_t second = 3;
		int32_t range = 0;
		int32_t ends [ 2 ] [ 2 ] [ 4 ] = { };
		int32_t picks [ 2 ] [ BLOCK_PIXELS ] = { };
		float error = 0.0f;

	};

	extern const square_form square_forms [ SQUARES_FORMS ];

	int32_t squares_levels ( const astc_range& range );

	uint8_t squares_code ( const astc_range& range, int32_t place );

	int32_t squares_color ( int32_t range, int32_t place );

	int32_t squares_weight ( int32_t weights, int32_t place );

	int32_t squares_color_range ( const square_form& form );

	float squares_pick ( const block_points& points, const int32_t ends [ 2 ] [ 4 ], int32_t weights, int32_t* picks );

	float squares_fit ( const block_points& points, const int32_t* channels, square_block& block, int32_t part, int32_t plane );

	void squares_try ( const uint8_t* rgba, const square_shapes& shapes, const square_form& form, int32_t shape, int32_t second, square_block& best );

	int32_t squares_rank ( const uint8_t* rgba, const square_shapes& shapes, int32_t channels, int32_t wanted, int32_t* order );

	uint32_t squares_digits ( const astc_range& range, const uint8_t* digits );

	void squares_integers ( laid_bits& into, const astc_range& range, const uint8_t* values, int32_t count );

	void squares_write ( square_block& block, uint8_t* out );

	void squares_encode ( const uint8_t* rgba, const square_shapes& shapes, effort care, uint8_t* out );

}
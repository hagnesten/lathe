#pragma once
#include "stock/essentials/integers/integers.h"
#include "image/blocks/astc/integers/integers.h"
#include "image/blocks/bits/bits.h"

#define UASTC_MODES 19
#define UASTC_SOLID 8
#define UASTC_PAIRS 30
#define UASTC_TRIPLES 11
#define UASTC_LOOSE_PAIRS 19
#define UASTC_ENDS_MOST 18

namespace image {

	enum class uastc_shapes : uint8_t {
		NONE,
		PAIRS,
		TRIPLES,
		LOOSE_PAIRS
	};

	struct uastc_mode {

		uint8_t length = 0;
		uint8_t hints = 0;
		uastc_shapes shapes = uastc_shapes::NONE;
		uint8_t planes = 1;
		uint8_t weight = 0;
		uint8_t values = 0;
		astc_range range;

	};

	int32_t uastc_mode_of ( uint32_t bits );

	int32_t uastc_seed ( uastc_shapes shapes, uint32_t pattern );

	void uastc_anchors ( const uint8_t subsets [ 16 ], int32_t anchors [ 3 ] );

	void uastc_ends ( block_bits& bits, const astc_range& range, int32_t count, uint8_t* out );

	bool uastc_read ( const uint8_t* block, uint16_t* rgba );

	void uastc_block ( const uint8_t* block, uint16_t* rgba );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/opus/ranging/ranging.h"

#define OPUS_ORDER_MOST 16
#define OPUS_SHAPES 32
#define OPUS_SHAPE_TRIES 20
#define OPUS_SHAPE_LEAST 107374
#define OPUS_SHAPE_NEAR 16773022

namespace sound {

	struct opus_book {

		int32_t order = 0;
		int32_t step = 0;
		const uint8_t* shapes = nullptr;
		const uint8_t* odds = nullptr;
		const uint8_t* choices = nullptr;
		const uint8_t* rests = nullptr;
		const uint8_t* leans = nullptr;
		const int16_t* gaps = nullptr;

	};

	const opus_book& opus_book_of ( int32_t rate );

	void opus_shape_choices ( const opus_book& book, int32_t shape, int32_t* rows, int32_t* leans );

	void opus_shape_read ( opus_range& from, const opus_book& book, bool voiced, int8_t* picks );

	void opus_shape_lines ( const opus_book& book, const int8_t* picks, int32_t* lines );

	void opus_shape_settle ( const opus_book& book, int32_t* lines );

	void opus_shape_half ( const int32_t* turns, int32_t count, int32_t* out );

	void opus_shape_soften ( int32_t* values, int32_t order, int32_t by );

	void opus_shape_widen ( int16_t* filter, int32_t order, int32_t by );

	bool opus_shape_steady ( const int16_t* filter, int32_t order );

	void opus_shape_filter ( const int32_t* lines, int32_t order, int16_t* filter );

}
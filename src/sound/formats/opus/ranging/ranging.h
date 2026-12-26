#pragma once

#include "stock/essentials/integers/integers.h"

#define OPUS_RANGE_TOP 0x80000000u
#define OPUS_RANGE_LOW 0x00800000u
#define OPUS_RANGE_START 9
#define OPUS_RANGE_WHOLE 8

namespace sound {

	struct opus_range {

		const uint8_t* bytes = nullptr;
		uint8_t* made = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t back = 0;
		uint32_t window = 0;
		int32_t held = 0;
		int32_t total = 0;
		uint32_t span = 0;
		uint32_t value = 0;
		uint32_t step = 0;
		uint32_t rest = 0;

	};

	void opus_range_open ( opus_range& to, const uint8_t* bytes, int32_t size );

	void opus_range_write ( opus_range& to, uint8_t* bytes, int32_t size );

	void opus_range_emit ( opus_range& to, uint32_t bits );

	void opus_range_close ( opus_range& to );

	uint32_t opus_range_next ( opus_range& from );

	void opus_range_fill ( opus_range& from );

	uint32_t opus_range_find ( opus_range& from, uint32_t count );

	void opus_range_take ( opus_range& from, uint32_t low, uint32_t high, uint32_t count );

	bool opus_range_rare ( opus_range& from, int32_t bits, bool wanted = false );

	int32_t opus_range_pick ( opus_range& from, const uint8_t* odds, int32_t bits, int32_t wanted = 0 );

	uint32_t opus_range_even ( opus_range& from, uint32_t count, uint32_t wanted = 0 );

	uint32_t opus_range_bits ( opus_range& from, int32_t bits, uint32_t wanted = 0 );

	int32_t opus_range_steep ( opus_range& from, uint32_t odds, int32_t decay, int32_t wanted = 0 );

	int32_t opus_range_used ( const opus_range& from );

	int32_t opus_range_eighths ( const opus_range& from );

}
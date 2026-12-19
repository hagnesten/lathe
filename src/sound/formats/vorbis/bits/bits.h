#pragma once

#include "stock/essentials/integers/integers.h"

namespace sound {

	struct vorbis_bits {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		int32_t bit = 0;
		bool ended = false;

	};

	vorbis_bits vorbis_bits_over ( const uint8_t* bytes, int64_t size );

	uint32_t vorbis_read ( vorbis_bits& from, int32_t count );

	int32_t vorbis_bit ( vorbis_bits& from );

	int32_t vorbis_ilog ( uint32_t value );

	float vorbis_float ( uint32_t packed );

	bool vorbis_word ( vorbis_bits& from, const char* letters, int32_t count );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/packed/packed.h"
#include "sound/sources/clip/clip.h"

#define PACKING_BLOCK 512
#define PACKING_HEAD 60
#define PACKING_TRIED 32
#define PACKING_CHANNELS_MOST 64

namespace sound {

	bool packing_wav ( const clip& from, stock::list < uint8_t >& out );

	int32_t packing_whole ( float sample );

	uint32_t packing_nibble ( packed_ima& state, int32_t wanted );

	int32_t packing_step ( const float* samples, int32_t count );

	void packing_block ( const float* samples, int32_t count, int32_t stride, packed_ima& state, uint8_t* head, uint8_t* body );

}
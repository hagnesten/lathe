#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/exr/reading/reading.h"

#define EXR_PACKINGS 10
#define EXR_B44_BLOCK 14
#define EXR_B44_FLAT 3
#define EXR_B44_FLAT_MARK 0xFC
#define EXR_B44_LOG 8.0f

namespace image {

	bool exr_unpack ( const exr_part& part, const exr_box& box, const uint8_t* from, int32_t size, int32_t whole, stock::list < uint16_t >& curve, stock::list < uint8_t >& out );

	bool exr_unpack_runs ( const uint8_t* from, int32_t size, int32_t whole, stock::list < uint8_t >& out );

	void exr_unpack_halves ( stock::list < uint8_t >& bytes );

	bool exr_unpack_differences ( const exr_part& part, const exr_box& box, const stock::list < uint8_t >& planes, stock::list < uint8_t >& out );

	bool exr_unpack_blocks ( const exr_part& part, const exr_box& box, const uint8_t* from, int32_t size, stock::list < uint16_t >& curve, stock::list < uint8_t >& planes );

	void exr_unpack_logs ( stock::list < uint16_t >& curve );

	void exr_unpack_block ( const uint8_t* from, bool flat, uint16_t* out );

	void exr_unpack_lines ( const exr_part& part, const exr_box& box, const stock::list < uint8_t >& planes, stock::list < uint8_t >& out );

}
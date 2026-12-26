#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define ARM_UNWINDING_FRAME 0xE1
#define ARM_UNWINDING_NOTHING 0xE3
#define ARM_UNWINDING_END 0xE4
#define ARM_UNWINDING_MOST_INSTRUCTIONS 262143
#define ARM_UNWINDING_MOST_PLACES 65535
#define ARM_UNWINDING_MOST_WORDS 255
#define ARM_UNWINDING_SHORT_COUNT 31
#define ARM_UNWINDING_HANDLER 0x10

namespace code {

	struct arm_unwinding_step {

		uint8_t bytes [ 4 ] = { ARM_UNWINDING_NOTHING, 0, 0, 0 };
		int32_t count = 1;

	};

	arm_unwinding_step arm_unwinding_one ( uint8_t value );

	arm_unwinding_step arm_unwinding_grown ( int64_t size );

	arm_unwinding_step arm_unwinding_saved ( int32_t first, int32_t second, int64_t offset, bool pushed );

	bool arm_unwinding_write ( const stock::list < arm_unwinding_step >& entry, const stock::list < arm_unwinding_step >& leaving, const stock::list < int32_t >& places, int64_t code_size, stock::list < uint8_t >& out );

}
#pragma once

#include "code/compile/back/assemble/assemble.h"

#define LANDINGS_LEFT_OUT 0xFF
#define LANDINGS_NUMBERS 0x01
#define LANDINGS_DISTANCE_HELD 0x9B

namespace code {

	void landings_write ( const ir_function& from, assembled_function& out );

	void landings_calls ( const assembled_function& from, const stock::list < int32_t >& actions, stock::list < uint8_t >& out );

	int32_t landings_actions ( const ir_function& from, const ir_pad& pad, int32_t ends, stock::list < uint8_t >& out );

	void landings_types ( const ir_function& from, int32_t count, assembled_function& out );

}
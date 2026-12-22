#pragma once

#include "code/compile/link/coff/coff.h"

#define CONTAINER_BLOCK 4096
#define CONTAINER_FIRST_BLOCK 3

namespace code {

	void container_write ( const stock::list < stock::list < uint8_t > >& streams, stock::list < uint8_t >& out );

	int32_t container_blocks ( int64_t size );

	int32_t container_place ( const uint8_t* bytes, int64_t size, stock::list < uint8_t >& out, stock::list < uint32_t >& blocks );

	void container_mark_used ( stock::list < uint8_t >& out );

}
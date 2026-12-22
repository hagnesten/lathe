#pragma once

#include "code/compile/link/linker/linker.h"

#define IMAGE_DOS_SIZE 0x80
#define IMAGE_OPTIONAL_SIZE 240
#define IMAGE_CHECKSUM_FIELD 64
#define IMAGE_EXECUTABLE 0x0002
#define IMAGE_LARGE_ADDRESSES 0x0020
#define IMAGE_IS_DLL 0x2000
#define IMAGE_RELOCATIONS_STRIPPED 0x0001
#define IMAGE_HIGH_ENTROPY 0x0020
#define IMAGE_DYNAMIC_BASE 0x0040
#define IMAGE_NX_COMPATIBLE 0x0100
#define IMAGE_TERMINAL_SERVER_AWARE 0x8000

namespace code {

	void image_write ( const link_state& s, stock::list < uint8_t >& out );

	bool image_holds ( const link_state& s, int32_t output );

	void image_section_headers ( const link_state& s, stock::list < uint8_t >& out );

	void image_dos_header ( stock::list < uint8_t >& out );

	uint32_t image_checksum ( const uint8_t* bytes, int64_t size, int64_t field );

	uint32_t image_checksum_of ( const uint8_t* bytes, int64_t size );

}
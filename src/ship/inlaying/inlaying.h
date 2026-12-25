#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "ship/stamping/stamping.h"

#define INLAY_DIRECTORIES 16u
#define INLAY_EXPORTS 0u
#define INLAY_IMPORTS 1u
#define INLAY_UNWINDING 3u
#define INLAY_RELOCATIONS 5u
#define INLAY_THREAD_VARIABLES 9u
#define INLAY_LOAD_SETTINGS 10u
#define INLAY_LATE_IMPORTS 13u
#define INLAY_RELOCATION_NONE 0u
#define INLAY_RELOCATION_WHOLE 10u
#define INLAY_RELOCATION_SECTION ".reloc2"
#define INLAY_RELOCATION_FLAGS 0x42000040u
#define INLAY_NAMES_MOST 65536u

namespace ship {

	struct inlay_range {

		uint32_t address = 0;
		uint32_t size = 0;

	};

	struct inlay_section {

		uint32_t virtual_size = 0;
		uint32_t address = 0;
		uint32_t raw_size = 0;
		uint32_t raw = 0;

	};

	bool inlay_file ( const stock::text& program, const stock::text& module, stock::text& why );

	bool inlay_program ( stock::list < uint8_t >& program, const stock::list < uint8_t >& module, stock::text& why );

	bool inlay_windows ( stock::list < uint8_t >& program, const stock::list < uint8_t >& module, stock::text& why );

	bool inlay_linux ( stock::list < uint8_t >& program, const stock::list < uint8_t >& module, stock::text& why );

	bool inlay_joins ( const stock::list < uint8_t >& program, const pe_layout& into, const stock::list < uint8_t >& module, const pe_layout& from, stock::text& why );

	bool inlay_relocate ( stock::list < uint8_t >& module, const pe_layout& from, uint32_t shift, uint64_t moved, stock::list < uint8_t >& blocks );

	bool inlay_exports ( stock::list < uint8_t >& module, const pe_layout& from, uint32_t shift );

	bool inlay_shift ( stock::list < uint8_t >& module, const pe_layout& from, uint32_t address, uint32_t count, uint32_t shift );

	void inlay_append ( stock::list < uint8_t >& program, pe_layout& into, const uint8_t* name, inlay_section section, const uint8_t* bytes, uint32_t flags );

	inlay_range inlay_directory ( const stock::list < uint8_t >& program, const pe_layout& layout, uint32_t which );

	inlay_section inlay_section_at ( const stock::list < uint8_t >& program, const pe_layout& layout, uint32_t which );

	uint32_t inlay_end ( const stock::list < uint8_t >& program, const pe_layout& layout );

	uint64_t inlay_read64 ( const stock::list < uint8_t >& bytes, uint32_t at );

	void inlay_put64 ( stock::list < uint8_t >& bytes, uint32_t at, uint64_t value );

}
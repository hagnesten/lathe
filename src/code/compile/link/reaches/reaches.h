#pragma once

#include "code/compile/back/assemble/assemble.h"
#include "code/compile/link/elf_object/elf_object.h"
#include "code/compile/link/layout/layout.h"

#define REACHES_ELF_AMD64 62
#define REACHES_ELF_ARM64 183
#define REACHES_X64_ENTRY 12
#define REACHES_ARM_ENTRY 8

namespace code {

	struct reaches_kinds {

		uint16_t address = 0;
		uint16_t address_short = 0;
		uint16_t image = 0;
		uint16_t distance = 0;
		uint16_t section = 0;
		uint16_t section_relative = 0;
		uint32_t moved = 0;
		uint32_t filled = 0;
		uint32_t filled_thread = 0;
		uint32_t filled_address = 0;
		const char* loader = "";

	};

	extern const reaches_kinds reaches_known [ 2 ];

	const reaches_kinds& reaches_kinds_of ( uint16_t machine );

	uint16_t reaches_machine_of ( os::processor_kind processor );

	uint16_t reaches_elf_machine ( uint16_t machine );

	uint16_t reaches_coff_machine ( uint16_t elf );

	int64_t reaches_width ( uint16_t machine, uint16_t kind );

	coff_relocation reaches_from_code ( uint16_t machine, const assembled_relocation& moved, int32_t symbol );

	bool reaches_read ( elf_reading& r, int32_t section, int64_t offset, uint32_t symbol, uint32_t kind, int64_t addend );

	elf_object_reach reaches_write ( const coff_object& from, const coff_section& section, const coff_relocation& moved, uint8_t* at );

	layout_reach reaches_apply ( link_state& s, const coff_relocation& moved, uint8_t* at, int64_t place, int64_t target, bool absolute );

	int64_t reaches_thunk_size ( const link_state& s );

	void reaches_thunk ( const link_state& s, uint8_t* at, int64_t place, int64_t slot );

}
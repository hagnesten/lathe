#pragma once

#include "code/compile/back/assemble/assemble.h"
#include "code/compile/link/elf_object/elf_object.h"
#include "code/compile/link/layout/layout.h"

#define X64_REACHES_ADDRESS 1u
#define X64_REACHES_DISTANCE 2u
#define X64_REACHES_CALL 4u
#define X64_REACHES_SLOT 9u
#define X64_REACHES_ADDRESS32 10u
#define X64_REACHES_THREAD_SLOT 22u
#define X64_REACHES_THREAD_OFFSET 23u
#define X64_REACHES_SLOT_SHORT 41u
#define X64_REACHES_SLOT_LONG 42u
#define X64_REACHES_BY_THREAD 0x100
#define X64_REACHES_THUNK 8
#define X64_REACHES_THUNK_JUMP 6

namespace code {

	bool x64_reaches_thread_load ( uint8_t* at );

	bool x64_reaches_read ( elf_reading& r, int32_t section, int64_t offset, uint32_t symbol, uint32_t kind, int64_t addend );

	elf_object_reach x64_reaches_write ( const coff_object& from, const coff_section& section, const coff_relocation& moved, uint8_t* at );

	void x64_reaches_from_code ( const assembled_relocation& moved, coff_relocation& made );

	layout_reach x64_reaches_apply ( link_state& s, const coff_relocation& moved, uint8_t* at, int64_t place, int64_t target );

	void x64_reaches_thunk ( uint8_t* at, int64_t place, int64_t slot );

}
#pragma once

#include "code/compile/back/assemble/assemble.h"
#include "code/compile/link/elf_object/elf_object.h"
#include "code/compile/link/layout/layout.h"

#define ARM_REACHES_ADDRESS 257u
#define ARM_REACHES_ADDRESS32 258u
#define ARM_REACHES_DISTANCE_WIDE 260u
#define ARM_REACHES_DISTANCE 261u
#define ARM_REACHES_NEAR 274u
#define ARM_REACHES_PAGE 275u
#define ARM_REACHES_PAGE_UNCHECKED 276u
#define ARM_REACHES_PAGE_ADD 277u
#define ARM_REACHES_LOAD8 278u
#define ARM_REACHES_BRANCH_TEST 279u
#define ARM_REACHES_BRANCH_SHORT 280u
#define ARM_REACHES_JUMP 282u
#define ARM_REACHES_CALL 283u
#define ARM_REACHES_LOAD16 284u
#define ARM_REACHES_LOAD32 285u
#define ARM_REACHES_LOAD64 286u
#define ARM_REACHES_LOAD128 299u
#define ARM_REACHES_SLOT_PAGE 311u
#define ARM_REACHES_SLOT_LOAD 312u
#define ARM_REACHES_THREAD_SLOT_PAGE 541u
#define ARM_REACHES_THREAD_SLOT_LOAD 542u
#define ARM_REACHES_THREAD_HIGH 549u
#define ARM_REACHES_THREAD_LOW 550u
#define ARM_REACHES_THREAD_LOW_UNCHECKED 551u
#define ARM_REACHES_THREAD_ASKED_PAGE 562u
#define ARM_REACHES_THREAD_ASKED_LOAD 563u
#define ARM_REACHES_THREAD_ASKED_ADD 564u
#define ARM_REACHES_THREAD_ASKED_CALL 569u
#define ARM_REACHES_BY_SLOT_PAGE 0x100
#define ARM_REACHES_BY_SLOT_LOAD 0x101
#define ARM_REACHES_BY_THREAD_PAGE 0x102
#define ARM_REACHES_BY_THREAD_LOAD 0x103
#define ARM_REACHES_ASKED_PAGE 0x104
#define ARM_REACHES_ASKED_LOAD 0x105
#define ARM_REACHES_ASKED_REST 0x106
#define ARM_REACHES_APART 0x107
#define ARM_REACHES_THUNK 16
#define ARM_REACHES_MOST_WRITTEN 1048576
#define ARM_REACHES_ADD 0x91000000u
#define ARM_REACHES_HIGH_NUMBER 0xD2A00000u
#define ARM_REACHES_LOW_NUMBER 0xF2800000u

namespace code {

	bool arm_reaches_in_code ( uint16_t kind );

	int64_t arm_reaches_written ( const uint8_t* at, uint16_t kind );

	void arm_reaches_keep ( uint8_t* at, uint16_t kind, int64_t addend );

	coff_object arm_reaches_settle ( const coff_object& from );

	uint16_t arm_reaches_kind_of ( uint32_t kind, bool note );

	uint32_t arm_reaches_load_size ( uint32_t word );

	bool arm_reaches_read ( elf_reading& r, int32_t section, int64_t offset, uint32_t symbol, uint32_t kind, int64_t addend );

	elf_object_reach arm_reaches_write ( const coff_object& from, const coff_section& section, const coff_relocation& moved, uint8_t* at );

	void arm_reaches_from_code ( const assembled_relocation& moved, coff_relocation& made );

	void arm_reaches_put ( uint8_t* at, uint32_t mask, uint32_t field );

	void arm_reaches_put_page ( uint8_t* at, int64_t pages );

	layout_reach arm_reaches_branch ( uint8_t* at, int64_t distance, int32_t bits, int32_t shift );

	layout_reach arm_reaches_apply ( link_state& s, const coff_relocation& moved, uint8_t* at, int64_t place, int64_t target, bool absolute );

	layout_reach arm_reaches_thread ( const coff_relocation& moved, uint8_t* at, uint32_t field );

	layout_reach arm_reaches_import ( link_state& s, const coff_relocation& moved, uint8_t* at, int64_t place, int64_t target, int32_t import );

	void arm_reaches_thunk ( uint8_t* at, int64_t place, int64_t slot );

}
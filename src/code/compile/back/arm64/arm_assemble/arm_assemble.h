#pragma once

#include "code/compile/back/assemble/assemble.h"
#include "code/compile/back/arm64/arm_encode/arm_encode.h"
#include "code/compile/back/arm64/arm_unwinding/arm_unwinding.h"

#define ARM_ASSEMBLE_PAGE 4096
#define ARM_ASSEMBLE_SINGLE_PROBES 3
#define ARM_ASSEMBLE_MOST_KEPT 20
#define ARM_ASSEMBLE_COOKIE_PAGE 0x90000010u
#define ARM_ASSEMBLE_COOKIE_LOAD 0xF9400210u
#define ARM_ASSEMBLE_COOKIE_MIX 0xCB306010u
#define ARM_ASSEMBLE_COOKIE_COMPARE 0xCB100231u
#define ARM_ASSEMBLE_COOKIE_SAME 0xB4000071u
#define ARM_ASSEMBLE_COOKIE_CODE 0x52800040u
#define ARM_ASSEMBLE_HOMES 64
#define ARM_ASSEMBLE_PAIR_PUSH 0xA9800000u
#define ARM_ASSEMBLE_PAIR_POP 0xA8C00000u
#define ARM_ASSEMBLE_PAIR_STORE 0xA9000000u
#define ARM_ASSEMBLE_PAIR_LOAD 0xA9400000u
#define ARM_ASSEMBLE_NUMBERED 0x3B000000u
#define ARM_ASSEMBLE_NUMBERED_KIND 0x39000000u
#define ARM_ASSEMBLE_LANE_PAIR 0xC4000000u

namespace code {

	struct arm_assemble_frame {

		int32_t kept [ ARM_ASSEMBLE_MOST_KEPT ];
		int32_t kept_count = 0;
		int64_t kept_size = 0;
		int64_t size = 0;
		int64_t outgoing = 0;
		int32_t base = ARM_SP;
		bool takes_stack = false;
		bool coded = false;
		int32_t cookie = -1;
		int32_t cookie_symbol = -1;
		stock::list < arm_unwinding_step > entry;
		stock::list < arm_unwinding_step > leaving;

	};

	bool arm_assemble_function ( machine_function& from, int32_t cookie_symbol, assembled_function& out, stock::writer& why );

	void arm_assemble_layout ( machine_function& from, int32_t cookie_symbol, arm_assemble_frame& frame );

	bool arm_assemble_resolve ( machine_operand& operand, const machine_function& from, const arm_assemble_frame& frame );

	void arm_assemble_pair ( encode_output& out, uint32_t word, int32_t first, int32_t second, int64_t offset );

	bool arm_assemble_join ( encode_output& out );

	void arm_assemble_probe ( encode_output& out, int64_t size );

	bool arm_assemble_together ( const arm_assemble_frame& frame, int32_t first, int32_t second );

	void arm_assemble_note ( const encode_output& out, int32_t before, const arm_unwinding_step& step, stock::list < arm_unwinding_step >& into );

	void arm_assemble_cookie ( encode_output& out, const arm_assemble_frame& frame );

	void arm_assemble_check ( encode_output& out, const arm_assemble_frame& frame );

	void arm_assemble_resize ( encode_output& out, int64_t size );

	void arm_assemble_name_handler ( const ir_function& from, assembled_function& out );

	void arm_assemble_prologue ( encode_output& out, arm_assemble_frame& frame );

	void arm_assemble_epilogue ( encode_output& out, arm_assemble_frame& frame );

	bool arm_assemble_body ( machine_function& from, arm_assemble_frame& frame, const stock::list < uint8_t >& short_jumps, encode_output& out, stock::list < int32_t >& block_offsets, stock::list < int32_t >& jump_fixups, stock::list < int32_t >& landing, stock::writer& why );

	bool arm_assemble_aims ( uint8_t kind, int64_t distance );

	void arm_assemble_aim ( encode_output& out, const encode_fixup& fixup, int64_t distance );

	void arm_assemble_relocate ( const encode_output& encoded, assembled_function& out );

}
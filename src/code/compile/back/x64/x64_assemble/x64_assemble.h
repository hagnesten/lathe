#pragma once

#include "code/compile/back/assemble/assemble.h"
#include "code/compile/back/x64/x64_encode/x64_encode.h"

#define X64_ASSEMBLE_PAGE 4096
#define X64_ASSEMBLE_SINGLE_PROBES 3
#define X64_ASSEMBLE_UNWIND_VERSION 1
#define X64_ASSEMBLE_EXCEPTION_HANDLER 1
#define X64_ASSEMBLE_UNWIND_HANDLER 2
#define X64_ASSEMBLE_SET_FRAME 3

namespace code {

	struct x64_assemble_frame {

		int32_t pushed [ 16 ];
		int32_t push_count = 0;
		int32_t vectors [ 16 ];
		int32_t vector_offsets [ 16 ];
		int32_t vector_count = 0;
		int64_t size = 0;
		int64_t outgoing = 0;
		int32_t base = MACHINE_RSP;
		bool takes_stack = false;
		int64_t cookie = -1;
		int32_t cookie_symbol = -1;

	};

	bool x64_assemble_function ( machine_function& from, int32_t cookie_symbol, assembled_function& out, stock::writer& why );

	void x64_assemble_layout ( machine_function& from, int32_t cookie_symbol, x64_assemble_frame& frame );

	bool x64_assemble_resolve ( machine_operand& operand, const machine_function& from, const x64_assemble_frame& frame );

	bool x64_assemble_prologue ( encode_output& out, const x64_assemble_frame& frame, stock::list < uint8_t >& codes, int32_t& prologue );

	bool x64_assemble_epilogue ( encode_output& out, const x64_assemble_frame& frame, int32_t fail_label );

	bool x64_assemble_body ( machine_function& from, const x64_assemble_frame& frame, const stock::list < uint8_t >& short_jumps, encode_output& out, stock::list < int32_t >& block_offsets, stock::list < int32_t >& jump_fixups, stock::list < int32_t >& landing, int32_t& prologue, stock::list < uint8_t >& codes, stock::writer& why );

	void x64_assemble_relocate ( const encode_output& encoded, assembled_function& out );

	void x64_assemble_unwind ( const stock::list < uint8_t >& codes, int32_t prologue, bool based, stock::list < uint8_t >& out );

	void x64_assemble_name_handler ( const ir_function& from, assembled_function& out );

}
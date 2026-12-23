#pragma once

#include "code/compile/back/machine/machine.h"
#include "code/compile/back/encode/encode.h"
#include "stock/strings/writer/writer.h"

#define ASSEMBLE_PAGE 4096
#define ASSEMBLE_MOST_FRAME 0x7FFF0000ll
#define ASSEMBLE_SINGLE_PROBES 3
#define ASSEMBLE_COOKIE_SYMBOL "__security_cookie"
#define ASSEMBLE_MOST_PASSES 32
#define ASSEMBLE_UNWIND_VERSION 1
#define ASSEMBLE_EXCEPTION_HANDLER 1
#define ASSEMBLE_UNWIND_HANDLER 2
#define ASSEMBLE_SET_FRAME 3

namespace code {

	struct assembled_relocation {

		int32_t offset = 0;
		int32_t symbol = -1;
		uint8_t kind = ENCODE_RELATIVE;

	};

	struct assembled_function {

		stock::list < uint8_t > bytes;
		stock::list < assembled_relocation > relocations;
		stock::list < encoded_place > places;
		stock::list < encoded_move > moves;
		stock::list < encoded_guard > guards;
		stock::list < int64_t > homes;
		stock::list < uint8_t > unwind;
		stock::list < int32_t > landing;
		stock::list < assembled_relocation > unwind_relocations;
		int32_t prologue = 0;
		int64_t frame = 0;
		int64_t outgoing = 0;
		int64_t exception_offset = -1;
		int32_t handler = -1;
		bool based = false;

	};

	struct assemble_frame {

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

	bool assemble_function ( machine_function& from, int32_t cookie_symbol, assembled_function& out, stock::writer& why );

	void assemble_layout ( machine_function& from, int32_t cookie_symbol, assemble_frame& frame );

	bool assemble_resolve ( machine_operand& operand, const machine_function& from, const assemble_frame& frame );

	bool assemble_prologue ( encode_output& out, const assemble_frame& frame, stock::list < uint8_t >& codes, int32_t& prologue );

	bool assemble_epilogue ( encode_output& out, const assemble_frame& frame, int32_t fail_label );

	void assemble_guarded ( encode_output& out, int32_t start, int32_t guard );

	bool assemble_body ( machine_function& from, const assemble_frame& frame, const stock::list < uint8_t >& short_jumps, encode_output& out, stock::list < int32_t >& block_offsets, stock::list < int32_t >& jump_fixups, stock::list < int32_t >& landing, int32_t& prologue, stock::list < uint8_t >& codes, stock::writer& why );

	void assemble_listing ( encode_output& out, const ir_listing& listing );

	void assemble_relocate ( const encode_output& encoded, assembled_function& out );

	void assemble_naked ( const machine_function& from, assembled_function& out );

	void assemble_unwind ( const stock::list < uint8_t >& codes, int32_t prologue, bool based, stock::list < uint8_t >& out );

	void assemble_push32 ( stock::list < uint8_t >& out, uint32_t value );

	void assemble_name_handler ( const ir_function& from, assembled_function& out );

	void assemble_handler ( const ir_function& from, assembled_function& out );

}
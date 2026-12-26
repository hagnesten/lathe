#pragma once

#include "code/compile/back/encode/encode.h"
#include "stock/strings/writer/writer.h"

#define ASSEMBLE_COOKIE_SYMBOL "__security_cookie"
#define ASSEMBLE_MOST_FRAME 0x7FFF0000ll
#define ASSEMBLE_MOST_PASSES 32

namespace code {

	struct assembled_relocation {

		int32_t offset = 0;
		int32_t symbol = -1;
		uint8_t kind = ENCODE_RELATIVE;
		int64_t addend = 0;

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
		int64_t above = 0;
		int32_t handler = -1;
		bool based = false;

	};

	void assemble_guarded ( encode_output& out, int32_t start, int32_t guard );

	void assemble_listing ( encode_output& out, const ir_listing& listing );

	void assemble_naked ( const machine_function& from, assembled_function& out );

	void assemble_push32 ( stock::list < uint8_t >& out, uint32_t value );

	bool assemble_function ( machine_function& from, int32_t cookie_symbol, assembled_function& out, stock::writer& why );

	void assemble_relocate ( const machine_rules& rules, const encode_output& encoded, assembled_function& out );

	void assemble_name_handler ( const ir_function& from, assembled_function& out );

	void assemble_handler ( const ir_function& from, assembled_function& out );

}
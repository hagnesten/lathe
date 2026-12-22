#pragma once

#include "code/compile/back/generate/generate.h"
#include "code/compile/link/coff/coff.h"

#define FRAMES_NOTE ".debug_frame"
#define FRAMES_LANDINGS ".gcc_except_table"
#define FRAMES_UNIT 0xFFFFFFFFu
#define FRAMES_NOTE_VERSION 4
#define FRAMES_LOADED_VERSION 1
#define FRAMES_DISTANCE 0x1B
#define FRAMES_DISTANCE_HELD 0x9B
#define FRAMES_ADVANCE 0x40
#define FRAMES_SAVED 0x80
#define FRAMES_RESTORED 0xC0
#define FRAMES_ADVANCE_FAR 0x04
#define FRAMES_REMEMBER 0x0A
#define FRAMES_RECALL 0x0B
#define FRAMES_MEASURE 0x0C
#define FRAMES_MEASURE_FROM 0x0D
#define FRAMES_DEPTH 0x0E
#define FRAMES_STACK_REGISTER 7
#define FRAMES_RETURN_REGISTER 16

namespace code {

	struct frames_writing {

		const stock::list < int32_t >* placed = nullptr;
		coff_object* out = nullptr;
		int32_t section = 0;
		int32_t symbol = -1;
		int32_t handler = -1;
		bool loaded = false;

	};

	void frames_note ( const generated_unit& code, const stock::list < int32_t >& placed, coff_object& out );

	void frames_load ( const generated_unit& code, const stock::list < int32_t >& placed, coff_object& out );

	void frames_write ( frames_writing& w, const generated_unit& code, const stock::list < int32_t >& landings );

	int32_t frames_landings ( const generated_function& one, const stock::list < int32_t >& placed, coff_object& out );

	void frames_start ( frames_writing& w );

	void frames_function ( frames_writing& w, const generated_function& one, int32_t landings );

	void frames_moves ( const stock::list < encoded_move >& moves, stock::list < uint8_t >& out );

	int32_t frames_code ( const frames_writing& w, int32_t symbol );

	void frames_distance ( coff_section& into, int32_t symbol );

	void frames_end ( coff_section& into, int32_t start );

	int32_t frames_register ( int32_t reg );

}
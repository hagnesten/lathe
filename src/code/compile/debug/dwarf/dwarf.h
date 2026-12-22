#pragma once

#include "code/compile/debug/facts/facts.h"
#include "code/compile/link/coff/coff.h"

#define DWARF_PRODUCER "Lathe"
#define DWARF_VERSION 5
#define DWARF_FRAME_VERSION 4
#define DWARF_COMPILE_UNIT 1
#define DWARF_CPP_14 0x21

#define DWARF_TAG_ARRAY 0x01
#define DWARF_TAG_CLASS 0x02
#define DWARF_TAG_CHOICE 0x04
#define DWARF_TAG_PARAMETER 0x05
#define DWARF_TAG_BLOCK 0x0B
#define DWARF_TAG_MEMBER 0x0D
#define DWARF_TAG_POINTER 0x0F
#define DWARF_TAG_REFERENCE 0x10
#define DWARF_TAG_UNIT 0x11
#define DWARF_TAG_STRUCT 0x13
#define DWARF_TAG_CALLABLE 0x15
#define DWARF_TAG_UNION 0x17
#define DWARF_TAG_MORE_PARAMETERS 0x18
#define DWARF_TAG_BASE_CLASS 0x1C
#define DWARF_TAG_LENGTH 0x21
#define DWARF_TAG_BASE_TYPE 0x24
#define DWARF_TAG_CONSTANT 0x26
#define DWARF_TAG_NAMED_VALUE 0x28
#define DWARF_TAG_FUNCTION 0x2E
#define DWARF_TAG_VARIABLE 0x34
#define DWARF_TAG_VOLATILE 0x35
#define DWARF_TAG_SPACE 0x39
#define DWARF_TAG_RVALUE 0x42

#define DWARF_LOCATION 0x02
#define DWARF_NAME 0x03
#define DWARF_SIZE 0x0B
#define DWARF_BIT_SIZE 0x0D
#define DWARF_LINES 0x10
#define DWARF_START 0x11
#define DWARF_LENGTH 0x12
#define DWARF_LANGUAGE 0x13
#define DWARF_FOLDER 0x1B
#define DWARF_VALUE 0x1C
#define DWARF_MADE_BY 0x25
#define DWARF_IMPLIED 0x34
#define DWARF_COUNT 0x37
#define DWARF_MEMBER_AT 0x38
#define DWARF_FILE 0x3A
#define DWARF_LINE 0x3B
#define DWARF_DECLARED 0x3C
#define DWARF_ENCODING 0x3E
#define DWARF_VISIBLE 0x3F
#define DWARF_DECLARED_AT 0x47
#define DWARF_TYPE 0x49
#define DWARF_RANGES 0x55
#define DWARF_BIT_AT 0x6B
#define DWARF_SCOPED 0x6D

#define DWARF_FORM_ADDRESS 0x01
#define DWARF_FORM_WORD 0x06
#define DWARF_FORM_TEXT 0x08
#define DWARF_FORM_SIGNED 0x0D
#define DWARF_FORM_NATURAL 0x0F
#define DWARF_FORM_IN_UNIT 0x13
#define DWARF_FORM_IN_SECTION 0x17
#define DWARF_FORM_STEPS 0x18
#define DWARF_FORM_PRESENT 0x19

#define DWARF_IS_TRUTH 2
#define DWARF_IS_REAL 4
#define DWARF_IS_NUMBER 5
#define DWARF_IS_NATURAL 7
#define DWARF_IS_LETTER 6
#define DWARF_IS_WIDE_LETTER 16

#define DWARF_AT_ADDRESS 0x03
#define DWARF_FOLLOW 0x06
#define DWARF_FROM_STACK 0x77

#define DWARF_RANGES_HEADER 12
#define DWARF_RANGES_HEADER 12
#define DWARF_RANGE_END 0
#define DWARF_RANGE_OF 7

#define DWARF_LINE_ADVANCE 2
#define DWARF_LINE_MOVE 3
#define DWARF_LINE_FILE 4
#define DWARF_LINE_COLUMN 5
#define DWARF_LINE_BODY 10
#define DWARF_LINE_END 1
#define DWARF_LINE_ADDRESS 2
#define DWARF_LINE_LEAST -5
#define DWARF_LINE_SPAN 14
#define DWARF_LINE_FIRST_SHORT 13
#define DWARF_LINE_PATH 1
#define DWARF_LINE_FOLDER 2

#define DWARF_FRAME_UNIT 0xFFFFFFFFu
#define DWARF_FRAME_ADVANCE 0x40
#define DWARF_FRAME_SAVED 0x80
#define DWARF_FRAME_RESTORED 0xC0
#define DWARF_FRAME_ADVANCE_FAR 0x04
#define DWARF_FRAME_REMEMBER 0x0A
#define DWARF_FRAME_RECALL 0x0B
#define DWARF_FRAME_START 0x0C
#define DWARF_FRAME_DEPTH 0x0E
#define DWARF_STACK_REGISTER 7
#define DWARF_RETURN_REGISTER 16

namespace code {

	struct dwarf_awaited {

		int32_t at = 0;
		int32_t type = -1;

	};

	struct dwarf_inside {

		stock::list < int32_t > functions;
		stock::list < int32_t > globals;

	};

	struct dwarf_level {

		stock::list < int32_t > spaces;
		stock::list < int32_t > types;
		stock::list < int32_t > functions;
		stock::list < int32_t > globals;

	};

	struct dwarf_writing {

		const unit_facts* facts = nullptr;
		const generated_unit* code = nullptr;
		const ir_module* module = nullptr;
		const stock::list < int32_t >* placed = nullptr;
		coff_object* out = nullptr;
		int32_t info = 0;
		int32_t shapes = 0;
		int32_t lines = 0;
		int32_t ranges = 0;
		int32_t frames = 0;
		int32_t frame_symbol = -1;
		stock::list < stock::text > known;
		stock::list < uint8_t > shape;
		stock::list < uint8_t > values;
		stock::list < coff_relocation > moved;
		stock::list < dwarf_awaited > pending;
		stock::list < dwarf_awaited > awaited;
		stock::list < int32_t > type_at;
		stock::list < dwarf_level > levels;
		stock::list < dwarf_inside > inside;
		stock::list < int32_t > function_at;
		stock::list < int32_t > global_at;

	};

	void dwarf_write ( const unit_facts& facts, const generated_unit& code, const ir_module& module, const stock::list < int32_t >& placed, coff_object& out );

	int32_t dwarf_section ( coff_object& out, const char* name );

	void dwarf_natural ( stock::list < uint8_t >& out, uint64_t value );

	void dwarf_signed ( stock::list < uint8_t >& out, int64_t value );

	void dwarf_text ( stock::list < uint8_t >& out, const char* letters );

	void dwarf_moved ( stock::list < coff_relocation >& into, int32_t offset, int32_t symbol, uint16_t kind );

	void dwarf_address ( coff_section& into, int32_t symbol );

	void dwarf_size ( coff_section& into, int32_t start );

	void dwarf_open ( dwarf_writing& w, uint8_t tag, bool children );

	void dwarf_close ( dwarf_writing& w );

	void dwarf_part ( dwarf_writing& w, uint8_t attribute, uint8_t form );

	void dwarf_end ( dwarf_writing& w );

	int32_t dwarf_reached ( const dwarf_writing& w );

	void dwarf_name ( dwarf_writing& w, uint8_t attribute, const stock::text& name );

	void dwarf_number ( dwarf_writing& w, uint8_t attribute, uint64_t value );

	void dwarf_flag ( dwarf_writing& w, uint8_t attribute );

	void dwarf_typed ( dwarf_writing& w, int32_t type );

	void dwarf_within ( dwarf_writing& w, uint8_t attribute, int32_t section );

	void dwarf_span ( dwarf_writing& w, int32_t symbol, int32_t first, int32_t end );

	void dwarf_steps ( dwarf_writing& w, const stock::list < uint8_t >& steps );

	void dwarf_place ( dwarf_writing& w, int32_t file, int32_t line );

	void dwarf_type ( dwarf_writing& w, int32_t index );

	void dwarf_members ( dwarf_writing& w, const fact_type& one );

	void dwarf_variable ( dwarf_writing& w, const fact_variable& one );

	void dwarf_block ( dwarf_writing& w, const fact_function& from, int32_t& at, int32_t end );

	void dwarf_name_of ( dwarf_writing& w, const stock::text& name, int32_t symbol, int32_t type, int32_t file, int32_t line );

	void dwarf_declared ( dwarf_writing& w, int32_t type );

	void dwarf_function ( dwarf_writing& w, int32_t index );

	void dwarf_global ( dwarf_writing& w, int32_t index );

	void dwarf_space ( dwarf_writing& w, int32_t space );

	void dwarf_unit ( dwarf_writing& w );

	void dwarf_lines ( dwarf_writing& w );

	void dwarf_line_steps ( dwarf_writing& w, const fact_function& one, coff_section& out );

	void dwarf_ranges ( dwarf_writing& w );

	void dwarf_frames ( dwarf_writing& w );

	void dwarf_frame ( dwarf_writing& w, const generated_function& one );

	int32_t dwarf_register ( int32_t reg );

}
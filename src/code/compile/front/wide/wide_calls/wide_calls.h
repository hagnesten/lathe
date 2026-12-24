#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/wide/wide_table/wide_table.h"

#define WIDE_SIZE 32
#define WIDE_MASK 0
#define WIDE_FIRST 1
#define WIDE_SECOND 2
#define WIDE_INTO 3
#define WIDE_NO_BYTE -1

namespace code {

	struct wide_form {

		uint8_t form = 0;
		uint8_t opcode = 0;
		bool wide = false;

	};

	struct wide_call_state {

		ir_listing listing;
		stock::list < int32_t > values;
		wide_form form;
		int32_t into = WIDE_FIRST;
		int32_t second = WIDE_SECOND;
		int32_t byte = WIDE_NO_BYTE;
		bool memory = false;
		bool masked = false;

	};

	const wide_function* wide_of ( const translation& t, int32_t function_index );

	void wide_bytes ( stock::list < uint8_t >& out, const int32_t* bytes, int32_t count );

	void wide_prefix ( stock::list < uint8_t >& out, const wide_form& form, int32_t reg, int32_t other, int32_t rm );

	void wide_register ( stock::list < uint8_t >& out, const wide_form& form, int32_t reg, int32_t other, int32_t rm );

	void wide_memory ( stock::list < uint8_t >& out, const wide_form& form, int32_t reg, int32_t other, int32_t address );

	void wide_give ( wide_call_state& state, int32_t where, int32_t value );

	void wide_take ( translation& t, wide_call_state& state, int32_t where, int32_t value, bool wide );

	bool wide_arguments ( translation& t, const wide_function& called, wide_call_state& state, const type_entry& type, const stock::list < int32_t >& given, int32_t place );

	void wide_gather ( wide_call_state& state, int32_t scale, bool everything );

	void wide_instruction ( const wide_function& called, wide_call_state& state );

	void wide_keep ( wide_call_state& state, char result, bool wide );

	void wide_run ( translation& t, const wide_function& called, const type_entry& type, const stock::list < int32_t >& given, int32_t slot, int32_t place );

	void wide_move ( translation& t, const wide_function& called, const type_entry& type, const stock::list < int32_t >& given, int32_t slot );

	int32_t wide_element ( translation& t, const wide_function& called, const type_entry& type, const stock::list < int32_t >& given, int32_t slot, int32_t place );

	operand wide_call ( translation& t, const wide_function& called, int32_t function_type, const stock::list < operand >& arguments, int32_t place );

}
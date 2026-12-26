#pragma once

#include "code/compile/middle/ir/ir.h"

#define LONG_SPLIT_SIZE 16
#define LONG_SPLIT_LOAD 0x28DB
#define LONG_SPLIT_STORE 0x38DB
#define LONG_SPLIT_LOAD_SINGLE 0x00D9
#define LONG_SPLIT_STORE_SINGLE 0x18D9
#define LONG_SPLIT_LOAD_DOUBLE 0x00DD
#define LONG_SPLIT_STORE_DOUBLE 0x18DD
#define LONG_SPLIT_LOAD_INTEGER 0x00DB
#define LONG_SPLIT_LOAD_LONG 0x28DF
#define LONG_SPLIT_ADD_SINGLE 0x00D8
#define LONG_SPLIT_SUBTRACT_SINGLE 0x20D8
#define LONG_SPLIT_ROOT 0xFAD9
#define LONG_SPLIT_ORDER 0xE9DF
#define LONG_SPLIT_DROP 0xD8DD

namespace code {

	struct long_home {

		int32_t slot = -1;
		int32_t block = -1;

	};

	struct long_listing {

		ir_listing listing;
		stock::list < int32_t > values;

	};

	struct long_state {

		ir_module* module = nullptr;
		ir_function* into = nullptr;
		int32_t after = -1;
		stock::list < ir_type > types;
		stock::list < long_home > homes;
		stock::list < int32_t > phis;

	};

	void long_split ( ir_module& module, int32_t function_index );

	void long_split_instruction ( long_state& s, int32_t value );

	ir_type long_split_type ( const long_state& s, int32_t value );

	int32_t long_split_data ( long_state& s, const char* name, const void* bytes, int32_t size );

	int32_t long_split_constant ( long_state& s, int32_t value );

	int32_t long_split_value ( long_state& s, int32_t value );

	int32_t long_split_address ( long_state& s, int32_t value );

	int32_t long_split_kept ( long_state& s, int32_t value );

	void long_split_become ( long_state& s, int32_t value, ir_op op, ir_type type, int32_t a, int32_t b );

	void long_split_push ( long_listing& made, int32_t code, int32_t reg );

	void long_split_bytes ( long_listing& made, const uint8_t* bytes, int32_t count );

	void long_split_give ( long_listing& made, int32_t reg, int32_t value );

	void long_split_finish ( long_state& s, long_listing& made );

	int32_t long_split_call ( long_state& s, const char* name, ir_type result, int32_t a, int32_t b );

	int32_t long_split_shift ( long_state& s, bool upper, int32_t condition );

	void long_split_arithmetic ( long_state& s, int32_t value );

	void long_split_opposite ( long_state& s, int32_t value );

	void long_split_compare ( long_state& s, int32_t value );

	void long_split_from_integer ( long_state& s, int32_t value );

	void long_split_to_integer ( long_state& s, int32_t value );

	void long_split_resize ( long_state& s, int32_t value );

	void long_split_take ( long_state& s, int32_t slot, bool pair );

	void long_split_result ( long_state& s, int32_t value );

	void long_split_return ( long_state& s, int32_t value );

}
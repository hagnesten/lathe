#pragma once

#include "code/compile/back/encode/encode.h"
#include "code/compile/middle/ir/ir.h"

#define LISTING_FORM_COUNT 54
#define LISTING_FIXED_COUNT 38
#define LISTING_CONDITION_COUNT 30

namespace code {

	enum class listing_shape : uint8_t {

		MOVE,
		GROUP,
		TEST,
		LOAD_ADDRESS,
		MULTIPLY,
		SINGLE,
		SHIFT,
		SCAN,
		SWAP_BYTES,
		EXCHANGE,
		EXTEND,
		CONDITIONAL_SET,
		CONDITIONAL_MOVE,
		CONDITIONAL_JUMP,
		JUMP,
		CALL,
		PUSH,
		POP,
		VECTOR_MOVE

	};

	struct listing_form {

		const char* name = "";
		listing_shape shape = listing_shape::MOVE;
		int32_t opcode = 0;
		uint8_t from = 0;
		uint8_t to = 0;

	};

	struct listing_fixed {

		const char* name = "";
		uint8_t count = 0;
		uint8_t bytes [ 3 ] = { };

	};

	struct listing_condition {

		const char* name = "";
		uint8_t code = 0;

	};

	struct listing_binding {

		stock::text name;
		machine_operand operand;

	};

	struct listing_line {

		encode_output made;
		stock::text label;
		int32_t condition = -1;
		int32_t target = -1;
		int32_t offset = 0;
		bool jumps = false;
		bool far = false;

	};

	struct listing_label {

		stock::text name;
		int32_t line = 0;

	};

	struct listing_state {

		ir_module* module = nullptr;
		const listing_binding* bindings = nullptr;
		int32_t binding_count = 0;
		bool bound = false;
		const char* at = nullptr;
		const char* end = nullptr;
		uint8_t segment = 0;
		uint8_t address = 0;
		stock::list < listing_line > lines;
		stock::list < listing_label > labels;

	};

	extern const listing_form listing_forms [ LISTING_FORM_COUNT ];

	extern const listing_fixed listing_fixeds [ LISTING_FIXED_COUNT ];

	extern const listing_condition listing_conditions [ LISTING_CONDITION_COUNT ];

	bool listing_assemble ( ir_module& module, const stock::text& letters, const stock::list < listing_binding >& bindings, bool bound, encode_output& out, stock::writer& why );

	int32_t listing_register ( const stock::text& name, uint8_t& width );

	bool listing_is_name ( char one );

	void listing_spaces ( listing_state& s );

	bool listing_take ( listing_state& s, char one );

	stock::text listing_word ( listing_state& s );

	bool listing_number ( listing_state& s, int64_t& out );

	bool listing_reads_number ( const listing_state& s );

	bool listing_bound ( listing_state& s, machine_operand& out );

	bool listing_displacement ( listing_state& s, machine_operand& out );

	bool listing_memory ( listing_state& s, machine_operand& out );

	bool listing_operand ( listing_state& s, machine_operand& out );

	int32_t listing_symbol ( ir_module& module, const stock::text& name );

	void listing_take_labels ( listing_state& s );

	bool listing_statement ( listing_state& s );

	bool listing_find_fixed ( const stock::text& word, encode_output& out );

	bool listing_find_form ( const stock::text& word, listing_form& out, uint8_t& size );

	bool listing_condition_of ( const char* name, int32_t size, uint8_t& code );

	bool listing_jump ( listing_state& s, const listing_form& form, listing_line& line );

	bool listing_extend ( const listing_form& form, const stock::list < machine_operand >& given, encode_output& out );

	bool listing_sized ( const listing_form& form, uint8_t& size, stock::list < machine_operand >& given );

	bool listing_encode ( const listing_form& form, uint8_t size, stock::list < machine_operand >& given, encode_output& out );

	bool listing_encode_single ( int32_t opcode, uint8_t size, const machine_operand& given, encode_output& out );

	bool listing_encode_multiply ( uint8_t size, const stock::list < machine_operand >& given, encode_output& out );

	bool listing_encode_shift ( int32_t field, uint8_t size, const stock::list < machine_operand >& given, encode_output& out );

	bool listing_encode_stack ( bool push, const machine_operand& given, encode_output& out );

	bool listing_aim ( listing_state& s, stock::writer& why );

	int32_t listing_settle ( listing_state& s );

	int32_t listing_distance ( const listing_state& s, const listing_line& from, int32_t end, int32_t size );

	void listing_place ( listing_state& s, int32_t end, encode_output& out );

	int32_t listing_target ( const listing_state& s, int32_t line );

}
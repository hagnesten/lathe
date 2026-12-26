#pragma once

#include "code/compile/back/listing/listing.h"
#include "code/compile/back/x64/x64_encode/x64_encode.h"

#define X64_LISTING_FORM_COUNT 54
#define X64_LISTING_FIXED_COUNT 38
#define X64_LISTING_CONDITION_COUNT 30

namespace code {

	enum class x64_listing_shape : uint8_t {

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

	struct x64_listing_form {

		const char* name = "";
		x64_listing_shape shape = x64_listing_shape::MOVE;
		int32_t opcode = 0;
		uint8_t from = 0;
		uint8_t to = 0;

	};

	struct x64_listing_fixed {

		const char* name = "";
		uint8_t count = 0;
		uint8_t bytes [ 3 ] = { };

	};

	struct x64_listing_condition {

		const char* name = "";
		uint8_t code = 0;

	};

	struct x64_listing_line {

		encode_output made;
		stock::text label;
		int32_t condition = -1;
		int32_t target = -1;
		int32_t offset = 0;
		bool jumps = false;
		bool far = false;

	};

	struct x64_listing_label {

		stock::text name;
		int32_t line = 0;

	};

	struct x64_listing_state {

		ir_module* module = nullptr;
		const listing_binding* bindings = nullptr;
		int32_t binding_count = 0;
		bool bound = false;
		const char* at = nullptr;
		const char* end = nullptr;
		uint8_t segment = 0;
		uint8_t address = 0;
		stock::list < x64_listing_line > lines;
		stock::list < x64_listing_label > labels;

	};

	extern const x64_listing_form x64_listing_forms [ X64_LISTING_FORM_COUNT ];

	extern const x64_listing_fixed x64_listing_fixeds [ X64_LISTING_FIXED_COUNT ];

	extern const x64_listing_condition x64_listing_conditions [ X64_LISTING_CONDITION_COUNT ];

	bool x64_listing_assemble ( ir_module& module, const stock::text& letters, const stock::list < listing_binding >& bindings, bool bound, encode_output& out, stock::writer& why );

	int32_t x64_listing_register ( const stock::text& name, uint8_t& width );

	bool x64_listing_is_name ( char one );

	void x64_listing_spaces ( x64_listing_state& s );

	bool x64_listing_take ( x64_listing_state& s, char one );

	stock::text x64_listing_word ( x64_listing_state& s );

	bool x64_listing_number ( x64_listing_state& s, int64_t& out );

	bool x64_listing_reads_number ( const x64_listing_state& s );

	bool x64_listing_bound ( x64_listing_state& s, machine_operand& out );

	bool x64_listing_displacement ( x64_listing_state& s, machine_operand& out );

	bool x64_listing_memory ( x64_listing_state& s, machine_operand& out );

	bool x64_listing_operand ( x64_listing_state& s, machine_operand& out );

	int32_t x64_listing_symbol ( ir_module& module, const stock::text& name );

	void x64_listing_take_labels ( x64_listing_state& s );

	bool x64_listing_statement ( x64_listing_state& s );

	bool x64_listing_find_fixed ( const stock::text& word, encode_output& out );

	bool x64_listing_find_form ( const stock::text& word, x64_listing_form& out, uint8_t& size );

	bool x64_listing_condition_of ( const char* name, int32_t size, uint8_t& code );

	bool x64_listing_jump ( x64_listing_state& s, const x64_listing_form& form, x64_listing_line& line );

	bool x64_listing_extend ( const x64_listing_form& form, const stock::list < machine_operand >& given, encode_output& out );

	bool x64_listing_sized ( const x64_listing_form& form, uint8_t& size, stock::list < machine_operand >& given );

	bool x64_listing_encode ( const x64_listing_form& form, uint8_t size, stock::list < machine_operand >& given, encode_output& out );

	bool x64_listing_encode_single ( int32_t opcode, uint8_t size, const machine_operand& given, encode_output& out );

	bool x64_listing_encode_multiply ( uint8_t size, const stock::list < machine_operand >& given, encode_output& out );

	bool x64_listing_encode_shift ( int32_t field, uint8_t size, const stock::list < machine_operand >& given, encode_output& out );

	bool x64_listing_encode_stack ( bool push, const machine_operand& given, encode_output& out );

	bool x64_listing_aim ( x64_listing_state& s, stock::writer& why );

	int32_t x64_listing_settle ( x64_listing_state& s );

	int32_t x64_listing_distance ( const x64_listing_state& s, const x64_listing_line& from, int32_t end, int32_t size );

	void x64_listing_place ( x64_listing_state& s, int32_t end, encode_output& out );

	int32_t x64_listing_target ( const x64_listing_state& s, int32_t line );

}
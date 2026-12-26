#pragma once

#include "code/compile/middle/ir/ir.h"
#include "code/compile/back/machine/machine.h"

namespace code {

	struct select_rotation {

		int32_t value = -1;
		int32_t amount = -1;
		int32_t fixed = -1;
		bool backward = false;

	};

	struct select_state {

		ir_module* module = nullptr;
		const ir_function* from = nullptr;
		machine_function* into = nullptr;
		stock::list < int32_t > vreg;
		stock::list < int32_t > uses;
		stock::list < uint8_t > folded;
		stock::list < select_rotation > rotations;
		stock::list < int32_t > rotation_of;
		stock::list < int32_t > first_block;
		stock::list < int32_t > last_block;
		stock::list < int32_t > terminator;
		stock::list < int32_t > slot_of;
		stock::list < int32_t > phi_temp;
		int32_t rest_slot = -1;
		int32_t current = -1;

	};

	bool select_function ( ir_module& module, int32_t function_index, machine_function& out, stock::writer& why );

	uint8_t select_size ( ir_type type );

	bool select_float ( ir_type type );

	uint8_t select_kind ( ir_type type );

	int32_t select_vreg ( select_state& s, int32_t value );

	machine_operand select_incoming ( int64_t offset, uint8_t size );

	bool select_is_place ( ir_op op );

	int32_t select_constant_symbol ( select_state& s, const uint8_t* bytes, int32_t size, int32_t align );

	machine_instruction& select_emit ( select_state& s, machine_op op, uint8_t size, const machine_operand& a, const machine_operand& b );

	int32_t select_split ( select_state& s );

	void select_unwind ( select_state& s, machine_instruction& from, int32_t block );

	void select_phis ( select_state& s );

	void select_landings ( select_state& s );

	bool select_is_compare_folded ( select_state& s, int32_t branch_value );

}
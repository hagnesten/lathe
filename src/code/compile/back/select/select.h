#pragma once

#include "code/compile/middle/ir/ir.h"
#include "code/compile/back/machine/machine.h"

#define SELECT_MOST_MOVED 128
#define SELECT_MOST_MOVED_WIDE 256

namespace code {

	struct select_state {

		ir_module* module = nullptr;
		const ir_function* from = nullptr;
		machine_function* into = nullptr;
		stock::list < int32_t > vreg;
		stock::list < int32_t > uses;
		stock::list < uint8_t > folded;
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

	machine_op select_move ( ir_type type );

	int32_t select_vreg ( select_state& s, int32_t value );

	int32_t select_register ( select_state& s, int32_t value );

	machine_operand select_incoming ( int64_t offset, uint8_t size );

	bool select_is_place ( ir_op op );

	int32_t select_from_memory ( const ir_function& from, const ir_instruction& one );

	machine_op select_sum ( ir_op op );

	int32_t select_changed ( const select_state& s, const ir_instruction& store );

	void select_loads ( select_state& s );

	void select_arguments ( select_state& s );

	void select_rest ( select_state& s, const machine_places& named );

	void select_wide ( select_state& s, uint16_t flags, int32_t address, bool returning, uint32_t& reads );

	machine_operand select_operand ( select_state& s, int32_t value, bool immediate );

	machine_operand select_memory ( select_state& s, int32_t address, uint8_t size );

	machine_operand select_constant ( select_state& s, const ir_instruction& one );

	int32_t select_constant_symbol ( select_state& s, const uint8_t* bytes, int32_t size, int32_t align );

	machine_instruction& select_emit ( select_state& s, machine_op op, uint8_t size, const machine_operand& a, const machine_operand& b );

	int32_t select_split ( select_state& s );

	void select_instruction ( select_state& s, int32_t value );

	uint8_t select_flags ( select_state& s, const ir_instruction& one );

	void select_compare ( select_state& s, const ir_instruction& one, int32_t yes, int32_t no, int32_t result );

	void select_call ( select_state& s, int32_t value );

	void select_bits ( select_state& s, int32_t value );

	void select_listing ( select_state& s, const ir_instruction& one );

	int32_t select_masked ( select_state& s, int32_t from, int32_t mask, int32_t shift, uint8_t width );

	void select_unwind ( select_state& s, machine_instruction& from, int32_t block );

	machine_op select_real_op ( ir_op op, bool single );

	void select_lanes ( select_state& s, int32_t value );

	int64_t select_most_moved ( const select_state& s );

	uint8_t select_chunk ( const select_state& s, int64_t left );

	void select_copy_memory ( select_state& s, const ir_instruction& one );

	void select_zero_memory ( select_state& s, const ir_instruction& one );

	void select_phis ( select_state& s );

	void select_landings ( select_state& s );

	bool select_is_scale ( const ir_function& from, const ir_instruction& one );

	bool select_is_offset ( const ir_instruction& one );

	void select_addresses ( select_state& s );

	void select_fold_address ( select_state& s, stock::list < int32_t >& wanted, int32_t address, int64_t offset, bool indexed, bool far );

	bool select_is_compare_folded ( select_state& s, int32_t branch_value );

	uint8_t select_condition ( ir_op op );

}
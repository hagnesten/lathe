#pragma once

#include "code/compile/back/select/select.h"

#define X64_SELECT_MOST_MOVED 128
#define X64_SELECT_MOST_MOVED_WIDE 256

namespace code {

	machine_op x64_select_move ( ir_type type );

	int32_t x64_select_register ( select_state& s, int32_t value );

	int32_t x64_select_from_memory ( const ir_function& from, const ir_instruction& one );

	machine_op x64_select_sum ( ir_op op );

	int32_t x64_select_changed ( const select_state& s, const ir_instruction& store );

	void x64_select_loads ( select_state& s );

	void x64_select_arguments ( select_state& s );

	void x64_select_rest ( select_state& s, const machine_places& named );

	void x64_select_wide ( select_state& s, uint16_t flags, int32_t address, bool returning, uint64_t& reads );

	machine_operand x64_select_operand ( select_state& s, int32_t value, bool immediate );

	machine_operand x64_select_memory ( select_state& s, int32_t address, uint8_t size );

	machine_operand x64_select_constant ( select_state& s, const ir_instruction& one );

	void x64_select_instruction ( select_state& s, int32_t value );

	uint8_t x64_select_flags ( select_state& s, const ir_instruction& one );

	void x64_select_compare ( select_state& s, const ir_instruction& one, int32_t yes, int32_t no, int32_t result );

	void x64_select_call ( select_state& s, int32_t value );

	void x64_select_bits ( select_state& s, int32_t value );

	void x64_select_listing ( select_state& s, const ir_instruction& one );

	int32_t x64_select_masked ( select_state& s, int32_t from, int32_t mask, int32_t shift, uint8_t width );

	machine_op x64_select_real_op ( ir_op op, bool single );

	void x64_select_lanes ( select_state& s, int32_t value );

	int64_t x64_select_most_moved ( const select_state& s );

	uint8_t x64_select_chunk ( const select_state& s, int64_t left );

	void x64_select_copy_memory ( select_state& s, const ir_instruction& one );

	void x64_select_zero_memory ( select_state& s, const ir_instruction& one );

	bool x64_select_is_scale ( const ir_function& from, const ir_instruction& one );

	void x64_select_landing ( select_state& s );

	bool x64_select_is_offset ( const ir_instruction& one );

	void x64_select_addresses ( select_state& s );

	void x64_select_fold_address ( select_state& s, stock::list < int32_t >& wanted, int32_t address, int64_t offset, bool indexed, bool far );

	uint8_t x64_select_condition ( ir_op op );

}
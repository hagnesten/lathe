#pragma once

#include "code/compile/back/arm64/arm_select/arm_select.h"

namespace code {

	int32_t arm_fields_length ( uint64_t bits, uint8_t width );

	int32_t arm_fields_shift ( const ir_function& from, const ir_instruction& one );

	int32_t arm_fields_plain ( const select_state& s, int32_t value, const ir_instruction& user, stock::list < int32_t >& passed );

	bool arm_fields_opposite ( const select_state& s, const ir_instruction& up, const ir_instruction& down, select_rotation& out, stock::list < int32_t >& folds );

	bool arm_fields_rotates ( const select_state& s, const ir_instruction& one, select_rotation& out, stock::list < int32_t >& folds );

	void arm_fields_rotate ( select_state& s, const ir_instruction& one, int32_t made );

	bool arm_fields_turns ( select_state& s, int32_t value );

	bool arm_fields_combine ( select_state& s, int32_t value );

	void arm_fields_up ( select_state& s, int32_t value, uint8_t width, int32_t shift, int32_t made );

	bool arm_fields_extend ( select_state& s, const ir_instruction& one, int32_t made );

	bool arm_fields_widens ( const select_state& s, const ir_instruction& one );

	void arm_fields_multiply ( select_state& s, const ir_instruction& one, int32_t made, bool subtracts, int32_t third );

}
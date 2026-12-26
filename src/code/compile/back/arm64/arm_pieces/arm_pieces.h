#pragma once

#include "code/compile/back/registers/pieces/pieces.h"

namespace code {

	bool arm_pieces_moves ( machine_op op );

	bool arm_pieces_can_remake ( const machine_instruction& one );

	bool arm_pieces_fold ( const register_state& s, const register_plan& plan, machine_instruction& one );

	machine_instruction arm_pieces_load ( const register_state& s, const register_plan& plan, int32_t to, int32_t place );

	machine_instruction arm_pieces_store ( const register_state& s, const register_plan& plan, int32_t from, int32_t place );

}
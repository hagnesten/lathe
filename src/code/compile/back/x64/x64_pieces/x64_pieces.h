#pragma once

#include "code/compile/back/registers/pieces/pieces.h"

namespace code {

	bool x64_pieces_moves ( machine_op op );

	bool x64_pieces_can_remake ( const machine_instruction& one );

	bool x64_pieces_reads_memory ( machine_op op );

	bool x64_pieces_is_sum ( machine_op op );

	bool x64_pieces_fold ( const register_state& s, const register_plan& plan, machine_instruction& one, bool reads, bool writes );

	bool x64_pieces_fold_maker ( const register_plan& plan, machine_instruction& one );

	machine_op x64_pieces_move ( const register_state& s, const register_plan& plan );

	machine_instruction x64_pieces_load ( const register_state& s, const register_plan& plan, int32_t to, int32_t place );

	machine_instruction x64_pieces_store ( const register_state& s, const register_plan& plan, int32_t from, int32_t place );

}
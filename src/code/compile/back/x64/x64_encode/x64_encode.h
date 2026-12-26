#pragma once

#include "code/compile/back/encode/encode.h"

namespace code {

	int32_t x64_encode_number ( int32_t reg );

	bool x64_encode_rex ( encode_output& out, bool wide, int32_t reg_field, const machine_operand& rm, bool byte_operands );

	bool x64_encode_rm ( encode_output& out, int32_t reg_field, const machine_operand& rm, int32_t trailing );

	bool x64_encode_form ( encode_output& out, uint8_t prefix, bool wide, const uint8_t* opcode, int32_t opcode_size, int32_t reg_field, const machine_operand& rm, bool byte_operands, int32_t trailing );

	bool x64_encode_alu ( encode_output& out, int32_t group, const machine_instruction& one );

	bool x64_encode_move ( encode_output& out, const machine_instruction& one );

	bool x64_encode_sse ( encode_output& out, uint8_t prefix, uint8_t opcode, bool wide, const machine_operand& reg, const machine_operand& rm );

	bool x64_encode_lanes ( encode_output& out, const machine_instruction& one );

	bool x64_encode_one ( encode_output& out, const machine_instruction& one, bool short_jump );

}
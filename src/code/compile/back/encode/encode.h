#pragma once

#include "code/compile/back/machine/machine.h"

#define ENCODE_RELATIVE 0
#define ENCODE_SECTION_RELATIVE 1

namespace code {

	struct encode_fixup {

		int32_t offset = 0;
		int32_t symbol = -1;
		int32_t label = -1;
		int64_t addend = 0;
		bool short_jump = false;
		uint8_t kind = 0;

	};

	struct encoded_place {

		int32_t offset = 0;
		int32_t place = -1;

	};

	enum class frame_move : uint8_t {

		PUSHED,
		GROWN,
		BASED,
		LEAVING,
		SHRUNK,
		POPPED,
		LEFT

	};

	struct encoded_move {

		int32_t offset = 0;
		frame_move move = frame_move::GROWN;
		int32_t reg = -1;
		int64_t depth = 0;

	};

	struct encoded_guard {

		int32_t start = 0;
		int32_t end = 0;
		int32_t guard = -1;

	};

	struct encode_output {

		stock::list < encoded_place > places;
		stock::list < encoded_move > moves;
		stock::list < encoded_guard > guards;
		stock::list < uint8_t > bytes;
		stock::list < encode_fixup > fixups;

	};

	int32_t encode_number ( int32_t reg );

	void encode_byte ( encode_output& out, uint8_t value );

	void encode_value ( encode_output& out, int64_t value, int32_t size );

	bool encode_rex ( encode_output& out, bool wide, int32_t reg_field, const machine_operand& rm, bool byte_operands );

	bool encode_rm ( encode_output& out, int32_t reg_field, const machine_operand& rm, int32_t trailing );

	bool encode_form ( encode_output& out, uint8_t prefix, bool wide, const uint8_t* opcode, int32_t opcode_size, int32_t reg_field, const machine_operand& rm, bool byte_operands, int32_t trailing );

	bool encode_alu ( encode_output& out, int32_t group, const machine_instruction& one );

	bool encode_move ( encode_output& out, const machine_instruction& one );

	bool encode_sse ( encode_output& out, uint8_t prefix, uint8_t opcode, bool wide, const machine_operand& reg, const machine_operand& rm );

	bool encode_lanes ( encode_output& out, const machine_instruction& one );

	bool encode_one ( encode_output& out, const machine_instruction& one, bool short_jump );

}
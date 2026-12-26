#pragma once

#include "code/compile/back/arm64/arm_select/arm_select.h"

#define ARM_KNOWN_NEGATES 0x5A800400u

namespace code {

	struct arm_known_function {

		const char* name = nullptr;
		const char* types = nullptr;
		uint32_t word = 0;

	};

	extern const arm_known_function arm_known_functions [ ];

	ir_type arm_known_type ( const select_state& s, char letter );

	const arm_known_function* arm_known_find ( const select_state& s, const ir_instruction& one );

	bool arm_known_call ( select_state& s, int32_t value );

}
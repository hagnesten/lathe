#pragma once

#include "code/compile/back/arm64/arm_select/arm_select.h"

#define ARM_LANES_FADD 0x0E20D400u
#define ARM_LANES_FSUB 0x0EA0D400u
#define ARM_LANES_FMUL 0x2E20DC00u
#define ARM_LANES_FDIV 0x2E20FC00u
#define ARM_LANES_FROOT 0x2EA1F800u
#define ARM_LANES_FMORE 0x2EA0E400u
#define ARM_LANES_CHOOSE 0x2E601C00u
#define ARM_LANES_FLIP 0x2E201C00u
#define ARM_LANES_JOIN 0x0E803800u
#define ARM_LANES_SECOND 0x5E0C0400u

namespace code {

	void arm_lanes_keep ( select_state& s, uint32_t word, int32_t made, int32_t left, int32_t right );

	void arm_lanes_run ( select_state& s, int32_t value );

}
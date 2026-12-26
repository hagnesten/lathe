#pragma once

#include "code/compile/back/arm64/arm_select/arm_select.h"

#define ARM_LANES_FADD 0x0E20D400u
#define ARM_LANES_FSUB 0x0EA0D400u
#define ARM_LANES_FMUL 0x2E20DC00u
#define ARM_LANES_FDIV 0x2E20FC00u
#define ARM_LANES_FROOT 0x2EA1F800u
#define ARM_LANES_FMORE 0x2EA0E400u
#define ARM_LANES_FREACH 0x2E20E400u
#define ARM_LANES_FSAME 0x0E20E400u
#define ARM_LANES_CHOOSE 0x2E601C00u
#define ARM_LANES_ADD 0x0E208400u
#define ARM_LANES_SUB 0x2E208400u
#define ARM_LANES_MUL 0x0E209C00u
#define ARM_LANES_AND 0x0E201C00u
#define ARM_LANES_OR 0x0EA01C00u
#define ARM_LANES_FLIP 0x2E201C00u
#define ARM_LANES_NOT 0x2E205800u
#define ARM_LANES_SAME 0x2E208C00u
#define ARM_LANES_MORE 0x0E203400u
#define ARM_LANES_JOIN 0x0E003800u
#define ARM_LANES_JOIN_HIGH 0x0E007800u
#define ARM_LANES_FROM_INTEGERS 0x0E21D800u
#define ARM_LANES_TO_INTEGERS 0x0EA1B800u
#define ARM_LANES_SECOND 0x5E0C0400u
#define ARM_LANES_FROM_LONG 0x9E670000u
#define ARM_LANES_FROM_INT 0x1E270000u
#define ARM_LANES_SPREAD 0x4E000400u
#define ARM_LANES_PUT 0x6E000400u
#define ARM_LANES_LOW_DOUBLE 0x1E604000u
#define ARM_LANES_WHOLE 0x40000000u
#define ARM_LANES_DOUBLES 0x00400000u
#define ARM_LANES_SIZE_AT 22

namespace code {

	void arm_lanes_keep ( select_state& s, uint32_t word, int32_t made, int32_t left, int32_t right );

	uint32_t arm_lanes_word ( uint32_t form );

	void arm_lanes_shuffle ( select_state& s, bool doubles, uint32_t byte, int32_t made, int32_t left, int32_t right );

	void arm_lanes_order ( select_state& s, uint32_t form, uint32_t byte, int32_t made, int32_t left, int32_t right );

	void arm_lanes_run ( select_state& s, int32_t value );

}
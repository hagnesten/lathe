#pragma once

#include "code/compile/front/unit/unit.h"

#define ARM_VECTORS_HALF 8
#define ARM_VECTORS_WHOLE 0x40000000u
#define ARM_VECTORS_DOUBLES 0x00400000u
#define ARM_VECTORS_SIZE_AT 22
#define ARM_VECTORS_SCALAR 0x10000000u
#define ARM_VECTORS_ADD 0x0E208400u
#define ARM_VECTORS_SUB 0x2E208400u
#define ARM_VECTORS_MUL 0x0E209C00u
#define ARM_VECTORS_AND 0x0E201C00u
#define ARM_VECTORS_OR 0x0EA01C00u
#define ARM_VECTORS_FLIP 0x2E201C00u
#define ARM_VECTORS_FADD 0x0E20D400u
#define ARM_VECTORS_FSUB 0x0EA0D400u
#define ARM_VECTORS_FMUL 0x2E20DC00u
#define ARM_VECTORS_FDIV 0x2E20FC00u
#define ARM_VECTORS_SHIFT 0x0E204400u
#define ARM_VECTORS_UNSIGNED 0x20000000u
#define ARM_VECTORS_SAME 0x2E208C00u
#define ARM_VECTORS_MORE 0x0E203400u
#define ARM_VECTORS_REACH 0x0E203C00u
#define ARM_VECTORS_FSAME 0x0E20E400u
#define ARM_VECTORS_FMORE 0x2EA0E400u
#define ARM_VECTORS_FREACH 0x2E20E400u
#define ARM_VECTORS_NEG 0x2E20B800u
#define ARM_VECTORS_FNEG 0x2EA0F800u
#define ARM_VECTORS_ROOT 0x2EA1F800u
#define ARM_VECTORS_NOT 0x2E205800u
#define ARM_VECTORS_SPREAD_LANE 0x0E000400u
#define ARM_VECTORS_SPREAD 0x0E000C00u

namespace code {

	struct arm_vector_step {

		uint32_t word = 0;
		bool swapped = false;
		bool inverted = false;
		bool negated = false;

	};

	bool arm_vectors_are ( const translation& t );

	ir_type arm_vectors_type ( const translation& t, int32_t type );

	int32_t arm_vectors_make ( translation& t, ir_type type, uint32_t word, int32_t a, int32_t b );

	uint32_t arm_vectors_sized ( const translation& t, int32_t type, uint32_t word );

	arm_vector_step arm_vectors_arithmetic ( const translation& t, uint32_t mark, int32_t type );

	arm_vector_step arm_vectors_order ( const translation& t, uint32_t mark, int32_t type );

	int32_t arm_vectors_spread ( translation& t, int32_t type, ir_type part, int32_t value );

	int32_t arm_vectors_unary ( translation& t, uint32_t mark, int32_t type, int32_t value );

}
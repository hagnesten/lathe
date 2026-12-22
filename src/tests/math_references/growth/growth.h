#pragma once

#include "tests/math_references/reference/reference.h"

#define MATH_REFERENCES_EXP 267
#define MATH_REFERENCES_EXP2 266
#define MATH_REFERENCES_LOG 294
#define MATH_REFERENCES_LOG2 294
#define MATH_REFERENCES_LOG10 294
#define MATH_REFERENCES_POW 288

namespace tests {

	extern const math_reference exp_references [ MATH_REFERENCES_EXP ];

	extern const math_reference exp2_references [ MATH_REFERENCES_EXP2 ];

	extern const math_reference log_references [ MATH_REFERENCES_LOG ];

	extern const math_reference log2_references [ MATH_REFERENCES_LOG2 ];

	extern const math_reference log10_references [ MATH_REFERENCES_LOG10 ];

	extern const math_reference pow_references [ MATH_REFERENCES_POW ];

}
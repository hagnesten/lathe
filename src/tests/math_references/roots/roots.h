#pragma once

#include "tests/math_references/reference/reference.h"

#define MATH_REFERENCES_CBRT 213
#define MATH_REFERENCES_HYPOT 216

namespace tests {

	extern const math_reference cbrt_references [ MATH_REFERENCES_CBRT ];

	extern const math_reference hypot_references [ MATH_REFERENCES_HYPOT ];

}
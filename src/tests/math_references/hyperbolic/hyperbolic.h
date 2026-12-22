#pragma once

#include "tests/math_references/reference/reference.h"

#define MATH_REFERENCES_SINH 206
#define MATH_REFERENCES_COSH 206
#define MATH_REFERENCES_TANH 204

namespace tests {

	extern const math_reference sinh_references [ MATH_REFERENCES_SINH ];

	extern const math_reference cosh_references [ MATH_REFERENCES_COSH ];

	extern const math_reference tanh_references [ MATH_REFERENCES_TANH ];

}
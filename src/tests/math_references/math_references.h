#pragma once

#include "stock/essentials/integers/integers.h"

#define MATH_REFERENCES_SIN 370
#define MATH_REFERENCES_COS 370
#define MATH_REFERENCES_TAN 370
#define MATH_REFERENCES_EXP 267
#define MATH_REFERENCES_EXP2 266
#define MATH_REFERENCES_LOG 294
#define MATH_REFERENCES_LOG2 294
#define MATH_REFERENCES_LOG10 294
#define MATH_REFERENCES_POW 288
#define MATH_REFERENCES_CBRT 213
#define MATH_REFERENCES_HYPOT 216
#define MATH_REFERENCES_SINH 206
#define MATH_REFERENCES_COSH 206
#define MATH_REFERENCES_TANH 204
#define MATH_REFERENCES_ASIN 235
#define MATH_REFERENCES_ACOS 235
#define MATH_REFERENCES_ATAN 265
#define MATH_REFERENCES_ATAN2 225

namespace tests {

	struct math_reference {

		double input = 0.0;
		double other = 0.0;
		double expected = 0.0;
		double expected_low = 0.0;

	};

	extern const math_reference sin_references [ MATH_REFERENCES_SIN ];

	extern const math_reference cos_references [ MATH_REFERENCES_COS ];

	extern const math_reference tan_references [ MATH_REFERENCES_TAN ];

	extern const math_reference exp_references [ MATH_REFERENCES_EXP ];

	extern const math_reference exp2_references [ MATH_REFERENCES_EXP2 ];

	extern const math_reference log_references [ MATH_REFERENCES_LOG ];

	extern const math_reference log2_references [ MATH_REFERENCES_LOG2 ];

	extern const math_reference log10_references [ MATH_REFERENCES_LOG10 ];

	extern const math_reference pow_references [ MATH_REFERENCES_POW ];

	extern const math_reference cbrt_references [ MATH_REFERENCES_CBRT ];

	extern const math_reference hypot_references [ MATH_REFERENCES_HYPOT ];

	extern const math_reference sinh_references [ MATH_REFERENCES_SINH ];

	extern const math_reference cosh_references [ MATH_REFERENCES_COSH ];

	extern const math_reference tanh_references [ MATH_REFERENCES_TANH ];

	extern const math_reference asin_references [ MATH_REFERENCES_ASIN ];

	extern const math_reference acos_references [ MATH_REFERENCES_ACOS ];

	extern const math_reference atan_references [ MATH_REFERENCES_ATAN ];

	extern const math_reference atan2_references [ MATH_REFERENCES_ATAN2 ];

}
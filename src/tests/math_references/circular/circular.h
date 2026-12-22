#pragma once

#include "tests/math_references/reference/reference.h"

#define MATH_REFERENCES_SIN 370
#define MATH_REFERENCES_COS 370
#define MATH_REFERENCES_TAN 370
#define MATH_REFERENCES_ASIN 235
#define MATH_REFERENCES_ACOS 235
#define MATH_REFERENCES_ATAN 265
#define MATH_REFERENCES_ATAN2 225

namespace tests {

	extern const math_reference sin_references [ MATH_REFERENCES_SIN ];

	extern const math_reference cos_references [ MATH_REFERENCES_COS ];

	extern const math_reference tan_references [ MATH_REFERENCES_TAN ];

	extern const math_reference asin_references [ MATH_REFERENCES_ASIN ];

	extern const math_reference acos_references [ MATH_REFERENCES_ACOS ];

	extern const math_reference atan_references [ MATH_REFERENCES_ATAN ];

	extern const math_reference atan2_references [ MATH_REFERENCES_ATAN2 ];

}
#pragma once

#include "code/compile/front/unit/unit.h"

#define IDENTITY_BYTES 16
#define IDENTITY_LETTERS 36

namespace code {

	extern const uint8_t identity_order [ IDENTITY_BYTES ];

	bool identity_read ( const stock::text& given, uint8_t* out );

	int32_t identity_token ( const translation& t, int32_t type );

	int32_t identity_type ( translation& t, int32_t place );

	int32_t identity_variable ( translation& t, const uint8_t* bytes, int32_t type );

	operand identity_expression ( translation& t );

}
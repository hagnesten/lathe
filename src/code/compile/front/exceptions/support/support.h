#pragma once

#include "code/compile/front/unit/unit.h"

#define SUPPORT_SPACE "__lathe_thrown"
#define SUPPORT_HANDLER "handle"
#define SUPPORT_CATCH "caught"
#define SUPPORT_CATCH_END "caught_end"
#define SUPPORT_RESUME "resume"
#define SUPPORT_THROW "raise"
#define SUPPORT_BAD_CAST "bad_cast"
#define SUPPORT_BAD_TYPEID "bad_typeid"
#define SUPPORT_LANDING_SIZE 56
#define SUPPORT_LANDING_STACK 0
#define SUPPORT_LANDING_BACK 8
#define SUPPORT_LANDING_CHOICE 16
#define SUPPORT_CATCH_SIZE 48

namespace code {

	extern const char support_text [ ];

	int32_t support_function ( translation& t, const char* name );

	int32_t support_call ( translation& t, const char* name, int32_t first, int32_t second );

}
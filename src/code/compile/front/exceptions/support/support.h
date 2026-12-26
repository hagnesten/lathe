#pragma once

#include "code/compile/front/unit/unit.h"

#define SUPPORT_SPACE "__lathe_thrown"
#define SUPPORT_HANDLER "handle"
#define SUPPORT_GUARD "guard"
#define SUPPORT_CATCH "caught"
#define SUPPORT_CATCH_END "caught_end"
#define SUPPORT_CATCH_HELD "caught_held"
#define SUPPORT_RESUME "resume"
#define SUPPORT_THROW "raise"
#define SUPPORT_BAD_CAST "bad_cast"
#define SUPPORT_BAD_TYPEID "bad_typeid"
#define SUPPORT_END "end"
#define SUPPORT_PERSONALITY "__gxx_personality_v0"
#define SUPPORT_ALLOCATE "__cxa_allocate_exception"
#define SUPPORT_FREE "__cxa_free_exception"
#define SUPPORT_RAISE "__cxa_throw"
#define SUPPORT_LANDING_SIZE 56
#define SUPPORT_LANDING_STACK 0
#define SUPPORT_LANDING_BACK 8
#define SUPPORT_LANDING_CHOICE 16
#define SUPPORT_LANDING_CODE 20
#define SUPPORT_LANDING_THROWN 24
#define SUPPORT_CATCH_SIZE 48
#define SUPPORT_ARRIVED_SIZE 16
#define SUPPORT_ARRIVED_CHOICE 8
#define SUPPORT_THROWN_HEADER 32
#define SUPPORT_OUTSIDE_COUNT 8

namespace code {

	struct support_outside {

		const char* name;
		const char* outside;
		bool takes_thrown;

	};

	extern const char support_frames [ ];

	extern const char support_arm_frames [ ];

	extern const char support_text [ ];

	extern const support_outside support_outside_names [ SUPPORT_OUTSIDE_COUNT ];

	int32_t support_function ( translation& t, const char* name );

	int32_t support_call ( translation& t, const char* name, int32_t first, int32_t second );

	int32_t support_call_outside ( translation& t, const char* name );

	int32_t support_held ( translation& t, int32_t symbol );

}
#pragma once

#include "base/types/types.h"

namespace base {

	[[noreturn]] void check_failed ( const char* what, const char* file, int32_t line );

}

#if defined ( LATHE_CHECKS )

#define LATHE_CHECK( condition ) ( ( condition ) ? static_cast < void > ( 0 ) : base::check_failed ( #condition, __FILE__, __LINE__ ) )

#else

#define LATHE_CHECK( condition ) static_cast < void > ( 0 )

#endif
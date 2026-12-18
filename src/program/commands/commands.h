#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace program {

	const char* option_value ( const base::list < base::text >& arguments, const char* name );

	bool option_given ( const base::list < base::text >& arguments, const char* name );

	int32_t run ( const base::list < base::text >& arguments );

}
#pragma once

#include "code/compile/back/assemble/assemble.h"

namespace code {

	int32_t guards_offset ( const assembled_function& from, int32_t pad );

	void guards_write ( const ir_function& from, assembled_function& out );

}
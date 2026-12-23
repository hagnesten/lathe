#pragma once

#include "code/compile/back/registers/accesses/accesses.h"

#define COPIES_FARTHEST 256

namespace code {

	void copies_count ( const machine_function& from, stock::list < int32_t >& reads, stock::list < int32_t >& writes );

	int32_t copies_last_read ( const stock::list < machine_instruction >& code, int32_t copy, int32_t reads );

	void copies_run ( machine_function& into );

}
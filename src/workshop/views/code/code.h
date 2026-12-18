#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define CODE_AROUND 4

namespace workshop {

	void views_code ( shell& made );

	void views_code_source ( shell& made, const code::problem& one );

	void views_code_read ( shell& made, const stock::text& path );

}
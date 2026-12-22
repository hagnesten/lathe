#pragma once

#include "code/compile/link/linker/linker.h"

namespace code {

	extern const char* const runtime_linux;

	bool runtime_make ( link_options& options, coff_object& out, problems& report );

}
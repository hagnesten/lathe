#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/reflect/problems/problems.h"
#include "code/compile/front/unit/unit.h"
#include "code/compile/link/coff/coff.h"

#define UNITS_COMPILER_NAME "lathe-cc"
#define UNITS_COMPILER_VERSION 3

namespace code {

	bool units_compile_file ( const stock::text& path, const unit_settings& settings, coff_object& out, stock::list < stock::text >& files, problems& report );

	bool units_compile_text ( const char* name, const char* letters, int32_t size, const unit_settings& settings, coff_object& out, problems& report );

	bool units_finish ( translation& t, const char* source, const unit_settings& settings, coff_object& out, problems& report );

	void units_depends ( const stock::text& object, const stock::list < stock::text >& files, stock::writer& out );

	void units_escape ( const stock::text& path, stock::writer& out );

}
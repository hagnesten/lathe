#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/compile/middle/ir/ir.h"
#include "code/compile/back/generate/generate.h"
#include "code/compile/link/coff/coff.h"

#define OBJECTS_START_SYMBOL "lathe_start"
#define OBJECTS_MAIN_SYMBOL "main"
#define OBJECTS_EXIT_DLL "kernel32.dll"
#define OBJECTS_EXIT_NAME "ExitProcess"

namespace code {

	void objects_from_unit ( const ir_module& module, const generated_unit& code, const char* source, coff_object& out );

	void objects_start ( coff_object& out );

	void objects_unwind_sections ( coff_object& out, int32_t function_section, int32_t function_symbol, int64_t code_size, const stock::list < uint8_t >& unwind, bool comdat, int32_t handler_at = -1, int32_t handler_symbol = -1 );

	int32_t objects_section_symbol ( coff_object& out, int32_t section );

	void objects_export_directive ( const stock::text& name, bool data, stock::writer& out );

}
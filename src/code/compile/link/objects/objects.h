#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/compile/middle/ir/ir.h"
#include "code/compile/back/generate/generate.h"
#include "code/compile/link/coff/coff.h"

namespace code {

	void objects_from_unit ( const ir_module& module, const generated_unit& code, const char* source, coff_object& out, stock::list < int32_t >& mine );

	void objects_unwind_sections ( coff_object& out, int32_t function_section, int32_t function_symbol, int64_t code_size, const stock::list < uint8_t >& unwind, bool comdat, int32_t handler_at = -1, int32_t handler_symbol = -1 );

	int32_t objects_section_symbol ( coff_object& out, int32_t section );

	bool objects_read ( const uint8_t* bytes, int64_t size, const char* path, coff_object& out, stock::writer& why );
	void objects_write ( const coff_object& from, stock::list < uint8_t >& out );
	void objects_export_directive ( const stock::text& name, bool data, stock::writer& out );

}
#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void translate_settings ( translation& t, const unit_settings& settings, problems& report, expand_settings& out );

	bool translate_file ( const stock::text& path, const unit_settings& settings, translation& t, problems& report );

	bool translate_text ( const char* name, const char* letters, int32_t size, const unit_settings& settings, translation& t, problems& report );

	void translate_name ( translation& t, piece& one, stock::list < int32_t >& plain );

	void translate_language ( translation& t, int32_t token );

	bool translate_run ( translation& t );

	void translate_function ( translation& t, int32_t index );

	void translate_drain ( translation& t );

}
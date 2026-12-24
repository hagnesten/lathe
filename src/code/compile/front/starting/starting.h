#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool starting_importable ( const translation& t );

	void starting_name ( const stock::text& module, stock::writer& out );

	void starting_begin ( translation& t );

	bool starting_takes ( translation& t, int32_t function_index );

	void starting_emit ( translation& t, int32_t function_index );

}
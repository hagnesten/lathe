#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define REFERENCES_DIGITS 6

namespace workshop {

	void views_references ( shell& made );

	void views_references_color ( shell& made );

	void views_references_heading ( shell& made, int32_t files );

	void views_references_file ( shell& made, int32_t first );

	void views_references_code ( shell& made, int32_t at );

	void views_references_piece ( shell& made, const stock::text& words, code_tone tone, bool found, int32_t index );

}
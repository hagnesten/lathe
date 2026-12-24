#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define OUTPUT_SOURCE_BUILD 0
#define OUTPUT_SOURCE_LATHE 1
#define OUTPUT_SOURCE_IMPORTS 2
#define OUTPUT_SOURCE_CHECKS 3
#define OUTPUT_CHOICE_WIDTH 120.0f
#define OUTPUT_WIDE 640.0f
#define OUTPUT_FILE_WIDTH 260.0f
#define OUTPUT_CHECK_WIDTH 160.0f
#define OUTPUT_STATE_WIDTH 144.0f
#define OUTPUT_TIME_WIDTH 72.0f
#define OUTPUT_SIZE_WIDTH 160.0f

namespace workshop {

	void views_output ( shell& made );

	const stock::list < stock::text >& views_output_lines ( const shell& made );

	void views_output_imports ( shell& made );

	void views_output_import ( shell& made, int32_t index, bool wide );

	void views_output_check ( shell& made, int32_t index, bool wide );

	stock::text views_output_counts ( const shell& made );

	const char* views_output_empty ( const shell& made );

	void views_output_clear ( shell& made );

	void views_output_add ( shell& made, const stock::text& line );

	void views_output_build ( shell& made, const stock::text& name, bool fine, const code::problems& report, int64_t took );

	bool views_output_place ( const stock::text& line, stock::text& file, int32_t& number );

}
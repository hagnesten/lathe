#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/formats/lines/lines.h"
#include "code/build/driver/driver.h"

#define OUTSIDE_FILE "outside.lines"
#define OUTSIDE_KIND "libraries"
#define OUTSIDE_VERSION 1
#define OUTSIDE_DIGITS_MOST 18

namespace code {

	const char* outside_system ( );

	bool outside_system_known ( const stock::lines_document& document, int32_t line );

	bool outside_fail ( const build_request& asked, int32_t line, const stock::writer& said, problems& report );

	bool outside_define_read ( const stock::text& words, source_define& out );

	stock::text outside_define_words ( const source_define& one );

	bool outside_define ( build_request& asked, const stock::lines_document& document, int32_t line, problems& report );

	bool outside_line (build_request& asked, const stock::lines_document& document, int32_t line, problems& report );

	bool outside_apply ( build_request& asked, problems& report );

	bool outside_place ( const build_request& asked, build_result& out );

}
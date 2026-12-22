#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/build/driver/driver.h"
#include "code/compile/front/unit/unit.h"

#define INHOUSE_COMPILER "lathe-cc"
#define INHOUSE_LINKER "lathe-link"

namespace code {

	void inhouse_settings ( const build_request& asked, unit_settings& out );

	void inhouse_compile_arguments ( const build_request& asked, stock::list < stock::text >& out );

	void inhouse_link_arguments ( const build_request& asked, const build_result& made, stock::list < stock::text >& out );

	bool inhouse_compile ( const build_request& asked, build_unit& unit, build_result& out );

	bool inhouse_link ( const build_request& asked, const build_result& made, problems& report );

	void inhouse_merge ( const problems& from, problems& into );

}
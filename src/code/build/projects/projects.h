#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/build/driver/driver.h"

#define PROJECTS_COMMANDS "compile_commands.json"
#define PROJECTS_CPP_KIND "{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}"

namespace code {

	void projects_commands ( const toolset& tools, const build_request& asked, const build_result& made, stock::writer& out );

	void projects_studio ( const build_request& asked, const build_result& made, const stock::text& lathe, stock::writer& out );

	void projects_solution ( const build_request& asked, stock::writer& out );

	stock::text projects_solution_path ( const build_request& asked );

	stock::text projects_windowed ( const stock::text& lathe );

	stock::text projects_guid ( const stock::text& name );

	stock::text projects_backslashes ( const stock::text& path );

	bool projects_write ( const toolset& tools, const build_request& asked, const build_result& made );

}
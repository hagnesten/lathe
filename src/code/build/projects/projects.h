#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/build/driver/driver.h"

#define PROJECTS_COMMANDS "compile_commands.json"

namespace code {

	void projects_commands ( const toolset& tools, const build_request& asked, const build_result& made, stock::writer& out );

	void projects_studio ( const build_request& asked, const build_result& made, const stock::text& lathe, stock::writer& out );

	stock::text projects_guid ( const stock::text& name );

	stock::text projects_backslashes ( const stock::text& path );

	bool projects_write ( const toolset& tools, const build_request& asked, const build_result& made );

}
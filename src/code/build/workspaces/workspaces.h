#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/formats/json/json.h"
#include "code/build/driver/driver.h"

#define WORKSPACES_ENDING ".code-workspace"

namespace code {

	stock::text workspaces_path ( const build_request& asked );

	stock::text workspaces_source_folder ( const build_request& asked );

	void workspaces_words ( const stock::text& line, stock::list < stock::text >& out );

	void workspaces_pair ( stock::json_writer& to, const char* name, const stock::text& value );

	void workspaces_tasks ( const build_request& asked, const stock::text& lathe, stock::json_writer& to );

	void workspaces_launch ( const build_request& asked, const stock::text& windowed, bool windows, stock::json_writer& to );

	void workspaces_write ( const build_request& asked, const stock::text& lathe, const stock::text& windowed, bool windows, stock::writer& out );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace code {

	bool system_windows_kit ( stock::text& root, stock::text& version );

	bool system_windows_tools ( stock::text& root );

	void system_add_folder ( const stock::text& folder, stock::list < stock::text >& out );

	void system_include_folders ( stock::list < stock::text >& out );

	void system_linux_include_folders ( bool in_c, stock::list < stock::text >& out );

	void system_library_folders ( stock::list < stock::text >& out );

	bool system_newest_version ( const stock::text& folder, stock::text& out );

	bool system_version_less ( const stock::text& a, const stock::text& b );

}
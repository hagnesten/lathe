#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/process/machine/machine.h"

namespace code {

	bool system_windows_kit ( stock::text& root, stock::text& version );

	bool system_windows_tools ( stock::text& root );

	void system_add_folder ( const stock::text& folder, stock::list < stock::text >& out );

	void system_include_folders ( stock::list < stock::text >& out );

	stock::text system_triple ( os::processor_kind processor );

	stock::text system_linux_cross ( os::processor_kind processor );

	void system_linux_include_folders ( os::processor_kind processor, bool in_c, stock::list < stock::text >& out );

	void system_linux_library_folders ( os::processor_kind processor, stock::list < stock::text >& out );

	void system_library_folders ( os::processor_kind processor, stock::list < stock::text >& out );

	bool system_newest_version ( const stock::text& folder, stock::text& out );

	bool system_version_less ( const stock::text& a, const stock::text& b );

}
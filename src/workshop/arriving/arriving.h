#pragma once

#include "workshop/shell/shell.h"

namespace workshop {

	void shell_dropped ( shell& made, const stock::list < stock::text >& files );

	bool shell_taught_waits ( const shell& made );

	void shell_taught_changed ( shell& made, stock::list < stock::text >& reload );

	void shell_defaults_changed ( shell& made, stock::list < stock::text >& reload );

	void shell_assets ( shell& made );

	void shell_intake ( shell& made );

	void shell_checked ( shell& made );

	void shell_analyzed ( shell& made );

	bool shell_tested ( shell& made );

	void shell_vault_start ( shell& made );

	void shell_vault ( shell& made );

	void shell_films ( shell& made );

	void shell_charts ( shell& made );

	void shell_brought ( shell& made );

	void shell_files_changed ( shell& made, const stock::text& root, const stock::list < os::watch_event >& changes, stock::list < stock::text >& reload );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/process/spawn/spawn.h"
#include "os/window/desk_peer/desk_peer.h"

#define SECOND_PROGRAM_WAIT 120000000000ll
#define SECOND_PROGRAM_TICK 2000000ll
#define SECOND_PROGRAM_LOCK "lathe-service-clipboard"

namespace tests {

	int32_t second_program ( const stock::list < stock::text >& arguments );

	int32_t second_clipboard ( );

	int32_t second_paste ( );

	int32_t second_copy ( const stock::list < stock::text >& arguments );

	int32_t second_drop ( const stock::list < stock::text >& arguments );

	os::spawn_settings second_settings ( const char* mode, const stock::text& desktop );

	bool second_run ( const os::spawn_settings& settings, stock::text& output, uint32_t& id );

	bool second_pasted ( const stock::text& output, os::desk_pasted& out );

	int64_t second_number ( const stock::text& from );

	stock::text second_line ( const stock::text& output, const char* name );

}
#pragma once

#include "base/types/types.h"

namespace host {

	[[noreturn]] void process_exit ( int32_t code );

	int32_t processor_count ( );

	uint32_t process_id ( );

	const wchar_t* process_command_line ( );

}
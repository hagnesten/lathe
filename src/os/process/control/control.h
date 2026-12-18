#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace os {

	[[noreturn]] void process_exit ( int32_t code );

	int32_t processor_count ( );

	uint32_t process_id ( );

	const wchar_t* process_command_line ( );

	stock::text process_path ( );

	stock::text process_folder ( );

}
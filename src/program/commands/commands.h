#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define COMMANDS_ICON_SIZES 6

namespace program {

	const char* option_value ( const stock::list < stock::text >& arguments, const char* name );

	bool option_given ( const stock::list < stock::text >& arguments, const char* name );

	int32_t option_number ( const stock::list < stock::text >& arguments, const char* name, int32_t fallback );

	int32_t run ( const stock::list < stock::text >& arguments );

	int32_t console_copy ( const stock::text& to );

	int32_t window_copy ( const stock::text& to );

	bool stamp_icon ( const stock::text& path, stock::text& why );

	bool carry_sdk ( const stock::text& path, stock::text& why );

	int32_t whole_copy ( const stock::text& to );

	int32_t stamp_run ( const stock::text& path );

}
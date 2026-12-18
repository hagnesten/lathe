#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "code/loader/host/host.h"

#define LOAD_ENTRY "lathe_module"
#define LOAD_ATTEMPTS 64

namespace code {

	struct loaded_module {

		stock::text built;
		stock::text copy;
		void* library = nullptr;
		module_entry entry = nullptr;
		int32_t serial = 0;

		loaded_module ( ) = default;

		loaded_module ( const loaded_module& ) = delete;

		loaded_module& operator = ( const loaded_module& ) = delete;

		~loaded_module ( );

	};

	bool load_module ( const stock::text& built, int32_t serial, loaded_module& out, stock::text& why );

	bool load_in_place ( const stock::text& built, loaded_module& out, stock::text& why );

	bool load_entry ( const stock::text& built, const stock::text& opened, loaded_module& out, stock::text& why );

	void load_release ( loaded_module& module );

	stock::text load_copy_name ( const stock::text& built, int32_t serial, int32_t attempt );

	stock::text load_backslashes ( const stock::text& path );

}
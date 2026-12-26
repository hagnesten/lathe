#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	enum class system_kind : int32_t {

		WINDOWS,
		LINUX

	};

	enum class processor_kind : int32_t {

		X64,
		ARM64

	};

	struct machine_facts {

		system_kind system = system_kind::WINDOWS;
		int32_t cores = 1;
		int64_t page_size = 4096;
		int64_t memory = 0;

	};

	system_kind system_now ( );

	const char* system_name ( system_kind kind );

	processor_kind processor_now ( );

	machine_facts machine_read ( );

	int64_t machine_memory ( );

	const char* program_suffix ( );

	const char* library_suffix ( );

	char path_list_separator ( );

}
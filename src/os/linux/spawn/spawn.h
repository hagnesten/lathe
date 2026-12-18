#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/process/spawn/spawn.h"

#if defined ( __linux__ )

#define SPAWN_PIPES 3
#define SPAWN_BUFFER_SIZE 65536
#define SPAWN_CHILD_STACK 65536
#define LINUX_POLL_IN 0x001
#define LINUX_POLL_OUT 0x004
#define LINUX_POLL_ERROR 0x008
#define LINUX_POLL_HANG_UP 0x010
#define LINUX_WAIT_NO_HANG 1
#define LINUX_F_DUPFD_CLOEXEC 1030
#define LINUX_X_OK 1

namespace os {

	struct spawn_pipe {

		spawn_run* owner = nullptr;
		int32_t which = 0;
		int32_t file = -1;
		int64_t sent = 0;

	};

	struct spawn_run {

		spawn_hub* hub = nullptr;
		spawn_hub* own_hub = nullptr;
		spawn_pipe pipes [ SPAWN_PIPES ];
		stock::list < char > output;
		stock::list < char > error;
		stock::text input;
		int32_t process = 0;
		int32_t exit_watch = -1;
		uint32_t id = 0;
		int32_t code = -1;
		bool finished = false;
		bool killed = false;

	};

	struct spawn_child {

		const char* program = nullptr;
		char* const* arguments = nullptr;
		char* const* environment = nullptr;
		const char* folder = nullptr;
		int32_t ends [ SPAWN_PIPES ] = { -1, -1, -1 };
		int32_t parent = 0;
		int32_t failure = 0;

	};

	bool spawn_find_program ( const stock::text& program, stock::text& out );

	void spawn_environment_list ( const spawn_settings& settings, stock::list < stock::text >& out );

	bool spawn_name_matches ( const stock::text& entry, const stock::text& name );

	int32_t spawn_code_of ( int32_t status, bool killed );

}

extern "C" {

	int64_t linux_spawn_clone ( uint64_t flags, void* stack_top, void* given );

	void linux_spawn_child ( void* given );

}

#endif
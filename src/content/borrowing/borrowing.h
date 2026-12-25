#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/process/spawn/spawn.h"
#include "os/threading/locks/locks.h"

#define BORROWING_PROGRAMS 2
#define BORROWING_PATH 1024
#define BORROWING_SAID 300
#define BORROWING_WAIT 600000000000ll
#define BORROWING_MOST 1073741824ll
#define BORROWING_PLACE "LATHE_BORROWED"
#define BORROWING_INSTALLED "C:/Program Files/Blender Foundation"

namespace content {

	enum class borrowed_way : int32_t {

		SCRIPT,
		TALK

	};

	struct borrowed_program {

		const char* ending = nullptr;
		const char* name = nullptr;
		const char* program = nullptr;
		const char* words = nullptr;
		borrowed_way way = borrowed_way::SCRIPT;

	};

	struct borrowing_state {

		os::lock turn;
		os::shared_lock lock;
		char picked [ BORROWING_PATH ] = { };
		bool ( *run ) ( const borrowed_program& by, const stock::text& path, const stock::text& to, stock::text& why ) = nullptr;

	};

	extern const borrowed_program borrowed_programs [ BORROWING_PROGRAMS ];

	extern const char* const borrowing_script;

	extern borrowing_state borrowing_now;

	const borrowed_program* borrowing_of ( const stock::text& path );

	void borrowing_pick ( const stock::text& program );

	bool borrowing_is ( const borrowed_program& by, const stock::text& program );

	bool borrowing_find ( const borrowed_program& by, stock::text& out );

	void borrowing_talk ( const stock::text& path, const stock::text& to, stock::text& out );

	void borrowing_ask ( const borrowed_program& by, const stock::text& path, const stock::text& to, os::spawn_settings& out );

	stock::text borrowing_line ( const stock::text& said );

	stock::text borrowing_refused ( const stock::text& said );

	bool borrowing_run ( const borrowed_program& by, const stock::text& path, const stock::text& to, stock::text& why );

	bool borrowing_turn ( const borrowed_program& by, const stock::text& path, stock::list < uint8_t >& out, stock::text& why );

}
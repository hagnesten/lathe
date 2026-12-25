#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"

#define HOLDING_WORKERS_MOST 4
#define HOLDING_GRACE 10000000000ll
#define HOLDING_IDLE 60

namespace content {

	enum class held_state : int32_t {

		ABSENT,
		WAITING,
		READY,
		FAILED

	};

	struct held_kind;

	struct held_need {

		stock::text path;
		const held_kind* kind = nullptr;

	};

	struct held_made {

		void* data = nullptr;
		int32_t takes = 1;
		stock::list < held_need > needs;
		stock::text why;

	};

	struct held_kind {

		bool ( *make ) ( const stock::text& path, held_made& out ) = nullptr;
		void* ( *twin ) ( const void* data ) = nullptr;
		void ( *drop ) ( void* data ) = nullptr;
		const char* name = "Files";

	};

	struct held_file {

		stock::text path;
		const held_kind* kind = nullptr;
		held_state state = held_state::WAITING;
		held_made made;
		stock::list < const void* > owners;
		int64_t let_go = 0;
		int64_t bytes = 0;
		int64_t began = 0;
		int64_t took = 0;
		bool working = false;
		bool stale = false;

	};

	struct held_line {

		stock::text path;
		held_state state = held_state::ABSENT;
		int32_t wanted = 0;
		stock::text why;
		const held_kind* kind = nullptr;
		int64_t bytes = 0;
		int64_t began = 0;
		int64_t took = 0;
		int64_t let_go = 0;
		stock::list < stock::text > by;

	};

	struct held_files {

		stock::list < held_file* > files;
		stock::table < stock::text, held_file* > places;
		stock::list < held_file* > waiting;
		os::thread workers [ HOLDING_WORKERS_MOST ];
		int32_t started = 0;

	};

	struct held_door {

		os::lock lock;
		os::signal more;
		os::signal done;
		stock::atomic < int64_t > changes;
		held_files* list = nullptr;
		int64_t grace = HOLDING_GRACE;
		bool leaving = false;

	};

	extern held_door holding_now;

	held_state holding_ask ( const stock::text& path, const held_kind& kind, const void* owner );

	void holding_let_go ( const stock::text& path, const void* owner, int64_t now );

	void holding_leave ( const void* owner, int64_t now );

	held_state holding_state ( const stock::text& path );

	int32_t holding_left ( const void* owner );

	held_state holding_take ( const stock::text& path, void*& data, bool wait = false );

	void holding_settle ( const stock::text& path );

	void holding_again ( const stock::text& path );

	int64_t holding_changes ( );

	void holding_lines ( stock::list < held_line >& out );

	void holding_grace ( int64_t nanoseconds );

	void holding_tick ( int64_t now );

	void holding_stop ( );

	held_file* holding_find ( const stock::text& path );

	void holding_add ( const stock::text& key, const held_kind& kind, const void* owner );

	held_state holding_whole ( const held_file& one, int32_t depth );

	void holding_part ( held_file& one, const void* owner, int64_t now );

	void holding_run ( void* given );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"
#include "os/threading/events/events.h"

#define LISTENING_MOST 4096
#define LISTENING_CODES 512
#define LISTENING_APART 2000000ll
#define LISTENING_STALE 20000000ll

namespace os {

	enum class heard_kind : uint8_t {

		KEY,
		BUTTON,
		MOTION

	};

	struct heard {

		int64_t time = 0;
		heard_kind kind = heard_kind::KEY;
		uint32_t code = 0;
		bool down = false;
		int32_t x = 0;
		int32_t y = 0;
		bool absolute = false;
		bool whole = false;

	};

	struct listener {

		lock guard;
		stock::list < heard > waiting;
		int64_t told [ 2 ] [ LISTENING_CODES ] [ 2 ] = { };
		thread runner;
		once_event ready;
		void* window = nullptr;

	};

	bool listening_start ( listener& of );

	void listening_stop ( listener& of );

	void listening_run ( void* given );

	void listening_input ( listener& of, void* raw, int64_t now );

	void listening_add ( listener& of, const heard& one );

	int64_t listening_time ( listener& of, heard_kind kind, uint32_t code, bool down, int64_t now );

	void listening_take_motion ( listener& of, stock::list < heard >& out );

	void listening_forget ( listener& of, int64_t before );

}
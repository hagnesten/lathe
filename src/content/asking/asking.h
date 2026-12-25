#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/threading/locks/locks.h"

namespace content {

	struct asked_note {

		stock::text words;
		int32_t line = 0;

	};

	typedef void ( *asked_make ) ( void* run, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < asked_note >& out );

	struct asked_check {

		stock::text ending;
		uint64_t stamp = 0;
		asked_make make = nullptr;
		void* run = nullptr;
		const void* owner = nullptr;
		int32_t busy = 0;
		bool gone = false;

	};

	struct asked_checks {

		os::shared_lock lock;
		stock::list < asked_check* >* list = nullptr;
		stock::atomic < int32_t > count;

	};

	extern asked_checks asking_now;

	void asking_add ( const asked_check& one );

	void asking_drop ( const void* owner );

	bool asking_leave ( const void* owner );

	uint64_t asking_stamp ( const stock::text& path );

	void asking_run ( const stock::text& path, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < asked_note >& out );

}
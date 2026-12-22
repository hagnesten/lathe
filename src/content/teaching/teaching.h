#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/threading/locks/locks.h"
#include "content/kinds/kinds.h"

namespace content {

	typedef bool ( *taught_make ) ( void* run, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out, stock::text& why );

	struct taught_reader {

		stock::text ending;
		asset_kind kind = asset_kind::NONE;
		uint64_t stamp = 0;
		taught_make make = nullptr;
		void* run = nullptr;
		const void* owner = nullptr;
		int32_t busy = 0;
		bool gone = false;

	};

	struct taught_readers {

		os::shared_lock lock;
		stock::list < taught_reader* >* list = nullptr;
		stock::atomic < int32_t > count;
		stock::atomic < int32_t > changes;

	};

	extern taught_readers teaching_now;

	void teaching_add ( const taught_reader& one );

	void teaching_drop ( const void* owner );

	bool teaching_leave ( const void* owner );

	taught_reader* teaching_last ( const stock::text& ending );

	bool teaching_find ( const stock::text& path, taught_reader& out );

	asset_kind teaching_kind ( const stock::text& ending );

	bool teaching_run ( const stock::text& path, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out, stock::text& why );

	stock::text teaching_words ( const taught_reader& one, const stock::text& path );

	void teaching_list ( stock::list < taught_reader >& out );

}
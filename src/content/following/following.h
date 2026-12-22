#pragma once

#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "os/threading/locks/locks.h"

namespace content {

	struct followed_folder {

		stock::text root;
		stock::text source;

	};

	struct followed_folders {

		os::shared_lock lock;
		stock::atomic < int32_t > count;
		stock::list < followed_folder >* list = nullptr;

	};

	extern followed_folders following_now;

	void following_start ( const stock::text& root, const stock::text& source );

	void following_stop ( const stock::text& root );

	bool following_place ( const stock::text& path, stock::text& out );

}
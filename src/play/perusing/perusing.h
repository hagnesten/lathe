#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/threading/locks/locks.h"
#include "content/holding/holding.h"

#define PERUSING_FILE_MOST 1073741824ll

namespace play {

	extern const content::held_kind perusing_kind;

	struct perused_file {

		stock::text path;
		stock::list < uint8_t > bytes;
		bool there = false;

	};

	struct perusal {

		os::lock lock;
		stock::list < perused_file* > files;
		stock::list < perused_file* > gone;

		~perusal ( );

	};

	bool perusing_make ( const stock::text& path, content::held_made& out );

	void perusing_drop ( void* data );

	const uint8_t* perusing_read ( perusal& all, const stock::text& path, bool ahead, int64_t& size );

	bool perusing_forget ( perusal& all, const stock::text& path );

	void perusing_sweep ( perusal& all );

	void perusing_clear ( perusal& all );

}
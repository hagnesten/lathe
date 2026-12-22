#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/codecs/pressing/pressing.h"
#include "os/files/files/files.h"
#include "content/packs/mounting/mounting.h"

namespace content {

	struct mounted_range {

		stock::text path;
		stock::list < uint8_t > bytes;
		stock::list < stock::press_room > room;
		uint64_t held = 0;
		int64_t size = 0;
		bool whole = false;

	};

	mounted_range* ranging_open ( const stock::text& path );

	os::file_error ranging_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got );

	void ranging_drop ( void* given );

}
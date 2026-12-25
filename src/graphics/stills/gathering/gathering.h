#pragma once

#include "graphics/stills/paths/paths.h"
#include "image/picture/picture.h"
#include "jobs/pool/pool.h"
#include "os/threading/threads/threads.h"
#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define GATHERING_ROUND_MOST 8
#define GATHERING_CORES_LEFT 2

namespace graphics {

	struct still_gathering {

		still_scene scene;
		path_settings how;
		jobs::pool crew;
		os::thread thread;
		stock::spin held;
		image::picture sum;
		int32_t gathered = 0;
		stock::atomic < int32_t > stopping;
		stock::atomic < int32_t > done;
		stock::atomic < int32_t > failed;

		still_gathering ( ) = default;

		~still_gathering ( );

		still_gathering ( const still_gathering& ) = delete;

		still_gathering& operator = ( const still_gathering& ) = delete;

	};

	int32_t gathering_round ( int32_t gathered, int32_t wanted );

	void gathering_add ( still_gathering& to, const image::picture& round, int32_t samples );

	void gathering_main ( void* given );

	bool gathering_start ( still_gathering& made );

	bool gathering_read ( still_gathering& from, int32_t& seen, image::picture& out );

	void gathering_stop ( still_gathering& made );

}
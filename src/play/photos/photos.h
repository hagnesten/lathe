#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "graphics/snapping/snapping.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"
#include "sdk/lathe/lathe.h"

#define PHOTOS_ASKS_MOST 16
#define PHOTOS_FOLDER "photos"
#define PHOTOS_TRIED ".lathe/photos"
#define PHOTOS_NAME "photo-"
#define PHOTOS_NUMBER_MOST 99999
#define PHOTOS_WIDTH 1920
#define PHOTOS_HEIGHT 1080

namespace play {

	struct play_state;

	struct photo_ask {

		stock::text name;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct photo_writing {

		stock::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		stock::text folder;
		stock::text path;
		stock::text problem;
		bool busy = false;
		stock::atomic < int32_t > done;
		os::thread thread;

	};

	struct photo_state {

		stock::text folder;
		stock::list < photo_ask > asks;
		photo_ask now;
		bool held = false;
		bool drawing = false;
		bool repeating = false;
		graphics::snap_run snap;
		photo_writing writing;
		stock::text file;
		stock::text problem;
		int32_t taken = 0;
		int32_t number = 0;
		os::lock guard;

		~photo_state ( );

	};

	bool photos_hear ( void* given, const lathe::photo_request* request, lathe::photo_facts* out );

	bool photos_next ( photo_state& of );

	bool photos_begin ( photo_state& of );

	void photos_shown ( photo_state& of, graphics::canvas& paint, gpu::commands list );

	void photos_sent ( photo_state& of, uint64_t ticket );

	void photos_settle ( play_state& state, bool live );

	void photos_finish ( play_state& state );

	void photos_leave ( play_state& state, gpu::device on );

	void photos_forget ( photo_state& of );

	stock::text photos_path ( photo_state& of, const stock::text& name );

	bool photos_write ( photo_state& of, stock::list < uint8_t >&& pixels, int32_t width, int32_t height );

	void photos_collect ( play_state& state, bool wait );

	void photos_fail ( play_state& state, const stock::text& why );

	void photos_work ( void* given );

}
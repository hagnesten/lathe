#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "graphics/hulls/hulls.h"
#include "graphics/inking/inking.h"
#include "graphics/pages/pages.h"
#include "graphics/pieces/pieces.h"
#include "graphics/sights/sights.h"
#include "image/decoding/decoding.h"
#include "image/picture/picture.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "jobs/pool/pool.h"
#include "content/holding/holding.h"
#include "content/speaking/speaking.h"
#include "os/threading/threads/threads.h"
#include "stock/threading/atomic/atomic.h"

#define PICTURES_SIDE 128
#define PICTURES_CELL 130
#define PICTURES_PAGE_CELLS 8
#define PICTURES_MOST 1024
#define PICTURES_BATCH 64
#define PICTURES_DRAWN_BATCH 8
#define PICTURES_TAKEN_A_FRAME 16
#define PICTURES_BYTES_A_FRAME 540800
#define PICTURES_CORES_LEFT 2
#define PICTURES_FULL_SIDE 8192
#define PICTURES_FULL_KEY "full:"
#define PICTURES_OWNER_MARK '\n'
#define PICTURES_SIDE_MARK '\r'
#define PICTURES_SIDE_MOST 512
#define PICTURES_SIDES_KEPT 4

namespace graphics {

	struct picture_load {

		stock::text path;
		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > pixels;
		bool fine = false;
		stock::text why;
		stock::list < stock::text > uses;

	};

	struct picture_loader {

		os::thread worker;
		stock::atomic < uint32_t > turn;
		stock::atomic < int32_t > finished;
		stock::atomic < int32_t > stopping;
		stock::list < picture_load > batch;
		stock::list < stock::list < uint8_t > > spares;
		bool busy = false;
		bool alone = false;

	};

	struct picture_slot {

		stock::text path;
		gpu::texture texture;
		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > pixels;
		bool failed = false;
		bool waiting = false;
		int64_t used = 0;
		uint64_t version = 0;
		bool loading = false;
		bool again = false;
		int32_t cell = -1;
		page_spot spot;
		hull_shelf hulls;
		bool live = false;
		stock::list < live_piece > pieces;
		picture_sight sight;
		bool held = false;
		bool spare = false;
		bool inked = false;
		int32_t drawn = 0;
		int32_t plain_width = 0;
		int32_t plain_height = 0;
		float asked = 0.0f;
		stock::text problem;
		stock::list < stock::text > uses;

	};

	struct picture_owner {

		const void* given = nullptr;
		stock::list < stock::text > names;
		int64_t used = 0;

	};

	struct picture_cache {

		stock::list < picture_slot > slots;
		stock::table < stock::text, int32_t > named;
		stock::text named_root;
		int64_t resolved = 0;
		int64_t given_away = 0;
		stock::table < stock::text, int32_t > places;
		stock::list < stock::text > wanted;
		picture_loader* loader = nullptr;
		ink_desk* desk = nullptr;
		stock::list < stock::list < uint8_t > > spares;
		stock::list < gpu::texture > pages;
		stock::list < int32_t > cells;
		page_set shared;
		int64_t layout = 0;
		bool shares = true;
		bool cuts = true;
		int32_t textures = 0;
		int32_t uploads = 0;
		int64_t uploaded = 0;
		int64_t clock = 0;
		int64_t shown = 0;
		int64_t shown_before = 0;
		bool background = false;
		bool patient = false;
		bool at_once = false;
		int64_t held_seen = 0;
		stock::list < picture_owner > owners;
		int32_t owner = 0;
		uint64_t live_version = 0;
		const content::spoken_files* spoken = nullptr;
		const content::spoken_files* spoken_last = nullptr;
		uint32_t spoken_version = 0;
		stock::list < int32_t > sides;

	};

	typedef bool ( *picture_maker ) ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	void pictures_owner_begin ( picture_cache& cache, const void* given, bool taking );

	void pictures_owner_end ( picture_cache& cache );

	void pictures_owner_show ( picture_cache& cache, const stock::text& name );

	bool pictures_owner_shows ( const picture_cache& cache, const stock::text& name );

	stock::text pictures_owner_name ( const picture_cache& cache, const stock::text& name );

	stock::text pictures_owner_file ( const stock::text& name );

	stock::text pictures_sized_key ( const stock::text& path, int32_t side );

	stock::text pictures_sized_file ( const stock::text& key, int32_t& side );

	int32_t pictures_find ( picture_cache& cache, gpu::device on, const stock::text& path, int32_t side = PICTURES_SIDE );

	int32_t pictures_find_shown ( picture_cache& cache, gpu::device on, const stock::text& path, int32_t side );

	stock::text pictures_full_key ( const stock::text& path, const stock::text& root );

	stock::text pictures_file ( const stock::text& full_key );

	void pictures_speak ( picture_cache& cache, const content::spoken_files* files );

	int32_t pictures_named ( picture_cache& cache, gpu::device on, const stock::text& given, const stock::text& root );

	int32_t pictures_full ( picture_cache& cache, gpu::device on, const stock::text& path, const stock::text& root );

	int32_t pictures_made ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t side, picture_maker maker );

	int32_t pictures_known ( picture_cache& cache, const stock::text& key );

	void pictures_batch ( picture_cache& cache, gpu::device on );

	void pictures_batch_run ( void* given );

	void pictures_batch_load ( picture_loader& loader, jobs::pool& on );

	void pictures_batch_start ( picture_cache& cache );

	void pictures_batch_pick ( stock::list < stock::text >& wanted, stock::list < stock::text >& now );

	int32_t pictures_workers ( int32_t cores );

	void pictures_want ( picture_cache& cache, picture_slot& slot );

	void pictures_batch_take ( picture_cache& cache, gpu::device on );

	content::held_state pictures_take ( picture_cache& cache, const stock::text& whole, picture_load& out );

	void pictures_follow ( picture_cache& cache, gpu::device on );

	void pictures_free ( picture_cache& cache, gpu::device on, int32_t at );

	int32_t pictures_room ( picture_cache& cache, gpu::device on, const stock::text& key );

	bool pictures_texture ( picture_cache& cache, gpu::device on, picture_slot& slot );

	bool pictures_cell ( picture_cache& cache, gpu::device on, picture_slot& slot );

	bool pictures_share ( picture_cache& cache, gpu::device on, picture_slot& slot, int32_t width, int32_t height, stock::list < uint8_t >&& pixels );

	void pictures_spot ( const picture_slot& slot, float* source );

	void pictures_ink ( picture_slot& slot );

	void pictures_settle ( picture_cache& cache, gpu::device on, picture_slot& slot );

	bool pictures_paged ( const picture_cache& cache, const picture_slot& slot );

	void pictures_sharing ( picture_cache& cache, bool shares );

	void pictures_cutting ( picture_cache& cache, bool cuts );

	sprite_hull pictures_hull ( picture_slot& slot, const float* window, bool flip_x, bool flip_y );

	gpu::texture pictures_window ( const picture_cache& cache, const picture_slot& slot, const float* window, bool shared, float* source );

	bool pictures_upload_shared ( picture_cache& cache, gpu::device on, gpu::commands list, const picture_slot& slot );

	int64_t pictures_bytes ( const picture_slot& slot );

	void pictures_write ( const picture_slot& slot, uint8_t* into );

	bool pictures_fill ( picture_cache& cache, gpu::device on, picture_slot& slot, int32_t width, int32_t height, stock::list < uint8_t >&& pixels );

	int32_t pictures_live ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version );

	int32_t pictures_live_pieces ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t width, int32_t height, stock::list < live_piece >&& pieces );

	int32_t pictures_reload ( picture_cache& cache, gpu::device on, const stock::text& path );

	bool pictures_load ( const stock::text& path, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba, stock::text* problem = nullptr, stock::list < stock::text >* uses = nullptr );

	bool pictures_beside ( const stock::text& file, const stock::text& part, stock::list < image::decoding_file >& out, stock::text& why );

	bool pictures_uses ( const stock::text& file, const stock::text& part, const stock::text& wanted );

	bool pictures_fit ( image::picture& plain, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	bool pictures_upload ( picture_cache& cache, gpu::device on, gpu::commands list );

	void pictures_stop ( picture_cache& cache, gpu::device on );

}
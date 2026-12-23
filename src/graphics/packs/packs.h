#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "gpu/device/device.h"
#include "image/blocks/packing/packing.h"
#include "image/picture/picture.h"
#include "models/materials/materials.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"

#define PACKS_FOLDER ".lathe/packed"
#define PACKS_SHIPPED "packed"
#define PACKS_BOARDS "small"
#define PACKS_ENDING ".packed"
#define PACKS_MARK 0x4b41504cu
#define PACKS_VERSION 2
#define PACKS_HEAD_BYTES 32
#define PACKS_THREADS_MOST 16
#define PACKS_BAND_ROWS 8
#define PACKS_SIDE_MOST 8192

namespace graphics {

	enum class pack_care : int32_t {

		PLAIN,
		QUICK,
		GOOD,
		BEST,
		COUNT

	};

	enum class pack_blocks : int32_t {

		PAIRS,
		HALVES,
		SQUARES,
		COUNT

	};

	enum class pack_step : int32_t {

		ASKED,
		OPENING,
		PACKING,
		DONE,
		FAILED

	};

	struct pack_head {

		uint32_t mark = PACKS_MARK;
		int32_t version = PACKS_VERSION;
		int32_t kind = 0;
		int32_t care = 0;
		int32_t srgb = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t levels = 0;

	};

	static_assert ( sizeof ( pack_head ) == PACKS_HEAD_BYTES, "a packed file starts with these eight words" );

	struct packed_picture {

		pack_head head;
		stock::list < uint8_t > bytes;

	};

	struct pack_job {

		stock::text key;
		stock::list < uint8_t > source;
		bool shown = true;
		models::material_packing how = models::material_packing::FINE;
		pack_blocks blocks = pack_blocks::PAIRS;
		float cut = 0.0f;
		stock::list < image::picture > levels;
		packed_picture made;
		pack_step step = pack_step::ASKED;
		int32_t level = 0;
		int32_t row = 0;
		int64_t at = 0;
		int32_t busy = 0;

	};

	struct pack_band {

		int32_t level = 0;
		int32_t row = 0;
		int32_t rows = 0;
		int64_t at = 0;

	};

	struct pack_crew {

		stock::text folder;
		pack_care care = pack_care::PLAIN;
		os::thread threads [ PACKS_THREADS_MOST ];
		int32_t count = 0;
		os::lock guard;
		os::signal work;
		os::signal rest;
		stock::list < pack_job* > jobs;
		stock::lookup ended;
		int32_t left = 0;
		bool stopping = false;
		stock::atomic < int32_t > finished;

	};

	extern const char* const pack_care_names [ static_cast < int32_t > ( pack_care::COUNT ) ];

	bool packs_care_read ( const stock::text& name, pack_care& out );

	stock::text packs_key ( const stock::list < uint8_t >& source, bool shown, models::material_packing how, pack_blocks blocks = pack_blocks::PAIRS, float cut = 0.0f );

	stock::text packs_path ( const stock::text& folder, const stock::text& key );

	bool packs_open ( const stock::list < uint8_t >& source, bool shown, image::picture& out );

	bool packs_levels ( const image::picture& plain, stock::list < image::picture >& out, float cut = 0.0f );

	pack_blocks packs_blocks ( const gpu::features& can, models::material_packing how );

	image::block_kind packs_kind ( const image::picture& plain, models::material_packing how, pack_blocks blocks = pack_blocks::PAIRS );

	int64_t packs_bytes ( const pack_head& head );

	bool packs_ready ( const stock::list < image::picture >& levels, image::block_kind kind, pack_care care, packed_picture& out );

	void packs_band ( const stock::list < image::picture >& levels, const pack_band& which, packed_picture& into );

	bool packs_save ( const stock::text& folder, const stock::text& key, const packed_picture& from );

	bool packs_load ( const stock::text& folder, const stock::text& key, packed_picture& out );

	bool packs_start ( pack_crew& crew, const stock::text& folder, pack_care care, int32_t threads );

	void packs_stop ( pack_crew& crew );

	bool packs_find ( const pack_crew& crew, const stock::text& key, packed_picture& out );

	void packs_ask ( pack_crew& crew, const stock::text& key, const stock::list < uint8_t >& source, bool shown, models::material_packing how, pack_blocks blocks = pack_blocks::PAIRS, float cut = 0.0f );

	pack_step packs_step ( pack_crew& crew, const stock::text& key );

	void packs_wait ( pack_crew& crew );

	pack_job* packs_take ( pack_crew& crew, pack_band& band );

	void packs_leave ( pack_crew& crew, pack_job& job, pack_step step );

	void packs_begin ( pack_crew& crew, pack_job& job );

	void packs_end ( pack_crew& crew, pack_job& job );

	void packs_work ( void* given );

}
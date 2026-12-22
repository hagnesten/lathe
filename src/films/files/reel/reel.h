#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/coding/pressing/pressing.h"
#include "films/frame/frame.h"
#include "jobs/pool/pool.h"
#include "os/files/files/files.h"
#include "sound/sources/supply/supply.h"

#define REEL_ENDING "film"
#define REEL_MARK 0x4D4C464Cu
#define REEL_VERSION 1
#define REEL_HEAD 64
#define REEL_VERSION_TILED 2
#define REEL_LEVELS_MOST 16
#define REEL_GAP 65536
#define REEL_PLACE 12
#define REEL_PLACE_TILED 16
#define REEL_FRAMES_MOST 16777216
#define REEL_FRAME_MOST 0x20000000ll
#define REEL_RATE_MOST 1000000u

namespace films {

	struct reel_place {

		int64_t at = 0;
		int64_t size = 0;
		int64_t head = 0;

	};

	struct reel_part {

		int32_t level = 0;
		int32_t left = 0;
		int32_t top = 0;
		int32_t across = 0;
		int32_t down = 0;

	};

	struct reel_head {

		frame_shape shape;
		uint32_t rate = 30;
		uint32_t per = 1;
		int32_t frames = 0;
		int64_t index_at = 0;
		int64_t sound_at = 0;
		int64_t sound_size = 0;
		int32_t levels = 0;

	};

	struct reel_writer {

		os::file file;
		reel_head head;
		stock::text path;
		stock::text unfinished;
		stock::list < reel_place > places;
		stock::list < uint8_t > last;
		stock::list < frame > smaller;
		int64_t at = 0;

	};

	struct reel_reader {

		reel_head head;
		stock::list < reel_place > places;
		stock::list < uint8_t > bytes;
		stock::list < uint8_t > block;
		int32_t opened = -1;
		int64_t opened_head = 0;
		bool opened_opaque = false;
		press_scratch* scratch = nullptr;

		reel_reader ( ) = default;

		reel_reader ( const reel_reader& ) = delete;

		reel_reader& operator = ( const reel_reader& ) = delete;

		~reel_reader ( );

	};

	bool reel_is ( const uint8_t* bytes, int64_t size );

	void reel_head_write ( const reel_head& from, uint8_t* out );

	bool reel_head_read ( const uint8_t* from, reel_head& out, stock::text& why );

	bool reel_start ( reel_writer& to, const stock::text& path, const frame_shape& shape, uint32_t rate, uint32_t per, bool tiled, stock::text& why );

	bool reel_put ( reel_writer& to, const void* bytes, int64_t size, stock::text& why );

	bool reel_add ( reel_writer& to, const frame& one, int32_t quality, jobs::pool& on, stock::text& why );

	bool reel_finish ( reel_writer& to, const stock::list < uint8_t >& sound, stock::text& why );

	void reel_drop ( reel_writer& to );

	bool reel_take ( const sound::supply& from, int64_t at, int64_t size, stock::list < uint8_t >& out );

	bool reel_open ( reel_reader& to, const sound::supply& from, stock::text& why );

	bool reel_read ( reel_reader& of, const sound::supply& from, int32_t which, jobs::pool& on, frame& out, stock::text& why );

	int32_t reel_levels ( const frame_shape& shape );

	int32_t reel_first ( const reel_head& head, int32_t level );

	reel_part reel_whole ( const frame_shape& shape, int32_t level );

	frame_shape reel_part_shape ( const frame_shape& shape, const reel_part& part );

	bool reel_open_frame ( reel_reader& of, const sound::supply& from, int32_t which, stock::text& why );

	bool reel_gather ( reel_reader& of, const sound::supply& from, const reel_place& place, const reel_part& part );

	bool reel_read_part ( reel_reader& of, const sound::supply& from, int32_t which, const reel_part& part, jobs::pool& on, frame& out, stock::text& why );

	int32_t reel_at ( const reel_head& head, double time );

	double reel_time ( const reel_head& head, int32_t which );

}
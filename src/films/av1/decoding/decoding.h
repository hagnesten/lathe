#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/av1/state/state.h"
#include "films/bitwise/bitwise.h"
#include "jobs/pool/pool.h"

#define AV1_UNIT_SEQUENCE 1
#define AV1_UNIT_HEAD 3
#define AV1_UNIT_TILES 4
#define AV1_UNIT_FRAME 6
#define AV1_UNIT_HEAD_AGAIN 7
#define AV1_SETUP_HEAD 4
#define AV1_SETUP_MARK 129
#define AV1_BEGIN_STILL 8
#define AV1_BEGIN_MASK 240
#define AV1_BEGIN_KEY 16
#define AV1_ROOM 128
#define AV1_CHANCE_TOP 32768

namespace films {

	struct av1_unit {

		int32_t kind = 0;
		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		bool layered = false;
		int32_t temporal = 0;
		int32_t spatial = 0;

	};

	struct av1_tile_bytes {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;

	};

	av1_decoder* av1_open ( );

	void av1_close ( av1_decoder* of );

	bool av1_begins ( const uint8_t* bytes, int64_t size );

	bool av1_unit_next ( const uint8_t* bytes, int64_t size, int64_t& at, av1_unit& out );

	void av1_setup ( av1_decoder& of, const uint8_t* bytes, int64_t size );

	const raw_picture* av1_decode ( av1_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why );

	bool av1_unit_read ( av1_decoder& of, const av1_unit& unit, jobs::pool& on, const raw_picture*& shown, stock::text& why );

	bool av1_frame_repeat ( av1_decoder& of, jobs::pool& on, const raw_picture*& shown, stock::text& why );

	void av1_picture_make ( const av1_decoder& of, raw_picture& to, int32_t width );

	void av1_frame_start ( av1_decoder& of );

	bool av1_tiles_read ( av1_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, const raw_picture*& shown, stock::text& why );

	void av1_chances_keep ( av1_chances& to, const av1_chances& from );

	void av1_frame_finish ( av1_decoder& of, jobs::pool& on );

	void av1_frame_store ( av1_decoder& of );

	const raw_picture* av1_frame_show ( av1_decoder& of, const raw_picture& from, const av1_grain& grain, jobs::pool& on );

}
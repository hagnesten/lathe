#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/files/packets/packets.h"
#include "sound/sources/supply/supply.h"

#define MATROSKA_MARK 0x1A45DFA3u
#define MATROSKA_SEGMENT 0x18538067u
#define MATROSKA_INFO 0x1549A966u
#define MATROSKA_SCALE 0x2AD7B1u
#define MATROSKA_LENGTH 0x4489u
#define MATROSKA_TRACKS 0x1654AE6Bu
#define MATROSKA_TRACK 0xAEu
#define MATROSKA_NUMBER 0xD7u
#define MATROSKA_KIND 0x83u
#define MATROSKA_CODEC 0x86u
#define MATROSKA_SETUP 0x63A2u
#define MATROSKA_DELAY 0x56AAu
#define MATROSKA_SEALED 0x6D80u
#define MATROSKA_VIDEO 0xE0u
#define MATROSKA_WIDTH 0xB0u
#define MATROSKA_HEIGHT 0xBAu
#define MATROSKA_CLEAR 0x53C0u
#define MATROSKA_COLOR 0x55B0u
#define MATROSKA_MATRIX 0x55B1u
#define MATROSKA_RANGE 0x55B9u
#define MATROSKA_AUDIO 0xE1u
#define MATROSKA_RATE 0xB5u
#define MATROSKA_CHANNELS 0x9Fu
#define MATROSKA_BITS 0x6264u
#define MATROSKA_CLUSTER 0x1F43B675u
#define MATROSKA_TIME 0xE7u
#define MATROSKA_SIMPLE 0xA3u
#define MATROSKA_GROUP 0xA0u
#define MATROSKA_BLOCK 0xA1u
#define MATROSKA_BUILDS_ON 0xFBu
#define MATROSKA_ADDITIONS 0x75A1u
#define MATROSKA_MORE 0xA6u
#define MATROSKA_MORE_KIND 0xEEu
#define MATROSKA_MORE_BYTES 0xA5u
#define MATROSKA_UNKNOWN -1
#define MATROSKA_DEEPEST 8
#define MATROSKA_LACES_MOST 256

namespace films {

	struct matroska_part {

		uint32_t id = 0;
		int64_t at = 0;
		int64_t size = 0;

	};

	struct matroska_reading {

		track_window from;
		track_set* out = nullptr;
		double scale = 0.001;
		int64_t cluster = 0;
		int64_t at = 0;
		bool done = false;

	};

	struct matroska_block {

		int64_t at = 0;
		int64_t size = 0;
		int64_t clear_at = 0;
		int64_t clear_size = 0;
		bool simple = false;
		bool key = true;

	};

	bool matroska_is ( const uint8_t* bytes, int64_t size );

	bool matroska_open ( matroska_reading& of, const sound::supply& from, track_set& out, stock::text& why );

	void matroska_grow ( matroska_reading& of, int64_t until );

	int32_t matroska_number ( track_window& from, int64_t at, bool marked, int64_t& out );

	bool matroska_next ( track_window& from, int64_t& at, int64_t end, matroska_part& out );

	uint64_t matroska_whole ( track_window& from, const matroska_part& part );

	double matroska_real ( track_window& from, const matroska_part& part );

	stock::text matroska_words ( track_window& from, const matroska_part& part );

	void matroska_info ( matroska_reading& of, const matroska_part& part );

	void matroska_tracks ( matroska_reading& of, const matroska_part& part );

	void matroska_track ( matroska_reading& of, const matroska_part& part, track& to, int32_t depth );

	void matroska_codec ( track& to );

	void matroska_group ( matroska_reading& of, const matroska_part& part );

	void matroska_more ( matroska_reading& of, const matroska_part& part, matroska_block& to, int32_t depth );

	bool matroska_laces ( matroska_reading& of, const matroska_block& block, int64_t at, int32_t kind, stock::list < int64_t >& out, int64_t& first );

	void matroska_take ( matroska_reading& of, const matroska_block& block );

}
#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/files/packets/packets.h"
#include "sound/sources/supply/supply.h"

#define BOXES_NAME( a, b, c, d ) ( ( static_cast < uint32_t > ( a ) << 24 ) | ( static_cast < uint32_t > ( b ) << 16 ) | ( static_cast < uint32_t > ( c ) << 8 ) | static_cast < uint32_t > ( d ) )
#define BOXES_DEEPEST 8
#define BOXES_TRACKS_MOST 64
#define BOXES_TABLE_MOST 268435456ll
#define BOXES_JOINED_MOST 16384
#define BOXES_PICTURE_HEAD 78
#define BOXES_SOUND_HEAD 28

namespace films {

	struct box {

		uint32_t name = 0;
		int64_t at = 0;
		int64_t size = 0;

	};

	struct box_track {

		track made;
		double scale = 0.0;
		int64_t ahead = 0;
		double waits = 0.0;
		int64_t passed = 0;
		uint32_t usual_time = 0;
		uint32_t usual_size = 0;
		uint32_t usual_flags = 0;
		stock::list < uint8_t > times;
		stock::list < uint8_t > shifts;
		stock::list < uint8_t > sizes;
		stock::list < uint8_t > runs;
		stock::list < uint8_t > places;
		stock::list < uint8_t > keys;
		bool wide = false;
		bool all_keys = true;

	};

	struct box_run {

		int64_t at = 0;
		uint32_t time = 0;
		uint32_t size = 0;
		uint32_t flags = 0;

	};

	struct box_reading {

		track_window from;
		double scale = 0.0;
		double length = 0.0;
		stock::list < box_track > tracks;
		int64_t fragment = 0;
		track_set* out = nullptr;
		int64_t at = 0;
		bool split = false;
		bool done = false;

	};

	bool boxes_is ( const uint8_t* bytes, int64_t size );

	bool boxes_open ( box_reading& of, const sound::supply& from, track_set& out, stock::text& why );

	void boxes_grow ( box_reading& of, int64_t until );

	void boxes_give ( box_reading& of );

	bool boxes_next ( track_window& from, int64_t& at, int64_t end, box& out );

	void boxes_walk ( box_reading& of, const box& part, box_track* to, int32_t depth );

	void boxes_take ( box_reading& of, const box& one, box_track* to, int32_t depth );

	void boxes_movie ( box_reading& of, const box& one );

	void boxes_whole ( box_reading& of, const box& one );

	void boxes_scale ( box_reading& of, const box& one, box_track& to );

	void boxes_edit ( box_reading& of, const box& one, box_track& to );

	void boxes_codec ( box_reading& of, const box& one, box_track& to, int32_t depth );

	void boxes_known ( track& to, uint32_t name );

	void boxes_colors ( box_reading& of, const box& one, track& to );

	void boxes_table ( box_reading& of, const box& one, stock::list < uint8_t >& to );

	uint32_t boxes_cell ( const stock::list < uint8_t >& table, int64_t at );

	void boxes_samples ( box_track& of );

	void boxes_add ( box_track& to, int64_t at, uint32_t size, int64_t moment, bool key );

	void boxes_usual ( box_reading& of, const box& one );

	void boxes_fragment ( box_reading& of, const box& part );

	void boxes_run ( box_reading& of, const box& one, box_track& to, const box_run& usual );

}
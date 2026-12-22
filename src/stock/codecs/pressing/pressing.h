#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/match/match.h"
#include "stock/codecs/packing/packing.h"
#include "stock/codecs/rans/rans.h"

#define PRESS_BLOCK_MOST 1048576
#define PRESS_LEAST 4
#define PRESS_AGAIN_LEAST 3
#define PRESS_DEPTH 48
#define PRESS_ENOUGH 160
#define PRESS_PAST 3
#define PRESS_NEW_PLACE 2
#define PRESS_PLAIN 0
#define PRESS_CODED 1
#define PRESS_STORED 0x80000000u

namespace stock {

	struct press_past {

		int32_t distances [ PRESS_PAST ] = { 1, 4, 8 };

	};

	struct press_match {

		int32_t length = 0;
		int32_t distance = 0;
		int32_t place = 0;
		int32_t gain = 0;

	};

	struct press_streams {

		list < uint8_t > plain;
		list < uint8_t > turned;
		list < uint8_t > runs;
		list < uint8_t > lengths;
		list < uint8_t > places;
		pack_writer extra;

	};

	struct press_room {

		list < uint8_t > plain;
		list < uint8_t > runs;
		list < uint8_t > lengths;
		list < uint8_t > places;
		rans_slot slots [ RANS_SCALE ];

	};

	void press_block ( const uint8_t* from, int32_t size, list < uint8_t >& out );

	press_match press_find ( match_finder& finder, const press_past& past, int32_t at );

	void press_value ( uint32_t value, list < uint8_t >& codes, pack_writer& extra );

	uint32_t press_value_read ( uint32_t code, pack_reader& extra );

	int32_t press_turn ( press_past& past, int32_t place, int32_t distance );

	void press_stream ( const list < uint8_t >& bytes, list < uint8_t >& out );

	bool press_stream_read ( const uint8_t*& at, const uint8_t* end, int32_t most, rans_slot* slots, list < uint8_t >& out );

	void press_all ( const uint8_t* from, int64_t size, list < uint8_t >& out );

	bool unpress_all ( const uint8_t* from, int64_t size, int64_t wanted, list < uint8_t >& out );

	bool unpress_block ( const uint8_t* from, int32_t size, uint8_t* out, int32_t wanted, press_room& room );

}
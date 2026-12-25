#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "content/fetching/distant/distant.h"
#include "films/files/boxes/boxes.h"
#include "films/files/matroska/matroska.h"
#include "films/files/packets/packets.h"
#include "films/listing/sides/sides.h"
#include "sound/sources/supply/supply.h"

#define FOLLOWING_SLOT 0x100000000ll
#define FOLLOWING_KEPT 3
#define FOLLOWING_AHEAD 2

namespace films {

	struct following_part {

		int32_t which = -1;
		int64_t used = 0;
		stock::list < uint8_t > bytes;

	};

	struct following_base {

		bool known = false;
		double at = 0.0;

	};

	struct following {

		listing_side* of = nullptr;
		const stock::atomic < int32_t >* stop = nullptr;
		bool picture = false;
		bool boxed = false;
		bool ready = false;
		bool goes_on = false;
		sound::supply bytes;
		sound::supply first;
		stock::list < uint8_t > beginning;
		stock::list < following_part > parts;
		stock::list < following_base > bases;
		stock::list < content::distant_hold* > holds;
		box_reading boxes;
		matroska_reading matroska;
		track_set set;
		int32_t head = -1;
		int32_t kept = -1;
		int32_t turns = 0;
		int32_t asked = -1;
		int64_t uses = 0;
		double speed = 0.0;

		following ( ) = default;

		following ( const following& ) = delete;

		following& operator = ( const following& ) = delete;

		~following ( );

	};

	bool following_open ( following& to, listing_side& of, bool picture, const stock::atomic < int32_t >* stop, stock::text& why );

	void following_close ( following& of );

	void following_let ( following& of );

	bool following_fetch ( following& of, const listing_piece& from, stock::list < uint8_t >& out, stock::text& why );

	bool following_text ( const stock::text& address, const stock::atomic < int32_t >* stop, stock::list < uint8_t >& out, stock::text& why );

	bool following_spread ( following& of, stock::text& why );

	bool following_begin ( following& of, int32_t head, stock::text& why );

	void following_ahead ( following& of, int32_t which );

	following_part* following_part_of ( following& of, int32_t which, stock::text& why );

	bool following_load ( following& of, int32_t which, stock::list < track_packet >& out, stock::text& why, int32_t depth = 0 );

	bool following_times ( following& of, int32_t which, stock::list < track_packet >& out, stock::text& why, int32_t depth );

	void following_parse ( following& of, int32_t which, int32_t size );

	const track* following_track ( const following& of );

	os::file_error following_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got );

}
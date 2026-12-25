#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define LISTING_SIDES_MOST 256
#define LISTING_PIECES_MOST 262144
#define LISTING_PIECE_MOST 67108864
#define LISTING_TEXT_MOST 16777216
#define LISTING_TIME_MOST 1.0e7
#define LISTING_DEEPEST 4
#define LISTING_SPEED_FIRST 3000000

namespace films {

	struct listing_piece {

		stock::text address;
		int64_t from = 0;
		int64_t size = -1;
		double start = 0.0;
		double length = 0.0;
		double base = 0.0;
		int32_t head = -1;
		int32_t group = 0;
		bool based = false;
		bool index = false;

	};

	struct listing_side {

		stock::text list;
		stock::text codecs;
		stock::text family;
		stock::text sound;
		bool picture = false;
		bool heard = false;
		bool usual = false;
		bool locked = false;
		int32_t width = 0;
		int32_t height = 0;
		int64_t rate = 0;
		int32_t groups = 0;
		double length = 0.0;
		stock::list < listing_piece > heads;
		stock::list < listing_piece > pieces;

	};

	struct listing {

		stock::list < listing_side > sides;
		double length = 0.0;

	};

	bool listing_join ( const stock::text& base, const stock::text& to, stock::text& out );

	stock::text listing_plain ( const stock::text& path );

	bool listing_range ( const stock::text& from, int64_t& at, int64_t& size );

	bool listing_known ( const stock::text& codecs, bool picture );

	stock::text listing_unread ( const listing& of );

	int32_t listing_picture ( const listing& of, double speed, int32_t now );

	int32_t listing_heard ( const listing& of, int32_t picture );

	int32_t listing_largest ( const listing& of, int32_t like );

	int32_t listing_at ( const listing_side& of, double time );

}
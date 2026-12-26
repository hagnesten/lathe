#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"

#define TILEWORK_NONE -1
#define TILEWORK_TILE_MOST 65535
#define TILEWORK_ROWS 3
#define TILEWORK_ACROSS_MOST 3
#define TILEWORK_CORNERS_MOST 8
#define TILEWORK_RATE_MOST 1000.0
#define TILEWORK_STEPS_MOST 4096
#define TILEWORK_STAMP_SIDE 64

namespace play {

	struct tilework_run {

		uint32_t first = 1;
		uint32_t last = 1;
		float rate = 8.0f;
		stock::list < uint32_t > steps;

	};

	struct tilework_form {

		stock::vector2 corners [ TILEWORK_CORNERS_MOST ];
		int32_t count = 0;

	};

	struct tilework_blend {

		stock::text name;
		bool edge = false;

	};

	struct tilework_fit {

		uint32_t tile = 1;
		int32_t blend = 0;
		stock::text rows [ TILEWORK_ROWS ];
		int32_t weight = 1;

	};

	struct tilework_around {

		char rows [ TILEWORK_ROWS ] [ TILEWORK_ACROSS_MOST + 1 ] = { };

	};

	struct tilework_tile {

		bool open = false;
		bool stays = false;
		int32_t run = TILEWORK_NONE;
		int32_t form = TILEWORK_NONE;
		int32_t blend = TILEWORK_NONE;
		int32_t object = TILEWORK_NONE;

	};

	struct tilework_stamp {

		stock::text name;
		int32_t width = 0;
		int32_t height = 0;
		bool odd = false;
		stock::list < uint32_t > cells;

	};

	struct tilework_rules {

		stock::list < tilework_run > runs;
		stock::list < tilework_form > forms;
		stock::list < tilework_blend > blends;
		stock::list < tilework_fit > fits;
		stock::list < tilework_tile > tiles;
		stock::list < tilework_stamp > stamps;
		stock::list < stock::text > objects;

	};

	struct tilework_file {

		stock::text full;
		tilework_rules rules;
		stock::text problem;
		uint64_t hash = 0;

	};

	struct tilework_shelf {

		stock::list < tilework_file* > files;

	};

	struct tilework_hold {

		tilework_shelf* open = nullptr;
		stock::spin guard;
		stock::atomic < uint32_t > version;

	};

	extern tilework_hold tilework_now;

	const tilework_file* tilework_find ( const char* path );

	uint32_t tilework_version ( );

	void tilework_forget ( const stock::text& full );

	void tilework_close ( );

	bool tilework_parse ( const char* letters, int32_t size, tilework_rules& out, stock::text& why );

	const char* tilework_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const char* tilework_tile_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const char* tilework_run_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const char* tilework_turn_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const char* tilework_blend_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const char* tilework_fit_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const char* tilework_join_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const char* tilework_place_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const stock::text* tilework_object ( const tilework_rules& rules, uint32_t tile );

	const char* tilework_stamp_line ( const stock::lines_document& read, int32_t line, tilework_rules& out );

	const tilework_stamp* tilework_stamp_find ( const tilework_rules& rules, const char* name );

	void tilework_stamp_write ( const tilework_stamp& stamp, stock::lines_writer& out );

	bool tilework_convex ( tilework_form& form );

	void tilework_write ( const tilework_rules& rules, stock::lines_writer& out );

	tilework_tile& tilework_at ( tilework_rules& rules, uint32_t tile );

	tilework_tile tilework_of ( const tilework_rules& rules, uint32_t tile );

	uint32_t tilework_shown ( const tilework_rules& rules, uint32_t tile, double seconds );

	bool tilework_fits ( const tilework_fit& fit, const tilework_around& around );

	bool tilework_alike ( const tilework_fit& a, const tilework_fit& b );

	uint32_t tilework_choose ( const tilework_rules& rules, int32_t blend, const tilework_around& around, int32_t x, int32_t y );

}
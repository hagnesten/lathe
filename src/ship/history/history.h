#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define HISTORY_FOLDER ".lathe/ships"
#define HISTORY_ENDING ".ship"
#define HISTORY_SERVER "-server.ship"
#define HISTORY_KEPT 64
#define HISTORY_LINES_MOST 1000000

namespace ship {

	struct history_step {

		stock::text name;
		double seconds = 0.0;

	};

	struct history_file {

		stock::text path;
		int64_t size = 0;
		int64_t packed = 0;
		bool inside = false;

	};

	struct history_ship {

		stock::text name;
		bool server = false;
		int64_t made = 0;
		int64_t total = 0;
		double seconds = 0.0;
		stock::list < history_step > steps;
		stock::list < history_file > files;

	};

	struct history_change {

		stock::text path;
		int64_t before = 0;
		int64_t now = 0;
		bool inside = false;
		bool had = false;
		bool has = false;

	};

	struct history_place {

		stock::text path;
		int64_t made = 0;
		bool server = false;

	};

	void history_write ( const history_ship& one, stock::text& out );

	bool history_read ( const char* letters, int32_t size, history_ship& out, stock::text& why );

	bool history_keep ( const stock::text& content, const history_ship& one, stock::text& why );

	void history_list ( const stock::text& content, stock::list < history_place >& out );

	bool history_open ( const history_place& place, history_ship& out, stock::text& why );

	void history_compare ( const history_ship& before, const history_ship& now, stock::list < history_change >& out );

	int64_t history_weight ( const history_file& one );

}
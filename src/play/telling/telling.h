#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/threading/atomic/atomic.h"
#include "world/world/world.h"
#include "code/loader/host/host.h"
#include "sdk/lathe/lathe.h"

#define TELLING_LINES_MOST 20000
#define TELLING_WORDS_MOST 2000
#define TELLING_LEVELS 4
#define TELLING_SHORT_BELOW 100000.0

namespace play {

	struct telling_line {

		int64_t serial = 0;
		int64_t tick = 0;
		lathe::report_level level = lathe::report_level::NOTE;
		int32_t phase = 0;
		uint32_t position = 0;
		int32_t block = 0;
		stock::text system;
		stock::text words;
		stock::text file;
		int32_t place = 0;
		int32_t times = 1;

	};

	struct telling_state {

		stock::list < telling_line > lines;
		stock::list < telling_line > waiting;
		stock::spin guard;
		int64_t told = 0;
		int64_t serial = 0;
		int64_t wrong = 0;
		int64_t dropped = 0;
		int64_t edition = 0;
		bool quiet = false;

	};

	void telling_hear ( void* given, const code::module_report& one );

	void telling_wrong ( telling_state& state, const world::world& in, const stock::text& words );

	void telling_warn ( telling_state& state, const world::world& in, const stock::text& words );

	void telling_settle ( telling_state& state );

	void telling_gather ( stock::list < telling_line >& waiting );

	void telling_ran ( telling_state& state, const world::world& in );

	void telling_forget_after ( telling_state& state, int64_t tick );

	void telling_clear ( telling_state& state );

	int64_t telling_tick ( const world::world& in );

	bool telling_before ( const telling_line& a, const telling_line& b );

	void telling_write ( const world::world& in, const char* words, const lathe::report_value* given, int32_t count, stock::writer& out );

	void telling_write_value ( const world::world& in, const lathe::report_value& one, stock::writer& out );

	void telling_write_entity ( const world::world& in, world::entity which, stock::writer& out );

	const char* telling_level_name ( lathe::report_level level );

}
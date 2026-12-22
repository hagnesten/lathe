#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"

#define PRESSING_BITS 32
#define PRESSING_WAIT_MOST 10000
#define PRESSING_NEVER ( LATHE_INT64_LEAST / 2 )

namespace input {

	struct press_rules {

		uint32_t whole = 0;
		uint32_t alone = 0;
		int32_t wait [ PRESSING_BITS ] = { };

	};

	struct press_watch {

		int64_t taken [ PRESSING_BITS ] = { };
		uint32_t refused = 0;
		int64_t left_out = 0;

		press_watch ( );

	};

	void pressing_refuse ( const press_rules& rules, press_watch& watch, int64_t start, int64_t length, lathe::input& of );

	bool pressing_taken ( const press_rules& rules, const press_watch& watch, const lathe::input& of, uint32_t at, int64_t time );

	int64_t pressing_time ( const lathe::input_event& one, int64_t start, int64_t length );

}
#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/initialize/initialize.h"

namespace code {

	struct fill_level {

		init_place at;
		int32_t type = 0;
		int64_t next = 0;
		int64_t limit = 0;

	};

	struct fill_state {

		stock::list < fill_level > path;
		int64_t reached = 0;
		bool repeats = false;

	};

	bool c_fill ( translation& t, const init_place& at, int32_t type, int32_t place );

	int64_t c_fill_length ( translation& t, int32_t type );

	bool c_fill_braced ( translation& t, const init_place& at, int32_t type, int32_t place, int64_t& reached );

	bool c_fill_all ( translation& t, fill_state& state, int32_t place );

	void c_fill_open ( translation& t, fill_state& state, const init_place& at, int32_t type );

	fill_level c_fill_next ( translation& t, fill_state& state );

	bool c_fill_put ( translation& t, fill_state& state, int32_t place );

	bool c_fill_designated ( translation& t, fill_state& state, int32_t depth, int32_t place );

	bool c_fill_member ( translation& t, fill_state& state, int32_t place );

	bool c_fill_elements ( translation& t, fill_state& state, int32_t place );

	bool c_fill_after ( translation& t, fill_state& state, int32_t place );

	void c_fill_make_room ( translation& t, const init_place& at, int64_t size );

	void c_fill_clear ( translation& t, const init_place& at, int32_t type );

}
#pragma once

#include "code/compile/front/unit/unit.h"

#define NESTING_BODY 2

namespace code {

	struct nesting_walk {

		int32_t function = -1;
		int32_t place = -1;
		int32_t last = NESTING_BODY - 1;
		int32_t found = -1;

	};

	bool nesting_word ( const translation& t, int32_t at, int32_t keyword );

	int32_t nesting_past ( const translation& t, int32_t at, const char* mark );

	bool nesting_ranged ( const translation& t, int32_t open, int32_t close );

	int32_t nesting_head ( const translation& t, nesting_walk& walk, int32_t at, int32_t number );

	int32_t nesting_block ( const translation& t, nesting_walk& walk, int32_t at );

	uint64_t nesting_key ( int32_t function_index, int32_t place );

	void nesting_choose ( translation& t, int32_t function_index, int32_t place, bool first );

	int32_t nesting_chosen ( const translation& t, nesting_walk& walk, int32_t at, int32_t number, bool first );

	int32_t nesting_choice ( const translation& t, nesting_walk& walk, int32_t at, int32_t number );

	int32_t nesting_loop ( const translation& t, nesting_walk& walk, int32_t at );

	int32_t nesting_tried ( const translation& t, nesting_walk& walk, int32_t at, int32_t number );

	int32_t nesting_statement ( const translation& t, nesting_walk& walk, int32_t at, int32_t number );

	int32_t nesting_number ( const translation& t, int32_t function_index, int32_t place );

}
#pragma once

#include "code/compile/middle/ir/ir.h"

namespace code {

	struct sequence_mark {

		int32_t block = -1;
		int32_t anchor = -1;
		int32_t first = 0;
		int32_t split = 0;
		int32_t left_end = -1;
		int32_t right = -1;

	};

	void sequence_begin ( ir_function& into, sequence_mark& mark );

	void sequence_split ( ir_function& into, sequence_mark& mark );

	void sequence_swap ( ir_function& into, const sequence_mark& mark );

	int32_t sequence_start ( const ir_function& from, const sequence_mark& mark );

	bool sequence_matters ( const ir_function& from, const stock::list < int32_t >& code, int32_t first, int32_t end, bool reads );

	void sequence_move ( ir_function& into, int32_t from, int32_t first, int32_t end, int32_t to );

}
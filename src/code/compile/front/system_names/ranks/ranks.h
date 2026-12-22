#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct ranked {

		int32_t function = -1;
		int32_t record = -1;
		int32_t name = -1;
		int32_t place = 0;
		int32_t index = 0;

	};

	ranked rank_of ( const translation& t, int32_t scope, int32_t name, int32_t place, int32_t index );

	bool rank_before ( const ranked& one, const ranked& other );

	int32_t rank_variable ( const translation& t, int32_t variable_index );

	int32_t rank_type ( const translation& t, const ranked& one );

	int32_t rank_lambda ( translation& t, int32_t record_index );

	int32_t rank_lambda_type ( translation& t, int32_t record_index );

	stock::text rank_tail ( int32_t rank );

}
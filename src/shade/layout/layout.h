#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "shade/checker/checker.h"

namespace shade {

	struct place {

		int32_t size = 0;
		int32_t align = 1;
		int32_t stride = 0;
		int32_t matrix_stride = 0;
		bool by_rows = false;

	};

	place layout_place ( const type* of, bool packed );

	int32_t layout_round ( int32_t value, int32_t step );

	int32_t layout_offset ( const type* record, int32_t member, bool packed );

	numeric numeric_of ( const type* of );

	void layout_members ( const type* record, bool packed, stock::list < member >& into );

	void layout_member_one ( const type* of, slice name, int32_t offset, bool packed, member& into );

	void layout_stage_values ( function* entry, const request& from, reflection& into );

	void layout_values_of ( const type* of, slice name, built_in built, bool output, stage stage_of, const stock::list < stage_value >* previous, stock::list < stage_value >& into );

	void layout_program ( checker& state, function* entry, const request& from, reflection& into, problems& report );

	int32_t frequency_set ( frequency of );

}
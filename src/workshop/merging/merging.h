#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace workshop {

	struct merging_line {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t name = 0;

	};

	void merging_split ( const stock::text& from, stock::list < merging_line >& out );

	const merging_line* merging_find ( const stock::list < merging_line >& in, const merging_line& like );

	bool merging_same ( const merging_line* a, const merging_line* b );

	stock::text merging_values ( const stock::text& from, const stock::text& to, const stock::text& now, bool careful );

	stock::text merging_file ( const stock::text& from, const stock::text& to, const stock::text& now );

	bool merging_about ( const stock::text& values, uint64_t id, const stock::text& type );

}
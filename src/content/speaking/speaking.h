#pragma once

#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define SPEAKING_FILES_MOST 65536

namespace content {

	struct spoken_files {

		stock::text root;
		stock::text folder;
		stock::text code;
		stock::table < stock::text, stock::text > places;
		uint32_t version = 0;

	};

	bool speaking_look ( spoken_files& files, const stock::text& root, const stock::text& folder, const stock::text& code );

	void speaking_again ( spoken_files& files );

	void speaking_gather ( spoken_files& files, const stock::text& code );

	const stock::text& speaking_place ( const spoken_files& files, const stock::text& path );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define LISTING_KINDS 14

namespace workshop {

	enum class listing_kind : int32_t {

		FOLDER,
		PROJECT,
		SCENE,
		CODE,
		PICTURE,
		SOUND,
		ACTIONS,
		REPLAY,
		WORKSPACE,
		GAME,
		PATTERN,
		OTHER,
		MODEL,
		MAP

	};

	struct listing_ending {

		const char* ending = nullptr;
		listing_kind kind = listing_kind::OTHER;

	};

	struct listing_entry {

		stock::text name;
		stock::text path;
		listing_kind kind = listing_kind::OTHER;
		int64_t size = 0;

	};

	bool listing_read ( const stock::text& folder, stock::list < listing_entry >& out, stock::text& why );

	listing_kind listing_kind_of ( const stock::text& name, bool folder );

	const char* listing_kind_name ( listing_kind kind );

	bool listing_inside ( const stock::text& root, const stock::text& path );

}
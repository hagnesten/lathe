#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define KINDS_COUNT 6
#define KINDS_ENDINGS 25

namespace content {

	enum class asset_kind : int32_t {

		NONE,
		PICTURE,
		MODEL,
		SOUND,
		FONT,
		MAP

	};

	asset_kind kinds_of ( const stock::text& path );

	const char* kinds_name ( asset_kind kind );

	asset_kind kinds_named ( const char* letters, int32_t size );

}
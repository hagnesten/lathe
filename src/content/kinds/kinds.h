#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define KINDS_COUNT 24
#define KINDS_ENDINGS 118

namespace content {

	enum class asset_kind : int32_t {

		NONE,
		PICTURE,
		MODEL,
		SOUND,
		FONT,
		MAP,
		GRADE,
		MACHINE,
		RAGDOLL,
		RIG,
		ROVE,
		STANCES,
		MATERIAL,
		PROFILE,
		TAKE,
		TABLE,
		DATA,
		TILES,
		GRAINS,
		CELS,
		FILM,
		CELLS,
		SPLATS,
		HEIGHTS

	};

	struct kind_ending {

		const char* ending = nullptr;
		asset_kind kind = asset_kind::NONE;

	};

	extern const kind_ending kinds_endings [ KINDS_ENDINGS ];

	asset_kind kinds_built ( const stock::text& ending );

	asset_kind kinds_of ( const stock::text& path );

	stock::text kinds_patterns ( );

	stock::text kinds_patterns_of ( asset_kind kind, asset_kind other = asset_kind::NONE );

	const char* kinds_name ( asset_kind kind );

	asset_kind kinds_named ( const char* letters, int32_t size );

}
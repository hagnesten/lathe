#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::sound_3d > [ ] = {

		ROWS_FIELD ( lathe::sound_3d, clip, .asset = TYPES_ASSET_SOUND ),
		ROWS_FIELD ( lathe::sound_3d, volume ),
		ROWS_FIELD ( lathe::sound_3d, pitch ),
		ROWS_FIELD ( lathe::sound_3d, near ),
		ROWS_FIELD ( lathe::sound_3d, far ),
		ROWS_FIELD ( lathe::sound_3d, loop ),
		ROWS_FIELD ( lathe::sound_3d, playing ),
		ROWS_FIELD ( lathe::sound_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::sound_3d, bus )

	};

}
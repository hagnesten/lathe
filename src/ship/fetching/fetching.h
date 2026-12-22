#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "ship/player/player.h"
#include "sdk/lathe/lathe.h"

#define FETCHING_TRY "lathe.try"

namespace ship {

	int64_t fetching_ask ( void* packer, const char* name, lathe::part_verb verb );

	bool fetching_begin ( player_state& state, int32_t part );

	void fetching_step ( player_state& state, stock::writer& said );

	const manifest_pack* fetching_next ( const player_state& state, int32_t part );

	int64_t fetching_size ( const player_state& state, int32_t part, bool got );

	stock::text fetching_folder ( player_state& state );

	void fetching_close ( player_state& state );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/tones/tone/tone.h"
#include "sound/blocks/block/block.h"
#include "play/hearing/hearing.h"

namespace play {

	sound::block_kind* tones_find ( hearing_state& state, const stock::text& path );

	bool tones_load ( hearing_state& state, tone_file& one );

	void tones_check ( hearing_state& state );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/loader/host/host.h"
#include "sound/blocks/block/block.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/sources/stream/stream.h"

#define BLOCKS_SPARE_MOST 16

namespace play {

	struct block_voice {

		sound::block_kind* kind = nullptr;
		sound::stream_source source;

	};

	struct block_rack {

		stock::list < sound::block_kind* > kinds;
		stock::list < block_voice* > voices;
		uint64_t started = 0;

	};

	void blocks_take ( block_rack& rack, const stock::list < code::module_block >& from );

	void blocks_learn ( sound::block_kind& kind, const code::module_block& from );

	bool blocks_same ( const sound::block_kind& kind, const code::module_block& from );

	void blocks_drop ( block_rack& rack );

	sound::block_kind* blocks_find ( const block_rack& rack, const stock::text& name );

	sound::voice_id blocks_play ( block_rack& rack, sound::mixer& mixer, sound::block_kind& kind, const sound::voice_settings& how );

	bool blocks_tune ( block_rack& rack, const stock::text& name, const char* setting, float value, int32_t glide_frames );

	void blocks_reclaim ( block_rack& rack );

	void blocks_stop ( block_rack& rack );

}
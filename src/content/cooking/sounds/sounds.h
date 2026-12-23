#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/settings/cuts/cuts.h"
#include "content/settings/defaults/defaults.h"
#include "sound/sources/clip/clip.h"

#define SOUNDS_FULL_LEVEL 0.89125094f
#define SOUNDS_SAMPLES_MOST 0x20000000

namespace content {

	bool sounds_cook ( const uint8_t* bytes, int64_t size, const stock::list < settled_setting >& settled, const sound_cut& cut, stock::list < uint8_t >& out, stock::text& why );

	bool sounds_keep ( const sound::clip& made, const stock::text& keep, const stock::text& quality, stock::list < uint8_t >& out );

	bool sounds_cut ( sound::clip& changed, const sound_cut& cut );

	bool sounds_join ( sound::clip& changed );

	bool sounds_slow ( sound::clip& changed, int32_t rate );

	void sounds_raise ( sound::clip& changed );

	void sounds_turn ( sound::clip& changed, double decibels );

}
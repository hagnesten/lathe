#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "content/settings/defaults/defaults.h"
#include "sound/sources/clip/clip.h"

#define SOUNDS_FULL_LEVEL 0.89125094f
#define SOUNDS_SAMPLES_MOST 0x20000000

namespace content {

	bool sounds_cook ( const uint8_t* bytes, int64_t size, const stock::list < settled_setting >& settled, stock::list < uint8_t >& out );

	bool sounds_join ( sound::clip& changed );

	bool sounds_slow ( sound::clip& changed, int32_t rate );

	void sounds_raise ( sound::clip& changed );

}
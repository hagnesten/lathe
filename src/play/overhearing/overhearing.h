#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sdk/lathe/lathe.h"
#include "sound/analysis/tap/tap.h"
#include "sound/analysis/loudness/loudness.h"
#include "sound/analysis/onsets/onsets.h"
#include "sound/mixing/mixer/mixer.h"

#define OVERHEARING_CHUNK 1024
#define OVERHEARING_QUICK_SECONDS 0.05f

namespace play {

	struct overheard {

		stock::text bus;
		int32_t id = -1;
		sound::tap from;
		sound::loudness meter;
		sound::onsets ear;
		float peak = 0.0f;
		float square = 0.0f;
		stock::list < float > memory;

	};

	struct overhearing {

		stock::list < overheard* > all;

	};

	overheard* overhearing_open ( overhearing& state, sound::mixer& mixer, const char* bus, int32_t id );

	void overhearing_take ( overheard& one );

	void overhearing_follow ( overhearing& state );

	void overhearing_facts ( overheard& one, lathe::bus_facts& out );

	void overhearing_stop ( overhearing& state );

}
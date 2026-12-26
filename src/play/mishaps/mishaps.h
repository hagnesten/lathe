#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "play/telling/telling.h"
#include "world/world/world.h"

#define MISHAPS_FOLDER "crashes"
#define MISHAPS_NEW "last.crash"
#define MISHAPS_START "crash "
#define MISHAPS_END ".txt"
#define MISHAPS_KEPT 20
#define MISHAPS_MOST 65536

namespace play {

	struct mishap_state {

		bool on = false;
		int64_t heard = 0;
		stock::text found;
		stock::text report;

	};

	bool mishaps_begin ( mishap_state& state, const stock::text& settings, const stock::text& name, const stock::text& version );

	void mishaps_find ( mishap_state& state, const stock::text& folder );

	void mishaps_prune ( const stock::text& folder );

	void mishaps_give ( const mishap_state& state, world::world& into );

	void mishaps_hear ( mishap_state& state, const telling_state& told, int64_t tick );

	void mishaps_end ( mishap_state& state );

}
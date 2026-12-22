#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/desk/desk.h"
#include "sound/mixing/rig/rig.h"

namespace play {

	struct driving_value {

		stock::text name;
		float value = 0.0f;

	};

	struct driving_last {

		float value = 0.0f;
		bool sent = false;

	};

	struct driving_state {

		stock::list < driving_value > values;
		stock::list < driving_last > last;
		double seconds = 0.0;

	};

	void driving_set ( driving_state& state, const char* name, float value );

	float driving_get ( const driving_state& state, const stock::text& name );

	void driving_again ( driving_state& state );

	void driving_send ( driving_state& state, sound::desk_rig& rig, const sound::desk& from, int32_t drive, float at, int32_t least_frames );

}
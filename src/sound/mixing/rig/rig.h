#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/mixing/desk/desk.h"

#define RIG_NONE -1

namespace sound {

	struct rig_bus {

		stock::text name;
		int32_t id = RIG_NONE;
		int32_t parent = RIG_NONE;
		float decibels = 0.0f;
		bool mute = false;
		bool solo = false;
		int32_t sends [ DESK_SENDS_MOST ] = { RIG_NONE, RIG_NONE, RIG_NONE, RIG_NONE };
		float levels [ DESK_SENDS_MOST ] = { };

	};

	struct desk_rig {

		mixer* target = nullptr;
		stock::list < rig_bus > buses;
		desk applied;

	};

	void rig_forget ( desk_rig& rig );

	bool rig_apply ( desk_rig& rig, mixer& into, const desk& wanted, int32_t fade_frames, stock::text& why );

	void rig_values ( desk_rig& rig, rig_bus& now, const rig_bus& wanted, const desk_bus* before, int32_t fade_frames );

	int32_t rig_find ( const desk_rig& rig, const char* name );

	int32_t rig_bus_id ( const desk_rig& rig, const char* name );

	bool rig_gain ( desk_rig& rig, const char* name, float decibels, int32_t fade_frames );

	bool rig_mute ( desk_rig& rig, const char* name, bool mute );

	bool rig_solo ( desk_rig& rig, const char* name, bool solo );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/mixing/desk/desk.h"

#define RIG_NONE -1
#define RIG_NEVER 0x7FFFFFFFFFFFFFFFll

namespace sound {

	struct rig_effect {

		stock::text name;
		effect_kind kind = effect_kind::NONE;
		bool off = false;
		int32_t key = RIG_NONE;
		stock::text file;
		block_kind* code = nullptr;
		int32_t version = 0;
		float values [ CATALOG_VALUES_MOST ] = { };
		effect_unit* unit = nullptr;

	};

	struct rig_retired {

		effect_unit* unit = nullptr;
		int64_t after = RIG_NEVER;

	};

	struct rig_bus {

		stock::text name;
		int32_t id = RIG_NONE;
		int32_t parent = RIG_NONE;
		float decibels = 0.0f;
		bool mute = false;
		bool solo = false;
		int32_t heard = 0;
		int32_t sends [ DESK_SENDS_MOST ] = { RIG_NONE, RIG_NONE, RIG_NONE, RIG_NONE };
		float levels [ DESK_SENDS_MOST ] = { };
		stock::list < rig_effect > effects;

	};

	struct desk_rig {

		mixer* target = nullptr;
		stock::list < rig_bus > buses;
		stock::list < rig_retired > retired;
		desk applied;
		const clip* ( *find_clip ) ( void* owner, const stock::text& file ) = nullptr;
		block_kind* ( *find_block ) ( void* owner, const stock::text& name ) = nullptr;
		void* owner = nullptr;

		desk_rig ( ) = default;

		desk_rig ( const desk_rig& ) = delete;

		desk_rig& operator = ( const desk_rig& ) = delete;

		~desk_rig ( );

	};

	void rig_forget ( desk_rig& rig );

	void rig_retire ( desk_rig& rig, effect_unit* unit, bool released );

	int32_t rig_reclaim ( desk_rig& rig );

	bool rig_apply ( desk_rig& rig, mixer& into, const desk& wanted, int32_t fade_frames, stock::text& why );

	void rig_values ( desk_rig& rig, rig_bus& now, const rig_bus& wanted, const desk_bus* before, int32_t fade_frames );

	void rig_unlink ( desk_rig& rig, rig_bus& now, const rig_bus& wanted, bool all );

	bool rig_effects ( desk_rig& rig, rig_bus& now, const rig_bus& wanted, const desk_bus* before, int32_t fade_frames );

	effect_unit* rig_unit ( const desk_rig& rig, const rig_effect& wanted, int32_t fade_frames );

	void rig_settle_values ( const desk_effect& from, const block_kind* code, float* values );

	int32_t rig_find_effect ( const rig_bus& in, const char* name );

	int32_t rig_find ( const desk_rig& rig, const char* name );

	int32_t rig_bus_id ( const desk_rig& rig, const char* name );

	bool rig_gain ( desk_rig& rig, const char* name, float decibels, int32_t fade_frames );

	bool rig_mute ( desk_rig& rig, const char* name, bool mute );

	bool rig_solo ( desk_rig& rig, const char* name, bool solo );

	bool rig_effect_set ( desk_rig& rig, const char* bus, const char* effect, const char* setting, float value, int32_t fade_frames );

	bool rig_effect_enable ( desk_rig& rig, const char* bus, const char* effect, bool enabled, int32_t fade_frames );

}
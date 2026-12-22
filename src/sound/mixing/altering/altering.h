#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/desk/desk.h"

namespace sound {

	void altering_bus_name ( desk& in, int32_t bus, const stock::text& name );

	bool altering_bus_parent ( desk& in, int32_t bus, const stock::text& parent, stock::text& why );

	void altering_bus_remove ( desk& in, int32_t bus );

	void altering_effect_name ( desk& in, int32_t bus, int32_t effect, const stock::text& name );

	void altering_effect_remove ( desk& in, int32_t bus, int32_t effect );

	desk_mood_gain& altering_mood_gain ( desk_mood& in, const stock::text& bus );

	desk_mood_effect& altering_mood_effect ( desk_mood& in, const stock::text& bus, const stock::text& effect );

}
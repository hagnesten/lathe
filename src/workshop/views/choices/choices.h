#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/machines/machines.h"
#include "workshop/shell/shell.h"

#define CHOICES_KEYS 200

namespace workshop {

	void views_choices ( shell& made, const animation::machine& shown, const animation::machine_state& state, int32_t playing, bool held, stock::text& wanted );

	void views_choices_picked ( shell& made, const animation::machine& shown, const animation::machine_state& state, stock::text& wanted );

	bool views_choices_row ( shell& made, const animation::machine& shown, const animation::machine_state& state, int32_t index, bool playing );

}
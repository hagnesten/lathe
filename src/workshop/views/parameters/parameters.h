#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/animators/animators.h"
#include "workshop/shell/shell.h"

namespace workshop {

	void views_parameters ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	void views_parameters_row ( shell& made, const animation::machine_parameter& shown, float value, bool own, int32_t index, stock::text& pending );

}
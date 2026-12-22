#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"
#include "workshop/views/inspector/inspector.h"
#include "animation/skeletal/stances/stances.h"

namespace workshop {

	void views_stances_line ( shell& made, const char* key, const char* title );

	void views_stances_edit ( shell& made, const animation::shelf_stances& shown, stock::text& pending );

	void views_stances ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending );

}
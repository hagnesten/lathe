#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/parameters/parameters.h"

#define CONTROLS_NOTE_LEAST 120.0f

namespace workshop {

	void views_controls_note ( shell& made, const stock::text& problem, bool failed );

	void views_controls_row ( shell& made, const world::world& in, world::entity one, const char* type, value_row& row, inspector_keying& keying, stock::text& pending );

	void views_controls ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending );

}
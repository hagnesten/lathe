#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"
#include "workshop/views/inspector/inspector.h"

#define CONTROLS_NOTE_LEAST 120.0f

namespace workshop {

	void views_controls ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending );

}
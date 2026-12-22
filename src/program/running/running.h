#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "gpu/device/device.h"
#include "ship/player/player.h"

namespace program {

	stock::text running_beside ( );

	int32_t running_run ( const stock::text& game, const stock::list < stock::text >& arguments );

	bool running_online ( ship::player_state& state, const stock::list < stock::text >& arguments, stock::text& why );

	bool running_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool running_shot ( ship::player_state& state, const char* path, bool reference, stock::writer& out );

	int32_t running_window ( ship::player_state& state, int32_t frames );

}
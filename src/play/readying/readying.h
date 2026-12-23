#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "graphics/readying/readying.h"
#include "play/session/session.h"
#include "world/world/world.h"

#define READYING_SCENE ".scene"
#define READYING_FILTER " filter_3d.file \""
#define READYING_COAT " material_2d.file \""

namespace play {

	void readying_files ( const stock::text& root, stock::list < stock::text >& out );

	bool readying_holds ( world::world& in, int32_t type );

	void readying_coat ( const stock::text& path, graphics::ready_wish& out );

	void readying_world ( world::world& in, graphics::ready_wish& out );

	void readying_scene ( const stock::text& path, graphics::ready_wish& out );

	void readying_draw ( play_state& state, graphics::canvas& paint );

}
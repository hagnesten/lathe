#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define NEW_SCENE_WIDTH 520.0f
#define NEW_SCENE_TOP 0.22f
#define NEW_SCENE_NAME "New scene"

namespace workshop {

	void views_new_scene ( shell& made );

	stock::text views_new_scene_name ( const shell& made );

}
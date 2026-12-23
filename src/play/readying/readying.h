#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/packs/ranging/ranging.h"
#include "graphics/canvas/canvas.h"
#include "graphics/readying/readying.h"
#include "os/files/files/files.h"
#include "play/session/session.h"
#include "world/world/world.h"

#define READYING_SCENE ".scene"
#define READYING_FILTER " filter_3d.file \""
#define READYING_COAT " material_2d.file \""
#define READYING_SHINE " light_2d.code \""
#define READYING_WORDS_MOST 67108864

namespace play {

	void readying_files ( const stock::text& root, stock::list < stock::text >& out );

	bool readying_holds ( world::world& in, int32_t type );

	void readying_want ( const stock::text& path, stock::list < stock::text >& out );

	void readying_quoted ( const stock::text& words, const char* mark, stock::list < stock::text >& out );

	void readying_world ( world::world& in, graphics::ready_wish& out );

	void readying_scene ( const stock::text& path, graphics::ready_wish& out );

	os::file_error readying_part ( content::mounted_range* packed, const os::file& loose, int64_t offset, void* into, int64_t size, int64_t& got );

	bool readying_thin ( const stock::text& path );

	void readying_draw ( play_state& state, graphics::canvas& paint );

}
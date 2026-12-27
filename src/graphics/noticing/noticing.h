#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "stock/codecs/hashing/hashing.h"

namespace graphics {

	struct canvas_mark {

		uint64_t flat = 0;
		uint64_t scenes = 0;

	};

	canvas_mark noticing_canvas ( const canvas& paint );

	uint64_t noticing_sprites ( const sprite_drawer& from, uint64_t mark );

	uint64_t noticing_items ( const stock::list < mesh_item >& items, uint64_t mark );

	uint64_t noticing_scene ( const scene_view& view, uint64_t mark );

	template < typename type >
	uint64_t noticing_list ( const stock::list < type >& from, uint64_t mark ) {

		return stock::hash_bytes ( from.data ( ), static_cast < int64_t > ( from.count ( ) ) * static_cast < int64_t > ( sizeof ( type ) ), mark + 1 );

	}

}
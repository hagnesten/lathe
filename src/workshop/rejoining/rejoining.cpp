#include "workshop/rejoining/rejoining.h"
#include "stock/formats/lines/lines.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"

bool workshop::rejoining_plain ( void* given, const stock::text& from, stock::text& out ) {

	const rejoining_shapes& like = *static_cast < const rejoining_shapes* > ( given );
	world::world into;
	world::scene_set set;
	stock::lines_writer plain;
	stock::text why;

	world::world_start ( into );
	into.types = like.types;
	world::scenes_start ( set, 1 );

	uint32_t scene = world::scenes_load ( into, set, "import", from.get ( ), from.size ( ), why );

	if ( scene == SCENE_NONE )
		return false;

	world::scenes_save ( into, scene, plain );
	out = stock::text ( plain.out.get ( ), plain.out.size ( ) );

	return true;

}
#include "world/scenes/scenes.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "stock/memory/bytes/bytes.h"

void world::scenes_start ( scene_set& set, uint64_t seed ) {

	set = scene_set ( );
	set.ids = stock::random_seeded ( seed, SCENES_STREAM );

}

uint32_t world::scenes_open ( scene_set& set, const char* name ) {

	scene_slot made;

	made.name = stock::text ( name ? name : "" );
	made.number = set.next++;
	made.loaded = true;
	set.slots.push ( stock::move ( made ) );

	return set.slots.back ( ).number;

}

uint32_t world::scenes_load ( world& into, scene_set& set, const char* name, const char* letters, int32_t size, stock::text& why, bool apart ) {

	uint32_t number = scenes_open ( set, name );

	if ( scene_read_with ( into, letters, size, number, false, false, why, apart ) )
		return number;

	scenes_unload ( into, set, number );

	return SCENE_NONE;

}

int32_t world::scenes_unload ( world& from, scene_set& set, uint32_t scene ) {

	stock::list < entity > leaving;

	for ( int32_t index = 0; index < from.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( from.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && scene_of ( from, one ) == scene )
			leaving.push ( one );

	}

	for ( entity one : leaving )
		world_destroy ( from, one );

	for ( scene_slot& slot : set.slots )
		if ( slot.number == scene )
			slot.loaded = false;

	return leaving.count ( );

}

void world::scenes_save ( const world& in, uint32_t scene, stock::lines_writer& out ) {

	scene_write_scene ( in, scene, out );

}

uint64_t world::scenes_new_id ( world& in, scene_set& set ) {

	while ( true ) {

		uint64_t id = static_cast < uint64_t > ( stock::random_next ( set.ids ) ) << 32 | stock::random_next ( set.ids );

		if ( id != 0 && !scenes_find ( in, id ).valid ( ) )
			return id;

	}

}

world::entity world::scenes_create ( world& into, scene_set& set, uint32_t scene ) {

	entity made = world_create ( into );

	scenes_adopt ( into, set, made, scene );

	return made;

}

void world::scenes_fill ( world& into, scene_set& set, uint32_t scene, int32_t count, stock::list < entity >& out ) {

	stock::table < uint64_t, entity > ids;

	if ( count <= 0 )
		return;

	scene_index ( into, ids );

	for ( int32_t i = 0; i < count; i++ ) {

		entity made = world_create ( into );
		uint64_t id = 0;

		while ( id == 0 || ids.has ( id ) )
			id = static_cast < uint64_t > ( stock::random_next ( set.ids ) ) << 32 | stock::random_next ( set.ids );

		ids.set ( id, made );
		cells_put ( into, made, into.types.scene_entry, own_scene_entry { id, scene } );
		out.push ( made );

	}

}

bool world::scenes_adopt ( world& in, scene_set& set, entity one, uint32_t scene ) {

	if ( !entities_alive ( in.entities, one ) )
		return false;

	uint64_t id = world_has ( in, one, in.types.scene_entry ) ? scene_key ( in, one ) : scenes_new_id ( in, set );

	return cells_put ( in, one, in.types.scene_entry, own_scene_entry { id, scene } );

}

world::entity world::scenes_find ( const world& in, uint64_t id ) {

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world_has ( in, one, in.types.scene_entry ) && scene_key ( in, one ) == id )
			return one;

	}

	return entity ( );

}

int32_t world::scenes_count ( const world& in, uint32_t scene ) {

	int32_t count = 0;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && scene_of ( in, one ) == scene )
			count++;

	}

	return count;

}

const world::scene_slot* world::scenes_slot ( const scene_set& set, uint32_t scene ) {

	for ( const scene_slot& slot : set.slots )
		if ( slot.number == scene )
			return &slot;

	return nullptr;

}

uint32_t world::scenes_named ( const scene_set& set, const char* name ) {

	for ( const scene_slot& slot : set.slots )
		if ( slot.loaded && slot.name == name )
			return slot.number;

	return SCENE_NONE;

}
#include "play/sharing/sharing.h"
#include "play/attaching/attaching.h"
#include "physics/dynamics/pieces/pieces.h"
#include "play/outlining/outlining.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/roping/roping.h"
#include "play/forming/forming.h"
#include "play/surfacing/surfacing.h"
#include "play/tilework/tilework.h"
#include "play/tiling/tiling.h"
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/handover/handover.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

play::shared_reading::shared_reading ( world::world& in, bool flat, bool projected ) : of ( sharing_of ( in, flat, projected ) ) {

	of.guard.take_shared ( );

	if ( !sharing_stale ( in, of ) )
		return;

	of.guard.give_shared ( );
	of.guard.take ( );
	alone = true;
	sharing_refresh ( in, of );

}

play::shared_reading::~shared_reading ( ) {

	if ( alone )
		of.guard.give ( );
	else
		of.guard.give_shared ( );

}

void* play::sharing_make ( ) {

	shared_spaces* made = stock::create < shared_spaces > ( stock::memory_tag::WORLD );

	made->flat.flat = true;
	made->drawn_flat.flat = true;
	made->projected.flat = true;
	made->projected.projected = true;

	return made;

}

void play::sharing_release ( void* state ) {

	stock::destroy ( static_cast < shared_spaces* > ( state ) );

}

play::shared_space& play::sharing_of ( world::world& in, bool flat, bool projected ) {

	shared_spaces* all = static_cast < shared_spaces* > ( world::world_companion_of ( in, sharing_make, sharing_release ) );

	if ( projected && flat && flatten_find ( in ).valid ( ) )
		return all->projected;

	if ( in.smooth )
		return flat ? all->drawn_flat : all->drawn_solid;

	return flat ? all->flat : all->solid;

}

void play::sharing_types ( const world::type_registry& types, bool flat, int32_t* out ) {

	const int32_t all [ SHARING_TYPES ] = {

		types.position, types.rotation, types.scale, types.position_2d, types.rotation_2d, types.scale_2d, types.parent, types.handover_2d,
		flat ? types.rigid_body_2d : types.rigid_body_3d,
		flat ? types.collider_2d : types.collider_3d,
		flat ? types.tile_map_2d : types.plane_3d,
		flat ? types.flatten_3d : TYPES_NONE,
		flat ? TYPES_NONE : types.model_3d,
		flat ? types.conveyor_2d : types.conveyor_3d,
		flat ? types.one_way_2d : types.one_way_3d,
		flat ? types.outline_2d : types.heights_3d,
		flat ? TYPES_NONE : types.broken_3d,
		flat ? TYPES_NONE : types.voxels_3d,
		types.enclosure

	};

	stock::bytes_copy ( out, all, sizeof ( all ) );

}

void play::sharing_reads ( const world::type_registry& types, stock::list < int32_t >& reads ) {

	int32_t all [ SHARING_TYPES * 2 + 4 ] = { types.tick, types.physics_settings, types.children, types.scene_physics };

	sharing_types ( types, false, all + 4 );
	sharing_types ( types, true, all + 4 + SHARING_TYPES );

	for ( int32_t type : all )
		if ( type >= 0 && !reads.has ( type ) )
			reads.push ( type );

}

bool play::sharing_stale ( const world::world& in, const shared_space& of ) {

	if ( !of.built || of.smooth != in.smooth || ( in.smooth && ( of.blend != in.smooth->blend || of.tick != in.tick ) ) )
		return true;

	if ( ( !of.flat || of.projected ) && of.shaped != forming_version ( ) )
		return true;

	if ( of.flat && of.ruled != tilework_version ( ) )
		return true;

	for ( int32_t type : of.watched )
		if ( world::stamps_open ( in.stamps, type, of.seen ) )
			return true;

	if ( of.projected )
		return false;

	int32_t types [ SHARING_TYPES ] = { };

	sharing_types ( in.types, of.flat, types );

	for ( int32_t type : types )
		if ( world::stamps_open ( in.stamps, type, of.seen ) )
			return true;

	return false;

}

void play::sharing_refresh ( world::world& in, shared_space& of ) {

	if ( !sharing_stale ( in, of ) )
		return;

	uint64_t seen = in.stamps.settled.load ( );
	uint32_t shaped = forming_version ( );
	uint32_t ruled = tilework_version ( );
	bool whole = in.smooth || ( of.flat && flatten_find ( in ).valid ( ) );

	if ( of.projected ) {

		sharing_project ( in, of );

	} else if ( whole || of.whole || !of.built || ( of.flat && of.ruled != ruled ) || !sharing_scan ( in, of ) || !sharing_follow ( in, of ) ) {

		of.whole = whole;
		sharing_rebuild ( in, of );

	}

	if ( !of.projected ) {

		roping_follow ( in, of );
		enclosing_ready ( in, of );

	}

	of.built = true;
	of.seen = seen;
	of.shaped = shaped;
	of.ruled = ruled;
	of.tick = in.tick;
	of.smooth = in.smooth;
	of.blend = in.smooth ? in.smooth->blend : 1.0f;

}

void play::sharing_project ( world::world& in, shared_space& of ) {

	of.builds++;
	of.watched.clear ( );
	sharing_reads ( in.types, of.watched );

	if ( in.types.mesh_3d >= 0 )
		of.watched.push ( in.types.mesh_3d );

	flatten_space ( in, of.space, of.owners );

}

void play::sharing_rebuild ( world::world& in, shared_space& of ) {

	physics::space_settings settings;
	stock::list < world::entity > found;

	of.builds++;
	bodies_settings ( in, of.flat, settings );
	physics::space_start ( of.space, settings );
	of.owners.clear ( );
	of.contacts.clear ( );
	of.grounds.clear ( );
	of.frames.clear ( );
	of.ropes.clear ( );
	of.roped.clear ( );
	of.forms.clear ( );
	of.free_hulls.clear ( );
	of.free_meshes.clear ( );
	of.where.clear ( );
	of.holders.clear ( );
	of.tables.clear ( );
	of.maps.clear ( );
	bodies_gather ( in, of.flat ? in.types.rigid_body_2d : in.types.rigid_body_3d, of.flat ? in.types.collider_2d : in.types.collider_3d, found );

	if ( of.flat )
		flatten_leave_out ( in, found );

	handover_leave_out ( in, found, of.flat );
	attaching_leave_out ( in, found, of.flat );

	for ( world::entity one : found )
		sharing_put ( in, of, one, SPACE_NONE );

	if ( of.flat )
		bodies_tiles ( in, of );

	of.forms.resize ( of.owners.count ( ) );

	if ( !of.whole )
		sharing_scan ( in, of );

	for ( world::entity one : of.changed ) {

		uint64_t hash = of.flat ? sharing_tiles ( in, one ) : 0;

		if ( hash != 0 )
			of.maps.push ( shared_map { one, hash } );

	}

	of.changed.clear ( );

}

bool play::sharing_scan ( world::world& in, shared_space& of ) {

	int32_t types [ SHARING_TYPES ] = { };
	bool kept = true;

	sharing_types ( in.types, of.flat, types );

	if ( of.edition != in.edition && !sharing_same_tables ( in, of ) )
		return false;

	of.edition = in.edition;

	while ( of.tables.count ( ) < in.tables.count ( ) ) {

		const world::table& rows = in.tables [ of.tables.count ( ) ];
		shared_table& known = of.tables.emplace ( );

		auto has = [ & ] ( int32_t type ) {

			return type >= 0 && world::table_column_of ( rows, type ) != TABLE_NO_COLUMN;

		};

		known.signature = world::table_signature ( rows.types.data ( ), rows.types.count ( ) );
		known.above = has ( in.types.children );
		known.watched = known.above || has ( types [ 8 ] ) || has ( types [ 9 ] ) || ( of.flat && has ( types [ 10 ] ) );

		for ( int32_t type : types )
			if ( known.watched && has ( type ) )
				known.columns.push ( world::table_column_of ( rows, type ) );

	}

	for ( int32_t t = 0; t < of.tables.count ( ); t++ ) {

		shared_table& known = of.tables [ t ];
		const world::table& rows = in.tables [ t ];

		if ( !known.watched )
			continue;

		for ( int32_t c = 0; c < stock::max ( rows.chunks.count ( ), known.chunks.count ( ) ); c++ ) {

			if ( c >= known.chunks.count ( ) )
				known.chunks.emplace ( );

			bool open = !of.built || in.stamps.everything >= of.seen || c >= rows.chunks.count ( ) || known.chunks [ c ].rows != rows.chunks [ c ].rows;

			for ( int32_t i = 0; !open && i < known.columns.count ( ); i++ )
				open = rows.chunks [ c ].touched [ known.columns [ i ] ] >= of.seen;

			if ( open )
				kept = sharing_scan_chunk ( in, of, rows, c, known, known.chunks [ c ] ) && kept;

		}

		known.chunks.cut ( rows.chunks.count ( ) );

	}

	if ( of.built && !of.flat )
		sharing_scan_models ( in, of );

	return kept;

}

bool play::sharing_same_tables ( const world::world& in, const shared_space& of ) {

	if ( of.tables.count ( ) > in.tables.count ( ) )
		return false;

	for ( int32_t t = 0; t < of.tables.count ( ); t++ )
		if ( of.tables [ t ].signature != world::table_signature ( in.tables [ t ].types.data ( ), in.tables [ t ].types.count ( ) ) )
			return false;

	return true;

}

void play::sharing_scan_models ( const world::world& in, shared_space& of ) {

	if ( of.shaped == forming_version ( ) && !world::stamps_open ( in.stamps, in.types.collider_3d, of.seen ) && !world::stamps_open ( in.stamps, in.types.model_3d, of.seen ) && !world::stamps_open ( in.stamps, in.types.heights_3d, of.seen ) && !world::stamps_open ( in.stamps, in.types.voxels_3d, of.seen ) )
		return;

	stock::list < attached_part > parts;

	for ( int32_t i = 0; i < of.owners.count ( ); i++ ) {

		if ( ( of.forms [ i ].model == 0 && of.forms [ i ].parts == 0 ) || !world::entities_alive ( in.entities, of.owners [ i ] ) )
			continue;

		attaching_find ( in, of.owners [ i ], of.forms [ i ].scale, false, parts );

		if ( bodies_model_hash ( in, of.owners [ i ] ) != of.forms [ i ].model || attaching_hash ( in, parts, false ) != of.forms [ i ].parts )
			of.changed.push ( of.owners [ i ] );

	}

}

bool play::sharing_scan_chunk ( const world::world& in, shared_space& of, const world::table& rows, int32_t chunk, shared_table& known, shared_chunk& kept ) {

	const world::table_chunk* place = chunk < rows.chunks.count ( ) ? &rows.chunks [ chunk ] : nullptr;
	int32_t held = place ? place->rows : 0;
	int32_t shared = stock::min ( held, kept.rows );
	bool tiles = of.flat && in.types.tile_map_2d >= 0 && world::table_column_of ( rows, in.types.tile_map_2d ) != TABLE_NO_COLUMN;
	int32_t width = static_cast < int32_t > ( sizeof ( world::entity ) );
	bool followed = true;

	for ( int32_t column : known.columns )
		width += rows.columns [ column ].size;

	kept.bytes.resize ( width * rows.capacity );

	world::entity* before = reinterpret_cast < world::entity* > ( kept.bytes.data ( ) );
	const world::entity* now = place ? world::table_entities ( rows, chunk ) : nullptr;

	for ( int32_t r = 0; r < stock::max ( held, kept.rows ); r++ ) {

		if ( r < shared && before [ r ] == now [ r ] && !tiles )
			continue;

		if ( r < kept.rows ) {

			of.changed.push ( before [ r ] );
			followed = followed && ( !known.above || world::entities_alive ( in.entities, before [ r ] ) );

		}

		if ( r < held )
			of.changed.push ( now [ r ] );

	}

	int32_t at = static_cast < int32_t > ( sizeof ( world::entity ) ) * rows.capacity;

	for ( int32_t column : known.columns ) {

		int32_t size = rows.columns [ column ].size;
		uint8_t* old = kept.bytes.data ( ) + at;
		const uint8_t* fresh = place ? place->memory + rows.columns [ column ].offset : nullptr;

		if ( shared > 0 && !stock::bytes_equal ( old, fresh, static_cast < int64_t > ( size ) * shared ) )
			for ( int32_t r = 0; r < shared; r++ )
				if ( !stock::bytes_equal ( old + static_cast < int64_t > ( size ) * r, fresh + static_cast < int64_t > ( size ) * r, size ) )
					of.changed.push ( now [ r ] );

		if ( held > 0 )
			stock::bytes_copy ( old, fresh, static_cast < int64_t > ( size ) * held );

		at += size * rows.capacity;

	}

	if ( held > 0 )
		stock::bytes_copy ( before, now, static_cast < int64_t > ( sizeof ( world::entity ) ) * held );

	kept.rows = held;

	return followed;

}

uint64_t play::sharing_tiles ( const world::world& in, world::entity map ) {

	tiling_map read;

	if ( !tiling_read ( in, map, read ) || !read.solid || !read.cells || world::world_has ( in, map, in.types.resting ) )
		return 0;

	world::placed_transform placed = enclosing_place ( in, map );
	const float size [ 2 ] = { read.cell [ 0 ], read.cell [ 1 ] };
	const uint32_t facts [ 6 ] = { read.width, read.height, read.stored_width, read.stored_height, read.layer, read.grid };
	int64_t count = static_cast < int64_t > ( read.stored_width ) * read.stored_height;
	uint64_t skin = surfacing_hash ( in, map, true );
	uint64_t hash = stock::hash_bytes ( &placed, sizeof ( placed ), 1 );

	hash = stock::hash_bytes ( &skin, 8, hash );
	hash = stock::hash_bytes ( size, sizeof ( size ), hash );
	hash = stock::hash_bytes ( facts, sizeof ( facts ), hash );

	hash = stock::hash_bytes ( read.cells, count * 2, hash );

	if ( read.flips )
		hash = stock::hash_bytes ( read.flips, count, hash );

	if ( const tilework_file* rules = tilework_find ( read.rules ) )
		hash = stock::hash_bytes ( &rules->hash, 8, hash );

	return hash;

}

bool play::sharing_tiles_kept ( const world::world& in, const shared_space& of, world::entity map ) {

	uint64_t hash = 0;

	for ( const shared_map& known : of.maps )
		if ( known.one == map )
			hash = known.hash;

	return sharing_tiles ( in, map ) == hash;

}

bool play::sharing_belongs ( const world::world& in, world::entity one, bool flat ) {

	int32_t body = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;
	int32_t collider = flat ? in.types.collider_2d : in.types.collider_3d;

	if ( world::world_has ( in, one, in.types.resting ) )
		return false;

	if ( !( body >= 0 && world::world_has ( in, one, body ) ) && !( collider >= 0 && world::world_has ( in, one, collider ) ) )
		return false;

	return in.types.handover_2d < 0 || !world::world_has ( in, one, in.types.handover_2d ) || handover_free ( in, one ) != flat;

}

bool play::sharing_follow ( world::world& in, shared_space& of ) {

	int32_t slots = in.entities.slots.count ( );

	for ( world::entity one : of.changed )
		slots = stock::max ( slots, static_cast < int32_t > ( one.index ) + 1 );

	of.asked.fill ( slots, 0 );

	for ( int32_t i = 0; i < of.changed.count ( ); i++ ) {

		world::entity one = of.changed [ i ];

		if ( of.flat && !sharing_tiles_kept ( in, of, one ) )
			return false;

		if ( of.asked [ static_cast < int32_t > ( one.index ) ] )
			continue;

		of.asked [ static_cast < int32_t > ( one.index ) ] = 1;
		sharing_place ( in, of, one.index );

		if ( enclosing_keeps ( in, of, one ) )
			continue;

		const world::entity* below = nullptr;
		int32_t count = world::hierarchy_children ( in, world::entities_at ( in.entities, one.index ), below );

		for ( int32_t c = 0; c < count; c++ )
			if ( world::entities_alive ( in.entities, below [ c ] ) )
				of.changed.push ( below [ c ] );

	}

	of.changed.clear ( );

	return true;

}

void play::sharing_place ( world::world& in, shared_space& of, uint32_t index ) {

	world::entity now = world::entities_at ( in.entities, index );
	int32_t slot = static_cast < int32_t > ( index );
	int32_t at = slot < of.where.count ( ) ? of.where [ slot ] : SPACE_NONE;
	bool belongs = now.valid ( ) && sharing_belongs ( in, now, of.flat );
	world::entity holder = now.valid ( ) ? attaching_holder ( in, now, of.flat ) : world::entity ( );
	world::entity before = slot < of.holders.count ( ) ? of.holders [ slot ] : world::entity ( );

	belongs = belongs && !holder.valid ( );

	if ( before.valid ( ) )
		of.changed.push ( before );

	if ( holder.valid ( ) )
		of.changed.push ( holder );

	if ( holder.valid ( ) || before.valid ( ) )
		sharing_hold ( of, index, holder );

	if ( at != SPACE_NONE && !( belongs && of.owners [ at ] == now ) ) {

		sharing_take_out ( of, at );
		at = SPACE_NONE;

	}

	if ( belongs )
		sharing_put ( in, of, now, at );

}

void play::sharing_hold ( shared_space& of, uint32_t index, world::entity holder ) {

	while ( of.holders.count ( ) <= static_cast < int32_t > ( index ) )
		of.holders.emplace ( );

	of.holders [ static_cast < int32_t > ( index ) ] = holder;

}

void play::sharing_put ( world::world& in, shared_space& of, world::entity one, int32_t at ) {

	int32_t body_type = of.flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;
	int32_t collider_type = of.flat ? in.types.collider_2d : in.types.collider_3d;
	int32_t size = of.flat ? TYPES_COLLIDER_2D_SIZE : TYPES_COLLIDER_3D_SIZE;
	const uint8_t* collider = collider_type >= 0 ? world::world_read ( in, one, collider_type ) : nullptr;
	physics::body_definition made;
	shared_form form;
	world::placed_transform placed = enclosing_place ( in, one );
	stock::list < attached_part > parts;

	of.reads++;
	bodies_define ( in, one, placed, body_type, of.flat, made );
	made.frame = enclosing_index ( in, of, enclosing_of ( in, one ) );
	form.scale = placed.scale;

	if ( collider )
		stock::bytes_copy ( form.collider, collider, size );

	form.model = of.flat ? outlining_hash ( in, one ) : bodies_model_hash ( in, one );

	attaching_find ( in, one, placed.scale, of.flat, parts );
	form.parts = attaching_hash ( in, parts, of.flat );
	form.skin = surfacing_hash ( in, one, of.flat );

	for ( const attached_part& part : parts )
		sharing_hold ( of, part.one.index, one );

	if ( at != SPACE_NONE && of.space.bodies [ at ].has_shape && stock::bytes_equal ( &form, &of.forms [ at ], sizeof ( form ) ) ) {

		made.has_shape = true;
		made.collider = of.space.bodies [ at ].collider;

		if ( of.space.bodies [ at ].extras != SPACE_NONE )
			made.extras = of.space.extras [ of.space.bodies [ at ].extras ];

	} else {

		bodies_fit ( in, one, form.scale, of.flat, of.space, made );
		attaching_shapes ( in, parts, of.flat, of.space, made );
		sharing_reuse_all ( of, made );

		if ( at != SPACE_NONE )
			sharing_free ( of, at );

	}

	made.sleeping = made.sleeping && made.has_shape;

	if ( at == SPACE_NONE )
		at = physics::space_add_body ( of.space, made );
	else
		physics::space_set_body ( of.space, at, made );

	of.owners.resize ( of.space.bodies.count ( ) );
	of.forms.resize ( of.space.bodies.count ( ) );
	of.owners [ at ] = one;
	of.forms [ at ] = form;

	while ( of.where.count ( ) <= static_cast < int32_t > ( one.index ) )
		of.where.push ( SPACE_NONE );

	of.where [ static_cast < int32_t > ( one.index ) ] = at;

}

void play::sharing_reuse_all ( shared_space& of, physics::body_definition& made ) {

	for ( int32_t i = made.extras.count ( ); i >= 0; i-- ) {

		physics::shape& form = i == 0 ? made.collider : made.extras [ i - 1 ];

		sharing_reuse ( of.space.hulls, of.free_hulls, form.hull );
		sharing_reuse ( of.space.meshes, of.free_meshes, form.mesh );

	}

}

void play::sharing_free ( shared_space& of, int32_t at ) {

	for ( int32_t p = 0; p < physics::pieces_count ( of.space, of.space.bodies [ at ] ); p++ ) {

		const physics::shape& form = physics::pieces_at ( of.space, of.space.bodies [ at ], p );

		if ( form.hull != SHAPES_NO_HULL )
			of.free_hulls.push ( form.hull );

		if ( form.mesh != SHAPES_NO_MESH )
			of.free_meshes.push ( form.mesh );

	}

}

void play::sharing_take_out ( shared_space& of, int32_t at ) {

	sharing_free ( of, at );
	of.where [ static_cast < int32_t > ( of.owners [ at ].index ) ] = SPACE_NONE;
	of.owners [ at ] = world::entity ( );
	physics::space_remove_body ( of.space, at );

}

int32_t play::sharing_find ( const shared_space& of, world::entity one ) {

	int32_t at = one.valid ( ) && static_cast < int32_t > ( one.index ) < of.where.count ( ) ? of.where [ static_cast < int32_t > ( one.index ) ] : SPACE_NONE;

	return at != SPACE_NONE && of.owners [ at ] == one ? at : SPACE_NONE;

}

int32_t play::sharing_column_at ( const world::table& rows, const shared_table& known, int32_t column ) {

	int32_t before = static_cast < int32_t > ( sizeof ( world::entity ) );

	for ( int32_t i = 0; known.columns [ i ] != column; i++ )
		before += rows.columns [ known.columns [ i ] ].size;

	return before * rows.capacity;

}
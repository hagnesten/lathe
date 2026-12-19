#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/tiling/tiling.h"
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/handover/handover.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/dynamics/queries/queries.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void play::bodies_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, BODIES_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( BODIES_SYSTEM );
	made.when = world::phase::TICK;
	made.run = bodies_tick;
	made.module = -1;

	if ( types ) {

		const int32_t reads [ 12 ] = { types->tick, types->physics_settings, types->collider_3d, types->collider_2d, types->scale, types->scale_2d, types->parent, types->children, types->tile_map_2d, types->flatten_3d, types->plane_3d, types->handover_2d };
		const int32_t writes [ 9 ] = { types->position, types->rotation, types->position_2d, types->rotation_2d, types->rigid_body_3d, types->rigid_body_2d, types->physics_state, types->collision_3d, types->collision_2d };

		for ( int32_t type : reads )
			if ( type >= 0 )
				made.reads.push ( type );

		for ( int32_t type : writes )
			if ( type >= 0 )
				made.writes.push ( type );

	}

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::bodies_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = BODIES_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) )
		return;

	bodies_step ( in, static_cast < float > ( step ), false );
	bodies_step ( in, static_cast < float > ( step ), true );

}

void play::bodies_settings ( const world::world& in, bool flat, physics::space_settings& out ) {

	const uint8_t* cell = in.types.physics_settings >= 0 ? world::resource_read ( in, in.types.physics_settings ) : nullptr;
	const world::type_record* record = world::types_at ( in.types, in.types.physics_settings );
	stock::list < uint8_t > held;

	if ( cell )
		held.add ( cell, TYPES_PHYSICS_SETTINGS_SIZE );
	else if ( record )
		held = record->defaults;

	out = physics::space_settings ( );

	if ( held.count ( ) < TYPES_PHYSICS_SETTINGS_SIZE )
		return;

	stock::vector3 gravity;
	stock::vector2 flat_gravity;
	int32_t substeps = 4;

	stock::bytes_copy ( &gravity, held.data ( ), 12 );
	stock::bytes_copy ( &flat_gravity, held.data ( ) + 12, 8 );
	stock::bytes_copy ( &substeps, held.data ( ) + 20, 4 );
	stock::bytes_copy ( out.layers, held.data ( ) + 24, TYPES_PHYSICS_LAYERS * 4 );
	out.gravity = flat ? stock::vector3 { flat_gravity.x, flat_gravity.y, 0.0f } : gravity;
	out.substeps = stock::clamp ( substeps, 1, 16 );

}

uint64_t play::bodies_key ( world::entity one ) {

	return ( static_cast < uint64_t > ( one.index ) << 32 ) | static_cast < uint64_t > ( one.generation );

}

void play::bodies_gather ( world::world& in, int32_t body_type, int32_t collider_type, stock::list < world::entity >& out ) {

	const int32_t kinds [ 2 ] = { body_type, collider_type };

	out.clear ( );

	for ( int32_t kind : kinds ) {

		if ( kind < 0 )
			continue;

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		world::query_add ( all, kind, world::query_access::READ );

		while ( world::query_next ( in, all, walk, chunk ) )
			for ( int32_t r = 0; r < chunk.count; r++ )
				out.push ( chunk.ids [ r ] );

	}

	stock::sort_stable ( out, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

	int32_t kept = 0;

	for ( int32_t i = 0; i < out.count ( ); i++ )
		if ( kept == 0 || !( out [ kept - 1 ] == out [ i ] ) )
			out [ kept++ ] = out [ i ];

	out.cut ( kept );

}

bool play::bodies_shape_3d ( const uint8_t* collider, stock::vector3 scale, physics::space& into, physics::shape& out ) {

	uint32_t shape = 0;
	stock::vector3 size;
	stock::vector3 center;
	float radius = 0.5f;
	float height = 1.0f;
	stock::vector3 sizes = stock::abs ( scale );
	float round = stock::max ( sizes.x, sizes.z );

	stock::bytes_copy ( &shape, collider, 4 );
	stock::bytes_copy ( &size, collider + 4, 12 );
	stock::bytes_copy ( &radius, collider + 16, 4 );
	stock::bytes_copy ( &height, collider + 20, 4 );
	stock::bytes_copy ( &center, collider + 24, 12 );
	stock::bytes_copy ( &out.friction, collider + 36, 4 );
	stock::bytes_copy ( &out.restitution, collider + 40, 4 );
	stock::bytes_copy ( &out.layer, collider + 44, 4 );
	out.sensor = collider [ 48 ] != 0;
	out.offset.position = center * scale;

	if ( shape == TYPES_COLLIDER_SPHERE ) {

		out.kind = physics::shape_kind::SPHERE;
		out.radius = stock::max ( radius * stock::max ( round, sizes.y ), BODIES_SMALLEST );

	} else if ( shape == TYPES_COLLIDER_CAPSULE ) {

		out.kind = physics::shape_kind::CAPSULE;
		out.radius = stock::max ( radius * round, BODIES_SMALLEST );
		out.half_height = stock::max ( height * sizes.y * 0.5f - out.radius, 0.0f );

	} else if ( shape == TYPES_COLLIDER_CYLINDER || shape == TYPES_COLLIDER_CONE ) {

		physics::hull made;
		float wide = stock::max ( radius * round, BODIES_SMALLEST );
		float tall = stock::max ( height * sizes.y, BODIES_SMALLEST );
		bool fine = shape == TYPES_COLLIDER_CYLINDER ? physics::hulls_prism ( wide, tall, BODIES_ROUND_SIDES, made ) : physics::hulls_pyramid ( wide, tall, BODIES_ROUND_SIDES, made );

		if ( !fine )
			return false;

		out.kind = physics::shape_kind::HULL;
		out.hull = physics::space_keep_hull ( into, stock::move ( made ) );

	} else {

		out.kind = physics::shape_kind::BOX;
		out.half = { stock::max ( stock::abs ( size.x ) * sizes.x * 0.5f, BODIES_SMALLEST ), stock::max ( stock::abs ( size.y ) * sizes.y * 0.5f, BODIES_SMALLEST ), stock::max ( stock::abs ( size.z ) * sizes.z * 0.5f, BODIES_SMALLEST ) };

	}

	return true;

}

bool play::bodies_shape_2d ( const uint8_t* collider, stock::vector3 scale, physics::shape& out ) {

	uint32_t shape = 0;
	stock::vector2 size;
	stock::vector2 center;
	float radius = 0.5f;
	float height = 1.0f;
	stock::vector3 sizes = stock::abs ( scale );

	stock::bytes_copy ( &shape, collider, 4 );
	stock::bytes_copy ( &size, collider + 4, 8 );
	stock::bytes_copy ( &radius, collider + 12, 4 );
	stock::bytes_copy ( &height, collider + 16, 4 );
	stock::bytes_copy ( &center, collider + 20, 8 );
	stock::bytes_copy ( &out.friction, collider + 28, 4 );
	stock::bytes_copy ( &out.restitution, collider + 32, 4 );
	stock::bytes_copy ( &out.layer, collider + 36, 4 );
	out.sensor = collider [ 40 ] != 0;
	out.offset.position = { center.x * scale.x, center.y * scale.y, 0.0f };

	if ( shape == 1 ) {

		out.kind = physics::shape_kind::SPHERE;
		out.radius = stock::max ( radius * stock::max ( sizes.x, sizes.y ), BODIES_SMALLEST );

	} else if ( shape == 2 ) {

		out.kind = physics::shape_kind::CAPSULE;
		out.radius = stock::max ( radius * sizes.x, BODIES_SMALLEST );
		out.half_height = stock::max ( height * sizes.y * 0.5f - out.radius, 0.0f );

	} else {

		out.kind = physics::shape_kind::BOX;
		out.half = { stock::max ( stock::abs ( size.x ) * sizes.x * 0.5f, BODIES_SMALLEST ), stock::max ( stock::abs ( size.y ) * sizes.y * 0.5f, BODIES_SMALLEST ), BODIES_FLAT_DEPTH };

	}

	return true;

}

void play::bodies_define ( const world::world& in, world::entity one, int32_t body_type, bool flat, physics::body_definition& out ) {

	const uint8_t* rigid = body_type >= 0 ? world::world_read ( in, one, body_type ) : nullptr;
	world::placed_transform placed = drawing_place ( in, one );

	out = physics::body_definition ( );
	out.key = bodies_key ( one );
	out.kind = physics::body_kind::STATIC;
	out.position = stock::rough ( placed.position );
	out.rotation = stock::normalize ( placed.rotation );
	out.locks = flat ? BODIES_PLANE : 0u;

	if ( flat )
		out.position.z = 0.0f;

	if ( !rigid )
		return;

	uint32_t kind = 0;
	int32_t tail = flat ? 32 : 44;

	stock::bytes_copy ( &kind, rigid, 4 );
	stock::bytes_copy ( &out.mass, rigid + 4, 4 );
	stock::bytes_copy ( &out.linear_damping, rigid + 8, 4 );
	stock::bytes_copy ( &out.angular_damping, rigid + 12, 4 );
	stock::bytes_copy ( &out.gravity_scale, rigid + 16, 4 );

	if ( flat ) {

		stock::bytes_copy ( &out.velocity, rigid + 20, 8 );
		stock::bytes_copy ( &out.angular_velocity.z, rigid + 28, 4 );

	} else {

		stock::bytes_copy ( &out.velocity, rigid + 20, 12 );
		stock::bytes_copy ( &out.angular_velocity, rigid + 32, 12 );

	}

	stock::bytes_copy ( &out.sleep_time, rigid + tail, 4 );
	out.can_sleep = rigid [ tail + 4 ] != 0;
	out.kind = kind == TYPES_BODY_KINEMATIC ? physics::body_kind::KINEMATIC : kind == TYPES_BODY_STATIC ? physics::body_kind::STATIC : physics::body_kind::DYNAMIC;
	out.sleeping = rigid [ tail + 5 ] != 0 && stock::length_squared ( out.velocity ) == 0.0f && stock::length_squared ( out.angular_velocity ) == 0.0f;

	if ( rigid [ tail + 6 ] != 0 )
		out.locks |= BODIES_TURN_X | BODIES_TURN_Y | BODIES_TURN_Z;

	stock::vector3 normal;
	bool spin = true;

	if ( flat || !handover_plane ( in, one, normal, spin ) )
		return;

	out.plane = normal;

	if ( !spin )
		out.locks |= BODIES_TURN_X | BODIES_TURN_Y | BODIES_TURN_Z;

}

void play::bodies_step ( world::world& in, float step, bool flat ) {

	int32_t slot = flat ? BODIES_CONTACTS_2D : BODIES_CONTACTS_3D;
	stock::list < world::entity > owners;
	stock::list < uint8_t > resting;
	physics::space space;

	if ( !bodies_build ( in, flat, space, owners, resting ) )
		return;

	bodies_load ( in, slot, space );

	if ( !owners.empty ( ) )
		physics::space_step ( space, step );

	for ( int32_t i = 0; i < owners.count ( ); i++ ) {

		const physics::body& moved = space.bodies [ i ];

		if ( moved.kind == physics::body_kind::STATIC || ( resting [ i ] && moved.sleeping ) )
			continue;

		bodies_write_back ( in, owners [ i ], moved, flat );

	}

	bodies_save ( in, slot, space );
	bodies_post ( in, space, owners, flat );

}

bool play::bodies_build ( world::world& in, bool flat, physics::space& space, stock::list < world::entity >& owners, stock::list < uint8_t >& resting ) {

	int32_t body_type = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;
	int32_t collider_type = flat ? in.types.collider_2d : in.types.collider_3d;
	physics::space_settings settings;

	owners.clear ( );
	resting.clear ( );

	if ( body_type < 0 && collider_type < 0 )
		return false;

	bodies_gather ( in, body_type, collider_type, owners );

	if ( flat )
		flatten_leave_out ( in, owners );

	handover_leave_out ( in, owners, flat );
	bodies_settings ( in, flat, settings );
	physics::space_start ( space, settings );

	for ( world::entity one : owners ) {

		physics::body_definition made;
		const uint8_t* collider = collider_type >= 0 ? world::world_read ( in, one, collider_type ) : nullptr;
		world::placed_transform placed = drawing_place ( in, one );

		bodies_define ( in, one, body_type, flat, made );
		made.has_shape = collider && ( flat ? bodies_shape_2d ( collider, placed.scale, made.collider ) : bodies_shape_3d ( collider, placed.scale, space, made.collider ) );
		made.sleeping = made.sleeping && made.has_shape;

		int32_t index = physics::space_add_body ( space, made );
		physics::body& added = space.bodies [ index ];

		if ( flat && added.kind == physics::body_kind::DYNAMIC && made.has_shape && made.collider.kind == physics::shape_kind::SPHERE ) {

			float disc = 0.5f * added.mass * made.collider.radius * made.collider.radius;

			added.inverse_inertia = stock::diagonal ( { 0.0f, 0.0f, disc > 0.0f ? 1.0f / disc : 0.0f } );

		}

		resting.push ( made.sleeping ? 1 : 0 );

	}

	if ( flat )
		bodies_tiles ( in, space, owners, resting );

	return true;

}

bool play::bodies_ray ( world::world& in, bool flat, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, lathe::hit& out ) {

	stock::list < world::entity > owners;
	stock::list < uint8_t > resting;
	physics::space space;
	stock::vector3 start = { from [ 0 ], from [ 1 ], flat ? 0.0f : from [ 2 ] };
	stock::vector3 toward = { direction [ 0 ], direction [ 1 ], flat ? 0.0f : direction [ 2 ] };
	float length = stock::length ( toward );

	out = lathe::hit ( );

	if ( flat && flatten_find ( in ).valid ( ) )
		return flatten_ray ( in, from, direction, distance, layers, ignore, out );

	if ( !( length > 0.0f ) || !( distance > 0.0f ) || !bodies_build ( in, flat, space, owners, resting ) )
		return false;

	physics::query_filter filter;
	physics::query_hit found;

	filter.layers = layers;

	for ( int32_t i = 0; ignore.valid ( ) && i < owners.count ( ) && filter.skip == SPACE_NONE; i++ )
		if ( owners [ i ] == ignore && i < space.bodies.count ( ) && !( space.bodies [ i ].key & BODIES_TILE_KEY ) )
			filter.skip = i;

	stock::vector3 reach = toward * ( distance / length );

	if ( !physics::queries_ray ( space, start, start + reach, filter, found ) || !found.hit || found.body < 0 || found.body >= owners.count ( ) )
		return false;

	world::entity what = owners [ found.body ];

	stock::bytes_copy ( &out.what, &what, 8 );
	out.point = { found.point.x, found.point.y, flat ? 0.0f : found.point.z };
	out.normal = { found.normal.x, found.normal.y, flat ? 0.0f : found.normal.z };
	out.distance = found.fraction * distance;

	return true;

}

void play::bodies_tiles ( world::world& in, physics::space& space, stock::list < world::entity >& owners, stock::list < uint8_t >& resting ) {

	if ( in.types.tile_map_2d < 0 )
		return;

	stock::list < world::entity > maps;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.tile_map_2d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			maps.push ( chunk.ids [ r ] );

	stock::sort_stable ( maps, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

	stock::list < tiling_rect > rects;

	for ( world::entity one : maps ) {

		tiling_map map;

		if ( !tiling_read ( in, one, map ) || !map.solid )
			continue;

		tiling_solid_rects ( map, rects );

		world::placed_transform placed = drawing_place ( in, one );
		stock::vector3 sizes = stock::abs ( placed.scale );

		for ( int32_t i = 0; i < rects.count ( ); i++ ) {

			const tiling_rect& one_rect = rects [ i ];
			physics::body_definition made;
			double wx = 0.0;
			double wy = 0.0;

			tiling_cell_center ( map, placed, one_rect.x + one_rect.width * 0.5, one_rect.y + one_rect.height * 0.5, wx, wy );
			made.key = BODIES_TILE_KEY | ( static_cast < uint64_t > ( one.index & 0x7FFFFFFFu ) << 32 ) | static_cast < uint64_t > ( static_cast < uint32_t > ( i ) );
			made.kind = physics::body_kind::STATIC;
			made.position = stock::rough ( stock::vector3d { wx, wy, 0.0 } );
			made.rotation = stock::normalize ( placed.rotation );
			made.locks = BODIES_PLANE;
			made.has_shape = true;
			made.collider.kind = physics::shape_kind::BOX;
			made.collider.half = { stock::max ( static_cast < float > ( one_rect.width ) * map.cell [ 0 ] * sizes.x * 0.5f, BODIES_SMALLEST ), stock::max ( static_cast < float > ( one_rect.height ) * map.cell [ 1 ] * sizes.y * 0.5f, BODIES_SMALLEST ), BODIES_FLAT_DEPTH };
			made.collider.layer = map.layer;
			physics::space_add_body ( space, made );
			owners.push ( one );
			resting.push ( 0 );

		}

	}

}

bool play::bodies_tile_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	tiling_map map;
	stock::list < tiling_rect > rects;

	if ( !tiling_read ( in, one, map ) || !map.solid )
		return false;

	tiling_solid_rects ( map, rects );

	world::placed_transform placed = drawing_place ( in, one );
	const double corners [ 4 ] [ 2 ] = { { 0.0, 0.0 }, { 1.0, 0.0 }, { 1.0, 1.0 }, { 0.0, 1.0 } };

	for ( const tiling_rect& rect : rects ) {

		stock::vector3d points [ 4 ];

		for ( int32_t c = 0; c < 4; c++ ) {

			double wx = 0.0;
			double wy = 0.0;

			tiling_cell_center ( map, placed, rect.x + corners [ c ] [ 0 ] * rect.width, rect.y + corners [ c ] [ 1 ] * rect.height, wx, wy );
			points [ c ] = { wx, wy, 0.0 };

		}

		for ( int32_t c = 0; c < 4; c++ ) {

			out.push ( points [ c ] );
			out.push ( points [ ( c + 1 ) % 4 ] );

		}

	}

	return !rects.empty ( );

}

void play::bodies_load ( world::world& in, int32_t slot, physics::space& into ) {

	const uint8_t* cell = in.types.physics_state >= 0 ? world::resource_read ( in, in.types.physics_state ) : nullptr;
	world::store_handle handle;

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell + slot * 8, 8 );

	const uint8_t* bytes = world::store_bytes ( in.data, handle );

	if ( bytes )
		physics::space_load_contacts ( into, bytes, world::store_size ( in.data, handle ) );

}

void play::bodies_save ( world::world& in, int32_t slot, const physics::space& from ) {

	stock::list < uint8_t > bytes;
	world::store_handle handle;

	if ( in.types.physics_state < 0 )
		return;

	physics::space_save_contacts ( from, bytes );

	const uint8_t* before = world::resource_read ( in, in.types.physics_state );

	if ( !before && bytes.empty ( ) )
		return;

	uint8_t* cell = world::resource_add ( in, in.types.physics_state );

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell + slot * 8, 8 );

	if ( bytes.empty ( ) ) {

		if ( handle.valid ( ) )
			world::store_free ( in.data, handle );

		stock::bytes_zero ( cell + slot * 8, 8 );

		return;

	}

	const world::store_slot* held = world::store_slot_of ( in.data, handle );

	if ( !held )
		handle = world::store_make ( in.data, bytes.count ( ) );
	else if ( bytes.count ( ) > held->room )
		world::store_resize ( in.data, handle, bytes.count ( ) * 2 );

	world::store_resize ( in.data, handle, bytes.count ( ) );

	uint8_t* place = world::store_bytes ( in.data, handle );

	if ( place )
		stock::bytes_copy ( place, bytes.data ( ), bytes.count ( ) );

	cell = world::resource_write ( in, in.types.physics_state );

	if ( cell )
		stock::bytes_copy ( cell + slot * 8, &handle, 8 );

}

void play::bodies_write_back ( world::world& in, world::entity one, const physics::body& moved, bool flat ) {

	int32_t body_type = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;
	world::entity above = world::hierarchy_parent ( in, one );
	stock::vector3d position = stock::precise ( moved.place.position );
	stock::quaternion rotation = moved.place.rotation;
	stock::vector3 normal;
	bool spin = true;

	if ( !flat && handover_plane ( in, one, normal, spin ) ) {

		stock::vector3d before = drawing_place ( in, one ).position;
		const uint8_t* held = above.valid ( ) ? nullptr : world::world_read ( in, one, in.types.position );

		if ( held )
			stock::bytes_copy ( &before, held, 24 );

		double shift = ( before.x - position.x ) * normal.x + ( before.y - position.y ) * normal.y + ( before.z - position.z ) * normal.z;

		position.x += normal.x * shift;
		position.y += normal.y * shift;
		position.z += normal.z * shift;

	}

	if ( above.valid ( ) ) {

		world::placed_transform parent = drawing_place ( in, above );
		stock::quaternion back = stock::conjugate ( parent.rotation );
		stock::vector3 offset = stock::rotate ( back, stock::relative ( position, parent.position ) );
		stock::vector3 sizes = { parent.scale.x != 0.0f ? parent.scale.x : 1.0f, parent.scale.y != 0.0f ? parent.scale.y : 1.0f, parent.scale.z != 0.0f ? parent.scale.z : 1.0f };

		position = stock::precise ( stock::vector3 { offset.x / sizes.x, offset.y / sizes.y, offset.z / sizes.z } );
		rotation = stock::normalize ( back * rotation );

	}

	if ( flat ) {

		stock::quaternion held = rotation.w < 0.0f ? stock::quaternion { -rotation.x, -rotation.y, -rotation.z, -rotation.w } : rotation;
		float angle = 2.0f * stock::atan2 ( held.z, held.w );
		const double place [ 2 ] = { position.x, position.y };
		uint8_t* cell = world::world_has ( in, one, in.types.position_2d ) ? world::world_write ( in, one, in.types.position_2d ) : world::world_add ( in, one, in.types.position_2d );

		if ( cell )
			stock::bytes_copy ( cell, place, 16 );

		cell = world::world_has ( in, one, in.types.rotation_2d ) ? world::world_write ( in, one, in.types.rotation_2d ) : world::world_add ( in, one, in.types.rotation_2d );

		if ( cell )
			stock::bytes_copy ( cell, &angle, 4 );

	} else {

		uint8_t* cell = world::world_has ( in, one, in.types.position ) ? world::world_write ( in, one, in.types.position ) : world::world_add ( in, one, in.types.position );

		if ( cell )
			stock::bytes_copy ( cell, &position, 24 );

		cell = world::world_has ( in, one, in.types.rotation ) ? world::world_write ( in, one, in.types.rotation ) : world::world_add ( in, one, in.types.rotation );

		if ( cell )
			stock::bytes_copy ( cell, &rotation, 16 );

	}

	uint8_t* rigid = body_type >= 0 ? world::world_write ( in, one, body_type ) : nullptr;

	if ( !rigid )
		return;

	uint8_t asleep = moved.sleeping ? 1 : 0;

	if ( flat ) {

		stock::bytes_copy ( rigid + 20, &moved.velocity, 8 );
		stock::bytes_copy ( rigid + 28, &moved.angular_velocity.z, 4 );
		stock::bytes_copy ( rigid + 32, &moved.sleep_time, 4 );
		rigid [ 37 ] = asleep;

	} else {

		stock::bytes_copy ( rigid + 20, &moved.velocity, 12 );
		stock::bytes_copy ( rigid + 32, &moved.angular_velocity, 12 );
		stock::bytes_copy ( rigid + 44, &moved.sleep_time, 4 );
		rigid [ 49 ] = asleep;

	}

}

void play::bodies_post ( world::world& in, const physics::space& from, const stock::list < world::entity >& owners, bool flat ) {

	int32_t type = flat ? in.types.collision_2d : in.types.collision_3d;

	if ( type < 0 )
		return;

	for ( const physics::contact_event& seen : from.events ) {

		if ( seen.a < 0 || seen.b < 0 || seen.a >= owners.count ( ) || seen.b >= owners.count ( ) )
			continue;

		uint8_t record [ TYPES_COLLISION_3D_SIZE ] = { };
		uint32_t kind = seen.begin ? 0u : 1u;
		world::entity a = owners [ seen.a ];
		world::entity b = owners [ seen.b ];

		stock::bytes_copy ( record, &a, 8 );
		stock::bytes_copy ( record + 8, &b, 8 );

		if ( flat ) {

			stock::bytes_copy ( record + 16, &seen.point, 8 );
			stock::bytes_copy ( record + 24, &seen.normal, 8 );
			stock::bytes_copy ( record + 32, &seen.speed, 4 );
			stock::bytes_copy ( record + 36, &seen.sliding, 4 );
			stock::bytes_copy ( record + 40, &kind, 4 );
			record [ 44 ] = seen.sensor ? 1 : 0;
			world::events_post ( in, type, record, TYPES_COLLISION_2D_SIZE );

		} else {

			stock::bytes_copy ( record + 16, &seen.point, 12 );
			stock::bytes_copy ( record + 28, &seen.normal, 12 );
			stock::bytes_copy ( record + 40, &seen.speed, 4 );
			stock::bytes_copy ( record + 44, &seen.sliding, 4 );
			stock::bytes_copy ( record + 48, &kind, 4 );
			record [ 52 ] = seen.sensor ? 1 : 0;
			world::events_post ( in, type, record, TYPES_COLLISION_3D_SIZE );

		}

	}

}

void play::bodies_segment ( const physics::pose& at, stock::vector3 from, stock::vector3 to, stock::vector3d origin, stock::list < stock::vector3d >& out ) {

	out.push ( stock::offset ( origin, physics::pose_point ( at, from ) ) );
	out.push ( stock::offset ( origin, physics::pose_point ( at, to ) ) );

}

void play::bodies_ring ( const physics::pose& at, stock::vector3 center, float radius, int32_t axis, stock::vector3d origin, stock::list < stock::vector3d >& out ) {

	auto point = [ & ] ( int32_t s ) {

		float angle = 2.0f * stock::pi_float * static_cast < float > ( s ) / static_cast < float > ( BODIES_RING_STEPS );
		float c = stock::cos ( angle ) * radius;
		float n = stock::sin ( angle ) * radius;
		stock::vector3 offset = axis == 0 ? stock::vector3 { 0.0f, c, n } : axis == 1 ? stock::vector3 { c, 0.0f, n } : stock::vector3 { c, n, 0.0f };

		return center + offset;

	};

	for ( int32_t s = 0; s < BODIES_RING_STEPS; s++ )
		bodies_segment ( at, point ( s ), point ( s + 1 ), origin, out );

}

bool play::bodies_collider_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	bool solid = in.types.collider_3d >= 0 && world::world_has ( in, one, in.types.collider_3d );
	bool flat = !solid && in.types.collider_2d >= 0 && world::world_has ( in, one, in.types.collider_2d );

	out.clear ( );

	if ( !solid && !flat )
		return bodies_tile_lines ( in, one, out );

	world::placed_transform placed = drawing_place ( in, one );
	physics::space scratch;
	physics::shape form;
	physics::pose body;
	stock::vector3d origin = placed.position;

	body.rotation = stock::normalize ( placed.rotation );

	if ( flat ) {

		origin.z = 0.0;
		bodies_shape_2d ( world::world_read ( in, one, in.types.collider_2d ), placed.scale, form );

	} else if ( !bodies_shape_3d ( world::world_read ( in, one, in.types.collider_3d ), placed.scale, scratch, form ) ) {

		return false;

	}

	physics::pose at = physics::pose_multiply ( body, form.offset );
	stock::vector3 middle;

	if ( form.kind == physics::shape_kind::SPHERE ) {

		for ( int32_t axis = flat ? 2 : 0; axis < 3; axis++ )
			bodies_ring ( at, middle, form.radius, axis, origin, out );

	} else if ( form.kind == physics::shape_kind::CAPSULE ) {

		float r = form.radius;
		float h = form.half_height;

		for ( int32_t side = 0; side < 2; side++ ) {

			stock::vector3 cap = { 0.0f, side == 0 ? -h : h, 0.0f };

			if ( !flat )
				bodies_ring ( at, cap, r, 1, origin, out );

			for ( int32_t plane = 0; plane < ( flat ? 1 : 2 ); plane++ ) {

				for ( int32_t s = 0; s < BODIES_RING_STEPS / 2; s++ ) {

					float a = stock::pi_float * static_cast < float > ( s ) / static_cast < float > ( BODIES_RING_STEPS / 2 );
					float b = stock::pi_float * static_cast < float > ( s + 1 ) / static_cast < float > ( BODIES_RING_STEPS / 2 );
					float lift = side == 0 ? -1.0f : 1.0f;
					stock::vector3 from = plane == 0 ? stock::vector3 { stock::cos ( a ) * r, lift * stock::sin ( a ) * r, 0.0f } : stock::vector3 { 0.0f, lift * stock::sin ( a ) * r, stock::cos ( a ) * r };
					stock::vector3 to = plane == 0 ? stock::vector3 { stock::cos ( b ) * r, lift * stock::sin ( b ) * r, 0.0f } : stock::vector3 { 0.0f, lift * stock::sin ( b ) * r, stock::cos ( b ) * r };

					bodies_segment ( at, cap + from, cap + to, origin, out );

				}

			}

		}

		const stock::vector3 sides [ 4 ] = { { r, 0.0f, 0.0f }, { -r, 0.0f, 0.0f }, { 0.0f, 0.0f, r }, { 0.0f, 0.0f, -r } };

		for ( int32_t s = 0; s < ( flat ? 2 : 4 ); s++ )
			bodies_segment ( at, sides [ s ] + stock::vector3 { 0.0f, -h, 0.0f }, sides [ s ] + stock::vector3 { 0.0f, h, 0.0f }, origin, out );

	} else if ( form.kind == physics::shape_kind::BOX ) {

		const int32_t edges [ 12 ] [ 2 ] = { { 0, 1 }, { 1, 3 }, { 3, 2 }, { 2, 0 }, { 4, 5 }, { 5, 7 }, { 7, 6 }, { 6, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
		stock::vector3 corners [ 8 ];

		for ( int32_t c = 0; c < 8; c++ )
			corners [ c ] = { ( c & 1 ) ? form.half.x : -form.half.x, ( c & 2 ) ? form.half.y : -form.half.y, ( c & 4 ) ? form.half.z : -form.half.z };

		for ( int32_t e = 0; e < ( flat ? 4 : 12 ); e++ ) {

			stock::vector3 from = corners [ edges [ e ] [ 0 ] ];
			stock::vector3 to = corners [ edges [ e ] [ 1 ] ];

			if ( flat ) {

				from.z = 0.0f;
				to.z = 0.0f;

			}

			bodies_segment ( at, from, to, origin, out );

		}

	} else {

		const physics::hull* solid_hull = physics::space_hull_of ( scratch, form );

		if ( !solid_hull )
			return false;

		for ( int32_t e = 0; e < solid_hull->edges.count ( ); e++ ) {

			const physics::hull_edge& edge = solid_hull->edges [ e ];

			if ( edge.twin < e )
				continue;

			bodies_segment ( at, solid_hull->points [ edge.origin ], solid_hull->points [ solid_hull->edges [ edge.next ].origin ], origin, out );

		}

	}

	return true;

}
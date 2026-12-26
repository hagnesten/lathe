#include "play/outlining/outlining.h"
#include "play/bodies/bodies.h"
#include "play/breaking/breaking.h"
#include "play/carving/carving.h"
#include "play/attaching/attaching.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/crossing/crossing.h"
#include "play/probing/probing.h"
#include "play/roping/roping.h"
#include "play/sharing/sharing.h"
#include "play/forming/forming.h"
#include "play/heights/heights.h"
#include "play/settling/settling.h"
#include "play/taking/taking.h"
#include "play/jointing/jointing.h"
#include "play/serving/serving.h"
#include "play/striking/striking.h"
#include "play/zoning/zoning.h"
#include "play/mixing/mixing.h"
#include "play/vehicles/vehicles.h"
#include "play/surfacing/surfacing.h"
#include "play/tilerims/tilerims.h"
#include "play/tiling/tiling.h"
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/handover/handover.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/nesting/nesting.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/meshes/meshes.h"
#include "stock/codecs/hashing/hashing.h"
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

		const int32_t reads [ 17 ] = { types->wind_3d, types->hair_3d, types->skeleton_3d, types->model_3d, types->take_3d, types->taken_3d, types->joint_axes_3d, types->joint_pose_3d, types->force_zone_3d, types->force_zone_2d, types->cloth_3d, types->soft_body_3d, types->soft_pin_3d, types->drops_3d, types->liquid_spout_3d, types->breakable_3d, types->voxels_3d };
		const int32_t writes [ 19 ] = { types->servo, types->servo_reach, types->position, types->rotation, types->position_2d, types->rotation_2d, types->rigid_body_3d, types->rigid_body_2d, types->physics_state, types->collision_3d, types->collision_2d, types->joint_3d, types->joint_2d, types->joint_break, types->vehicle, types->vehicle_wheel, types->rope_3d, types->rope_2d, types->liquid_meter_3d };

		sharing_reads ( *types, made.reads );

		for ( int32_t type : reads )
			if ( type >= 0 )
				made.reads.push ( type );

		for ( int32_t type : writes )
			if ( type >= 0 )
				made.writes.push ( type );

	}

	world::schedule_add ( plan, made );
	crossing_add ( plan, types );
	breaking_add ( plan, types );
	carving_add ( plan, types );
	taking_add ( plan, types );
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

	bodies_step ( in, static_cast < float > ( step ), false, context.workers );
	bodies_step ( in, static_cast < float > ( step ), true, context.workers );

}

void play::bodies_settings ( const world::world& in, bool flat, physics::space_settings& out ) {

	const uint8_t* cell = in.types.physics_settings >= 0 ? world::resource_read ( in, in.types.physics_settings ) : nullptr;
	const world::type_record* record = world::types_at ( in.types, in.types.physics_settings );

	if ( !cell && record && record->defaults.count ( ) >= TYPES_PHYSICS_SETTINGS_SIZE )
		cell = record->defaults.data ( );

	out = physics::space_settings ( );

	if ( !cell )
		return;

	lathe::physics_settings given;

	stock::bytes_copy ( &given, cell, sizeof ( given ) );
	stock::bytes_copy ( out.layers, given.layers, sizeof ( out.layers ) );
	out.gravity = flat ? stock::vector3 { given.gravity_2d.x, given.gravity_2d.y, 0.0f } : stock::vector3 { given.gravity.x, given.gravity.y, given.gravity.z };
	out.substeps = stock::clamp ( given.substeps, 1, 16 );

	lathe::scene_physics own;

	if ( !bodies_scene_physics ( in, own ) )
		return;

	out.gravity = flat ? stock::vector3 { own.gravity_2d.x, own.gravity_2d.y, 0.0f } : stock::vector3 { own.gravity.x, own.gravity.y, own.gravity.z };

	if ( own.substeps > 0 )
		out.substeps = stock::min ( own.substeps, 16 );

}

bool play::bodies_scene_physics ( const world::world& in, lathe::scene_physics& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	world::entity first;

	if ( in.types.scene_physics < 0 )
		return false;

	while ( world::query_each ( const_cast < world::world& > ( in ), in.types.scene_physics, walk, chunk ) ) {

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			world::entity one = chunk.ids [ i ];

			if ( world::nesting_under ( in, one ) )
				continue;

			uint32_t scene = world::scene_of ( in, one );
			uint32_t best = first.valid ( ) ? world::scene_of ( in, first ) : 0;

			if ( !first.valid ( ) || scene < best || ( scene == best && world::scene_key ( in, one ) < world::scene_key ( in, first ) ) )
				first = one;

		}

	}

	return first.valid ( ) && world::cells_read ( in, first, in.types.scene_physics, out );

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

bool play::bodies_solids ( const world::world& in, world::entity one, stock::vector3 scale, physics::space& into, stock::list < physics::shape >& out ) {

	if ( world::world_has ( in, one, in.types.broken_3d ) )
		return breaking_shapes ( in, one, scale, into, out );

	if ( world::world_has ( in, one, in.types.voxels_3d ) )
		return carving_shapes ( in, one, into, out );

	const uint8_t* cell = world::world_read ( in, one, in.types.collider_3d );
	lathe::collider_3d collider;
	physics::shape made;
	forming_form form;

	stock::bytes_copy ( &collider, cell, sizeof ( collider ) );

	if ( collider.shape < lathe::COLLIDER_MODEL || collider.shape > lathe::COLLIDER_PIECES ) {

		if ( collider.shape == lathe::COLLIDER_HEIGHTS ? !heights_shape ( in, one, scale, into, made, form.problem ) : !bodies_shape_3d ( cell, scale, into, made ) )
			return false;

		out.push ( made );

		return true;

	}

	if ( !forming_find ( bodies_model_of ( in, one, collider ), scale, bodies_wanted ( in, one, collider ), form ) )
		return false;

	made.offset.position = stock::vector3 { collider.center.x, collider.center.y, collider.center.z } * scale;
	made.friction = collider.friction;
	made.restitution = collider.bounce;
	made.layer = collider.layer;
	made.sensor = collider.sensor;

	for ( const physics::hull& solid : form.solids ) {

		made.kind = physics::shape_kind::HULL;
		made.hull = physics::space_keep_hull ( into, physics::hull ( solid ) );
		out.push ( made );

	}

	if ( form.want.kind == forming_kind::GROUND ) {

		stock::vector3 center = made.offset.position;

		physics::space_keep_mesh ( into, form.ground, made );
		made.offset.position = made.offset.position + center;
		out.push ( made );

	}

	return true;

}

bool play::bodies_shapes ( const world::world& in, world::entity one, stock::vector3 scale, bool flat, physics::space& into, stock::list < physics::shape >& out ) {

	physics::shape form;

	out.clear ( );

	if ( !flat )
		return bodies_solids ( in, one, scale, into, out );

	if ( !bodies_shape_2d ( world::world_read ( in, one, in.types.collider_2d ), scale, form ) )
		return false;

	if ( outlining_used ( in, one ) )
		return outlining_shapes ( in, one, form, scale, into, out );

	out.push ( form );

	return true;

}

void play::bodies_fit ( const world::world& in, world::entity one, stock::vector3 scale, bool flat, physics::space& into, physics::body_definition& out ) {

	int32_t type = flat ? in.types.collider_2d : in.types.collider_3d;
	stock::list < physics::shape > forms;

	out.has_shape = false;

	if ( type < 0 || !world::world_has ( in, one, type ) || !bodies_shapes ( in, one, scale, flat, into, forms ) )
		return;

	for ( physics::shape& form : forms ) {

		surfacing_skin ( in, one, flat, form.skin );
		bodies_give ( form, out );

	}

}

void play::bodies_give ( const physics::shape& form, physics::body_definition& out ) {

	if ( out.has_shape )
		out.extras.push ( form );
	else
		out.collider = form;

	out.has_shape = true;

}

bool play::bodies_extent ( const world::world& in, world::entity one, stock::vector3 scale, bool flat, physics::bounds& out ) {

	physics::space scratch;
	stock::list < physics::shape > forms;

	if ( !bodies_shapes ( in, one, scale, flat, scratch, forms ) )
		return false;

	out = physics::bounds ( );

	for ( const physics::shape& form : forms )
		out = physics::bounds_join ( out, physics::shapes_bounds ( form, physics::space_hull_of ( scratch, form ), physics::pose ( ) ) );

	return true;

}

const char* play::bodies_model_of ( const world::world& in, world::entity one, const lathe::collider_3d& collider ) {

	world::store_handle handle;

	stock::bytes_copy ( &handle, &collider.model, 8 );

	const char* own = world::store_text ( in.data, handle );

	if ( own [ 0 ] || in.types.model_3d < 0 || !world::world_has ( in, one, in.types.model_3d ) )
		return own;

	stock::bytes_copy ( &handle, world::world_read ( in, one, in.types.model_3d ), 8 );

	return world::store_text ( in.data, handle );

}

play::forming_want play::bodies_wanted ( const world::world& in, world::entity one, const lathe::collider_3d& collider ) {

	const uint8_t* rigid = attaching_rigid ( in, one, false );
	uint32_t kind = lathe::BODY_STATIC;
	forming_want want;

	if ( rigid )
		stock::bytes_copy ( &kind, rigid, 4 );

	if ( collider.shape == lathe::COLLIDER_PIECES )
		want = { forming_kind::PIECES, { collider.pieces, collider.slack } };
	else if ( collider.shape == lathe::COLLIDER_WRAP || kind == lathe::BODY_DYNAMIC )
		want.kind = forming_kind::WRAP;

	return want;

}

uint64_t play::bodies_model_hash ( const world::world& in, world::entity one ) {

	if ( world::world_has ( in, one, in.types.broken_3d ) )
		return breaking_hash ( in, one );

	if ( world::world_has ( in, one, in.types.voxels_3d ) )
		return carving_hash ( in, one );

	const uint8_t* cell = in.types.collider_3d >= 0 ? world::world_read ( in, one, in.types.collider_3d ) : nullptr;
	lathe::collider_3d collider;

	if ( cell )
		stock::bytes_copy ( &collider, cell, sizeof ( collider ) );

	if ( cell && collider.shape == lathe::COLLIDER_HEIGHTS )
		return heights_hash ( in, one );

	if ( collider.shape < lathe::COLLIDER_MODEL || collider.shape > lathe::COLLIDER_PIECES )
		return 0;

	forming_want want = bodies_wanted ( in, one, collider );
	uint64_t hash = stock::hash_bytes ( &want.kind, 1, forming_hash ( bodies_model_of ( in, one, collider ) ) );

	if ( want.kind == forming_kind::PIECES ) {

		hash = stock::hash_bytes ( &want.split.most, 4, hash );
		hash = stock::hash_bytes ( &want.split.slack, 4, hash );

	}

	return hash;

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

	if ( shape > TYPES_COLLIDER_CONE )
		return false;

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
	out.half.z = BODIES_FLAT_DEPTH;
	out.flat = true;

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

void play::bodies_define ( const world::world& in, world::entity one, const world::placed_transform& placed, int32_t body_type, bool flat, physics::body_definition& out ) {

	const uint8_t* rigid = body_type >= 0 ? world::world_read ( in, one, body_type ) : nullptr;

	out = physics::body_definition ( );
	out.key = bodies_key ( one );
	out.kind = physics::body_kind::STATIC;
	out.position = physics::frames_split ( flat ? stock::vector3d { placed.position.x, placed.position.y, 0.0 } : placed.position, out.block );
	out.rotation = stock::normalize ( placed.rotation );
	out.locks = flat ? BODIES_PLANE : 0u;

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

void play::bodies_step ( world::world& in, float step, bool flat, jobs::pool* workers ) {

	if ( !flat )
		vehicles_prepare ( in );

	int32_t slot = flat ? BODIES_CONTACTS_2D : BODIES_CONTACTS_3D;
	shared_space& shared = sharing_of ( in, flat );
	os::write_hold hold ( shared.guard );
	physics::space& space = shared.space;

	sharing_refresh ( in, shared );

	physics::space_settings settings;

	bodies_settings ( in, flat, settings );

	if ( !stock::bytes_equal ( settings.layers, space.settings.layers, sizeof ( settings.layers ) ) )
		physics::space_place_all ( space );

	space.settings = settings;
	stock::swap ( space.contacts, shared.contacts );

	int32_t size = 0;
	const uint8_t* saved = bodies_saved ( in, slot, size );

	enclosing_measure ( in, shared, step );
	physics::space_load_contacts ( space, saved, size );
	jointing_enter ( in, shared );
	serving_run ( in, shared, step );
	roping_enter ( in, shared );
	zoning_run ( in, shared, step );
	vehicles_run ( in, shared, step );

	if ( !flat ) {

		striking_push ( in, shared );
		mixing_run ( in, shared, step, workers );
		breaking_watch ( in, shared );

	}

	bool quiet = physics::space_count ( space ) > 0;

	if ( quiet ) {

		physics::space_step ( space, step, workers );
		quiet = space.quiet;

	}

	if ( !quiet )
		settling_write ( in, shared, workers );

	roping_leave ( in, shared );
	jointing_leave ( in, shared );
	physics::space_put_in_order ( space );

	for ( int32_t at = 0; at < space.order.count ( ) && !quiet; at++ ) {

		int32_t i = space.order [ at ];

		if ( shared.settled [ i ] || space.bodies [ i ].motion == BODIES_FIXED )
			continue;

		shared.changed.push ( shared.owners [ i ] );
		bodies_write_back ( in, shared.owners [ i ], space.bodies [ i ], flat );

	}

	saved = quiet ? bodies_saved ( in, slot, size ) : nullptr;

	if ( !saved || !physics::space_holds_contacts ( space, saved, size ) ) {

		physics::space_save_contacts ( space, shared.saved );
		bodies_save ( in, slot, shared.saved );

	}

	bodies_post ( in, space, shared.owners, flat );

	stock::swap ( space.contacts, shared.contacts );
	space.events.clear ( );

}

bool play::bodies_ray ( world::world& in, bool flat, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, lathe::hit& out ) {

	lathe::probe what;

	what.flat = flat;
	what.from = { from [ 0 ], from [ 1 ], from [ 2 ] };
	what.direction = { direction [ 0 ], direction [ 1 ], direction [ 2 ] };
	what.distance = distance;
	what.layers = layers;
	stock::bytes_copy ( &what.ignore, &ignore, 8 );
	out = lathe::hit ( );

	return probing_run ( in, what, &out, nullptr, 1 ) > 0;

}

void play::bodies_tiles ( world::world& in, shared_space& of ) {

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

	stock::list < tiling_solid > solids;

	for ( world::entity one : maps ) {

		stock::list < bodies_tile_hull > hulls;
		tiling_map map;

		if ( !tiling_read ( in, one, map ) || !map.solid )
			continue;

		int32_t frame = enclosing_index ( in, of, enclosing_of ( in, one ) );
		world::placed_transform placed = enclosing_place ( in, one );

		if ( map.joined ) {

			physics::body_definition ground;

			if ( !bodies_tile_ground ( map, placed.scale, of.space, ground.collider ) )
				continue;

			ground.key = BODIES_TILE_KEY | ( static_cast < uint64_t > ( one.index & 0x7FFFFFFFu ) << 32 );
			ground.kind = physics::body_kind::STATIC;
			ground.position = stock::rough ( stock::vector3d { placed.position.x, placed.position.y, 0.0 } );
			ground.rotation = stock::normalize ( placed.rotation );
			ground.locks = BODIES_PLANE;
			ground.frame = frame;
			ground.has_shape = true;
			ground.collider.layer = map.layer;
			surfacing_skin ( in, one, true, ground.collider.skin );
			physics::space_add_body ( of.space, ground );
			of.owners.push ( one );

			continue;

		}

		tiling_solids ( map, solids );

		for ( int32_t i = 0; i < solids.count ( ); i++ ) {

			const tiling_solid& solid = solids [ i ];
			physics::body_definition made;
			double wx = 0.0;
			double wy = 0.0;

			if ( !bodies_tile_shape ( solid, placed.scale, of.space, hulls, made.collider ) )
				continue;

			tiling_place ( placed, solid.x, solid.y, wx, wy );
			made.key = BODIES_TILE_KEY | ( static_cast < uint64_t > ( one.index & 0x7FFFFFFFu ) << 32 ) | static_cast < uint64_t > ( static_cast < uint32_t > ( i ) );
			made.kind = physics::body_kind::STATIC;
			made.position = physics::frames_split ( { wx, wy, 0.0 }, made.block );
			made.rotation = stock::normalize ( placed.rotation );
			made.locks = BODIES_PLANE;
			made.frame = frame;
			made.has_shape = true;
			made.collider.layer = map.layer;
			surfacing_skin ( in, one, true, made.collider.skin );
			physics::space_add_body ( of.space, made );
			of.owners.push ( one );

		}

	}

}

bool play::bodies_tile_shape ( const tiling_solid& solid, stock::vector3 scale, physics::space& into, stock::list < bodies_tile_hull >& hulls, physics::shape& out ) {

	if ( solid.box ) {

		out.kind = physics::shape_kind::BOX;
		out.half = { stock::max ( stock::abs ( solid.corners [ 2 ].x * scale.x ), BODIES_SMALLEST ), stock::max ( stock::abs ( solid.corners [ 2 ].y * scale.y ), BODIES_SMALLEST ), BODIES_FLAT_DEPTH };

		return true;

	}

	out.kind = physics::shape_kind::HULL;

	for ( const bodies_tile_hull& kept : hulls ) {

		if ( kept.like->count != solid.count || !stock::bytes_equal ( kept.like->corners, solid.corners, static_cast < int64_t > ( solid.count ) * sizeof ( stock::vector2 ) ) )
			continue;

		out.hull = kept.hull;

		return true;

	}

	stock::vector3 points [ TILEWORK_CORNERS_MOST * 2 ];
	stock::text why;

	for ( int32_t c = 0; c < solid.count; c++ ) {

		points [ c ] = { solid.corners [ c ].x * scale.x, solid.corners [ c ].y * scale.y, -BODIES_FLAT_DEPTH };
		points [ solid.count + c ] = { points [ c ].x, points [ c ].y, BODIES_FLAT_DEPTH };

	}

	out.hull = physics::space_add_hull ( into, points, solid.count * 2, why );

	if ( out.hull == SHAPES_NO_HULL )
		return false;

	hulls.push ( { &solid, out.hull } );

	return true;

}

bool play::bodies_tile_ground ( const tiling_map& map, stock::vector3 scale, physics::space& into, physics::shape& out ) {

	tilerims_rims rims;
	stock::list < stock::vector3 > corners;
	stock::list < int32_t > faces;
	stock::text why;
	bool mirrored = scale.x * scale.y * map.cell [ 0 ] * map.cell [ 1 ] < 0.0f;

	tilerims_trace ( map, rims );

	for ( int32_t r = 0; r < rims.ends.count ( ); r++ ) {

		stock::list < stock::vector2 > points;
		stock::list < stock::vector3 > loop_corners;
		stock::list < int32_t > loop_faces;
		int32_t before = corners.count ( );

		for ( int32_t i = r > 0 ? rims.ends [ r - 1 ] : 0; i < rims.ends [ r ]; i++ )
			points.push ( { rims.points [ i ].x * scale.x, rims.points [ i ].y * scale.y } );

		if ( !mirrored )
			physics::outlines_reverse ( points );

		physics::outlines_ground ( points, true, BODIES_FLAT_DEPTH, loop_corners, loop_faces );

		for ( stock::vector3 corner : loop_corners )
			corners.push ( corner );

		for ( int32_t face : loop_faces )
			faces.push ( before + face );

	}

	return !faces.empty ( ) && physics::space_shape_mesh ( into, corners.data ( ), corners.count ( ), faces.data ( ), faces.count ( ) / 3, out, why );

}

bool play::bodies_tile_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	tiling_map map;
	stock::list < tiling_solid > solids;

	if ( !tiling_read ( in, one, map ) || !map.solid )
		return false;

	world::placed_transform placed = drawing_place ( in, one );

	if ( map.joined ) {

		tilerims_rims rims;

		tilerims_trace ( map, rims );

		for ( int32_t r = 0; r < rims.ends.count ( ); r++ ) {

			int32_t first = r > 0 ? rims.ends [ r - 1 ] : 0;

			for ( int32_t i = first; i < rims.ends [ r ]; i++ ) {

				stock::vector2 from = rims.points [ i ];
				stock::vector2 to = rims.points [ i + 1 < rims.ends [ r ] ? i + 1 : first ];
				stock::vector3d a;
				stock::vector3d b;

				tiling_place ( placed, from.x, from.y, a.x, a.y );
				tiling_place ( placed, to.x, to.y, b.x, b.y );
				out.push ( a );
				out.push ( b );

			}

		}

		return !rims.ends.empty ( );

	}

	tiling_solids ( map, solids );

	for ( const tiling_solid& solid : solids ) {

		stock::vector3d points [ TILEWORK_CORNERS_MOST ];

		for ( int32_t c = 0; c < solid.count; c++ )
			tiling_place ( placed, solid.x + solid.corners [ c ].x, solid.y + solid.corners [ c ].y, points [ c ].x, points [ c ].y );

		for ( int32_t c = 0; c < solid.count; c++ ) {

			out.push ( points [ c ] );
			out.push ( points [ ( c + 1 ) % solid.count ] );

		}

	}

	return !solids.empty ( );

}

const uint8_t* play::bodies_saved ( const world::world& in, int32_t slot, int32_t& size ) {

	const uint8_t* cell = in.types.physics_state >= 0 ? world::resource_read ( in, in.types.physics_state ) : nullptr;
	world::store_handle handle;

	size = 0;

	if ( !cell )
		return nullptr;

	stock::bytes_copy ( &handle, cell + slot * 8, 8 );

	const uint8_t* bytes = world::store_bytes ( in.data, handle );

	if ( bytes )
		size = world::store_size ( in.data, handle );

	return bytes;

}

void play::bodies_save ( world::world& in, int32_t slot, const stock::list < uint8_t >& bytes ) {

	world::store_handle handle;

	if ( in.types.physics_state < 0 )
		return;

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

void play::bodies_into_parent ( const world::world& in, world::entity above, stock::vector3d& position, stock::quaternion& rotation ) {

	world::placed_transform parent = world::world_has ( in, above, in.types.enclosure ) ? enclosing_seen ( in, above, above ) : enclosing_place ( in, above );
	stock::quaternion back = stock::conjugate ( parent.rotation );
	stock::vector3 offset = stock::rotate ( back, stock::relative ( position, parent.position ) );
	stock::vector3 sizes = { parent.scale.x != 0.0f ? parent.scale.x : 1.0f, parent.scale.y != 0.0f ? parent.scale.y : 1.0f, parent.scale.z != 0.0f ? parent.scale.z : 1.0f };

	position = stock::precise ( stock::vector3 { offset.x / sizes.x, offset.y / sizes.y, offset.z / sizes.z } );
	rotation = stock::normalize ( back * rotation );

}

void play::bodies_put_place ( world::world& in, world::entity one, const stock::vector3d& position, stock::quaternion rotation ) {

	uint8_t* cell = world::world_has ( in, one, in.types.position ) ? world::world_write ( in, one, in.types.position ) : world::world_add ( in, one, in.types.position );

	if ( cell )
		stock::bytes_copy ( cell, &position, 24 );

	cell = world::world_has ( in, one, in.types.rotation ) ? world::world_write ( in, one, in.types.rotation ) : world::world_add ( in, one, in.types.rotation );

	if ( cell )
		stock::bytes_copy ( cell, &rotation, 16 );

}

void play::bodies_write_back ( world::world& in, world::entity one, const physics::body& moved, bool flat ) {

	int32_t body_type = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;
	world::entity above = world::hierarchy_parent ( in, one );
	stock::vector3d position = physics::frames_whole ( moved.place.position, moved.block );
	stock::quaternion rotation = moved.place.rotation;
	stock::vector3 normal;
	bool spin = true;

	if ( !flat && handover_plane ( in, one, normal, spin ) ) {

		stock::vector3d before = enclosing_place ( in, one ).position;
		const uint8_t* held = above.valid ( ) ? nullptr : world::world_read ( in, one, in.types.position );

		if ( held )
			stock::bytes_copy ( &before, held, 24 );

		double shift = ( before.x - position.x ) * normal.x + ( before.y - position.y ) * normal.y + ( before.z - position.z ) * normal.z;

		position.x += normal.x * shift;
		position.y += normal.y * shift;
		position.z += normal.z * shift;

	}

	if ( above.valid ( ) )
		bodies_into_parent ( in, above, position, rotation );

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

		bodies_put_place ( in, one, position, rotation );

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
		world::entity within = enclosing_of ( in, a );
		stock::vector3 point = stock::rough ( enclosing_point ( in, within, physics::frames_whole ( seen.point, seen.block ) ) );
		stock::vector3 normal = enclosing_way ( in, within, seen.normal );

		stock::bytes_copy ( record, &a, 8 );
		stock::bytes_copy ( record + 8, &b, 8 );

		if ( flat ) {

			stock::bytes_copy ( record + 16, &point, 8 );
			stock::bytes_copy ( record + 24, &normal, 8 );
			stock::bytes_copy ( record + 32, &seen.speed, 4 );
			stock::bytes_copy ( record + 36, &seen.sliding, 4 );
			stock::bytes_copy ( record + 40, &kind, 4 );
			record [ 44 ] = seen.sensor ? 1 : 0;
			world::events_post ( in, type, record, TYPES_COLLISION_2D_SIZE );

		} else {

			stock::bytes_copy ( record + 16, &point, 12 );
			stock::bytes_copy ( record + 28, &normal, 12 );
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

void play::bodies_capsule ( const physics::pose& at, float r, float h, bool flat, stock::vector3d origin, stock::list < stock::vector3d >& out ) {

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

	bool flat = in.types.rigid_body_2d >= 0 && world::world_has ( in, one, in.types.rigid_body_2d );
	stock::list < attached_part > parts;

	out.clear ( );

	bool drawn = bodies_shape_lines ( in, one, out );

	attaching_find ( in, one, drawing_place ( in, one ).scale, flat, parts );

	for ( const attached_part& part : parts )
		drawn = bodies_shape_lines ( in, part.one, out ) || drawn;

	return drawn;

}

bool play::bodies_shape_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	bool solid = in.types.collider_3d >= 0 && world::world_has ( in, one, in.types.collider_3d );
	bool flat = !solid && in.types.collider_2d >= 0 && world::world_has ( in, one, in.types.collider_2d );

	if ( !solid && !flat )
		return bodies_tile_lines ( in, one, out );

	if ( flat && outlining_used ( in, one ) )
		return outlining_lines ( in, one, out );

	world::placed_transform placed = drawing_place ( in, one );
	physics::space scratch;
	stock::list < physics::shape > forms;
	physics::pose body;
	stock::vector3d origin = placed.position;

	body.rotation = stock::normalize ( placed.rotation );

	if ( flat )
		origin.z = 0.0;

	bodies_shapes ( in, one, placed.scale, flat, scratch, forms );

	for ( const physics::shape& form : forms )
		bodies_form_lines ( scratch, form, body, origin, out );

	return !forms.empty ( );

}

void play::bodies_form_lines ( const physics::space& scratch, const physics::shape& form, const physics::pose& body, stock::vector3d origin, stock::list < stock::vector3d >& out ) {

	physics::pose at = physics::pose_multiply ( body, form.offset );
	const physics::mesh* ground = physics::space_mesh_of ( scratch, form );

	if ( ground && ground->field.columns > 0 ) {

		stock::list < stock::vector3 > lines;

		heights_lines ( *ground, lines );

		for ( int32_t i = 0; i < lines.count ( ); i += 2 )
			bodies_segment ( at, lines [ i ], lines [ i + 1 ], origin, out );

		return;

	}

	if ( ground ) {

		for ( int32_t f = 0; f < physics::meshes_count ( *ground ); f++ ) {

			physics::mesh_face room;
			const physics::mesh_face& face = physics::meshes_face ( *ground, f, room );

			for ( int32_t k = 0; k < 3; k++ )
				if ( face.edges [ k ] == physics::mesh_edge::OPEN || ( face.corners [ k ] < face.corners [ ( k + 1 ) % 3 ] && stock::dot ( face.normal, face.far [ k ] ) < BODIES_OUTLINE_COSINE ) )
					bodies_segment ( at, physics::meshes_point ( *ground, face.corners [ k ] ), physics::meshes_point ( *ground, face.corners [ ( k + 1 ) % 3 ] ), origin, out );

		}

		return;

	}

	stock::vector3 middle;

	if ( form.kind == physics::shape_kind::SPHERE ) {

		for ( int32_t axis = form.flat ? 2 : 0; axis < 3; axis++ )
			bodies_ring ( at, middle, form.radius, axis, origin, out );

	} else if ( form.kind == physics::shape_kind::CAPSULE ) {

		bodies_capsule ( at, form.radius, form.half_height, form.flat, origin, out );

	} else if ( form.kind == physics::shape_kind::BOX ) {

		const int32_t edges [ 12 ] [ 2 ] = { { 0, 1 }, { 1, 3 }, { 3, 2 }, { 2, 0 }, { 4, 5 }, { 5, 7 }, { 7, 6 }, { 6, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
		stock::vector3 corners [ 8 ];

		for ( int32_t c = 0; c < 8; c++ )
			corners [ c ] = { ( c & 1 ) ? form.half.x : -form.half.x, ( c & 2 ) ? form.half.y : -form.half.y, ( c & 4 ) ? form.half.z : -form.half.z };

		for ( int32_t e = 0; e < ( form.flat ? 4 : 12 ); e++ ) {

			stock::vector3 from = corners [ edges [ e ] [ 0 ] ];
			stock::vector3 to = corners [ edges [ e ] [ 1 ] ];

			if ( form.flat ) {

				from.z = 0.0f;
				to.z = 0.0f;

			}

			bodies_segment ( at, from, to, origin, out );

		}

	} else {

		const physics::hull* solid_hull = physics::space_hull_of ( scratch, form );

		for ( int32_t e = 0; e < solid_hull->edges.count ( ); e++ ) {

			const physics::hull_edge& edge = solid_hull->edges [ e ];

			if ( edge.twin < e )
				continue;

			bodies_segment ( at, solid_hull->points [ edge.origin ], solid_hull->points [ solid_hull->edges [ edge.next ].origin ], origin, out );

		}

	}

}
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/handover/handover.h"
#include "play/bodies/bodies.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/queries/queries.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void play::flatten_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, FLATTEN_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( FLATTEN_SYSTEM );
	made.when = world::phase::TICK;
	made.run = flatten_tick;
	made.module = -1;

	if ( types ) {

		const int32_t reads [ 12 ] = { types->tick, types->physics_settings, types->collider_3d, types->rigid_body_3d, types->mesh_3d, types->model_3d, types->camera_3d, types->collider_2d, types->scale, types->scale_2d, types->parent, types->children };
		const int32_t writes [ 5 ] = { types->position, types->rotation, types->rigid_body_2d, types->collision_2d, types->flatten_3d };

		for ( int32_t type : reads )
			if ( type >= 0 )
				made.reads.push ( type );

		for ( int32_t type : writes )
			if ( type >= 0 )
				made.writes.push ( type );

	}

	if ( world::schedule_find ( plan, BODIES_SYSTEM ) >= 0 )
		made.after.push ( stock::text ( BODIES_SYSTEM ) );

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::flatten_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = FLATTEN_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	world::entity level = flatten_find ( in );

	if ( step > 0.0 && level.valid ( ) )
		flatten_step ( in, level, static_cast < float > ( step ), context.workers );

}

world::entity play::flatten_find ( const world::world& in ) {

	world::entity best;
	uint64_t lowest = 0;

	for ( const world::table& rows : in.tables ) {

		if ( rows.rows == 0 || world::table_column_of ( rows, in.types.flatten_3d ) == TABLE_NO_COLUMN )
			continue;

		for ( int32_t c = 0; c < rows.chunks.count ( ); c++ ) {

			const world::entity* ids = world::table_entities ( rows, c );

			for ( int32_t r = 0; r < rows.chunks [ c ].rows; r++ ) {

				uint64_t key = world::scene_key ( in, ids [ r ] );

				if ( best.valid ( ) && key >= lowest )
					continue;

				best = ids [ r ];
				lowest = key;

			}

		}

	}

	return best;

}

bool play::flatten_read ( const world::world& in, world::entity one, lathe::flatten_3d& out ) {

	const uint8_t* cell = in.types.flatten_3d >= 0 && one.valid ( ) ? world::world_read ( in, one, in.types.flatten_3d ) : nullptr;

	out = lathe::flatten_3d ( );

	if ( !cell )
		return false;

	stock::bytes_copy ( &out, cell, TYPES_FLATTEN_3D_SIZE );

	return true;

}

void play::flatten_write ( world::world& in, world::entity one, const lathe::flatten_3d& from ) {

	uint8_t* cell = world::world_write ( in, one, in.types.flatten_3d );

	if ( cell )
		stock::bytes_copy ( cell, &from, FLATTEN_CONTACTS );

}

bool play::flatten_turn ( lathe::flatten_3d& settings, int32_t steps ) {

	if ( steps == 0 )
		return false;

	float step = settings.step > 0.0f && settings.step <= 360.0f ? settings.step : 90.0f;
	float start = silhouettes_wrap ( settings.turn );
	float target = start + step * static_cast < float > ( steps );
	float wrapped = silhouettes_wrap ( target );

	settings.from = start + ( wrapped - target );
	settings.turn = wrapped;
	settings.turning = settings.ease > 0.0f ? settings.ease : 0.0f;
	settings.request = 0;

	return true;

}

float play::flatten_eased ( const lathe::flatten_3d& settings ) {

	if ( !( settings.turning > 0.0f ) || !( settings.ease > 0.0f ) )
		return settings.turn;

	float done = 1.0f - stock::clamp ( settings.turning / settings.ease, 0.0f, 1.0f );
	float smooth = done * done * ( 3.0f - 2.0f * done );

	return settings.from + ( settings.turn - settings.from ) * smooth;

}

void play::flatten_step ( world::world& in, world::entity level, float step, jobs::pool* workers ) {

	lathe::flatten_3d settings;

	if ( !flatten_read ( in, level, settings ) )
		return;

	bool turned = false;

	if ( settings.turning > 0.0f )
		settings.turning = stock::max ( settings.turning - step, 0.0f );

	if ( !( settings.turning > 0.0f ) )
		settings.from = settings.turn;

	if ( !( settings.turning > 0.0f ) && settings.request != 0 )
		turned = flatten_turn ( settings, settings.request );

	flat_view view = silhouettes_view ( settings.turn );
	float eased = flatten_eased ( settings );

	settings.right = { view.right.x, view.right.y, view.right.z };
	settings.toward = { view.toward.x, view.toward.y, view.toward.z };
	flatten_write ( in, level, settings );
	flatten_drive ( in, level, settings );

	stock::list < world::entity > bodies;
	flat_shapes sources;

	flatten_bodies ( in, bodies );
	silhouettes_project ( in, view, settings.layers, settings.meshes, sources );

	if ( turned ) {

		physics::space none;

		flatten_save ( in, level, none, true );

		for ( world::entity one : bodies )
			flatten_settle ( in, view, sources, one, false );

	}

	if ( settings.turning > 0.0f && settings.from != settings.turn ) {

		flatten_hold ( in, bodies, eased );

		return;

	}

	physics::space space;
	stock::list < world::entity > owners;
	stock::list < stock::vector2 > before;
	stock::list < uint8_t > resting;
	int32_t count = 0;

	if ( !flatten_build ( in, settings, sources, space, owners, count ) )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		before.push ( { space.bodies [ i ].place.position.x, space.bodies [ i ].place.position.y } );
		resting.push ( space.bodies [ i ].sleeping ? 1 : 0 );

	}

	flatten_load ( in, level, space );

	if ( count > 0 )
		physics::space_step ( space, step, workers );

	for ( int32_t i = 0; i < count; i++ ) {

		const physics::body& moved = space.bodies [ i ];

		if ( moved.kind == physics::body_kind::STATIC || ( resting [ i ] && moved.sleeping ) )
			continue;

		flatten_write_back ( in, owners [ i ], moved, view, eased, before [ i ] );
		flatten_settle ( in, view, sources, owners [ i ], true );

	}

	flatten_save ( in, level, space, false );
	bodies_post ( in, space, owners, true );

}

bool play::flatten_lives_flat ( const world::world& in, world::entity one ) {

	return in.types.position >= 0 && world::world_has ( in, one, in.types.position ) && !( in.types.position_2d >= 0 && world::world_has ( in, one, in.types.position_2d ) );

}

void play::flatten_bodies ( const world::world& in, stock::list < world::entity >& out ) {

	const int32_t kinds [ 2 ] = { in.types.rigid_body_2d, in.types.collider_2d };
	stock::list < world::entity > found;

	out.clear ( );

	for ( int32_t kind : kinds ) {

		if ( kind < 0 )
			continue;

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		world::query_add ( all, kind, world::query_access::READ );

		while ( world::query_next ( const_cast < world::world& > ( in ), all, walk, chunk ) )
			for ( int32_t r = 0; r < chunk.count; r++ )
				if ( flatten_lives_flat ( in, chunk.ids [ r ] ) && !handover_free ( in, chunk.ids [ r ] ) )
					found.push ( chunk.ids [ r ] );

	}

	stock::sort_stable ( found, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

	for ( int32_t i = 0; i < found.count ( ); i++ )
		if ( out.empty ( ) || !( out.back ( ) == found [ i ] ) )
			out.push ( found [ i ] );

}

void play::flatten_leave_out ( const world::world& in, stock::list < world::entity >& owners ) {

	if ( !flatten_find ( in ).valid ( ) )
		return;

	int32_t kept = 0;

	for ( int32_t i = 0; i < owners.count ( ); i++ )
		if ( !flatten_lives_flat ( in, owners [ i ] ) )
			owners [ kept++ ] = owners [ i ];

	owners.cut ( kept );

}

world::entity play::flatten_camera ( const world::world& in, world::entity level ) {

	world::entity best;

	if ( in.types.camera_3d < 0 )
		return best;

	if ( world::world_has ( in, level, in.types.camera_3d ) )
		return level;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t lowest = 0;

	world::query_add ( all, in.types.camera_3d, world::query_access::READ );

	while ( world::query_next ( const_cast < world::world& > ( in ), all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint64_t key = world::scene_key ( in, chunk.ids [ r ] );

			if ( best.valid ( ) && key >= lowest )
				continue;

			best = chunk.ids [ r ];
			lowest = key;

		}

	}

	return best;

}

void play::flatten_drive ( world::world& in, world::entity level, const lathe::flatten_3d& settings ) {

	world::entity camera = flatten_camera ( in, level );

	if ( !camera.valid ( ) )
		return;

	float eased = flatten_eased ( settings );
	flat_view view = silhouettes_view ( eased );
	world::placed_transform placed = world::transforms_world ( in, camera );
	stock::vector3d where = placed.position;
	world::entity follow;

	stock::bytes_copy ( &follow, &settings.follow, 8 );

	if ( follow.valid ( ) && world::entities_alive ( in.entities, follow ) && world::transforms_placed ( in, follow ) ) {

		world::placed_transform target = world::transforms_world ( in, follow );
		double back = static_cast < double > ( settings.distance );

		where = stock::vector3d { target.position.x + view.toward.x * back, target.position.y, target.position.z + view.toward.z * back };

	}

	flatten_place ( in, camera, where, silhouettes_yaw ( eased ) );

}

void play::flatten_place ( world::world& in, world::entity one, const stock::vector3d& position, const stock::quaternion& rotation ) {

	world::entity above = world::hierarchy_parent ( in, one );
	stock::vector3d local = position;
	stock::quaternion turn = stock::normalize ( rotation );

	if ( above.valid ( ) ) {

		world::placed_transform parent = world::transforms_world ( in, above );
		stock::quaternion back = stock::conjugate ( parent.rotation );
		stock::vector3 offset = stock::rotate ( back, stock::relative ( position, parent.position ) );
		stock::vector3 sizes = { parent.scale.x != 0.0f ? parent.scale.x : 1.0f, parent.scale.y != 0.0f ? parent.scale.y : 1.0f, parent.scale.z != 0.0f ? parent.scale.z : 1.0f };

		local = stock::precise ( stock::vector3 { offset.x / sizes.x, offset.y / sizes.y, offset.z / sizes.z } );
		turn = stock::normalize ( back * turn );

	}

	uint8_t* cell = world::world_has ( in, one, in.types.position ) ? world::world_write ( in, one, in.types.position ) : world::world_add ( in, one, in.types.position );

	if ( cell )
		stock::bytes_copy ( cell, &local, 24 );

	cell = world::world_has ( in, one, in.types.rotation ) ? world::world_write ( in, one, in.types.rotation ) : world::world_add ( in, one, in.types.rotation );

	if ( cell )
		stock::bytes_copy ( cell, &turn, 16 );

}

bool play::flatten_build ( world::world& in, const lathe::flatten_3d& settings, const flat_shapes& sources, physics::space& space, stock::list < world::entity >& owners, int32_t& bodies ) {

	physics::space_settings rules;
	stock::list < world::entity > found;
	flat_view view = silhouettes_view ( settings.turn );
	flat_shapes merged;

	bodies = 0;
	owners.clear ( );
	bodies_settings ( in, true, rules );
	physics::space_start ( space, rules );
	flatten_bodies ( in, found );

	for ( world::entity one : found ) {

		physics::body_definition made;
		const uint8_t* collider = in.types.collider_2d >= 0 ? world::world_read ( in, one, in.types.collider_2d ) : nullptr;
		world::placed_transform placed = world::transforms_world ( in, one );
		stock::vector2 at = silhouettes_place ( view, placed.position );

		bodies_define ( in, one, placed, in.types.rigid_body_2d, true, made );
		made.position = { at.x, at.y, 0.0f };
		made.rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, flatten_roll ( placed.rotation ) );
		made.has_shape = collider && bodies_shape_2d ( collider, placed.scale, made.collider );
		made.sleeping = made.sleeping && made.has_shape;

		int32_t index = physics::space_add_body ( space, made );
		physics::body& added = space.bodies [ index ];

		if ( added.kind == physics::body_kind::DYNAMIC && made.has_shape && made.collider.kind == physics::shape_kind::SPHERE ) {

			float disc = 0.5f * added.mass * made.collider.radius * made.collider.radius;

			added.inverse_inertia = stock::diagonal ( { 0.0f, 0.0f, disc > 0.0f ? 1.0f / disc : 0.0f } );

		}

		owners.push ( one );

	}

	bodies = owners.count ( );
	silhouettes_merge ( sources, merged );
	silhouettes_add ( merged, space, owners );

	return true;

}

float play::flatten_roll ( const stock::quaternion& rotation ) {

	stock::vector3 ahead = stock::rotate ( rotation, { 0.0f, 0.0f, 1.0f } );
	float yaw = stock::atan2 ( ahead.x, ahead.z );
	stock::quaternion rest = stock::conjugate ( stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, yaw ) ) * rotation;

	if ( rest.w < 0.0f )
		rest = { -rest.x, -rest.y, -rest.z, -rest.w };

	return 2.0f * stock::atan2 ( rest.z, rest.w );

}

float play::flatten_bottom ( const world::world& in, world::entity one, stock::vector2& middle ) {

	const uint8_t* collider = in.types.collider_2d >= 0 ? world::world_read ( in, one, in.types.collider_2d ) : nullptr;
	physics::shape form;

	middle = { 0.0f, 0.0f };

	if ( !collider || !bodies_shape_2d ( collider, world::transforms_world ( in, one ).scale, form ) )
		return 0.0f;

	middle = { form.offset.position.x, form.offset.position.y };

	if ( form.kind == physics::shape_kind::SPHERE )
		return middle.y - form.radius;

	if ( form.kind == physics::shape_kind::CAPSULE )
		return middle.y - form.half_height - form.radius;

	return middle.y - form.half.y;

}

bool play::flatten_settle ( world::world& in, const flat_view& view, const flat_shapes& sources, world::entity one, bool touching ) {

	const uint8_t* rigid = in.types.rigid_body_2d >= 0 ? world::world_read ( in, one, in.types.rigid_body_2d ) : nullptr;
	uint32_t kind = TYPES_BODY_STATIC;

	if ( rigid )
		stock::bytes_copy ( &kind, rigid, 4 );

	if ( kind == TYPES_BODY_STATIC )
		return false;

	world::placed_transform placed = world::transforms_world ( in, one );
	stock::vector2 at = silhouettes_place ( view, placed.position );
	stock::vector2 middle;
	float below = flatten_bottom ( in, one, middle );
	int32_t found = silhouettes_ground ( sources, at.x + middle.x, at.y + below, FLATTEN_REACH, touching );

	if ( found < 0 )
		return false;

	double now = silhouettes_depth ( view, placed.position );
	double wanted = sources.outlines [ found ].depth;

	if ( now == wanted )
		return true;

	double shift = wanted - now;
	stock::vector3d moved = { placed.position.x + view.toward.x * shift, placed.position.y + view.toward.y * shift, placed.position.z + view.toward.z * shift };

	flatten_place ( in, one, moved, placed.rotation );

	return true;

}

void play::flatten_write_back ( world::world& in, world::entity one, const physics::body& moved, const flat_view& view, float eased, stock::vector2 before ) {

	world::placed_transform placed = world::transforms_world ( in, one );
	double across = static_cast < double > ( moved.place.position.x ) - static_cast < double > ( before.x );
	double rise = static_cast < double > ( moved.place.position.y ) - static_cast < double > ( before.y );
	stock::quaternion held = moved.place.rotation.w < 0.0f ? stock::quaternion { -moved.place.rotation.x, -moved.place.rotation.y, -moved.place.rotation.z, -moved.place.rotation.w } : moved.place.rotation;
	float angle = 2.0f * stock::atan2 ( held.z, held.w );
	stock::vector3d position = { placed.position.x + view.right.x * across + view.up.x * rise, placed.position.y + view.right.y * across + view.up.y * rise, placed.position.z + view.right.z * across + view.up.z * rise };

	flatten_place ( in, one, position, silhouettes_yaw ( eased ) * stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, angle ) );

	uint8_t* rigid = in.types.rigid_body_2d >= 0 ? world::world_write ( in, one, in.types.rigid_body_2d ) : nullptr;

	if ( !rigid )
		return;

	stock::bytes_copy ( rigid + 20, &moved.velocity, 8 );
	stock::bytes_copy ( rigid + 28, &moved.angular_velocity.z, 4 );
	stock::bytes_copy ( rigid + 32, &moved.sleep_time, 4 );
	rigid [ 37 ] = moved.sleeping ? 1 : 0;

}

void play::flatten_hold ( world::world& in, const stock::list < world::entity >& bodies, float eased ) {

	for ( world::entity one : bodies ) {

		world::placed_transform placed = world::transforms_world ( in, one );

		flatten_place ( in, one, placed.position, silhouettes_yaw ( eased ) * stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, flatten_roll ( placed.rotation ) ) );

	}

}

void play::flatten_load ( world::world& in, world::entity level, physics::space& into ) {

	const uint8_t* cell = world::world_read ( in, level, in.types.flatten_3d );
	world::store_handle handle;

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell + FLATTEN_CONTACTS, 8 );

	const uint8_t* bytes = world::store_bytes ( in.data, handle );

	if ( bytes )
		physics::space_load_contacts ( into, bytes, world::store_size ( in.data, handle ) );

}

void play::flatten_save ( world::world& in, world::entity level, const physics::space& from, bool forget ) {

	stock::list < uint8_t > bytes;
	world::store_handle handle;
	const uint8_t* before = world::world_read ( in, level, in.types.flatten_3d );

	if ( !before )
		return;

	if ( !forget )
		physics::space_save_contacts ( from, bytes );

	stock::bytes_copy ( &handle, before + FLATTEN_CONTACTS, 8 );

	if ( bytes.empty ( ) && !handle.valid ( ) )
		return;

	world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) );

	uint8_t* cell = world::world_write ( in, level, in.types.flatten_3d );

	if ( cell )
		stock::bytes_copy ( cell + FLATTEN_CONTACTS, &handle, 8 );

}

bool play::flatten_ray ( world::world& in, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, lathe::hit& out ) {

	world::entity level = flatten_find ( in );
	lathe::flatten_3d settings;
	stock::vector3 start = { from [ 0 ], from [ 1 ], 0.0f };
	stock::vector3 toward = { direction [ 0 ], direction [ 1 ], 0.0f };
	float length = stock::length ( toward );

	out = lathe::hit ( );

	if ( !( length > 0.0f ) || !( distance > 0.0f ) || !flatten_read ( in, level, settings ) )
		return false;

	flat_shapes sources;
	physics::space space;
	stock::list < world::entity > owners;
	int32_t count = 0;

	silhouettes_project ( in, silhouettes_view ( settings.turn ), settings.layers, settings.meshes, sources );

	if ( !flatten_build ( in, settings, sources, space, owners, count ) )
		return false;

	physics::query_filter filter;
	physics::query_hit found;

	filter.layers = layers;

	for ( int32_t i = 0; ignore.valid ( ) && i < count && filter.skip == SPACE_NONE; i++ )
		if ( owners [ i ] == ignore )
			filter.skip = i;

	stock::vector3 reach = toward * ( distance / length );

	if ( !physics::queries_ray ( space, start, start + reach, filter, found ) || !found.hit || found.body < 0 || found.body >= owners.count ( ) )
		return false;

	world::entity what = owners [ found.body ];

	stock::bytes_copy ( &out.what, &what, 8 );
	out.point = { found.point.x, found.point.y, 0.0f };
	out.normal = { found.normal.x, found.normal.y, 0.0f };
	out.distance = found.fraction * distance;

	return true;

}

double play::flatten_pivot_depth ( const world::world& in, world::entity one, const lathe::flatten_3d& settings, const flat_view& view ) {

	world::entity follow;

	stock::bytes_copy ( &follow, &settings.follow, 8 );

	if ( follow.valid ( ) && world::entities_alive ( in.entities, follow ) && world::transforms_placed ( in, follow ) )
		return silhouettes_depth ( view, world::transforms_world ( in, follow ).position );

	double depth = silhouettes_depth ( view, world::transforms_world ( in, one ).position );

	if ( flatten_camera ( in, one ) == one )
		depth -= static_cast < double > ( settings.distance );

	return depth;

}

bool play::flatten_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	lathe::flatten_3d settings;

	out.clear ( );

	if ( !flatten_read ( in, one, settings ) )
		return false;

	flat_view view = silhouettes_view ( settings.turn );
	flat_shapes sources;
	flat_shapes merged;

	silhouettes_project ( in, view, settings.layers, settings.meshes, sources );
	silhouettes_merge ( sources, merged );
	silhouettes_lines ( merged, view, flatten_pivot_depth ( in, one, settings, view ), out );

	return !out.empty ( );

}

bool play::flatten_lens ( const world::world& in, world::entity camera, float& height ) {

	world::entity level = flatten_find ( in );
	lathe::flatten_3d settings;

	if ( !flatten_read ( in, level, settings ) || !( settings.height > 0.0f ) || !( flatten_camera ( in, level ) == camera ) )
		return false;

	height = settings.height;

	return true;

}
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/nearing/nearing.h"
#include "physics/dynamics/touching/touching.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/surfaces/surfaces.h"
#include "physics/dynamics/waking/waking.h"
#include "physics/dynamics/solving/solving.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void physics::space_start ( space& into, const space_settings& settings ) {

	into = space ( );
	into.settings = settings;
	into.settings.substeps = stock::clamp ( settings.substeps, 1, 64 );

}

int32_t physics::space_add_hull ( space& into, const stock::vector3* points, int32_t count, stock::text& why ) {

	hull made;

	if ( !hulls_build ( points, count, made, why ) )
		return SHAPES_NO_HULL;

	return space_keep_hull ( into, stock::move ( made ) );

}

int32_t physics::space_keep_hull ( space& into, hull&& made ) {

	into.hulls.push ( stock::move ( made ) );

	return into.hulls.count ( ) - 1;

}

const physics::hull* physics::space_hull_of ( const space& in, const shape& one ) {

	return one.kind == shape_kind::HULL && one.hull >= 0 && one.hull < in.hulls.count ( ) ? &in.hulls [ one.hull ] : nullptr;

}

const physics::mesh* physics::space_mesh_of ( const space& in, const shape& one ) {

	return one.kind == shape_kind::MESH && one.mesh >= 0 && one.mesh < in.meshes.count ( ) ? in.meshes [ one.mesh ].get ( ) : nullptr;

}

void physics::space_keep_mesh ( space& into, const stock::shared < mesh >& made, shape& out ) {

	out.kind = shape_kind::MESH;
	out.half = made.get ( )->half;
	out.offset.position = made.get ( )->center;
	out.offset.rotation = stock::quaternion ( );
	out.mesh = into.meshes.count ( );
	into.meshes.push ( made );

}

bool physics::space_shape_mesh ( space& into, const stock::vector3* points, int32_t point_count, const int32_t* corners, int32_t face_count, shape& out, stock::text& why ) {

	mesh made;

	if ( !meshes_build ( points, point_count, corners, face_count, made, why ) )
		return false;

	space_keep_mesh ( into, stock::shared < mesh > ( stock::move ( made ), stock::memory_tag::WORLD ), out );

	return true;

}

bool physics::space_shape_field ( space& into, const field_definition& given, shape& out, stock::text& why ) {

	mesh made;

	if ( !fields_build ( given, made, why ) )
		return false;

	space_keep_mesh ( into, stock::shared < mesh > ( stock::move ( made ), stock::memory_tag::WORLD ), out );

	return true;

}

int32_t physics::space_add_body ( space& into, const body_definition& made ) {

	int32_t index = SPACE_NONE;

	if ( !into.free_bodies.empty ( ) ) {

		index = into.free_bodies.back ( );
		into.free_bodies.pop ( );

	} else {

		into.bodies.push ( body ( ) );
		index = into.bodies.count ( ) - 1;

	}

	space_set_body ( into, index, made );

	return index;

}

void physics::space_set_body ( space& in, int32_t index, const body_definition& made ) {

	body& one = in.bodies [ index ];
	int32_t proxy = one.proxy;
	int32_t extras = one.extras;
	int32_t frame = one.frame;
	uint64_t key = one.key;
	bool still = one.alive ? one.kind == body_kind::STATIC : made.kind == body_kind::STATIC;
	pose place;

	if ( proxy != TREE_ABSENT && frame != made.frame ) {

		tree_remove ( space_tree ( in, frame ), proxy );
		proxy = TREE_ABSENT;

	}

	one = body ( );
	one.proxy = proxy;
	one.frame = made.frame;
	one.key = made.key != 0 ? made.key : in.next_key++;
	one.kind = made.kind;
	one.alive = true;
	one.can_sleep = made.can_sleep;
	one.sleeping = made.sleeping && made.kind == body_kind::DYNAMIC;
	one.sleep_time = made.sleep_time;
	one.has_shape = made.has_shape;
	one.group = made.group;
	one.locks = made.locks;
	one.plane = made.plane;
	one.collider = made.collider;
	one.linear_damping = made.linear_damping;
	one.angular_damping = made.angular_damping;
	one.gravity_scale = made.gravity_scale;
	pieces_keep ( in, one, made.extras, extras );
	pieces_weigh ( in, one, made.mass );
	place.position = made.position;
	place.rotation = made.rotation;
	in.room.near_known = in.room.near_known && still == ( one.kind == body_kind::STATIC );
	bodies_stand ( one, place, made.block );

	if ( made.kind != body_kind::STATIC ) {

		one.velocity = made.velocity;
		one.angular_velocity = made.angular_velocity;

	}

	in.ordered = in.ordered && one.key == key;
	space_measure_box ( in, one );
	space_place_box ( in, index );
	in.placed.push ( index );

}

bool physics::space_remove_body ( space& from, int32_t index ) {

	body* one = space_body ( from, index );

	if ( !one )
		return false;

	stock::list < contact > kept;

	for ( const contact& touch : from.contacts ) {

		if ( touch.a != index && touch.b != index ) {

			kept.push ( touch );

			continue;

		}

		if ( touch.touching )
			space_wake ( from, touch.a == index ? touch.b : touch.a );

	}

	from.contacts = stock::move ( kept );

	for ( int32_t j = 0; j < from.joints.count ( ); j++ )
		if ( from.joints [ j ].alive && ( from.joints [ j ].a == index || from.joints [ j ].b == index ) )
			space_remove_joint ( from, j );

	if ( one->proxy != TREE_ABSENT )
		tree_remove ( space_tree ( from, one->frame ), one->proxy );

	from.room.near_known = from.room.near_known && one->kind != body_kind::STATIC;
	nearing_stray ( from, index );
	pieces_drop ( from, *one );
	*one = body ( );
	from.free_bodies.push ( index );
	from.ordered = false;

	return true;

}

physics::body* physics::space_body ( space& in, int32_t index ) {

	return index >= 0 && index < in.bodies.count ( ) && in.bodies [ index ].alive ? &in.bodies [ index ] : nullptr;

}

const physics::body* physics::space_body ( const space& in, int32_t index ) {

	return index >= 0 && index < in.bodies.count ( ) && in.bodies [ index ].alive ? &in.bodies [ index ] : nullptr;

}

int32_t physics::space_find ( space& in, uint64_t key ) {

	space_put_in_order ( in );

	int32_t at = stock::count_below ( in.order, [ & ] ( int32_t i ) {

		return in.bodies [ i ].key < key;

	} );

	return at < in.order.count ( ) && in.bodies [ in.order [ at ] ].key == key ? in.order [ at ] : SPACE_NONE;

}

int32_t physics::space_count ( const space& in ) {

	return in.bodies.count ( ) - in.free_bodies.count ( );

}

void physics::space_set_pose ( space& in, int32_t index, const pose& place, stock::vector3 block ) {

	body* one = space_body ( in, index );

	if ( !one )
		return;

	bodies_place ( *one, place, block );
	space_measure_box ( in, *one );
	space_place_box ( in, index );
	space_wake ( in, index );

}

void physics::space_set_velocity ( space& in, int32_t index, stock::vector3 velocity, stock::vector3 angular_velocity ) {

	body* one = space_body ( in, index );

	if ( !one || one->kind == body_kind::STATIC )
		return;

	one->velocity = velocity;
	one->angular_velocity = angular_velocity;
	space_wake ( in, index );

}

void physics::space_push ( space& in, int32_t index, stock::vector3 force, stock::vector3 torque ) {

	body* one = space_body ( in, index );

	if ( !one || one->kind != body_kind::DYNAMIC )
		return;

	one->force = one->force + force;
	one->torque = one->torque + torque;
	space_wake ( in, index );

}

void physics::space_impulse ( space& in, int32_t index, stock::vector3 impulse, stock::vector3 point ) {

	body* one = space_body ( in, index );

	if ( !one || one->kind != body_kind::DYNAMIC )
		return;

	motion state = bodies_motion ( *one );

	one->velocity = one->velocity + bodies_held ( state, state.inverse_mass * impulse );
	one->angular_velocity = one->angular_velocity + state.inverse_inertia * stock::cross ( point - one->center, impulse );
	space_wake ( in, index );

}

void physics::space_wake ( space& in, int32_t index ) {

	body* one = space_body ( in, index );

	if ( !one || one->kind != body_kind::DYNAMIC )
		return;

	one->sleeping = false;
	one->sleep_time = 0.0f;

}

int32_t physics::space_add_joint ( space& into, const joint_definition& made ) {

	int32_t bodies [ 2 ] = { made.a, made.b };

	if ( made.kind == joint_kind::GEAR ) {

		if ( !gears_fit ( into.joints, made ) )
			return SPACE_NONE;

		for ( int32_t g = 0; g < 2; g++ )
			bodies [ g ] = into.joints [ made.gears [ g ] ].b;

	}

	const body* a = space_body ( into, bodies [ 0 ] );
	const body* b = space_body ( into, bodies [ 1 ] );

	if ( !a || !b || bodies [ 0 ] == bodies [ 1 ] )
		return SPACE_NONE;

	int32_t index = SPACE_NONE;

	if ( !into.free_joints.empty ( ) ) {

		index = into.free_joints.back ( );
		into.free_joints.pop ( );

	} else {

		into.joints.push ( joint ( ) );
		index = into.joints.count ( ) - 1;

	}

	joint& one = into.joints [ index ];

	one = joints_make ( made, *a, *b );
	one.key = made.key != 0 ? made.key : into.next_key++;
	one.a = bodies [ 0 ];
	one.b = bodies [ 1 ];
	space_wake ( into, bodies [ 0 ] );
	space_wake ( into, bodies [ 1 ] );

	return index;

}

bool physics::space_remove_joint ( space& from, int32_t index ) {

	if ( index < 0 || index >= from.joints.count ( ) || !from.joints [ index ].alive )
		return false;

	space_wake ( from, from.joints [ index ].a );
	space_wake ( from, from.joints [ index ].b );
	from.joints [ index ] = joint ( );
	from.free_joints.push ( index );

	for ( int32_t j = 0; j < from.joints.count ( ); j++ )
		if ( from.joints [ j ].alive && from.joints [ j ].kind == joint_kind::GEAR && ( from.joints [ j ].gears [ 0 ] == index || from.joints [ j ].gears [ 1 ] == index ) )
			space_remove_joint ( from, j );

	return true;

}

physics::joint* physics::space_joint ( space& in, int32_t index ) {

	return index >= 0 && index < in.joints.count ( ) && in.joints [ index ].alive ? &in.joints [ index ] : nullptr;

}

void physics::space_measure_box ( const space& in, body& one ) {

	one.box = one.has_shape ? bounds_grow ( pieces_bounds ( in, one ), in.settings.speculative ) : bounds_around ( one.place.position );
	one.box = bounds_shifted ( one.box, one.block );

}

void physics::space_place_box ( space& in, int32_t index ) {

	body& one = in.bodies [ index ];

	if ( one.has_shape && one.proxy != TREE_ABSENT ) {

		if ( tree_move ( space_tree ( in, one.frame ), one.proxy, one.box, in.settings.margin ) )
			nearing_stray ( in, index );

	} else if ( one.has_shape ) {

		one.proxy = tree_insert ( space_tree ( in, one.frame ), bounds_grow ( one.box, in.settings.margin ), index );
		nearing_stray ( in, index );

	} else if ( one.proxy != TREE_ABSENT ) {

		tree_remove ( space_tree ( in, one.frame ), one.proxy );
		one.proxy = TREE_ABSENT;
		nearing_stray ( in, index );

	}

}

physics::tree& physics::space_tree ( space& in, int32_t frame ) {

	return frame > 0 ? in.frames [ frame - 1 ].broad : in.broad;

}

const physics::tree& physics::space_tree ( const space& in, int32_t frame ) {

	return frame > 0 ? in.frames [ frame - 1 ].broad : in.broad;

}

stock::vector3 physics::space_pull ( const space& in, int32_t frame, stock::vector3 at, float gravity_scale ) {

	return frame <= 0 ? in.settings.gravity * gravity_scale : in.frames [ frame - 1 ].gravity * gravity_scale - space_fling ( in.frames [ frame - 1 ], at );

}

stock::vector3 physics::space_fling ( const space_frame& of, stock::vector3 at ) {

	return of.speeding + stock::cross ( of.spinning_up, at ) + stock::cross ( of.spin, stock::cross ( of.spin, at ) );

}

void physics::space_put_in_order ( space& in ) {

	if ( in.ordered )
		return;

	in.order.clear ( );
	in.ranks.fill ( in.bodies.count ( ), SPACE_NONE );

	for ( int32_t i = 0; i < in.bodies.count ( ); i++ )
		if ( in.bodies [ i ].alive )
			in.order.push ( i );

	stock::sort_stable ( in.order, [ & ] ( int32_t a, int32_t b ) {

		return in.bodies [ a ].key < in.bodies [ b ].key;

	} );

	for ( int32_t r = 0; r < in.order.count ( ); r++ )
		in.ranks [ in.order [ r ] ] = r;

	in.ordered = true;

}

uint64_t physics::space_pair_key ( int32_t a, int32_t b ) {

	return ( static_cast < uint64_t > ( static_cast < uint32_t > ( stock::min ( a, b ) ) ) << 32 ) | static_cast < uint64_t > ( static_cast < uint32_t > ( stock::max ( a, b ) ) );

}

void physics::space_find_apart ( space& in ) {

	stock::swap ( in.apart, in.room.apart );
	in.apart.clear ( );
	in.apart.add ( in.parted.data ( ), in.parted.count ( ) );

	for ( const joint& link : in.joints )
		if ( link.alive && !link.collide )
			in.apart.push ( space_pair_key ( link.a, link.b ) );

	stock::sort_stable ( in.apart, [ ] ( uint64_t x, uint64_t y ) {

		return x < y;

	} );

	if ( in.apart.count ( ) != in.room.apart.count ( ) || !stock::bytes_equal ( in.apart.data ( ), in.room.apart.data ( ), static_cast < int64_t > ( in.apart.count ( ) ) * 8 ) )
		space_place_all ( in );

}

void physics::space_place_all ( space& in ) {

	in.placed.clear ( );

	for ( int32_t i = 0; i < in.bodies.count ( ); i++ )
		if ( in.bodies [ i ].alive )
			in.placed.push ( i );

}

bool physics::space_pair_before ( uint64_t a1, uint64_t b1, uint64_t a2, uint64_t b2 ) {

	return a1 < a2 || ( a1 == a2 && b1 < b2 );

}

bool physics::space_contact_before ( const contact& x, const contact& y ) {

	return space_pair_before ( x.key_a, x.key_b, y.key_a, y.key_b ) || ( x.key_a == y.key_a && x.key_b == y.key_b && x.part < y.part );

}

void physics::space_step ( space& in, float step, jobs::pool* workers ) {

	if ( !( step > 0.0f ) )
		return;

	in.events.clear ( );
	in.broken.clear ( );
	in.room.step = step;
	surfaces_wake ( in );
	space_prepare ( in );
	in.quiet = in.quiet && space_at_rest ( in );

	if ( in.quiet ) {

		in.steps++;

		return;

	}

	touching_find_pairs ( in, workers );
	touching_collide ( in, workers );
	space_islands ( in, step );
	solving_run ( in, step, workers );
	space_sleep ( in );
	in.steps++;

}

void physics::space_prepare ( space& in ) {

	space_put_in_order ( in );
	space_find_apart ( in );
	in.quiet = in.placed.empty ( );
	waking_moved ( in );

}

bool physics::space_at_rest ( space& in ) {

	if ( in.room.islands.count ( ) != in.bodies.count ( ) )
		return false;

	for ( body& one : in.bodies ) {

		if ( one.alive && one.kind != body_kind::STATIC && !waking_rests ( one ) )
			return false;

		one.motion = BODIES_FIXED;

	}

	for ( const contact& touch : in.contacts ) {

		const body& a = in.bodies [ touch.a ];
		const body& b = in.bodies [ touch.b ];

		if ( a.key != touch.key_a || b.key != touch.key_b || !a.has_shape || !b.has_shape )
			return false;

	}

	return true;

}

int32_t physics::space_island_root ( space& in, int32_t index ) {

	int32_t at = index;

	while ( in.room.islands [ at ] != at ) {

		in.room.islands [ at ] = in.room.islands [ in.room.islands [ at ] ];
		at = in.room.islands [ at ];

	}

	return at;

}

void physics::space_island_join ( space& in, int32_t a, int32_t b ) {

	int32_t first = space_island_root ( in, a );
	int32_t second = space_island_root ( in, b );

	if ( first == second )
		return;

	if ( in.bodies [ first ].key < in.bodies [ second ].key || ( in.bodies [ first ].key == in.bodies [ second ].key && first < second ) )
		in.room.islands [ second ] = first;
	else
		in.room.islands [ first ] = second;

}

bool physics::space_strikes ( const body& a, const body& b, const contact& touch, float step ) {

	for ( int32_t k = 0; k < touch.found.count; k++ ) {

		const manifold_point& at = touch.found.points [ k ];
		stock::vector3 speed_a = a.velocity + stock::cross ( a.angular_velocity, at.point - bodies_center ( a, touch.block ) );
		stock::vector3 speed_b = b.velocity + stock::cross ( b.angular_velocity, at.point - bodies_center ( b, touch.block ) );

		if ( at.separation + stock::dot ( speed_b - speed_a, touch.found.normal ) * step < 0.0f )
			return true;

	}

	return false;

}

void physics::space_islands ( space& in, float step ) {

	int32_t count = in.bodies.count ( );

	in.room.islands.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		in.room.islands [ i ] = i;

	for ( const contact& touch : in.contacts )
		if ( touch.touching && !touch.sensor && in.bodies [ touch.a ].kind == body_kind::DYNAMIC && in.bodies [ touch.b ].kind == body_kind::DYNAMIC )
			space_island_join ( in, touch.a, touch.b );

	for ( const joint& link : in.joints )
		if ( link.alive && in.bodies [ link.a ].kind == body_kind::DYNAMIC && in.bodies [ link.b ].kind == body_kind::DYNAMIC )
			space_island_join ( in, link.a, link.b );

	in.room.island_awake.fill ( count, 0 );

	for ( int32_t i = 0; i < count; i++ )
		if ( in.bodies [ i ].alive && in.bodies [ i ].kind == body_kind::DYNAMIC && !in.bodies [ i ].sleeping )
			in.room.island_awake [ space_island_root ( in, i ) ] = 1;

	auto moving = [ ] ( const body& one ) {

		return one.kind == body_kind::KINEMATIC && ( stock::length_squared ( one.velocity ) > 0.0f || stock::length_squared ( one.angular_velocity ) > 0.0f );

	};

	for ( const contact& touch : in.contacts ) {

		const body& a = in.bodies [ touch.a ];
		const body& b = in.bodies [ touch.b ];

		if ( touch.sensor || ( !touch.touching && ( a.sleeping == b.sleeping || !space_strikes ( a, b, touch, step ) ) ) )
			continue;

		if ( !touch.touching && a.kind == body_kind::DYNAMIC && b.kind == body_kind::DYNAMIC )
			in.room.island_awake [ space_island_root ( in, a.sleeping ? touch.a : touch.b ) ] = 1;

		if ( moving ( a ) && b.kind == body_kind::DYNAMIC )
			in.room.island_awake [ space_island_root ( in, touch.b ) ] = 1;

		if ( moving ( b ) && a.kind == body_kind::DYNAMIC )
			in.room.island_awake [ space_island_root ( in, touch.a ) ] = 1;

	}

	for ( const joint& link : in.joints ) {

		if ( !link.alive )
			continue;

		if ( moving ( in.bodies [ link.a ] ) && in.bodies [ link.b ].kind == body_kind::DYNAMIC )
			in.room.island_awake [ space_island_root ( in, link.b ) ] = 1;

		if ( moving ( in.bodies [ link.b ] ) && in.bodies [ link.a ].kind == body_kind::DYNAMIC )
			in.room.island_awake [ space_island_root ( in, link.a ) ] = 1;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		body& one = in.bodies [ i ];

		if ( one.alive && one.kind == body_kind::DYNAMIC && one.sleeping && in.room.island_awake [ space_island_root ( in, i ) ] ) {

			one.sleeping = false;
			one.sleep_time = 0.0f;

		}

	}

}

void physics::space_break ( space& in, const stock::list < int32_t >& joints ) {

	for ( int32_t j : joints ) {

		const joint& link = in.joints [ j ];
		bool pulled = link.strength > 0.0f && link.force > link.strength;
		bool twisted = link.turn_strength > 0.0f && link.torque > link.turn_strength;

		if ( !link.alive || !( pulled || twisted ) )
			continue;

		joint_event made;

		made.joint = j;
		made.key = link.key;
		made.force = link.force;
		made.torque = link.torque;
		in.broken.push ( made );
		space_remove_joint ( in, j );

	}

}

void physics::space_sleep ( space& in ) {

	if ( !in.settings.sleeping )
		return;

	int32_t count = in.bodies.count ( );

	in.room.island_rest.fill ( count, FRAMES_HUGE );

	for ( int32_t i = 0; i < count; i++ ) {

		const body& one = in.bodies [ i ];

		if ( one.alive && one.kind == body_kind::DYNAMIC && !one.sleeping ) {

			int32_t root = space_island_root ( in, i );

			in.room.island_rest [ root ] = stock::min ( in.room.island_rest [ root ], one.can_sleep ? one.sleep_time : 0.0f );

		}

	}

	for ( const contact& touch : in.contacts ) {

		if ( !touch.touching || touch.sensor )
			continue;

		const body& a = in.bodies [ touch.a ];
		const body& b = in.bodies [ touch.b ];

		if ( touch.driven )
			in.room.island_rest [ space_island_root ( in, a.kind == body_kind::DYNAMIC ? touch.a : touch.b ) ] = 0.0f;

		if ( a.kind == body_kind::KINEMATIC && b.kind == body_kind::DYNAMIC && ( stock::length_squared ( a.velocity ) > 0.0f || stock::length_squared ( a.angular_velocity ) > 0.0f ) )
			in.room.island_rest [ space_island_root ( in, touch.b ) ] = 0.0f;

		if ( b.kind == body_kind::KINEMATIC && a.kind == body_kind::DYNAMIC && ( stock::length_squared ( b.velocity ) > 0.0f || stock::length_squared ( b.angular_velocity ) > 0.0f ) )
			in.room.island_rest [ space_island_root ( in, touch.a ) ] = 0.0f;

	}

	for ( const joint& link : in.joints ) {

		if ( !link.alive || !joints_drives ( link, in.bodies [ link.a ], in.bodies [ link.b ] ) )
			continue;

		if ( in.bodies [ link.a ].kind == body_kind::DYNAMIC )
			in.room.island_rest [ space_island_root ( in, link.a ) ] = 0.0f;

		if ( in.bodies [ link.b ].kind == body_kind::DYNAMIC )
			in.room.island_rest [ space_island_root ( in, link.b ) ] = 0.0f;

	}

	waking_unsettled ( in );

	for ( int32_t i = 0; i < count; i++ ) {

		body& one = in.bodies [ i ];

		if ( !one.alive || one.kind != body_kind::DYNAMIC || one.sleeping || in.room.island_rest [ space_island_root ( in, i ) ] < in.settings.sleep_after )
			continue;

		one.sleeping = true;
		one.velocity = { 0.0f, 0.0f, 0.0f };
		one.angular_velocity = { 0.0f, 0.0f, 0.0f };

	}

}

uint64_t physics::space_hash ( const space& in ) {

	uint64_t hash = stock::hash_of ( static_cast < uint64_t > ( in.steps ) );

	for ( const body& one : in.bodies ) {

		if ( !one.alive )
			continue;

		const float values [ 14 ] = { one.place.position.x, one.place.position.y, one.place.position.z, one.place.rotation.x, one.place.rotation.y, one.place.rotation.z, one.place.rotation.w, one.velocity.x, one.velocity.y, one.velocity.z, one.angular_velocity.x, one.angular_velocity.y, one.angular_velocity.z, one.sleep_time };
		const uint64_t facts [ 2 ] = { one.key, static_cast < uint64_t > ( one.sleeping ? 1 : 0 ) | ( static_cast < uint64_t > ( one.kind ) << 1 ) };

		hash = stock::hash_bytes ( facts, 16, hash );
		hash = stock::hash_bytes ( values, 56, hash );

		if ( bodies_far ( one ) )
			hash = stock::hash_bytes ( &one.block, 12, hash );

	}

	for ( const contact& touch : in.contacts ) {

		const uint64_t keys [ 3 ] = { touch.key_a, touch.key_b, static_cast < uint64_t > ( touch.found.count ) | ( touch.touching ? 256u : 0u ) };

		hash = stock::hash_bytes ( keys, 24, hash );

		if ( touch.part != SPACE_NONE )
			hash = stock::hash_bytes ( &touch.part, 8, hash );

		for ( int32_t k = 0; k < touch.found.count; k++ ) {

			const manifold_point& point = touch.found.points [ k ];
			const float values [ 7 ] = { point.point.x, point.point.y, point.point.z, point.separation, point.normal_impulse, point.tangent_impulse [ 0 ], point.tangent_impulse [ 1 ] };

			hash = stock::hash_bytes ( values, 28, hash );
			hash = stock::hash_bytes ( &point.id, 4, hash );

		}

	}

	for ( const joint& link : in.joints ) {

		if ( !link.alive )
			continue;

		hash = stock::hash_bytes ( &link.key, 8, hash );
		hash = stock::hash_bytes ( static_cast < const joint_memory* > ( &link ), sizeof ( joint_memory ), hash );

	}

	return hash;

}

void physics::space_save_joints ( const space& in, stock::list < uint8_t >& out ) {

	static_assert ( sizeof ( joint_memory ) == SPACE_JOINT_BYTES - 8, "a joint record is its key and 32 floats with no padding" );

	stock::list < space_key > keys = space_joint_keys ( in );

	out.clear ( );
	out.reserve ( keys.count ( ) * SPACE_JOINT_BYTES );

	for ( const space_key& one : keys ) {

		const joint_memory& kept = in.joints [ one.index ];

		out.add ( reinterpret_cast < const uint8_t* > ( &one.key ), 8 );
		out.add ( reinterpret_cast < const uint8_t* > ( &kept ), sizeof ( joint_memory ) );

	}

}

bool physics::space_load_joints ( space& in, const uint8_t* bytes, int32_t size ) {

	if ( size < 0 || size % SPACE_JOINT_BYTES != 0 || ( size > 0 && !bytes ) )
		return false;

	stock::list < space_key > keys = space_joint_keys ( in );

	for ( int32_t at = 0; at < size; at += SPACE_JOINT_BYTES ) {

		uint64_t key = 0;

		stock::bytes_copy ( &key, bytes + at, 8 );

		int32_t found = space_find_key ( keys, key );

		if ( found >= 0 )
			stock::bytes_copy ( static_cast < joint_memory* > ( &in.joints [ found ] ), bytes + at + 8, sizeof ( joint_memory ) );

	}

	return true;

}

stock::list < physics::space_key > physics::space_joint_keys ( const space& in ) {

	stock::list < space_key > keys;

	for ( int32_t j = 0; j < in.joints.count ( ); j++ )
		if ( in.joints [ j ].alive )
			keys.push ( space_key { in.joints [ j ].key, j } );

	space_sort_keys ( keys );

	return keys;

}

void physics::space_sort_keys ( stock::list < space_key >& keys ) {

	stock::sort_stable ( keys, [ ] ( const space_key& x, const space_key& y ) {

		return x.key < y.key;

	} );

}

int32_t physics::space_find_key ( const stock::list < space_key >& keys, uint64_t key ) {

	int32_t at = stock::count_below ( keys, [ & ] ( const space_key& one ) {

		return one.key < key;

	} );

	return at < keys.count ( ) && keys [ at ].key == key ? keys [ at ].index : SPACE_NONE;

}

void physics::space_save_contacts ( const space& in, stock::list < uint8_t >& out ) {

	static_assert ( sizeof ( manifold ) == 160, "a manifold is 160 bytes with no padding" );

	out.clear ( );
	out.reserve ( in.contacts.count ( ) * SPACE_RECORD_BYTES );

	for ( const contact& touch : in.contacts ) {

		const uint8_t flags [ 2 ] = { static_cast < uint8_t > ( touch.touching ? 1 : 0 ), space_contact_flags ( touch ) };

		out.add ( reinterpret_cast < const uint8_t* > ( &touch.key_a ), 8 );
		out.add ( reinterpret_cast < const uint8_t* > ( &touch.key_b ), 8 );
		out.add ( reinterpret_cast < const uint8_t* > ( &touch.found ), 160 );
		out.add ( flags, 2 );

		if ( touch.part != SPACE_NONE )
			out.add ( reinterpret_cast < const uint8_t* > ( &touch.part ), 8 );

		if ( space_contact_flags ( touch ) & SPACE_RECORD_BLOCK )
			out.add ( reinterpret_cast < const uint8_t* > ( &touch.block ), 12 );

	}

}

uint8_t physics::space_contact_flags ( const contact& touch ) {

	return static_cast < uint8_t > ( ( touch.sensor ? SPACE_RECORD_SENSOR : 0 ) | ( touch.part != SPACE_NONE ? SPACE_RECORD_PART : 0 ) | ( stock::length_squared ( touch.block ) > 0.0f ? SPACE_RECORD_BLOCK : 0 ) );

}

int32_t physics::space_record_size ( const uint8_t* bytes, int32_t left ) {

	if ( left < SPACE_RECORD_BYTES )
		return 0;

	int32_t size = SPACE_RECORD_BYTES + ( ( bytes [ 177 ] & SPACE_RECORD_PART ) ? 8 : 0 ) + ( ( bytes [ 177 ] & SPACE_RECORD_BLOCK ) ? 12 : 0 );

	return left < size ? 0 : size;

}

physics::contact physics::space_record_contact ( const uint8_t* bytes ) {

	contact made;

	stock::bytes_copy ( &made.key_a, bytes, 8 );
	stock::bytes_copy ( &made.key_b, bytes + 8, 8 );
	stock::bytes_copy ( &made.found, bytes + 16, 160 );
	made.touching = bytes [ 176 ] != 0;
	made.sensor = ( bytes [ 177 ] & SPACE_RECORD_SENSOR ) != 0;

	if ( bytes [ 177 ] & SPACE_RECORD_PART )
		stock::bytes_copy ( &made.part, bytes + SPACE_RECORD_BYTES, 8 );

	if ( bytes [ 177 ] & SPACE_RECORD_BLOCK )
		stock::bytes_copy ( &made.block, bytes + SPACE_RECORD_BYTES + ( ( bytes [ 177 ] & SPACE_RECORD_PART ) ? 8 : 0 ), 12 );

	return made;

}

bool physics::space_holds_contacts ( const space& in, const uint8_t* bytes, int32_t size ) {

	for ( const contact& touch : in.contacts ) {

		int32_t taken = space_record_size ( bytes, size );

		if ( taken == 0 || in.bodies [ touch.a ].key != touch.key_a || in.bodies [ touch.b ].key != touch.key_b || !pieces_hold ( in, touch ) )
			return false;

		if ( !stock::bytes_equal ( &touch.key_a, bytes, 8 ) || !stock::bytes_equal ( &touch.key_b, bytes + 8, 8 ) || !stock::bytes_equal ( &touch.found, bytes + 16, 160 ) )
			return false;

		if ( bytes [ 176 ] != ( touch.touching ? 1 : 0 ) || bytes [ 177 ] != space_contact_flags ( touch ) || ( touch.part != SPACE_NONE && !stock::bytes_equal ( &touch.part, bytes + SPACE_RECORD_BYTES, 8 ) ) )
			return false;

		if ( ( bytes [ 177 ] & SPACE_RECORD_BLOCK ) && !stock::bytes_equal ( &touch.block, bytes + taken - 12, 12 ) )
			return false;

		bytes += taken;
		size -= taken;

	}

	return size == 0;

}

bool physics::space_load_contacts ( space& in, const uint8_t* bytes, int32_t size ) {

	if ( size < 0 || ( size > 0 && !bytes ) )
		return false;

	for ( int32_t at = 0; at < size; ) {

		int32_t taken = space_record_size ( bytes + at, size - at );

		if ( taken == 0 )
			return false;

		at += taken;

	}

	if ( space_holds_contacts ( in, bytes, size ) ) {

		for ( contact& touch : in.contacts )
			touching_mix ( in, touch );

		return true;

	}

	space_put_in_order ( in );
	in.contacts.clear ( );

	for ( int32_t at = 0; at < size; at += space_record_size ( bytes + at, size - at ) ) {

		contact made = space_record_contact ( bytes + at );

		made.a = space_find ( in, made.key_a );
		made.b = space_find ( in, made.key_b );

		if ( made.touching && ( made.a < 0 ) != ( made.b < 0 ) )
			space_wake ( in, made.a < 0 ? made.b : made.a );

		if ( made.a < 0 || made.b < 0 || made.found.count < 0 || made.found.count > MANIFOLDS_POINTS_MOST || !( made.key_a < made.key_b ) )
			continue;

		if ( !pieces_hold ( in, made ) )
			continue;

		touching_mix ( in, made );
		in.contacts.push ( made );

	}

	stock::sort_stable ( in.contacts, space_contact_before );

	return true;

}
#include "physics/dynamics/space/space.h"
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
	pose place;

	one = body ( );
	one.proxy = proxy;
	one.key = made.key != 0 ? made.key : in.next_key++;
	one.kind = made.kind;
	one.alive = true;
	one.can_sleep = made.can_sleep;
	one.sleeping = made.sleeping && made.kind == body_kind::DYNAMIC;
	one.sleep_time = made.sleep_time;
	one.has_shape = made.has_shape;
	one.locks = made.locks;
	one.plane = made.plane;
	one.collider = made.collider;
	one.linear_damping = made.linear_damping;
	one.angular_damping = made.angular_damping;
	one.gravity_scale = made.gravity_scale;
	bodies_mass ( one, space_hull_of ( in, one.collider ), made.mass );
	place.position = made.position;
	place.rotation = made.rotation;
	bodies_place ( one, place );

	if ( made.kind != body_kind::STATIC ) {

		one.velocity = made.velocity;
		one.angular_velocity = made.angular_velocity;

	}

	space_update_box ( in, index );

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

	if ( one->proxy != TREE_NONE )
		tree_remove ( from.broad, one->proxy );

	*one = body ( );
	from.free_bodies.push ( index );

	return true;

}

physics::body* physics::space_body ( space& in, int32_t index ) {

	return index >= 0 && index < in.bodies.count ( ) && in.bodies [ index ].alive ? &in.bodies [ index ] : nullptr;

}

const physics::body* physics::space_body ( const space& in, int32_t index ) {

	return index >= 0 && index < in.bodies.count ( ) && in.bodies [ index ].alive ? &in.bodies [ index ] : nullptr;

}

int32_t physics::space_find ( const space& in, uint64_t key ) {

	for ( int32_t i = 0; i < in.bodies.count ( ); i++ )
		if ( in.bodies [ i ].alive && in.bodies [ i ].key == key )
			return i;

	return SPACE_NONE;

}

int32_t physics::space_count ( const space& in ) {

	return in.bodies.count ( ) - in.free_bodies.count ( );

}

void physics::space_set_pose ( space& in, int32_t index, const pose& place ) {

	body* one = space_body ( in, index );

	if ( !one )
		return;

	bodies_place ( *one, place );
	space_update_box ( in, index );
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
	bool apart = made.kind == joint_kind::DISTANCE || made.kind == joint_kind::SPRING;
	stock::vector3 anchor_b = apart ? made.anchor_b : made.anchor;
	stock::quaternion frame = joints_facing ( made.axis, made.side );

	one = joint ( );
	static_cast < joint_traits& > ( one ) = made;
	joints_set_axes ( one );
	one.alive = true;
	one.key = made.key != 0 ? made.key : into.next_key++;
	one.a = bodies [ 0 ];
	one.b = bodies [ 1 ];
	one.local_anchor_a = pose_point_back ( a->place, made.anchor );
	one.local_anchor_b = pose_point_back ( b->place, anchor_b );
	one.frame_a = stock::normalize ( stock::conjugate ( a->place.rotation ) * frame );
	one.frame_b = stock::normalize ( stock::conjugate ( b->place.rotation ) * frame );
	one.length = made.length >= 0.0f ? made.length : stock::length ( anchor_b - made.anchor );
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

void physics::space_update_box ( space& in, int32_t index ) {

	body& one = in.bodies [ index ];

	if ( !one.has_shape ) {

		if ( one.proxy != TREE_NONE )
			tree_remove ( in.broad, one.proxy );

		one.proxy = TREE_NONE;
		one.box = bounds_around ( one.place.position );

		return;

	}

	one.box = bounds_grow ( shapes_bounds ( one.collider, space_hull_of ( in, one.collider ), one.place ), in.settings.speculative );

	if ( one.proxy == TREE_NONE )
		one.proxy = tree_insert ( in.broad, bounds_grow ( one.box, in.settings.margin ), index );
	else
		tree_move ( in.broad, one.proxy, one.box, in.settings.margin );

}

bool physics::space_queries ( const body& one ) {

	return one.alive && one.has_shape && one.kind != body_kind::STATIC && !one.sleeping;

}

bool physics::space_pair_allowed ( const space& in, int32_t a, int32_t b ) {

	const body& first = in.bodies [ a ];
	const body& second = in.bodies [ b ];

	if ( !first.has_shape || !second.has_shape || ( first.collider.sensor && second.collider.sensor ) )
		return false;

	if ( first.kind != body_kind::DYNAMIC && second.kind != body_kind::DYNAMIC ) {

		bool watched = ( first.collider.sensor && second.kind == body_kind::KINEMATIC ) || ( second.collider.sensor && first.kind == body_kind::KINEMATIC );

		if ( !watched )
			return false;

	}

	uint32_t layer_a = first.collider.layer % SHAPES_LAYERS;
	uint32_t layer_b = second.collider.layer % SHAPES_LAYERS;

	if ( ( ( in.settings.layers [ layer_a ] >> layer_b ) & 1u ) == 0 || ( ( in.settings.layers [ layer_b ] >> layer_a ) & 1u ) == 0 )
		return false;

	uint64_t wanted = space_pair_key ( a, b );
	int32_t at = stock::count_below ( in.apart, [ & ] ( uint64_t key ) {

		return key < wanted;

	} );

	return at == in.apart.count ( ) || in.apart [ at ] != wanted;

}

uint64_t physics::space_pair_key ( int32_t a, int32_t b ) {

	return ( static_cast < uint64_t > ( static_cast < uint32_t > ( stock::min ( a, b ) ) ) << 32 ) | static_cast < uint64_t > ( static_cast < uint32_t > ( stock::max ( a, b ) ) );

}

void physics::space_find_apart ( space& in ) {

	in.apart.clear ( );

	for ( const joint& link : in.joints )
		if ( link.alive && !link.collide )
			in.apart.push ( space_pair_key ( link.a, link.b ) );

	stock::sort_stable ( in.apart, [ ] ( uint64_t x, uint64_t y ) {

		return x < y;

	} );

}

bool physics::space_pair_before ( uint64_t a1, uint64_t b1, uint64_t a2, uint64_t b2 ) {

	return a1 < a2 || ( a1 == a2 && b1 < b2 );

}

void physics::space_step ( space& in, float step ) {

	if ( !( step > 0.0f ) )
		return;

	in.events.clear ( );
	in.broken.clear ( );
	space_find_pairs ( in );
	space_collide ( in );
	space_islands ( in );
	space_solve ( in, step );
	space_sleep ( in );
	in.steps++;

}

void physics::space_find_pairs ( space& in ) {

	in.pairs.clear ( );
	space_find_apart ( in );

	for ( int32_t i = 0; i < in.bodies.count ( ); i++ ) {

		const body& one = in.bodies [ i ];

		if ( !space_queries ( one ) )
			continue;

		in.found.clear ( );
		tree_query ( in.broad, one.box, in.found );

		for ( int32_t j : in.found ) {

			if ( j == i )
				continue;

			const body& other = in.bodies [ j ];

			if ( !other.alive || !bounds_overlap ( one.box, other.box ) )
				continue;

			if ( space_queries ( other ) && ( other.key < one.key || ( other.key == one.key && j < i ) ) )
				continue;

			if ( !space_pair_allowed ( in, i, j ) )
				continue;

			body_pair made;
			bool first = one.key < other.key || ( one.key == other.key && i < j );

			made.a = first ? i : j;
			made.b = first ? j : i;
			made.key_a = in.bodies [ made.a ].key;
			made.key_b = in.bodies [ made.b ].key;
			in.pairs.push ( made );

		}

	}

	stock::sort_stable ( in.pairs, [ ] ( const body_pair& x, const body_pair& y ) {

		return space_pair_before ( x.key_a, x.key_b, y.key_a, y.key_b ) || ( x.key_a == y.key_a && x.key_b == y.key_b && ( x.a < y.a || ( x.a == y.a && x.b < y.b ) ) );

	} );

}

void physics::space_collide ( space& in ) {

	int32_t i = 0;
	int32_t j = 0;

	in.fresh.clear ( );

	while ( i < in.pairs.count ( ) || j < in.contacts.count ( ) ) {

		bool take_pair = false;
		bool take_old = false;

		if ( j >= in.contacts.count ( ) ) {

			take_pair = true;

		} else if ( i >= in.pairs.count ( ) ) {

			take_old = true;

		} else {

			const body_pair& pair = in.pairs [ i ];
			const contact& old = in.contacts [ j ];

			if ( space_pair_before ( pair.key_a, pair.key_b, old.key_a, old.key_b ) ) {

				take_pair = true;

			} else if ( space_pair_before ( old.key_a, old.key_b, pair.key_a, pair.key_b ) ) {

				take_old = true;

			} else {

				take_pair = true;
				take_old = true;

			}

		}

		if ( take_pair ) {

			if ( i == 0 || in.pairs [ i - 1 ].key_a != in.pairs [ i ].key_a || in.pairs [ i - 1 ].key_b != in.pairs [ i ].key_b )
				space_collide_pair ( in, in.pairs [ i ], take_old ? &in.contacts [ j ] : nullptr );

			i++;

			if ( take_old )
				j++;

			continue;

		}

		const contact& old = in.contacts [ j ];
		const body* a = space_body ( in, old.a );
		const body* b = space_body ( in, old.b );
		bool kept = a && b && a->key == old.key_a && b->key == old.key_b && a->has_shape && b->has_shape && !space_queries ( *a ) && !space_queries ( *b );

		if ( kept ) {

			in.fresh.push ( old );

		} else if ( old.touching ) {

			contact_event ended;

			ended.a = old.a;
			ended.b = old.b;
			ended.key_a = old.key_a;
			ended.key_b = old.key_b;
			ended.begin = false;
			ended.sensor = old.sensor;
			ended.normal = old.found.normal;
			ended.point = old.found.count > 0 ? old.found.points [ 0 ].point : stock::vector3 ( );
			in.events.push ( ended );

		}

		j++;

	}

	stock::swap ( in.contacts, in.fresh );

}

void physics::space_collide_pair ( space& in, const body_pair& pair, const contact* before ) {

	const body& a = in.bodies [ pair.a ];
	const body& b = in.bodies [ pair.b ];
	contact made;

	made.a = pair.a;
	made.b = pair.b;
	made.key_a = pair.key_a;
	made.key_b = pair.key_b;
	made.sensor = a.collider.sensor || b.collider.sensor;
	made.friction = contacts_mix_friction ( a.collider.friction, b.collider.friction );
	made.restitution = contacts_mix_restitution ( a.collider.restitution, b.collider.restitution );
	manifolds_collide ( a.collider, space_hull_of ( in, a.collider ), bodies_shape_pose ( a ), b.collider, space_hull_of ( in, b.collider ), bodies_shape_pose ( b ), in.settings.speculative, in.room, made.found );

	float deepest = FRAMES_HUGE;

	for ( int32_t k = 0; k < made.found.count; k++ )
		deepest = stock::min ( deepest, made.found.points [ k ].separation );

	made.touching = made.found.count > 0 && deepest <= ( made.sensor ? 0.0f : MANIFOLDS_SLOP );

	if ( before && !made.sensor ) {

		for ( int32_t k = 0; k < made.found.count; k++ ) {

			manifold_point& point = made.found.points [ k ];

			for ( int32_t o = 0; o < before->found.count; o++ ) {

				const manifold_point& old = before->found.points [ o ];

				if ( old.id != point.id )
					continue;

				point.normal_impulse = old.normal_impulse;
				point.tangent_impulse [ 0 ] = old.tangent_impulse [ 0 ];
				point.tangent_impulse [ 1 ] = old.tangent_impulse [ 1 ];

				break;

			}

		}

	}

	bool was = before && before->touching;

	if ( made.touching != was ) {

		contact_event change;

		change.a = made.a;
		change.b = made.b;
		change.key_a = made.key_a;
		change.key_b = made.key_b;
		change.begin = made.touching;
		change.sensor = made.sensor;
		change.normal = made.found.normal;

		if ( made.found.count > 0 ) {

			stock::vector3 at = made.found.points [ 0 ].point;
			stock::vector3 rate_a = a.velocity + stock::cross ( a.angular_velocity, at - a.center );
			stock::vector3 rate_b = b.velocity + stock::cross ( b.angular_velocity, at - b.center );

			stock::vector3 relative = rate_b - rate_a;
			float along = stock::dot ( made.found.normal, relative );

			change.point = at;
			change.speed = -along;
			change.sliding = stock::length ( relative - made.found.normal * along );

		} else if ( before && before->found.count > 0 ) {

			change.point = before->found.points [ 0 ].point;

		}

		in.events.push ( change );

	}

	if ( made.found.count > 0 )
		in.fresh.push ( made );

}

int32_t physics::space_island_root ( space& in, int32_t index ) {

	int32_t at = index;

	while ( in.islands [ at ] != at ) {

		in.islands [ at ] = in.islands [ in.islands [ at ] ];
		at = in.islands [ at ];

	}

	return at;

}

void physics::space_island_join ( space& in, int32_t a, int32_t b ) {

	int32_t first = space_island_root ( in, a );
	int32_t second = space_island_root ( in, b );

	if ( first == second )
		return;

	if ( in.bodies [ first ].key < in.bodies [ second ].key || ( in.bodies [ first ].key == in.bodies [ second ].key && first < second ) )
		in.islands [ second ] = first;
	else
		in.islands [ first ] = second;

}

void physics::space_islands ( space& in ) {

	int32_t count = in.bodies.count ( );

	in.islands.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		in.islands [ i ] = i;

	for ( const contact& touch : in.contacts )
		if ( touch.touching && !touch.sensor && in.bodies [ touch.a ].kind == body_kind::DYNAMIC && in.bodies [ touch.b ].kind == body_kind::DYNAMIC )
			space_island_join ( in, touch.a, touch.b );

	for ( const joint& link : in.joints )
		if ( link.alive && in.bodies [ link.a ].kind == body_kind::DYNAMIC && in.bodies [ link.b ].kind == body_kind::DYNAMIC )
			space_island_join ( in, link.a, link.b );

	in.island_awake.fill ( count, 0 );

	for ( int32_t i = 0; i < count; i++ )
		if ( in.bodies [ i ].alive && in.bodies [ i ].kind == body_kind::DYNAMIC && !in.bodies [ i ].sleeping )
			in.island_awake [ space_island_root ( in, i ) ] = 1;

	auto moving = [ ] ( const body& one ) {

		return one.kind == body_kind::KINEMATIC && ( stock::length_squared ( one.velocity ) > 0.0f || stock::length_squared ( one.angular_velocity ) > 0.0f );

	};

	for ( const contact& touch : in.contacts ) {

		if ( !touch.touching || touch.sensor )
			continue;

		const body& a = in.bodies [ touch.a ];
		const body& b = in.bodies [ touch.b ];

		if ( moving ( a ) && b.kind == body_kind::DYNAMIC )
			in.island_awake [ space_island_root ( in, touch.b ) ] = 1;

		if ( moving ( b ) && a.kind == body_kind::DYNAMIC )
			in.island_awake [ space_island_root ( in, touch.a ) ] = 1;

	}

	for ( const joint& link : in.joints ) {

		if ( !link.alive )
			continue;

		if ( moving ( in.bodies [ link.a ] ) && in.bodies [ link.b ].kind == body_kind::DYNAMIC )
			in.island_awake [ space_island_root ( in, link.b ) ] = 1;

		if ( moving ( in.bodies [ link.b ] ) && in.bodies [ link.a ].kind == body_kind::DYNAMIC )
			in.island_awake [ space_island_root ( in, link.a ) ] = 1;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		body& one = in.bodies [ i ];

		if ( one.alive && one.kind == body_kind::DYNAMIC && one.sleeping && in.island_awake [ space_island_root ( in, i ) ] ) {

			one.sleeping = false;
			one.sleep_time = 0.0f;

		}

	}

}

void physics::space_solve ( space& in, float step ) {

	int32_t rounds = in.settings.substeps;
	float small = step / static_cast < float > ( rounds );
	float inverse = 1.0f / small;
	motion fixed;

	fixed.inverse_inertia = stock::diagonal ( { 0.0f, 0.0f, 0.0f } );
	in.motions.clear ( );
	in.motions.push ( fixed );

	for ( int32_t i = 0; i < in.bodies.count ( ); i++ ) {

		body& one = in.bodies [ i ];

		one.motion = BODIES_FIXED;

		if ( !one.alive || one.kind == body_kind::STATIC || one.sleeping )
			continue;

		motion made = bodies_motion ( one );

		made.body = i;
		one.motion = in.motions.count ( );
		in.motions.push ( made );

	}

	float hertz = stock::min ( in.settings.contact_hertz, 0.25f * inverse );
	softness soft = frames_soft ( hertz, in.settings.contact_damping, small );
	softness stiff = frames_soft ( 2.0f * hertz, in.settings.contact_damping, small );
	softness bound = frames_soft ( in.settings.joint_hertz, in.settings.joint_damping, small );

	auto active = [ ] ( const body& one ) {

		return one.kind == body_kind::DYNAMIC && one.motion != BODIES_FIXED;

	};

	in.constraints.clear ( );

	for ( int32_t c = 0; c < in.contacts.count ( ); c++ ) {

		const contact& touch = in.contacts [ c ];
		const body& a = in.bodies [ touch.a ];
		const body& b = in.bodies [ touch.b ];

		if ( touch.sensor || touch.found.count == 0 || !( active ( a ) || active ( b ) ) )
			continue;

		bool firm = !active ( a ) || !active ( b );

		in.constraints.push ( contact_constraint ( ) );
		contacts_prepare ( touch, c, a, b, in.motions, firm ? stiff : soft, in.constraints.back ( ) );

	}

	in.active_joints.clear ( );
	in.active_gears.clear ( );

	for ( int32_t j = 0; j < in.joints.count ( ); j++ ) {

		const joint& link = in.joints [ j ];

		if ( link.alive && ( active ( in.bodies [ link.a ] ) || active ( in.bodies [ link.b ] ) ) )
			( link.kind == joint_kind::GEAR ? in.active_gears : in.active_joints ).push ( j );

	}

	auto by_key = [ & ] ( int32_t x, int32_t y ) {

		return in.joints [ x ].key < in.joints [ y ].key || ( in.joints [ x ].key == in.joints [ y ].key && x < y );

	};

	stock::sort_stable ( in.active_joints, by_key );
	stock::sort_stable ( in.active_gears, by_key );

	for ( int32_t j : in.active_joints )
		joints_prepare ( in.joints [ j ], in.bodies [ in.joints [ j ].a ], in.bodies [ in.joints [ j ].b ], bound, small );

	for ( int32_t j : in.active_gears )
		gears_prepare ( in.joints [ j ], in.joints, in.bodies, in.motions, bound, small );

	auto solve_joints = [ & ] ( bool use_bias ) {

		for ( int32_t j : in.active_joints )
			joints_solve ( in.joints [ j ], in.motions, small, inverse, use_bias );

		for ( int32_t j : in.active_gears )
			gears_solve ( in.joints [ j ], in.joints, in.motions, use_bias );

	};

	for ( int32_t round = 0; round < rounds; round++ ) {

		space_integrate ( in, small );

		for ( int32_t j : in.active_joints )
			joints_warm ( in.joints [ j ], in.motions );

		for ( int32_t j : in.active_gears )
			gears_warm ( in.joints [ j ], in.joints, in.motions );

		for ( contact_constraint& one : in.constraints )
			contacts_warm ( one, in.motions );

		solve_joints ( true );

		for ( contact_constraint& one : in.constraints )
			contacts_solve ( one, in.motions, inverse, in.settings.push_most, true );

		for ( int32_t m = 1; m < in.motions.count ( ); m++ ) {

			motion& one = in.motions [ m ];

			one.delta_position = one.delta_position + one.velocity * small;
			one.delta_rotation = frames_integrate ( one.delta_rotation, one.angular_velocity, small );

		}

		solve_joints ( false );

		for ( contact_constraint& one : in.constraints )
			contacts_solve ( one, in.motions, inverse, in.settings.push_most, false );

	}

	for ( int32_t j : in.active_joints )
		joints_measure ( in.joints [ j ], in.motions, inverse );

	for ( int32_t j : in.active_gears )
		gears_measure ( in.joints [ j ], in.joints, inverse );

	for ( contact_constraint& one : in.constraints ) {

		contacts_bounce ( one, in.motions, in.settings.bounce_threshold );
		contacts_store ( one, in.contacts [ one.contact ] );

	}

	space_finish ( in, step );
	space_break ( in, in.active_joints );
	space_break ( in, in.active_gears );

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

void physics::space_integrate ( space& in, float step ) {

	stock::vector3 gravity = in.settings.gravity;
	float speed_most = in.settings.speed_most;
	float turn_most = SPACE_ROTATION_MOST / step;

	for ( int32_t m = 1; m < in.motions.count ( ); m++ ) {

		motion& one = in.motions [ m ];
		const body& owner = in.bodies [ one.body ];

		if ( owner.kind != body_kind::DYNAMIC )
			continue;

		float linear_keep = 1.0f / ( 1.0f + step * owner.linear_damping );
		float angular_keep = 1.0f / ( 1.0f + step * owner.angular_damping );
		stock::vector3 pull = owner.force + gravity * ( owner.mass * owner.gravity_scale );

		one.velocity = one.velocity * linear_keep + bodies_held ( one, one.inverse_mass * pull * step );
		one.angular_velocity = one.angular_velocity * angular_keep + one.inverse_inertia * owner.torque * step;

		float speed = stock::length ( one.velocity );

		if ( speed > speed_most )
			one.velocity = one.velocity * ( speed_most / speed );

		float spin = stock::length ( one.angular_velocity );

		if ( spin > turn_most )
			one.angular_velocity = one.angular_velocity * ( turn_most / spin );

	}

}

void physics::space_finish ( space& in, float step ) {

	for ( int32_t m = 1; m < in.motions.count ( ); m++ ) {

		const motion& state = in.motions [ m ];
		body& one = in.bodies [ state.body ];

		one.velocity = state.velocity;
		one.angular_velocity = state.angular_velocity;
		one.center = one.center + state.delta_position;
		one.place.rotation = stock::normalize ( state.delta_rotation * one.place.rotation );
		one.place.position = one.center - stock::rotate ( one.place.rotation, one.local_center );
		one.force = { 0.0f, 0.0f, 0.0f };
		one.torque = { 0.0f, 0.0f, 0.0f };

		if ( one.kind == body_kind::DYNAMIC ) {

			float speed = stock::length ( one.velocity ) + one.reach * stock::length ( one.angular_velocity );

			if ( !one.can_sleep || !one.has_shape || !in.settings.sleeping || speed > in.settings.sleep_speed )
				one.sleep_time = 0.0f;
			else
				one.sleep_time += step;

		}

		space_update_box ( in, state.body );

	}

}

void physics::space_sleep ( space& in ) {

	if ( !in.settings.sleeping )
		return;

	int32_t count = in.bodies.count ( );

	in.island_rest.fill ( count, FRAMES_HUGE );

	for ( int32_t i = 0; i < count; i++ ) {

		const body& one = in.bodies [ i ];

		if ( one.alive && one.kind == body_kind::DYNAMIC && !one.sleeping ) {

			int32_t root = space_island_root ( in, i );

			in.island_rest [ root ] = stock::min ( in.island_rest [ root ], one.can_sleep ? one.sleep_time : 0.0f );

		}

	}

	for ( const contact& touch : in.contacts ) {

		if ( !touch.touching || touch.sensor )
			continue;

		const body& a = in.bodies [ touch.a ];
		const body& b = in.bodies [ touch.b ];

		if ( a.kind == body_kind::KINEMATIC && b.kind == body_kind::DYNAMIC && ( stock::length_squared ( a.velocity ) > 0.0f || stock::length_squared ( a.angular_velocity ) > 0.0f ) )
			in.island_rest [ space_island_root ( in, touch.b ) ] = 0.0f;

		if ( b.kind == body_kind::KINEMATIC && a.kind == body_kind::DYNAMIC && ( stock::length_squared ( b.velocity ) > 0.0f || stock::length_squared ( b.angular_velocity ) > 0.0f ) )
			in.island_rest [ space_island_root ( in, touch.a ) ] = 0.0f;

	}

	for ( const joint& link : in.joints ) {

		if ( !link.alive || !link.motor || link.motor_speed == 0.0f || link.motor_most <= 0.0f )
			continue;

		if ( in.bodies [ link.a ].kind == body_kind::DYNAMIC )
			in.island_rest [ space_island_root ( in, link.a ) ] = 0.0f;

		if ( in.bodies [ link.b ].kind == body_kind::DYNAMIC )
			in.island_rest [ space_island_root ( in, link.b ) ] = 0.0f;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		body& one = in.bodies [ i ];

		if ( !one.alive || one.kind != body_kind::DYNAMIC || one.sleeping || in.island_rest [ space_island_root ( in, i ) ] < in.settings.sleep_after )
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

	}

	for ( const contact& touch : in.contacts ) {

		const uint64_t keys [ 3 ] = { touch.key_a, touch.key_b, static_cast < uint64_t > ( touch.found.count ) | ( touch.touching ? 256u : 0u ) };

		hash = stock::hash_bytes ( keys, 24, hash );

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

		const uint8_t flags [ 2 ] = { static_cast < uint8_t > ( touch.touching ? 1 : 0 ), static_cast < uint8_t > ( touch.sensor ? 1 : 0 ) };

		out.add ( reinterpret_cast < const uint8_t* > ( &touch.key_a ), 8 );
		out.add ( reinterpret_cast < const uint8_t* > ( &touch.key_b ), 8 );
		out.add ( reinterpret_cast < const uint8_t* > ( &touch.found ), 160 );
		out.add ( flags, 2 );

	}

}

bool physics::space_load_contacts ( space& in, const uint8_t* bytes, int32_t size ) {

	if ( size < 0 || size % SPACE_RECORD_BYTES != 0 || ( size > 0 && !bytes ) )
		return false;

	stock::list < space_key > keys;

	for ( int32_t i = 0; i < in.bodies.count ( ); i++ ) {

		if ( !in.bodies [ i ].alive )
			continue;

		space_key made;

		made.key = in.bodies [ i ].key;
		made.index = i;
		keys.push ( made );

	}

	space_sort_keys ( keys );
	in.contacts.clear ( );

	for ( int32_t at = 0; at < size; at += SPACE_RECORD_BYTES ) {

		contact made;

		stock::bytes_copy ( &made.key_a, bytes + at, 8 );
		stock::bytes_copy ( &made.key_b, bytes + at + 8, 8 );
		stock::bytes_copy ( &made.found, bytes + at + 16, 160 );
		made.touching = bytes [ at + 176 ] != 0;
		made.sensor = bytes [ at + 177 ] != 0;
		made.a = space_find_key ( keys, made.key_a );
		made.b = space_find_key ( keys, made.key_b );

		if ( made.touching && ( made.a < 0 ) != ( made.b < 0 ) )
			space_wake ( in, made.a < 0 ? made.b : made.a );

		if ( made.a < 0 || made.b < 0 || made.found.count < 0 || made.found.count > MANIFOLDS_POINTS_MOST || !( made.key_a < made.key_b ) )
			continue;

		made.friction = contacts_mix_friction ( in.bodies [ made.a ].collider.friction, in.bodies [ made.b ].collider.friction );
		made.restitution = contacts_mix_restitution ( in.bodies [ made.a ].collider.restitution, in.bodies [ made.b ].collider.restitution );
		in.contacts.push ( made );

	}

	stock::sort_stable ( in.contacts, [ ] ( const contact& x, const contact& y ) {

		return space_pair_before ( x.key_a, x.key_b, y.key_a, y.key_b );

	} );

	return true;

}
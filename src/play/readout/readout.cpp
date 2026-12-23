#include "play/readout/readout.h"
#include "play/bodies/bodies.h"
#include "world/cells/cells.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "sdk/lathe/lathe.h"

void play::readout_take ( world::world& in, double step, readout& out ) {

	out = readout ( );
	readout_take_space ( in, false, step, out );
	readout_take_space ( in, true, step, out );

}

void play::readout_take_space ( world::world& in, bool flat, double step, readout& out ) {

	shared_reading shared ( in, flat );
	const shared_space& of = shared.of;
	const physics::space& space = of.space;
	stock::list < probing_room > rooms;
	stock::list < physics::contact > contacts;
	stock::list < int32_t > roots;
	stock::list < int32_t > named;
	stock::list < int32_t > rows;
	float each = readout_rate ( space, step );

	readout_rooms ( in, of, rooms );
	readout_contacts ( in, of, contacts );
	readout_islands ( space, contacts, roots );
	named.fill ( space.bodies.count ( ), -1 );
	rows.fill ( space.bodies.count ( ), -1 );

	for ( int32_t i = 0; i < space.bodies.count ( ); i++ ) {

		const physics::body& one = space.bodies [ i ];
		world::entity owner = readout_owner ( of, i );

		if ( !one.alive || !owner.valid ( ) )
			continue;

		readout_body& made = out.bodies.emplace ( );
		bool moves = one.kind == physics::body_kind::DYNAMIC;

		rows [ i ] = out.bodies.count ( ) - 1;
		made.one = owner;
		made.center = readout_there ( readout_near ( rooms [ one.frame ], one.block ), one.center );
		made.kind = one.kind;
		made.flat = flat;
		made.asleep = one.sleeping;
		made.mass = moves ? one.mass : 0.0f;
		made.speed = stock::length ( one.velocity );
		made.spin = stock::length ( one.angular_velocity );
		out.still += moves ? 0 : 1;
		out.asleep += moves && one.sleeping ? 1 : 0;
		out.awake += moves && !one.sleeping ? 1 : 0;

		if ( !moves )
			continue;

		int32_t& island = named [ readout_root ( roots, i ) ];

		if ( island < 0 )
			island = out.islands++;

		made.island = island;

	}

	out.pairs += contacts.count ( );

	for ( const physics::contact& touch : contacts ) {

		if ( !touch.touching )
			continue;

		readout_contact& made = out.contacts.emplace ( );
		stock::vector3 middle;
		stock::vector3 rubbing;

		made.a = readout_owner ( of, touch.a );
		made.b = readout_owner ( of, touch.b );
		made.flat = flat;
		made.sensor = touch.sensor;
		made.points = touch.found.count;

		for ( int32_t p = 0; p < touch.found.count; p++ ) {

			const physics::manifold_point& point = touch.found.points [ p ];

			middle = middle + point.point / static_cast < float > ( touch.found.count );
			made.depth = stock::max ( made.depth, -point.separation );
			made.force += point.normal_impulse * each;
			rubbing.x += point.tangent_impulse [ 0 ] * each;
			rubbing.y += point.tangent_impulse [ 1 ] * each;

		}

		probing_room room = readout_near ( rooms [ space.bodies [ touch.a ].frame ], touch.block );

		made.point = readout_there ( room, middle );
		made.normal = stock::rotate ( room.turn, touch.found.normal );
		made.rubbing = stock::length ( rubbing );

		const int32_t sides [ 2 ] = { touch.a, touch.b };

		for ( int32_t side : sides ) {

			if ( rows [ side ] < 0 )
				continue;

			out.bodies [ rows [ side ] ].touching++;
			out.bodies [ rows [ side ] ].force += made.force;

		}

	}

	for ( const shared_joint& kept : of.joints ) {

		readout_joint& made = out.joints.emplace ( );
		float most = kept.made.strength;
		float turn_most = kept.made.turn_strength;
		lathe::joint_3d solid;
		lathe::joint_2d plane;

		made.one = kept.one;
		made.a = kept.body;
		made.b = kept.to;
		made.flat = flat;
		made.broken = kept.broken;

		if ( !flat && world::cells_read ( in, kept.one, in.types.joint_3d, solid ) ) {

			made.force = solid.force;
			made.torque = solid.torque;

		} else if ( flat && world::cells_read ( in, kept.one, in.types.joint_2d, plane ) ) {

			made.force = plane.force;
			made.torque = plane.torque;

		}

		if ( most > 0.0f || turn_most > 0.0f )
			made.used = stock::max ( most > 0.0f ? made.force / most : 0.0f, turn_most > 0.0f ? made.torque / turn_most : 0.0f );

	}

}

void play::readout_rooms ( const world::world& in, const shared_space& of, stock::list < probing_room >& out ) {

	stock::list < probing_room > found;

	probing_rooms ( in, of, found );
	out.clear ( );
	out.resize ( of.frames.count ( ) + 1 );

	for ( const probing_room& room : found )
		out [ room.frame ] = room;

}

float play::readout_rate ( const physics::space& space, double step ) {

	return step > 0.0 ? static_cast < float > ( static_cast < double > ( space.settings.substeps ) / step ) : 0.0f;

}

void play::readout_contacts ( const world::world& in, const shared_space& of, stock::list < physics::contact >& out ) {

	stock::list < physics::space_key > keys;
	int32_t size = 0;
	const uint8_t* saved = bodies_saved ( in, of.flat ? BODIES_CONTACTS_2D : BODIES_CONTACTS_3D, size );

	for ( int32_t i = 0; i < of.space.bodies.count ( ); i++ )
		if ( of.space.bodies [ i ].alive )
			keys.push ( { of.space.bodies [ i ].key, i } );

	stock::sort_stable ( keys, [ ] ( const physics::space_key& a, const physics::space_key& b ) {

		return a.key < b.key;

	} );

	for ( int32_t at = 0; at < size; at += physics::space_record_size ( saved + at, size - at ) ) {

		physics::contact made = physics::space_record_contact ( saved + at );

		made.a = physics::space_find_key ( keys, made.key_a );
		made.b = physics::space_find_key ( keys, made.key_b );

		if ( made.a >= 0 && made.b >= 0 )
			out.push ( made );

	}

}

void play::readout_islands ( const physics::space& space, const stock::list < physics::contact >& contacts, stock::list < int32_t >& out ) {

	auto moves = [ & ] ( int32_t body ) {

		return body >= 0 && space.bodies [ body ].kind == physics::body_kind::DYNAMIC;

	};

	out.resize ( space.bodies.count ( ) );

	for ( int32_t i = 0; i < out.count ( ); i++ )
		out [ i ] = i;

	for ( const physics::contact& touch : contacts )
		if ( touch.touching && !touch.sensor && moves ( touch.a ) && moves ( touch.b ) )
			readout_join ( out, touch.a, touch.b );

	for ( const physics::joint& link : space.joints )
		if ( link.alive && moves ( link.a ) && moves ( link.b ) )
			readout_join ( out, link.a, link.b );

}

void play::readout_join ( stock::list < int32_t >& roots, int32_t a, int32_t b ) {

	int32_t first = readout_root ( roots, a );
	int32_t second = readout_root ( roots, b );

	roots [ stock::max ( first, second ) ] = stock::min ( first, second );

}

int32_t play::readout_root ( stock::list < int32_t >& roots, int32_t at ) {

	while ( roots [ at ] != at ) {

		roots [ at ] = roots [ roots [ at ] ];
		at = roots [ at ];

	}

	return at;

}

play::probing_room play::readout_near ( const probing_room& room, stock::vector3 block ) {

	probing_room made = room;

	made.place = readout_there ( room, block );

	return made;

}

stock::vector3d play::readout_there ( const probing_room& room, stock::vector3 point ) {

	return stock::offset ( room.place, stock::rotate ( room.turn, point ) );

}

world::entity play::readout_owner ( const shared_space& of, int32_t body ) {

	return body >= 0 && body < of.owners.count ( ) ? of.owners [ body ] : world::entity ( );

}

const float* play::readout_color ( const physics::body& one, int32_t island, bool islands ) {

	if ( one.kind == physics::body_kind::STATIC )
		return readout_still;

	if ( one.kind == physics::body_kind::KINEMATIC )
		return readout_carried;

	if ( islands )
		return readout_hues [ island % READOUT_HUES ];

	return one.sleeping ? readout_asleep : readout_awake;

}

float play::readout_length ( float force ) {

	return force > 0.0f ? READOUT_ARROW * stock::log2 ( 1.0f + force ) : 0.0f;

}

void play::readout_lines ( world::world& in, bool flat, double step, uint32_t shown, stock::list < readout_line >& out ) {

	shared_reading shared ( in, flat );
	const shared_space& of = shared.of;
	const physics::space& space = of.space;
	stock::list < probing_room > rooms;
	stock::list < physics::contact > contacts;
	stock::list < stock::vector3d > outline;
	stock::list < int32_t > roots;
	float each = readout_rate ( space, step );

	out.clear ( );
	readout_rooms ( in, of, rooms );
	readout_contacts ( in, of, contacts );

	if ( shown & READOUT_ISLANDS )
		readout_islands ( space, contacts, roots );

	auto take = [ & ] ( const float* color ) {

		for ( int32_t i = 0; i + 1 < outline.count ( ) && out.count ( ) < READOUT_LINES_MOST; i += 2 )
			out.push ( { outline [ i ], outline [ i + 1 ], color } );

		outline.clear ( );

	};

	for ( int32_t i = 0; i < space.bodies.count ( ) && out.count ( ) < READOUT_LINES_MOST; i++ ) {

		const physics::body& one = space.bodies [ i ];

		if ( !one.alive )
			continue;

		const probing_room& room = rooms [ one.frame ];
		probing_room near = readout_near ( room, one.block );

		if ( shown & ( READOUT_SHAPES | READOUT_ISLANDS ) && one.has_shape )
			readout_shape_lines ( space, one, room, outline );

		take ( readout_color ( one, roots.empty ( ) ? 0 : readout_root ( roots, i ), !roots.empty ( ) ) );

		if ( shown & READOUT_BOXES && one.has_shape )
			readout_box ( room, one.box, flat, outline );

		take ( readout_still );

		if ( shown & READOUT_CENTERS && one.kind == physics::body_kind::DYNAMIC )
			readout_cross ( near, one.center, READOUT_CROSS, flat, outline );

		take ( readout_center );

		if ( shown & READOUT_SPEEDS && !one.sleeping )
			readout_arrow ( near, one.center, one.velocity * READOUT_ARROW, flat, outline );

		take ( readout_speed );

	}

	for ( const physics::contact& touch : contacts ) {

		if ( !( shown & READOUT_CONTACTS ) || !touch.touching )
			continue;

		probing_room room = readout_near ( rooms [ space.bodies [ touch.a ].frame ], touch.block );

		for ( int32_t p = 0; p < touch.found.count; p++ ) {

			const physics::manifold_point& point = touch.found.points [ p ];

			readout_cross ( room, point.point, READOUT_CROSS * 0.5f, flat, outline );
			readout_arrow ( room, point.point, touch.found.normal * readout_length ( point.normal_impulse * each ), flat, outline );

		}

		take ( touch.sensor ? readout_asleep : readout_touch );

	}

	for ( const physics::joint& link : space.joints ) {

		if ( !( shown & READOUT_JOINTS ) || !link.alive )
			continue;

		const physics::body& a = space.bodies [ link.a ];
		const physics::body& b = space.bodies [ link.b ];
		probing_room near_a = readout_near ( rooms [ a.frame ], a.block );
		probing_room near_b = readout_near ( rooms [ b.frame ], b.block );
		stock::vector3d first = readout_there ( near_a, physics::pose_point ( a.place, link.local_anchor_a ) );
		stock::vector3d second = readout_there ( near_b, physics::pose_point ( b.place, link.local_anchor_b ) );

		outline.push ( readout_there ( near_a, a.center ) );
		outline.push ( first );
		outline.push ( first );
		outline.push ( second );
		outline.push ( second );
		outline.push ( readout_there ( near_b, b.center ) );
		take ( readout_joined );

	}

}

void play::readout_shape_lines ( const physics::space& space, const physics::body& one, const probing_room& room, stock::list < stock::vector3d >& out ) {

	int32_t first = out.count ( );
	probing_room near = readout_near ( room, one.block );

	auto draw = [ & ] ( const physics::shape& form ) {

		const physics::mesh* ground = physics::space_mesh_of ( space, form );

		if ( ground && physics::meshes_count ( *ground ) > READOUT_FACES_MOST )
			readout_box ( near, physics::bodies_bounds ( one, one.block ), form.flat, out );
		else
			bodies_form_lines ( space, form, one.place, { }, out );

	};

	draw ( one.collider );

	if ( one.extras >= 0 )
		for ( const physics::shape& form : space.extras [ one.extras ] )
			draw ( form );

	for ( int32_t i = first; i < out.count ( ); i++ )
		out [ i ] = readout_there ( near, stock::relative ( out [ i ], { } ) );

}

void play::readout_arrow ( const probing_room& room, stock::vector3 from, stock::vector3 way, bool flat, stock::list < stock::vector3d >& out ) {

	float length = stock::length ( way );
	stock::vector3 sides [ 2 ];

	if ( !( length > 0.001f ) )
		return;

	physics::frames_tangents ( way / length, sides [ 0 ], sides [ 1 ] );

	if ( flat )
		sides [ 0 ] = { -way.y / length, way.x / length, 0.0f };

	stock::vector3 tip = from + way;
	stock::vector3 neck = from + way * 0.8f;

	out.push ( readout_there ( room, from ) );
	out.push ( readout_there ( room, tip ) );

	for ( int32_t s = 0; s < ( flat ? 1 : 2 ); s++ ) {

		out.push ( readout_there ( room, tip ) );
		out.push ( readout_there ( room, neck + sides [ s ] * length * 0.08f ) );
		out.push ( readout_there ( room, tip ) );
		out.push ( readout_there ( room, neck - sides [ s ] * length * 0.08f ) );

	}

}

void play::readout_cross ( const probing_room& room, stock::vector3 at, float size, bool flat, stock::list < stock::vector3d >& out ) {

	const stock::vector3 ways [ 3 ] = { { size, 0.0f, 0.0f }, { 0.0f, size, 0.0f }, { 0.0f, 0.0f, size } };

	for ( int32_t w = 0; w < ( flat ? 2 : 3 ); w++ ) {

		out.push ( readout_there ( room, at - ways [ w ] ) );
		out.push ( readout_there ( room, at + ways [ w ] ) );

	}

}

void play::readout_box ( const probing_room& room, const physics::bounds& box, bool flat, stock::list < stock::vector3d >& out ) {

	for ( int32_t axis = 0; axis < ( flat ? 2 : 3 ); axis++ ) {

		for ( int32_t c = 0; c < ( flat ? 2 : 4 ); c++ ) {

			bool ups [ 3 ] = { };

			ups [ ( axis + 1 ) % 3 ] = flat && axis == 1 ? false : ( c & 1 ) != 0;
			ups [ ( axis + 2 ) % 3 ] = flat && axis == 1 ? ( c & 1 ) != 0 : ( c & 2 ) != 0;

			stock::vector3 from = { ups [ 0 ] ? box.most.x : box.least.x, ups [ 1 ] ? box.most.y : box.least.y, flat ? 0.0f : ups [ 2 ] ? box.most.z : box.least.z };
			stock::vector3 to = from;

			( axis == 0 ? from.x : axis == 1 ? from.y : from.z ) = axis == 0 ? box.least.x : axis == 1 ? box.least.y : box.least.z;
			( axis == 0 ? to.x : axis == 1 ? to.y : to.z ) = axis == 0 ? box.most.x : axis == 1 ? box.most.y : box.most.z;
			out.push ( readout_there ( room, from ) );
			out.push ( readout_there ( room, to ) );

		}

	}

}
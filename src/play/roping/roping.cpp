#include "play/roping/roping.h"
#include "physics/dynamics/queries/queries.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/jointing/jointing.h"
#include "sdk/lathe/lathe.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::roping_follow ( const world::world& in, shared_space& of ) {

	int32_t size = 0;
	const uint8_t* bytes = bodies_saved ( in, of.flat ? BODIES_ROPES_2D : BODIES_ROPES_3D, size );

	if ( size == of.roped.count ( ) && stock::bytes_equal ( bytes, of.roped.data ( ), size ) )
		return;

	stock::list < strand > saved;

	for ( shared_rope& rope : of.ropes )
		roping_take_out ( of, rope );

	of.ropes.clear ( );
	of.roped.clear ( );
	of.roped.add ( bytes, size );
	strands_read ( in, of.flat, saved );

	for ( strand& one : saved ) {

		world::entity owner { static_cast < uint32_t > ( one.head.key >> 32 ), static_cast < uint32_t > ( one.head.key ) };
		shared_rope& rope = of.ropes.emplace ( );
		strand_settings how;

		rope.state = stock::move ( one );

		if ( !world::world_has ( in, owner, of.flat ? in.types.rope_2d : in.types.rope_3d ) )
			continue;

		strands_settings ( in, owner, of.flat, how );
		roping_place ( in, of, rope, owner, how );

	}

}

void play::roping_enter ( const world::world& in, shared_space& of ) {

	stock::list < world::entity > found;
	stock::list < shared_rope > before = stock::move ( of.ropes );
	int32_t next = 0;

	roping_gather ( in, of.flat, found );
	of.ropes.clear ( );

	for ( world::entity one : found ) {

		uint64_t key = bodies_key ( one );
		strand_settings how;

		strands_settings ( in, one, of.flat, how );

		while ( next < before.count ( ) && before [ next ].state.head.key < key )
			roping_let_go ( of, before [ next++ ] );

		bool known = next < before.count ( ) && before [ next ].state.head.key == key && before [ next ].state.head.count == how.pieces && of.space.bodies [ before [ next ].bodies [ 0 ] ].frame == enclosing_find ( of, enclosing_of ( in, one ) );
		shared_rope& rope = of.ropes.emplace ( );
		uint64_t set = strands_hash ( how );

		if ( known )
			rope = stock::move ( before [ next++ ] );
		else
			strands_start ( in, one, of.flat, how, rope.state );

		if ( !known || rope.state.head.set != set ) {

			if ( known && how.length > 0.0f )
				rope.state.head.length = how.length;

			for ( strand_piece& piece : rope.state.pieces ) {

				piece.flags &= ~STRANDS_ASLEEP;
				piece.sleep_time = 0.0f;

			}

			rope.state.head.set = set;
			roping_place ( in, of, rope, one, how );

		}

		bool fresh = how.cut_at >= 0.0f && roping_cut ( rope.state, how.cut_at );

		roping_join ( in, of, rope, one, how, fresh );

	}

	while ( next < before.count ( ) )
		roping_let_go ( of, before [ next++ ] );

}

void play::roping_leave ( world::world& in, shared_space& of ) {

	stock::list < strand > kept;

	for ( shared_rope& rope : of.ropes ) {

		roping_keep ( in, of, rope );
		kept.push ( rope.state );

	}

	of.space.parted.clear ( );
	strands_save ( in, of.flat, kept );

	int32_t size = 0;
	const uint8_t* bytes = bodies_saved ( in, of.flat ? BODIES_ROPES_2D : BODIES_ROPES_3D, size );

	of.roped.clear ( );
	of.roped.add ( bytes, size );

}

void play::roping_gather ( const world::world& in, bool flat, stock::list < world::entity >& out ) {

	int32_t type = flat ? in.types.rope_2d : in.types.rope_3d;

	for ( const world::table& rows : in.tables ) {

		if ( rows.rows == 0 || type < 0 || world::table_column_of ( rows, type ) == TABLE_NO_COLUMN || world::world_rests ( in, rows ) )
			continue;

		for ( int32_t c = 0; c < rows.chunks.count ( ); c++ )
			out.add ( world::table_entities ( rows, c ), rows.chunks [ c ].rows );

	}

	stock::sort_stable ( out, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

}

void play::roping_place ( const world::world& in, shared_space& of, shared_rope& rope, world::entity one, const strand_settings& how ) {

	physics::body_definition made;
	const strand& state = rope.state;

	made.frame = enclosing_index ( in, of, enclosing_of ( in, one ) );
	made.locks = of.flat ? BODIES_PLANE : 0u;
	made.mass = how.mass / static_cast < float > ( state.head.count );
	made.linear_damping = how.damping;
	made.angular_damping = how.damping;
	made.has_shape = how.collide;
	made.group = state.head.key;
	made.collider.kind = physics::shape_kind::CAPSULE;
	made.collider.radius = how.radius;
	made.collider.half_height = strands_half ( state ).y;
	made.collider.half.z = BODIES_FLAT_DEPTH;
	made.collider.flat = of.flat;
	made.collider.friction = how.friction;
	made.collider.layer = how.layer;

	for ( int32_t i = 0; i < state.head.count; i++ ) {

		const strand_piece& piece = state.pieces [ i ];

		made.key = BODIES_TILE_KEY | ( static_cast < uint64_t > ( one.index ) << 32 ) | ROPING_PIECE_KEY | static_cast < uint64_t > ( i );
		made.block = state.head.block;
		made.position = piece.position;
		made.rotation = piece.rotation;
		made.velocity = piece.velocity;
		made.angular_velocity = piece.spin;
		made.sleep_time = piece.sleep_time;
		made.sleeping = ( piece.flags & STRANDS_ASLEEP ) != 0;

		if ( i < rope.bodies.count ( ) )
			physics::space_set_body ( of.space, rope.bodies [ i ], made );
		else
			rope.bodies.push ( physics::space_add_body ( of.space, made ) );

	}

	of.owners.resize ( of.space.bodies.count ( ) );
	of.forms.resize ( of.space.bodies.count ( ) );

	for ( int32_t at : rope.bodies ) {

		of.owners [ at ] = one;
		of.forms [ at ] = shared_form ( );

	}

}

void play::roping_take_out ( shared_space& of, shared_rope& rope ) {

	for ( int32_t at : rope.bodies ) {

		of.owners [ at ] = world::entity ( );
		physics::space_remove_body ( of.space, at );

	}

	rope.bodies.clear ( );

}

void play::roping_let_go ( shared_space& of, shared_rope& rope ) {

	for ( uint64_t held : rope.state.head.held )
		if ( !jointing_ground_named ( held ) )
			physics::space_wake ( of.space, sharing_find ( of, world::entity { static_cast < uint32_t > ( held >> 32 ), static_cast < uint32_t > ( held ) } ) );

	roping_take_out ( of, rope );

}

bool play::roping_cut ( strand& of, float at ) {

	int32_t piece = stock::min ( static_cast < int32_t > ( at * static_cast < float > ( of.head.count ) + 0.5f ), of.head.count );
	uint32_t& flags = piece == of.head.count ? of.head.flags : of.pieces [ piece ].flags;

	if ( flags & STRANDS_CUT )
		return false;

	flags |= STRANDS_CUT;

	return true;

}

int32_t play::roping_holder ( const world::world& in, shared_space& of, world::entity one, int32_t frame, stock::vector3 block ) {

	for ( world::entity at = one; at.valid ( ); at = world::hierarchy_parent ( in, at ) ) {

		int32_t body = sharing_find ( of, at );

		if ( body != SPACE_NONE && of.space.bodies [ body ].frame == frame )
			return body;

	}

	return jointing_ground ( of, jointing_ground_key ( block ) );

}

void play::roping_join ( const world::world& in, shared_space& of, shared_rope& rope, world::entity one, const strand_settings& how, bool wake ) {

	physics::space& space = of.space;
	strand_head& head = rope.state.head;
	const world::entity ends [ 2 ] = { one, how.to };
	const stock::vector3 at [ 2 ] = { how.from_at, how.to_at };
	const bool cut [ 2 ] = { ( rope.state.pieces [ 0 ].flags & STRANDS_CUT ) != 0, ( head.flags & STRANDS_CUT ) != 0 };
	stock::vector3 half = strands_half ( rope.state );
	stock::vector3 anchors [ 2 ];
	int32_t holders [ 2 ] = { SPACE_NONE, SPACE_NONE };
	int32_t last = head.count - 1;
	int32_t frame = space.bodies [ rope.bodies [ 0 ] ].frame;
	world::entity within = enclosing_of ( in, one );

	for ( int32_t e = 0; e < 2; e++ ) {

		uint64_t held = 0;

		if ( world::entities_alive ( in.entities, ends [ e ] ) && !cut [ e ] ) {

			stock::vector3 point = strands_end ( in, within, ends [ e ], of.flat, head.block, at [ e ] );

			holders [ e ] = roping_holder ( in, of, ends [ e ], frame, head.block );
			held = space.bodies [ holders [ e ] ].key;
			anchors [ e ] = physics::pose_point_back ( physics::bodies_pose ( space.bodies [ holders [ e ] ], head.block ), point );
			wake = wake || ( space.bodies [ holders [ e ] ].kind != physics::body_kind::DYNAMIC && !stock::bytes_equal ( &head.ends [ e ], &point, sizeof ( point ) ) );
			head.ends [ e ] = point;

		}

		wake = wake || held != head.held [ e ];
		head.held [ e ] = held;

	}

	rope.joints = space.joints.count ( );
	rope.links.clear ( );

	if ( holders [ 0 ] != SPACE_NONE ) {

		const int32_t bodies [ 2 ] = { holders [ 0 ], rope.bodies [ 0 ] };
		const stock::vector3 points [ 2 ] = { anchors [ 0 ], -half };

		rope.links.push ( 0 );
		roping_link ( of, rope, how, 0, bodies, points, rope.state.pieces [ 0 ].memory );

	}

	for ( int32_t i = 1; i < head.count; i++ ) {

		const int32_t bodies [ 2 ] = { rope.bodies [ i - 1 ], rope.bodies [ i ] };
		const stock::vector3 points [ 2 ] = { half, -half };

		if ( rope.state.pieces [ i ].flags & STRANDS_CUT )
			continue;

		rope.links.push ( i );
		roping_link ( of, rope, how, i, bodies, points, rope.state.pieces [ i ].memory );

	}

	if ( holders [ 1 ] != SPACE_NONE ) {

		const int32_t bodies [ 2 ] = { rope.bodies [ last ], holders [ 1 ] };
		const stock::vector3 points [ 2 ] = { half, anchors [ 1 ] };

		rope.links.push ( head.count );
		roping_link ( of, rope, how, head.count, bodies, points, head.end_memory );

	}

	for ( int32_t e = 0; e < 2; e++ ) {

		int32_t holder = holders [ e ];

		if ( holder == SPACE_NONE )
			continue;

		if ( how.collide )
			roping_part ( of, rope, head.ends [ e ], e == 1 );

		if ( wake )
			physics::space_wake ( space, holder );

		for ( int32_t i = 0; how.collide && space.bodies [ holder ].has_shape && i < head.count; i++ )
			space.parted.push ( physics::space_pair_key ( holder, rope.bodies [ i ] ) );

	}

	for ( int32_t i = 0; wake && i < head.count; i++ )
		physics::space_wake ( space, rope.bodies [ i ] );

}

void play::roping_part ( shared_space& of, const shared_rope& rope, stock::vector3 tie, bool far ) {

	stock::list < int32_t > inside;
	stock::list < int32_t > around;
	physics::query_filter filter;
	physics::shape point;
	physics::pose at;
	int32_t count = rope.bodies.count ( );

	point.kind = physics::shape_kind::SPHERE;
	point.radius = BODIES_SMALLEST;
	filter.frame = of.space.bodies [ rope.bodies [ 0 ] ].frame;
	filter.block = rope.state.head.block;
	at.position = tie;
	physics::queries_overlap ( of.space, point, nullptr, at, filter, inside );

	for ( int32_t solid : inside ) {

		if ( of.space.bodies [ solid ].kind == physics::body_kind::DYNAMIC )
			continue;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t piece = rope.bodies [ far ? count - 1 - i : i ];

			of.space.parted.push ( physics::space_pair_key ( solid, piece ) );
			at.position = physics::bodies_pose ( of.space.bodies [ piece ], filter.block ).position;
			physics::queries_overlap ( of.space, point, nullptr, at, filter, around );

			if ( !around.has ( solid ) )
				break;

		}

	}

}

void play::roping_link ( shared_space& of, const shared_rope& rope, const strand_settings& how, int32_t piece, const int32_t* bodies, const stock::vector3* anchors, const physics::joint_memory& memory ) {

	physics::joint_definition made;
	bool bends = piece > 0 && piece < rope.state.head.count;

	made.kind = physics::joint_kind::BALL;
	made.a = bodies [ 0 ];
	made.b = bodies [ 1 ];
	made.key = rope.state.head.key;
	made.exact = true;
	made.bend = bends ? how.bend / ( strands_half ( rope.state ).y * 2.0f ) : 0.0f;
	made.bend_damping = made.bend * STRANDS_BEND_SETTLES;

	physics::joint link = physics::joints_make ( made, of.space.bodies [ made.a ], of.space.bodies [ made.b ] );

	link.local_anchor_a = anchors [ 0 ];
	link.local_anchor_b = anchors [ 1 ];
	link.frame_a = stock::quaternion ( );
	link.frame_b = stock::quaternion ( );
	static_cast < physics::joint_memory& > ( link ) = memory;
	of.space.joints.push ( link );

}

void play::roping_keep ( world::world& in, shared_space& of, shared_rope& rope ) {

	strand& state = rope.state;
	world::entity one { static_cast < uint32_t > ( state.head.key >> 32 ), static_cast < uint32_t > ( state.head.key ) };
	strand_settings how;
	float carried = 0.0f;
	int32_t tightest = 0;

	strands_settings ( in, one, of.flat, how );

	for ( int32_t i = 0; i < rope.links.count ( ); i++ ) {

		const physics::joint& link = of.space.joints [ rope.joints + i ];
		int32_t piece = rope.links [ i ];

		( piece == state.head.count ? state.head.end_memory : state.pieces [ piece ].memory ) = link;

		if ( link.force > carried ) {

			carried = link.force;
			tightest = piece;

		}

	}

	bool moved = false;
	stock::vector3 block = of.space.bodies [ rope.bodies [ 0 ] ].block;
	stock::vector3 shift = state.head.block - block;

	state.head.block = block;

	for ( stock::vector3& end : state.head.ends )
		end = end + shift;

	for ( int32_t i = 0; i < state.head.count; i++ ) {

		physics::body& body = of.space.bodies [ rope.bodies [ i ] ];
		strand_piece& piece = state.pieces [ i ];

		piece.before = piece.position + shift;
		piece.turned_before = piece.rotation;
		piece.position = physics::bodies_pose ( body, block ).position;
		piece.rotation = body.place.rotation;
		piece.velocity = body.velocity;
		piece.spin = body.angular_velocity;
		piece.sleep_time = body.sleep_time;
		piece.flags = ( piece.flags & STRANDS_CUT ) | ( body.sleeping ? STRANDS_ASLEEP : 0u );
		of.settled [ rope.bodies [ i ] ] = 1;
		moved = moved || body.motion != BODIES_FIXED;
		physics::bodies_stand ( body, { piece.position, piece.rotation }, block );
		physics::space_measure_box ( of.space, body );

	}

	if ( moved )
		roping_tell ( in, of.flat, one, carried );

	if ( !( how.strength > 0.0f ) || carried <= how.strength )
		return;

	lathe::joint_break told;

	roping_cut ( state, static_cast < float > ( tightest ) / static_cast < float > ( state.head.count ) );
	stock::bytes_copy ( &told.joint, &one, 8 );
	told.force = carried;
	world::events_post ( in, in.types.joint_break, &told, sizeof ( told ) );

}

void play::roping_tell ( world::world& in, bool flat, world::entity one, float force ) {

	uint8_t* cell = world::world_write ( in, one, flat ? in.types.rope_2d : in.types.rope_3d );

	stock::bytes_copy ( cell + ( flat ? __builtin_offsetof ( lathe::rope_2d, force ) : __builtin_offsetof ( lathe::rope_3d, force ) ), &force, 4 );

}
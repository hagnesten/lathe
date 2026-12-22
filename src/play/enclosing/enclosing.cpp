#include "play/enclosing/enclosing.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/moving/moving.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"

world::entity play::enclosing_of ( const world::world& in, world::entity one ) {

	world::entity above = in.types.enclosure >= 0 ? world::hierarchy_parent ( in, one ) : world::entity ( );

	while ( above.valid ( ) && !world::world_has ( in, above, in.types.enclosure ) )
		above = world::hierarchy_parent ( in, above );

	return above;

}

stock::vector3 play::enclosing_scale ( const world::world& in, world::entity of ) {

	return drawing_place ( in, of ).scale;

}

world::placed_transform play::enclosing_place ( const world::world& in, world::entity one ) {

	return enclosing_seen ( in, enclosing_of ( in, one ), one );

}

world::placed_transform play::enclosing_seen ( const world::world& in, world::entity from, world::entity which, const stock::list < world::moved_transform >* moved ) {

	if ( !from.valid ( ) )
		return moved ? world::transforms_world ( in, which, moved ) : drawing_place ( in, which );

	world::entity chain [ TRANSFORMS_DEPTH ];
	world::placed_transform made;
	int32_t count = 0;
	world::entity at = which;

	for ( ; at.valid ( ) && at != from && count < TRANSFORMS_DEPTH; at = world::hierarchy_parent ( in, at ) )
		chain [ count++ ] = at;

	if ( at == from && !in.smooth ) {

		made.scale = enclosing_scale ( in, from );

		for ( int32_t i = count - 1; i >= 0; i-- )
			made = world::transforms_combine ( made, world::transforms_local ( in, chain [ i ], moved ) );

		return made;

	}

	world::placed_transform outside = drawing_place ( in, from );
	stock::quaternion back = stock::conjugate ( stock::normalize ( outside.rotation ) );

	made = drawing_place ( in, which );
	made.position = stock::precise ( stock::rotate ( back, stock::relative ( made.position, outside.position ) ) );
	made.rotation = stock::normalize ( back * made.rotation );

	return made;

}

stock::vector3d play::enclosing_point ( const world::world& in, world::entity of, stock::vector3d point ) {

	if ( !of.valid ( ) )
		return point;

	world::placed_transform placed = drawing_place ( in, of );

	return stock::offset ( placed.position, stock::rotate ( stock::normalize ( placed.rotation ), stock::rough ( point ) ) );

}

stock::vector3d play::enclosing_point_back ( const world::world& in, world::entity of, stock::vector3d point ) {

	if ( !of.valid ( ) )
		return point;

	world::placed_transform placed = drawing_place ( in, of );

	return stock::precise ( stock::rotate ( stock::conjugate ( stock::normalize ( placed.rotation ) ), stock::relative ( point, placed.position ) ) );

}

stock::vector3 play::enclosing_way ( const world::world& in, world::entity of, stock::vector3 way ) {

	return of.valid ( ) ? stock::rotate ( stock::normalize ( drawing_place ( in, of ).rotation ), way ) : way;

}

stock::vector3 play::enclosing_way_back ( const world::world& in, world::entity of, stock::vector3 way ) {

	return of.valid ( ) ? stock::rotate ( stock::conjugate ( stock::normalize ( drawing_place ( in, of ).rotation ) ), way ) : way;

}

void play::enclosing_lines ( const world::world& in, world::entity within, int32_t first, stock::list < stock::vector3d >& out ) {

	for ( int32_t i = first; within.valid ( ) && i < out.count ( ); i++ )
		out [ i ] = enclosing_point ( in, within, out [ i ] );

}

int32_t play::enclosing_find ( const shared_space& of, world::entity which ) {

	for ( int32_t i = 0; which.valid ( ) && i < of.frames.count ( ); i++ )
		if ( of.frames [ i ].one == which )
			return i + 1;

	return 0;

}

int32_t play::enclosing_index ( const world::world& in, shared_space& of, world::entity which ) {

	int32_t at = enclosing_find ( of, which );

	if ( !which.valid ( ) )
		return 0;

	for ( int32_t i = 0; at == 0 && i < of.frames.count ( ); i++ )
		if ( !world::entities_alive ( in.entities, of.frames [ i ].one ) && of.space.frames [ i ].broad.leaves == 0 )
			at = i + 1;

	if ( at == 0 ) {

		of.frames.emplace ( );
		of.space.frames.emplace ( );
		at = of.frames.count ( );

	}

	of.frames [ at - 1 ] = { which, enclosing_scale ( in, which ) };

	return at;

}

bool play::enclosing_keeps ( const world::world& in, const shared_space& of, world::entity one ) {

	int32_t at = enclosing_find ( of, one );

	if ( at == 0 || in.types.enclosure < 0 || !world::world_has ( in, one, in.types.enclosure ) )
		return false;

	stock::vector3 scale = enclosing_scale ( in, one );

	return stock::bytes_equal ( &scale, &of.frames [ at - 1 ].scale, sizeof ( scale ) );

}

void play::enclosing_read ( const world::world& in, bool flat, stock::list < enclosing_record >& out ) {

	static_assert ( sizeof ( enclosing_record ) == ENCLOSING_RECORD_BYTES, "a saved enclosure has no padding" );

	int32_t size = 0;
	const uint8_t* bytes = bodies_saved ( in, flat ? BODIES_FRAMES_2D : BODIES_FRAMES_3D, size );

	out.clear ( );
	out.resize ( size / ENCLOSING_RECORD_BYTES );
	stock::bytes_copy ( out.data ( ), bytes, out.count ( ) * ENCLOSING_RECORD_BYTES );

}

void play::enclosing_ready ( const world::world& in, shared_space& of ) {

	stock::list < world::entity > found;
	stock::list < enclosing_record > kept;
	int32_t next = 0;

	moving_gather ( in, in.types.enclosure, found );

	if ( found.empty ( ) )
		return;

	enclosing_read ( in, of.flat, kept );

	for ( world::entity one : found ) {

		physics::space_frame& frame = of.space.frames [ enclosing_index ( in, of, one ) - 1 ];
		uint64_t key = bodies_key ( one );
		lathe::enclosure what;

		world::cells_read ( in, one, in.types.enclosure, what );
		frame.gravity = enclosing_gravity ( in, of.flat, one );

		while ( next < kept.count ( ) && kept [ next ].key < key )
			next++;

		if ( next < kept.count ( ) && kept [ next ].key == key )
			enclosing_feel ( kept [ next ], what.felt, frame );

	}

}

void play::enclosing_measure ( world::world& in, shared_space& of, float step ) {

	stock::list < world::entity > found;
	stock::list < enclosing_record > before;
	stock::list < enclosing_record > now;
	stock::list < uint8_t > bytes;
	int32_t next = 0;

	moving_gather ( in, in.types.enclosure, found );
	enclosing_read ( in, of.flat, before );

	if ( found.empty ( ) && before.empty ( ) )
		return;

	for ( world::entity one : found ) {

		lathe::enclosure what;
		uint64_t key = bodies_key ( one );
		int32_t frame = enclosing_index ( in, of, one );
		physics::space_frame& in_space = of.space.frames [ frame - 1 ];

		world::cells_read ( in, one, in.types.enclosure, what );

		while ( next < before.count ( ) && before [ next ].key < key )
			next++;

		bool known = next < before.count ( ) && before [ next ].key == key;
		enclosing_record& kept = now.emplace ( );

		if ( known )
			kept = before [ next ];

		kept.key = key;
		enclosing_follow ( in, of, one, step, kept );
		in_space.gravity = enclosing_gravity ( in, of.flat, one );
		enclosing_feel ( kept, what.felt, in_space );

		stock::vector3 pull = physics::space_pull ( of.space, frame, { }, 1.0f );
		float most = stock::max ( stock::length ( kept.stirred_pull ), 1.0f ) * ENCLOSING_STIR;

		if ( stock::length ( pull - kept.stirred_pull ) <= most && stock::length ( in_space.spin - kept.stirred_spin ) <= ENCLOSING_STIR )
			continue;

		kept.stirred_pull = pull;
		kept.stirred_spin = in_space.spin;

		for ( int32_t i = 0; i < of.space.bodies.count ( ); i++ )
			if ( of.space.bodies [ i ].frame == frame )
				physics::space_wake ( of.space, i );

	}

	bytes.add ( reinterpret_cast < const uint8_t* > ( now.data ( ) ), now.count ( ) * ENCLOSING_RECORD_BYTES );
	bodies_save ( in, of.flat ? BODIES_FRAMES_2D : BODIES_FRAMES_3D, bytes );

}

void play::enclosing_follow ( const world::world& in, const shared_space& of, world::entity one, float step, enclosing_record& kept ) {

	world::placed_transform placed = world::transforms_world ( in, one );
	stock::quaternion back = stock::conjugate ( placed.rotation );
	stock::vector3 velocity;
	stock::vector3 spin;
	stock::vector3 rate;
	stock::vector3 rising;
	bool moved = !( placed.position == kept.place ) || !stock::bytes_equal ( &placed.rotation, &kept.turn, sizeof ( kept.turn ) );

	if ( !enclosing_motion ( in, of, one, velocity, spin ) && kept.followed > 0 && moved ) {

		stock::vector3 axis;
		float angle = 0.0f;

		stock::to_axis_angle ( stock::normalize ( placed.rotation * stock::conjugate ( kept.turn ) ), axis, angle );
		velocity = stock::relative ( placed.position, kept.place ) / step;
		spin = axis * ( ( angle > stock::pi_float ? angle - 2.0f * stock::pi_float : angle ) / step );

	}

	if ( stock::length ( velocity ) > of.space.settings.speed_most ) {

		velocity = kept.velocity;
		spin = kept.spin;

	}

	if ( kept.followed == ENCLOSING_FOLLOWED ) {

		rate = ( velocity - kept.velocity ) / step;
		rising = ( spin - kept.spin ) / step;

	}

	kept.followed = stock::min ( kept.followed + 1u, ENCLOSING_FOLLOWED );

	kept.place = placed.position;
	kept.turn = placed.rotation;
	kept.velocity = velocity;
	kept.spin = spin;
	kept.speeding = stock::rotate ( back, rate );
	kept.spinning_up = stock::rotate ( back, rising );

}

stock::vector3 play::enclosing_gravity ( const world::world& in, bool flat, world::entity which ) {

	physics::space_settings settings;
	lathe::enclosure what;

	if ( !which.valid ( ) ) {

		bodies_settings ( in, flat, settings );

		return settings.gravity;

	}

	world::cells_read ( in, which, in.types.enclosure, what );

	if ( what.gravity_from == lathe::ENCLOSURE_OWN )
		return { what.gravity.x, what.gravity.y, flat ? 0.0f : what.gravity.z };

	return stock::rotate ( stock::conjugate ( stock::normalize ( enclosing_place ( in, which ).rotation ) ), enclosing_gravity ( in, flat, enclosing_of ( in, which ) ) );

}

stock::vector3d play::enclosing_pull ( const world::world& in, const shared_space& of, world::entity within, stock::vector3d at ) {

	int32_t frame = enclosing_find ( of, within );
	stock::vector3 gravity = enclosing_gravity ( in, of.flat, within );

	return stock::precise ( frame == 0 ? gravity : gravity - physics::space_fling ( of.space.frames [ frame - 1 ], stock::rough ( at ) ) );

}

bool play::enclosing_motion ( const world::world& in, const shared_space& of, world::entity one, stock::vector3& velocity, stock::vector3& spin ) {

	int32_t body = enclosing_of ( in, one ).valid ( ) ? SPACE_NONE : sharing_find ( of, one );

	if ( body == SPACE_NONE || of.space.bodies [ body ].kind != physics::body_kind::DYNAMIC )
		return false;

	const physics::body& held = of.space.bodies [ body ];

	spin = held.angular_velocity;
	velocity = held.velocity - stock::cross ( spin, held.center - held.place.position );

	return true;

}

void play::enclosing_put ( world::world& in, world::entity one, world::entity within, stock::vector3d position, stock::quaternion rotation, stock::vector3 scale ) {

	const world::entity* beside = nullptr;
	bool flat = world::world_has ( in, one, in.types.position_2d );

	world::hierarchy_set_parent ( in, one, within, within.valid ( ) ? world::hierarchy_children ( in, within, beside ) : 0 );

	if ( within.valid ( ) ) {

		stock::vector3 sizes = enclosing_scale ( in, within );

		bodies_into_parent ( in, within, position, rotation );
		scale = { scale.x / sizes.x, scale.y / sizes.y, scale.z / sizes.z };

	}

	if ( flat ) {

		world::cells_put ( in, one, in.types.position_2d, lathe::vector2d { position.x, position.y } );
		world::cells_put ( in, one, in.types.rotation_2d, 2.0f * stock::atan2 ( rotation.z, rotation.w ) );
		world::cells_put ( in, one, in.types.scale_2d, lathe::vector2 { scale.x, scale.y } );

		return;

	}

	bodies_put_place ( in, one, position, rotation );
	world::cells_put ( in, one, in.types.scale, scale );

}

stock::transform play::enclosing_drawn ( const world::world& in, world::entity within, stock::vector3 from, const stock::vector3d& origin ) {

	stock::transform made;

	made.position = stock::relative ( enclosing_point ( in, within, stock::precise ( from ) ), origin );

	if ( within.valid ( ) )
		made.rotation = stock::normalize ( drawing_place ( in, within ).rotation );

	return made;

}

void play::enclosing_feel ( const enclosing_record& from, float felt, physics::space_frame& out ) {

	out.speeding = from.speeding * felt;
	out.spinning_up = from.spinning_up * felt;
	out.spin = stock::rotate ( stock::conjugate ( from.turn ), from.spin ) * felt;

}
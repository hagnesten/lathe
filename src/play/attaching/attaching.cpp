#include "play/attaching/attaching.h"
#include "play/bodies/bodies.h"
#include "play/outlining/outlining.h"
#include "play/surfacing/surfacing.h"
#include "physics/dynamics/surfaces/surfaces.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"

bool play::attaching_marked ( const world::world& in, world::entity one, bool flat ) {

	int32_t body = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;
	int32_t collider = flat ? in.types.collider_2d : in.types.collider_3d;
	const uint8_t* cell = collider >= 0 ? world::world_read ( in, one, collider ) : nullptr;

	if ( !cell || world::world_has ( in, one, in.types.resting ) || ( body >= 0 && world::world_has ( in, one, body ) ) )
		return false;

	return cell [ flat ? __builtin_offsetof ( lathe::collider_2d, part ) : __builtin_offsetof ( lathe::collider_3d, part ) ] != 0;

}

world::entity play::attaching_holder ( const world::world& in, world::entity one, bool flat ) {

	int32_t body = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;

	if ( body < 0 || !attaching_marked ( in, one, flat ) )
		return world::entity ( );

	world::entity above = world::hierarchy_parent ( in, one );

	while ( above.valid ( ) && !world::world_has ( in, above, body ) )
		above = world::world_has ( in, above, in.types.enclosure ) ? world::entity ( ) : world::hierarchy_parent ( in, above );

	return above;

}

const uint8_t* play::attaching_rigid ( const world::world& in, world::entity one, bool flat ) {

	world::entity holder = attaching_holder ( in, one, flat );
	int32_t body = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;

	return body >= 0 ? world::world_read ( in, holder.valid ( ) ? holder : one, body ) : nullptr;

}

void play::attaching_find ( const world::world& in, world::entity holder, stock::vector3 scale, bool flat, stock::list < attached_part >& out, const stock::list < world::moved_transform >* moved ) {

	int32_t body = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;
	stock::list < attached_part > open;
	attached_part start;

	out.clear ( );

	if ( body < 0 || !world::world_has ( in, holder, body ) )
		return;

	start.one = holder;
	start.place.scale = scale;
	open.push ( start );

	for ( int32_t i = 0; i < open.count ( ); i++ ) {

		const world::entity* below = nullptr;
		int32_t count = world::hierarchy_children ( in, open [ i ].one, below );

		for ( int32_t c = 0; c < count; c++ ) {

			if ( !world::entities_alive ( in.entities, below [ c ] ) || world::world_has ( in, below [ c ], body ) )
				continue;

			attached_part next;

			next.one = below [ c ];
			next.place = world::transforms_combine ( open [ i ].place, world::transforms_local ( in, below [ c ], moved ) );

			if ( !world::world_has ( in, below [ c ], in.types.enclosure ) )
				open.push ( next );

			if ( attaching_marked ( in, below [ c ], flat ) )
				out.push ( next );

		}

	}

	stock::sort_stable ( out, [ ] ( const attached_part& a, const attached_part& b ) {

		return bodies_key ( a.one ) < bodies_key ( b.one );

	} );

}

uint64_t play::attaching_hash ( const world::world& in, const stock::list < attached_part >& parts, bool flat ) {

	uint64_t hash = 0;

	for ( const attached_part& part : parts ) {

		uint64_t key = bodies_key ( part.one );
		uint64_t model = flat ? outlining_hash ( in, part.one ) : bodies_model_hash ( in, part.one );
		uint64_t skin = surfacing_hash ( in, part.one, flat );

		hash = stock::hash_bytes ( &key, 8, hash );
		hash = stock::hash_bytes ( &model, 8, hash );
		hash = stock::hash_bytes ( &skin, 8, hash );
		hash = stock::hash_bytes ( &part.place.position, 24, hash );
		hash = stock::hash_bytes ( &part.place.rotation, 16, hash );
		hash = stock::hash_bytes ( &part.place.scale, 12, hash );
		hash = stock::hash_bytes ( world::world_read ( in, part.one, flat ? in.types.collider_2d : in.types.collider_3d ), flat ? TYPES_COLLIDER_2D_SIZE : TYPES_COLLIDER_3D_SIZE, hash );

	}

	return hash;

}

void play::attaching_shapes ( const world::world& in, const stock::list < attached_part >& parts, bool flat, physics::space& into, physics::body_definition& out ) {

	for ( const attached_part& part : parts ) {

		stock::list < physics::shape > forms;
		physics::pose place;

		if ( !bodies_shapes ( in, part.one, part.place.scale, flat, into, forms ) )
			continue;

		place.position = stock::rough ( part.place.position );
		place.rotation = stock::normalize ( part.place.rotation );

		if ( flat )
			place.position.z = 0.0f;

		for ( physics::shape& form : forms ) {

			form.offset = physics::pose_multiply ( place, form.offset );
			form.source = bodies_key ( part.one );
			surfacing_skin ( in, part.one, flat, form.skin );
			physics::surfaces_under ( place, form );
			bodies_give ( form, out );

		}

	}

}

void play::attaching_leave_out ( const world::world& in, stock::list < world::entity >& owners, bool flat ) {

	int32_t kept = 0;

	for ( int32_t i = 0; i < owners.count ( ); i++ )
		if ( !attaching_holder ( in, owners [ i ], flat ).valid ( ) )
			owners [ kept++ ] = owners [ i ];

	owners.cut ( kept );

}
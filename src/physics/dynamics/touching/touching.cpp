#include "physics/dynamics/touching/touching.h"
#include "physics/collision/meshing/meshing.h"
#include "physics/dynamics/nearing/nearing.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/surfaces/surfaces.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool physics::touching_looks ( const body& one ) {

	return one.alive && one.has_shape && one.kind != body_kind::STATIC && !one.sleeping;

}

bool physics::touching_allowed ( const space& in, int32_t a, int32_t b ) {

	const body& first = in.bodies [ a ];
	const body& second = in.bodies [ b ];

	if ( !first.has_shape || !second.has_shape || ( first.collider.sensor && second.collider.sensor ) )
		return false;

	if ( first.kind != body_kind::DYNAMIC && second.kind != body_kind::DYNAMIC ) {

		bool watched = ( first.collider.sensor && second.kind == body_kind::KINEMATIC ) || ( second.collider.sensor && first.kind == body_kind::KINEMATIC );

		if ( !watched )
			return false;

	}

	if ( first.group != 0 && first.group == second.group )
		return false;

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

void physics::touching_find_pairs ( space& in, jobs::pool* workers ) {

	for ( step_hand& hand : in.room.hands )
		hand.pairs.clear ( );

	nearing_follow ( in, workers );
	jobs::gang_clear ( in.room.gang );
	jobs::gang_add ( in.room.gang, in.bodies.count ( ), TOUCHING_BODIES );
	jobs::gang_run ( in.room.gang, workers, [ & ] ( int32_t, int32_t block, int32_t who ) {

		int32_t end = stock::min ( ( block + 1 ) * TOUCHING_BODIES, in.bodies.count ( ) );

		for ( int32_t i = block * TOUCHING_BODIES; i < end; i++ )
			touching_find_of ( in, i, in.room.hands [ who ] );

	} );

	for ( const body_pair& pair : in.room.watched )
		touching_add ( in, pair, in.room.hands [ 0 ] );

	touching_sort_pairs ( in );

}

void physics::touching_find_of ( const space& in, int32_t index, step_hand& hand ) {

	const body& one = in.bodies [ index ];

	if ( !touching_looks ( one ) )
		return;

	for ( int32_t j : in.room.near [ index ] ) {

		const body& other = in.bodies [ j ];
		bool first = in.ranks [ index ] < in.ranks [ j ];

		if ( !bounds_overlap ( one.box, other.box ) || ( !first && touching_looks ( other ) ) || !touching_allowed ( in, index, j ) )
			continue;

		touching_add ( in, first ? body_pair { index, j } : body_pair { j, index }, hand );

	}

}

void physics::touching_add ( const space& in, body_pair pair, step_hand& hand ) {

	touching_parts_of ( in, in.bodies [ pair.a ], in.bodies [ pair.b ], hand );

	for ( int64_t part : hand.parts ) {

		pair.part = part;
		hand.pairs.push ( pair );

	}

}

void physics::touching_parts_of ( const space& in, const body& a, const body& b, step_hand& hand ) {

	int32_t count_a = pieces_count ( in, a );
	int32_t count_b = pieces_count ( in, b );
	piece_part part;

	hand.parts.clear ( );

	if ( count_a == 1 && count_b == 1 && a.collider.kind != shape_kind::MESH && b.collider.kind != shape_kind::MESH ) {

		hand.parts.push ( SPACE_NONE );

		return;

	}

	pose b_at = bodies_pose ( b, a.block );
	bounds b_box = bodies_bounds ( b, a.block );

	for ( part.a = 0; part.a < count_a; part.a++ ) {

		const shape& first = pieces_at ( in, a, part.a );
		const mesh* first_mesh = space_mesh_of ( in, first );
		bounds box = bounds_grow ( shapes_bounds ( first, space_hull_of ( in, first ), a.place ), in.settings.speculative );

		if ( !bounds_overlap ( box, b_box ) )
			continue;

		for ( part.b = 0; part.b < count_b; part.b++ ) {

			const shape& second = pieces_at ( in, b, part.b );
			const mesh* second_mesh = space_mesh_of ( in, second );

			part.face = SPACE_NONE;

			if ( ( first_mesh && second_mesh ) || !bounds_overlap ( box, shapes_bounds ( second, space_hull_of ( in, second ), b_at ) ) )
				continue;

			if ( !first_mesh && !second_mesh ) {

				hand.parts.push ( pieces_pack ( part ) );

				continue;

			}

			const shape& solid = first_mesh ? second : first;
			const pose& mover = first_mesh ? b_at : a.place;
			pose ground = first_mesh ? pose_multiply ( a.place, first.offset ) : pose_multiply ( b_at, second.offset );

			hand.faces.clear ( );
			meshes_find ( first_mesh ? *first_mesh : *second_mesh, bounds_grow ( shapes_bounds ( solid, space_hull_of ( in, solid ), pose_between ( ground, mover ) ), in.settings.speculative ), hand.faces );

			for ( int32_t face : hand.faces ) {

				part.face = face;
				hand.parts.push ( pieces_pack ( part ) );

			}

		}

	}

}

void physics::touching_mix ( const space& in, contact& out ) {

	piece_part part = pieces_unpack ( out.part );

	if ( !pieces_hold ( in, out ) )
		return;

	contacts_mix ( out, pieces_at ( in, in.bodies [ out.a ], part.a ), pieces_at ( in, in.bodies [ out.b ], part.b ) );
	out.driven = surfaces_driven ( in, out );

}

void physics::touching_sort_pairs ( space& in ) {

	step_room& room = in.room;
	int32_t total = 0;

	for ( const step_hand& hand : room.hands )
		total += hand.pairs.count ( );

	room.pairs.resize ( total );
	room.spare.resize ( total );
	room.counts.fill ( in.bodies.count ( ) + 1, 0 );

	auto places = [ & ] {

		for ( int32_t i = 1; i < room.counts.count ( ); i++ )
			room.counts [ i ] += room.counts [ i - 1 ];

	};

	for ( const step_hand& hand : room.hands )
		for ( const body_pair& pair : hand.pairs )
			room.counts [ in.ranks [ pair.b ] + 1 ]++;

	places ( );

	for ( const step_hand& hand : room.hands )
		for ( const body_pair& pair : hand.pairs )
			room.spare [ room.counts [ in.ranks [ pair.b ] ]++ ] = pair;

	room.counts.fill ( in.bodies.count ( ) + 1, 0 );

	for ( const body_pair& pair : room.spare )
		room.counts [ in.ranks [ pair.a ] + 1 ]++;

	places ( );

	for ( const body_pair& pair : room.spare )
		room.pairs [ room.counts [ in.ranks [ pair.a ] ]++ ] = pair;

}

void physics::touching_plan ( space& in ) {

	step_room& room = in.room;
	int32_t i = 0;
	int32_t j = 0;

	room.plan.clear ( );

	while ( i < room.pairs.count ( ) || j < in.contacts.count ( ) ) {

		bool pair = i < room.pairs.count ( );
		bool old = j < in.contacts.count ( );

		if ( pair && old ) {

			const contact& before = in.contacts [ j ];
			uint64_t key_a = in.bodies [ room.pairs [ i ].a ].key;
			uint64_t key_b = in.bodies [ room.pairs [ i ].b ].key;

			int64_t part = room.pairs [ i ].part;
			bool same = before.key_a == key_a && before.key_b == key_b;

			pair = same ? part <= before.part : space_pair_before ( key_a, key_b, before.key_a, before.key_b );
			old = same ? before.part <= part : space_pair_before ( before.key_a, before.key_b, key_a, key_b );

		}

		room.plan.push ( touch_plan { pair ? i : SPACE_NONE, old ? j : SPACE_NONE } );
		i += pair ? 1 : 0;
		j += old ? 1 : 0;

	}

}

void physics::touching_collide ( space& in, jobs::pool* workers ) {

	step_room& room = in.room;
	int32_t used = 0;

	touching_plan ( in );
	room.fresh.resize ( room.plan.count ( ) );
	jobs::gang_clear ( room.gang );
	jobs::gang_add ( room.gang, room.plan.count ( ), TOUCHING_PAIRS );
	jobs::gang_run ( room.gang, workers, [ & ] ( int32_t, int32_t block, int32_t who ) {

		int32_t end = stock::min ( ( block + 1 ) * TOUCHING_PAIRS, room.plan.count ( ) );

		for ( int32_t p = block * TOUCHING_PAIRS; p < end; p++ )
			if ( room.plan [ p ].pair != SPACE_NONE )
				touching_pair ( in, room.plan [ p ], room.hands [ who ].clip, room.fresh [ p ] );

	} );

	for ( int32_t p = 0; p < room.plan.count ( ); p++ ) {

		const touch_plan& plan = room.plan [ p ];
		const contact* before = plan.before != SPACE_NONE ? &in.contacts [ plan.before ] : nullptr;

		if ( plan.pair != SPACE_NONE ) {

			const contact& now = room.fresh [ p ];

			if ( now.part == SPACE_NONE && now.touching != ( before && before->touching ) )
				touching_change ( in, now, before );

			if ( now.found.count > 0 ) {

				if ( used != p )
					room.fresh [ used ] = now;

				used++;

			}

			continue;

		}

		const body& a = in.bodies [ before->a ];
		const body& b = in.bodies [ before->b ];

		if ( a.key == before->key_a && b.key == before->key_b && a.has_shape && b.has_shape && !touching_looks ( a ) && !touching_looks ( b ) && ( !before->sensor || touching_allowed ( in, before->a, before->b ) ) )
			room.fresh [ used++ ] = *before;
		else if ( before->touching && before->part == SPACE_NONE )
			touching_end ( in, *before );

	}

	room.fresh.cut ( used );
	touching_parts ( in );
	stock::swap ( in.contacts, room.fresh );

}

stock::vector3 physics::touching_block ( const body& a, const body& b ) {

	return a.kind == body_kind::STATIC ? b.block : a.block;

}

void physics::touching_shapes ( const space& in, const body& a, const body& b, stock::vector3 block, int64_t part, collide_room& clip, manifold& out ) {

	piece_part of = pieces_unpack ( part );
	const shape& first = pieces_at ( in, a, of.a );
	const shape& second = pieces_at ( in, b, of.b );
	pose first_at = pose_multiply ( bodies_pose ( a, block ), first.offset );
	pose second_at = pose_multiply ( bodies_pose ( b, block ), second.offset );

	if ( const mesh* ground = space_mesh_of ( in, first ) ) {

		meshing_collide ( second, space_hull_of ( in, second ), second_at, *ground, of.face, first_at, in.settings.speculative, clip, out );
		manifolds_flip ( out );

	} else if ( const mesh* below = space_mesh_of ( in, second ) ) {

		meshing_collide ( first, space_hull_of ( in, first ), first_at, *below, of.face, second_at, in.settings.speculative, clip, out );

	} else {

		manifolds_collide ( first, space_hull_of ( in, first ), first_at, second, space_hull_of ( in, second ), second_at, in.settings.speculative, clip, out );

	}

}

void physics::touching_pair ( const space& in, const touch_plan& plan, collide_room& clip, contact& out ) {

	const body_pair& pair = in.room.pairs [ plan.pair ];
	const body& a = in.bodies [ pair.a ];
	const body& b = in.bodies [ pair.b ];

	out.a = pair.a;
	out.b = pair.b;
	out.key_a = a.key;
	out.key_b = b.key;
	out.block = touching_block ( a, b );
	out.part = pair.part;
	out.sensor = a.collider.sensor || b.collider.sensor;
	touching_mix ( in, out );
	touching_shapes ( in, a, b, out.block, pair.part, clip, out.found );

	if ( !out.sensor && surfaces_pass ( in, out, plan.before != SPACE_NONE ) )
		out.found.count = 0;

	float deepest = FRAMES_HUGE;

	for ( int32_t k = 0; k < out.found.count; k++ )
		deepest = stock::min ( deepest, out.found.points [ k ].separation );

	out.touching = out.found.count > 0 && deepest <= ( out.sensor ? 0.0f : MANIFOLDS_SLOP );

	if ( plan.before != SPACE_NONE && !out.sensor )
		contacts_remember ( out, in.contacts [ plan.before ] );

}

int32_t physics::touching_next_of_mesh ( const stock::list < contact >& in, int32_t from, int32_t& touched ) {

	int32_t end = from;

	touched = SPACE_NONE;

	while ( end < in.count ( ) && in [ end ].key_a == in [ from ].key_a && in [ end ].key_b == in [ from ].key_b ) {

		if ( touched == SPACE_NONE && in [ end ].touching )
			touched = end;

		end++;

	}

	return end;

}

void physics::touching_parts ( space& in ) {

	const stock::list < contact >& old = in.contacts;
	const stock::list < contact >& fresh = in.room.fresh;
	int32_t i = 0;
	int32_t j = 0;

	while ( i < fresh.count ( ) || j < old.count ( ) ) {

		if ( i < fresh.count ( ) && fresh [ i ].part == SPACE_NONE ) {

			i++;

			continue;

		}

		if ( j < old.count ( ) && old [ j ].part == SPACE_NONE ) {

			j++;

			continue;

		}

		bool now = i < fresh.count ( ) && ( j == old.count ( ) || !space_pair_before ( old [ j ].key_a, old [ j ].key_b, fresh [ i ].key_a, fresh [ i ].key_b ) );
		bool before = j < old.count ( ) && ( i == fresh.count ( ) || !space_pair_before ( fresh [ i ].key_a, fresh [ i ].key_b, old [ j ].key_a, old [ j ].key_b ) );
		int32_t begins = SPACE_NONE;
		int32_t ended = SPACE_NONE;

		if ( now )
			i = touching_next_of_mesh ( fresh, i, begins );

		if ( before )
			j = touching_next_of_mesh ( old, j, ended );

		if ( begins != SPACE_NONE && ended == SPACE_NONE )
			touching_change ( in, fresh [ begins ], nullptr );
		else if ( ended != SPACE_NONE && begins == SPACE_NONE )
			touching_end ( in, old [ ended ] );

	}

}

void physics::touching_change ( space& in, const contact& now, const contact* before ) {

	contact_event& change = in.events.emplace ( );

	change.a = now.a;
	change.b = now.b;
	change.key_a = now.key_a;
	change.key_b = now.key_b;
	change.begin = now.touching;
	change.sensor = now.sensor;
	change.block = now.block;
	change.normal = now.found.normal;

	if ( now.found.count > 0 ) {

		const body& a = in.bodies [ now.a ];
		const body& b = in.bodies [ now.b ];
		stock::vector3 at = now.found.points [ 0 ].point;
		stock::vector3 rate_a = a.velocity + stock::cross ( a.angular_velocity, at - bodies_center ( a, now.block ) );
		stock::vector3 rate_b = b.velocity + stock::cross ( b.angular_velocity, at - bodies_center ( b, now.block ) );
		stock::vector3 relative = rate_b - rate_a;

		if ( now.driven )
			relative = relative + surfaces_slip ( in, now, at );

		float along = stock::dot ( now.found.normal, relative );

		change.point = at;
		change.speed = -along;
		change.sliding = stock::length ( relative - now.found.normal * along );

	} else if ( before->found.count > 0 ) {

		change.block = before->block;
		change.point = before->found.points [ 0 ].point;

	}

}

void physics::touching_end ( space& in, const contact& old ) {

	contact_event& ended = in.events.emplace ( );

	ended.a = old.a;
	ended.b = old.b;
	ended.key_a = old.key_a;
	ended.key_b = old.key_b;
	ended.begin = false;
	ended.sensor = old.sensor;
	ended.block = old.block;
	ended.normal = old.found.normal;
	ended.point = old.found.count > 0 ? old.found.points [ 0 ].point : stock::vector3 ( );

}
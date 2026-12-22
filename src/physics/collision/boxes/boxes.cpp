#include "physics/collision/boxes/boxes.h"
#include "stock/math/scalar/scalar.h"

physics::box_view physics::boxes_view ( stock::vector3 half_a, const pose& at_a, stock::vector3 half_b, const pose& at_b ) {

	pose between = pose_between ( at_a, at_b );
	stock::matrix3 turn = stock::rotation_matrix ( between.rotation );
	box_view made = { { half_a.x, half_a.y, half_a.z }, { half_b.x, half_b.y, half_b.z }, { }, { }, { between.position.x, between.position.y, between.position.z } };

	for ( int32_t c = 0; c < 3; c++ ) {

		made.turn [ 0 ] [ c ] = turn.columns [ c ].x;
		made.turn [ 1 ] [ c ] = turn.columns [ c ].y;
		made.turn [ 2 ] [ c ] = turn.columns [ c ].z;

	}

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			made.reach [ r ] [ c ] = stock::abs ( made.turn [ r ] [ c ] );

	return made;

}

physics::box_view physics::boxes_swap ( const box_view& of ) {

	box_view made;

	for ( int32_t r = 0; r < 3; r++ ) {

		made.held [ r ] = of.other [ r ];
		made.other [ r ] = of.held [ r ];
		made.center [ r ] = -( of.center [ 0 ] * of.turn [ 0 ] [ r ] + of.center [ 1 ] * of.turn [ 1 ] [ r ] + of.center [ 2 ] * of.turn [ 2 ] [ r ] );

		for ( int32_t c = 0; c < 3; c++ ) {

			made.turn [ r ] [ c ] = of.turn [ c ] [ r ];
			made.reach [ r ] [ c ] = of.reach [ c ] [ r ];

		}

	}

	return made;

}

physics::box_axis physics::boxes_faces ( const box_view& of ) {

	box_axis best;

	for ( int32_t r = 0; r < 3; r++ ) {

		float separation = stock::abs ( of.center [ r ] ) - of.held [ r ] - ( of.reach [ r ] [ 0 ] * of.other [ 0 ] + of.reach [ r ] [ 1 ] * of.other [ 1 ] + of.reach [ r ] [ 2 ] * of.other [ 2 ] );

		if ( separation > best.separation )
			best = { r, -1, separation };

	}

	return best;

}

physics::box_axis physics::boxes_edges ( const box_view& of ) {

	box_axis best;

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t u = ( i + 1 ) % 3;
		int32_t v = ( i + 2 ) % 3;

		for ( int32_t j = 0; j < 3; j++ ) {

			int32_t p = ( j + 1 ) % 3;
			int32_t q = ( j + 2 ) % 3;
			float size = of.turn [ u ] [ j ] * of.turn [ u ] [ j ] + of.turn [ v ] [ j ] * of.turn [ v ] [ j ];

			if ( size < BOXES_PARALLEL )
				continue;

			float apart = stock::abs ( of.center [ v ] * of.turn [ u ] [ j ] - of.center [ u ] * of.turn [ v ] [ j ] );
			float covered = of.held [ u ] * of.reach [ v ] [ j ] + of.held [ v ] * of.reach [ u ] [ j ] + of.other [ p ] * of.reach [ i ] [ q ] + of.other [ q ] * of.reach [ i ] [ p ];
			float separation = ( apart - covered ) / stock::sqrt ( size );

			if ( separation > best.separation )
				best = { i, j, separation };

		}

	}

	return best;

}

void physics::boxes_collide ( stock::vector3 half_a, const pose& at_a, stock::vector3 half_b, const pose& at_b, float margin, collide_room& room, manifold& out ) {

	box_view from_a = boxes_view ( half_a, at_a, half_b, at_b );
	box_axis face_a = boxes_faces ( from_a );

	if ( face_a.separation > margin )
		return;

	box_view from_b = boxes_swap ( from_a );
	box_axis face_b = boxes_faces ( from_b );

	if ( face_b.separation > margin )
		return;

	box_axis edge = boxes_edges ( from_a );

	if ( edge.separation > margin )
		return;

	if ( edge.separation > MANIFOLDS_EDGE_TOLERANCE * stock::max ( face_a.separation, face_b.separation ) + MANIFOLDS_SLOP * 0.5f )
		boxes_edge ( from_a, edge, at_a, out );
	else if ( face_b.separation > MANIFOLDS_FACE_TOLERANCE * face_a.separation + MANIFOLDS_SLOP * 0.5f )
		boxes_face ( from_b, face_b.first, true, at_b, margin, room, out );
	else
		boxes_face ( from_a, face_a.first, false, at_a, margin, room, out );

}

void physics::boxes_edge ( const box_view& of, const box_axis& best, const pose& at, manifold& out ) {

	int32_t i = best.first;
	int32_t j = best.second;
	int32_t u = ( i + 1 ) % 3;
	int32_t v = ( i + 2 ) % 3;
	float way [ 3 ] = { };
	float on_a [ 3 ] = { };
	float on_b [ 3 ] = { of.center [ 0 ], of.center [ 1 ], of.center [ 2 ] };

	way [ u ] = -of.turn [ v ] [ j ];
	way [ v ] = of.turn [ u ] [ j ];

	float toward = of.center [ u ] * way [ u ] + of.center [ v ] * way [ v ] >= 0.0f ? 1.0f : -1.0f;
	float scale = toward / stock::sqrt ( way [ u ] * way [ u ] + way [ v ] * way [ v ] );

	way [ u ] *= scale;
	way [ v ] *= scale;
	on_a [ u ] = way [ u ] >= 0.0f ? of.held [ u ] : -of.held [ u ];
	on_a [ v ] = way [ v ] >= 0.0f ? of.held [ v ] : -of.held [ v ];

	for ( int32_t k = 0; k < 3; k++ ) {

		if ( k == j )
			continue;

		float along = way [ 0 ] * of.turn [ 0 ] [ k ] + way [ 1 ] * of.turn [ 1 ] [ k ] + way [ 2 ] * of.turn [ 2 ] [ k ];
		float side = along >= 0.0f ? -of.other [ k ] : of.other [ k ];

		for ( int32_t r = 0; r < 3; r++ )
			on_b [ r ] += side * of.turn [ r ] [ k ];

	}

	float half [ 3 ] = { };

	half [ i ] = of.held [ i ];

	stock::vector3 middle_a = { on_a [ 0 ], on_a [ 1 ], on_a [ 2 ] };
	stock::vector3 middle_b = { on_b [ 0 ], on_b [ 1 ], on_b [ 2 ] };
	stock::vector3 half_a = { half [ 0 ], half [ 1 ], half [ 2 ] };
	stock::vector3 half_b = stock::vector3 { of.turn [ 0 ] [ j ], of.turn [ 1 ] [ j ], of.turn [ 2 ] [ j ] } * of.other [ j ];
	stock::vector3 near_a;
	stock::vector3 near_b;
	float s = 0.0f;
	float t = 0.0f;

	frames_closest_segments ( middle_a - half_a, middle_a + half_a, middle_b - half_b, middle_b + half_b, s, t, near_a, near_b );
	out.normal = pose_vector ( at, { way [ 0 ], way [ 1 ], way [ 2 ] } );
	manifolds_add ( out, pose_point ( at, ( near_a + near_b ) * 0.5f ), best.separation, MANIFOLDS_EDGES | static_cast < uint32_t > ( i * 3 + j ) );

}

void physics::boxes_face ( const box_view& of, int32_t axis, bool from_b, const pose& at, float margin, collide_room& room, manifold& out ) {

	const float corners [ 4 ] [ 2 ] = { { 1.0f, 1.0f }, { -1.0f, 1.0f }, { -1.0f, -1.0f }, { 1.0f, -1.0f } };
	const stock::vector3 ways [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	bool above = of.center [ axis ] >= 0.0f;
	const float* reach = of.reach [ axis ];
	int32_t facing = reach [ 0 ] >= reach [ 1 ] && reach [ 0 ] >= reach [ 2 ] ? 0 : reach [ 1 ] >= reach [ 2 ] ? 1 : 2;
	int32_t p = ( facing + 1 ) % 3;
	int32_t q = ( facing + 2 ) % 3;
	bool front = ( of.turn [ axis ] [ facing ] >= 0.0f ) != above;
	uint32_t base = ( from_b ? MANIFOLDS_FROM_B : 0u ) | ( static_cast < uint32_t > ( axis * 2 + ( above ? 1 : 0 ) ) << 22 );

	auto column = [ & ] ( int32_t c, float size ) {

		return stock::vector3 { of.turn [ 0 ] [ c ], of.turn [ 1 ] [ c ], of.turn [ 2 ] [ c ] } * size;

	};

	stock::vector3 middle = stock::vector3 { of.center [ 0 ], of.center [ 1 ], of.center [ 2 ] } + column ( facing, front ? of.other [ facing ] : -of.other [ facing ] );

	room.first.clear ( );

	for ( int32_t k = 0; k < 4; k++ ) {

		clip_point made;

		made.point = middle + column ( p, corners [ k ] [ 0 ] * of.other [ p ] ) + column ( q, corners [ k ] [ 1 ] * of.other [ q ] );
		made.id = base | static_cast < uint32_t > ( facing * 8 + ( front ? 4 : 0 ) + k );
		room.first.push ( made );

	}

	for ( int32_t side = 0; side < 4; side++ ) {

		int32_t across = ( axis + 1 + side / 2 ) % 3;

		manifolds_clip_plane ( room, side % 2 == 0 ? ways [ across ] : -ways [ across ], of.held [ across ], base, side );

	}

	stock::vector3 reference = above ? ways [ axis ] : -ways [ axis ];

	manifolds_keep ( room, reference, of.held [ axis ], from_b, at, margin, out );

}
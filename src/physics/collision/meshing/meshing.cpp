#include "physics/collision/meshing/meshing.h"
#include "physics/geometry/distance/distance.h"
#include "stock/math/scalar/scalar.h"

const physics::hull_edge physics::meshing_edges [ 3 ] = { { 1, 0, 0, 0 }, { 2, 0, 1, 0 }, { 0, 0, 2, 0 } };

void physics::meshing_collide ( const shape& solid, const hull* form, const pose& at_solid, const mesh& ground, int32_t part, const pose& at_ground, float margin, collide_room& room, manifold& out ) {

	mesh_face made;
	const mesh_face& face = meshes_face ( ground, part, made );
	pose local = pose_between ( at_ground, at_solid );
	stock::vector3 corners [ 3 ];
	box_hull box;

	out = manifold ( );
	meshes_corners ( ground, part, corners );

	if ( solid.kind == shape_kind::SPHERE )
		meshing_sphere ( local.position, solid.radius, face, corners, at_ground, margin, out );
	else if ( solid.kind == shape_kind::CAPSULE )
		meshing_capsule ( solid, local, face, corners, at_ground, margin, out );
	else
		meshing_hull ( shapes_hull_view ( solid, form, box ), local, face, corners, at_ground, margin, room, out );

}

void physics::meshing_sphere ( stock::vector3 center, float radius, const mesh_face& face, const stock::vector3* corners, const pose& at, float margin, manifold& out ) {

	float height = stock::dot ( face.normal, center ) - face.offset;

	if ( height < 0.0f || height - radius > margin )
		return;

	proxy point;
	proxy flat;

	point.points = &center;
	point.count = 1;
	flat.points = corners;
	flat.count = 3;

	distance_result near = distance_between ( flat, point, pose ( ) );
	stock::vector3 normal = near.distance > 1.0e-6f ? near.normal : face.normal;
	stock::vector3 below = center - face.normal * height;
	mesh_lean lean = meshes_lean ( face, normal );

	if ( near.distance - radius > margin || lean == mesh_lean::DROP || ( lean == mesh_lean::FACE && stock::length ( near.point_a - below ) > radius * MESHING_EDGE_ROOM ) )
		return;

	float distance = near.distance;

	if ( lean == mesh_lean::FACE ) {

		normal = face.normal;
		distance = height;

	}

	out.normal = pose_vector ( at, -normal );
	manifolds_add ( out, pose_point ( at, center - normal * ( ( radius + distance ) * 0.5f ) ), distance - radius, 0 );

}

bool physics::meshing_clip ( const mesh_face& face, const stock::vector3* corners, stock::vector3& from, stock::vector3& to ) {

	for ( int32_t s = 0; s < 3; s++ ) {

		float offset = stock::dot ( face.sides [ s ], corners [ s ] );
		float a = stock::dot ( face.sides [ s ], from ) - offset;
		float b = stock::dot ( face.sides [ s ], to ) - offset;

		if ( a > 0.0f && b > 0.0f )
			return false;

		if ( a > 0.0f )
			from = from + ( to - from ) * ( a / ( a - b ) );
		else if ( b > 0.0f )
			to = to + ( from - to ) * ( b / ( b - a ) );

	}

	return true;

}

void physics::meshing_capsule ( const shape& solid, const pose& local, const mesh_face& face, const stock::vector3* corners, const pose& at, float margin, manifold& out ) {

	const stock::vector3 ends [ 2 ] = { pose_point ( local, { 0.0f, -solid.half_height, 0.0f } ), pose_point ( local, { 0.0f, solid.half_height, 0.0f } ) };

	if ( stock::dot ( face.normal, local.position ) < face.offset )
		return;

	proxy segment;
	proxy flat;

	segment.points = ends;
	segment.count = 2;
	flat.points = corners;
	flat.count = 3;

	distance_result near = distance_between ( flat, segment, pose ( ) );

	if ( near.distance - solid.radius > margin )
		return;

	bool crosses = near.overlap || near.distance <= 1.0e-6f;
	mesh_lean lean = crosses ? mesh_lean::FACE : meshes_lean ( face, near.normal );

	if ( lean == mesh_lean::DROP )
		return;

	if ( lean == mesh_lean::FACE || stock::dot ( near.normal, face.normal ) > MANIFOLDS_FACING ) {

		stock::vector3 kept [ 2 ] = { ends [ 0 ], ends [ 1 ] };

		if ( meshing_clip ( face, corners, kept [ 0 ], kept [ 1 ] ) ) {

			for ( int32_t k = 0; k < 2; k++ ) {

				float height = stock::dot ( face.normal, kept [ k ] ) - face.offset;

				if ( height - solid.radius <= margin )
					manifolds_add ( out, pose_point ( at, kept [ k ] - face.normal * ( ( solid.radius + height ) * 0.5f ) ), height - solid.radius, static_cast < uint32_t > ( k ) + 1u );

			}

		}

		out.normal = pose_vector ( at, -face.normal );

		if ( lean == mesh_lean::FACE || out.count > 0 )
			return;

	}

	out.normal = pose_vector ( at, -near.normal );
	manifolds_add ( out, pose_point ( at, near.point_b - near.normal * ( ( solid.radius + near.distance ) * 0.5f ) ), near.distance - solid.radius, 0 );

}

physics::edge_query physics::meshing_hull_edges ( const hull_view& solid, stock::vector3 middle, const mesh_face& face, const stock::vector3* corners, const collide_room& room ) {

	edge_query best;

	for ( int32_t i = 0; i < solid.edge_count; i++ ) {

		const hull_edge& one = solid.edges [ i ];

		if ( one.twin < i )
			continue;

		stock::vector3 n1 = room.normals [ one.face ];
		stock::vector3 n2 = room.normals [ solid.edges [ one.twin ].face ];
		stock::vector3 from = room.points [ one.origin ];
		stock::vector3 along = room.points [ solid.edges [ one.next ].origin ] - from;

		for ( int32_t s = 0; s < 3; s++ ) {

			if ( face.edges [ s ] == mesh_edge::FLAT || !manifolds_minkowski_face ( n1, n2, -face.normal, -face.far [ s ] ) )
				continue;

			stock::vector3 axis;
			float separation = manifolds_edge_separation ( from, along, corners [ s ], corners [ ( s + 1 ) % 3 ] - corners [ s ], middle, axis );

			if ( separation > best.separation ) {

				best.separation = separation;
				best.first = i;
				best.second = s;
				best.axis = axis;

			}

		}

	}

	return best;

}

void physics::meshing_hull ( const hull_view& solid, const pose& local, const mesh_face& face, const stock::vector3* corners, const pose& at, float margin, collide_room& room, manifold& out ) {

	stock::vector3 middle = pose_point ( local, solid.centroid );
	float lowest = FRAMES_HUGE;

	if ( stock::dot ( face.normal, middle ) < face.offset )
		return;

	manifolds_ensure ( room, solid.point_count, solid.face_count );

	for ( int32_t i = 0; i < solid.point_count; i++ ) {

		room.points [ i ] = pose_point ( local, solid.points [ i ] );
		lowest = stock::min ( lowest, stock::dot ( face.normal, room.points [ i ] ) );

	}

	float depth = lowest - face.offset;

	if ( depth > margin )
		return;

	face_query best;

	for ( int32_t f = 0; f < solid.face_count; f++ ) {

		stock::vector3 normal = stock::rotate ( local.rotation, solid.faces [ f ].normal );
		float offset = solid.faces [ f ].offset + stock::dot ( normal, local.position );
		float separation = stock::min ( stock::dot ( normal, corners [ 0 ] ), stock::min ( stock::dot ( normal, corners [ 1 ] ), stock::dot ( normal, corners [ 2 ] ) ) ) - offset;

		room.normals [ f ] = normal;
		room.offsets [ f ] = offset;

		if ( separation > margin )
			return;

		if ( separation > best.separation ) {

			best.separation = separation;
			best.face = f;

		}

	}

	edge_query edge = meshing_hull_edges ( solid, middle, face, corners, room );

	if ( edge.first >= 0 && edge.separation > margin )
		return;

	if ( edge.first >= 0 && edge.separation > MANIFOLDS_EDGE_TOLERANCE * stock::max ( depth, best.separation ) + MANIFOLDS_SLOP * 0.5f ) {

		const hull_edge& one = solid.edges [ edge.first ];
		float s = 0.0f;
		float t = 0.0f;
		stock::vector3 c1;
		stock::vector3 c2;

		frames_closest_segments ( room.points [ one.origin ], room.points [ solid.edges [ one.next ].origin ], corners [ edge.second ], corners [ ( edge.second + 1 ) % 3 ], s, t, c1, c2 );
		out.normal = pose_vector ( at, edge.axis );
		manifolds_add ( out, pose_point ( at, ( c1 + c2 ) * 0.5f ), edge.separation, MANIFOLDS_EDGES | ( ( static_cast < uint32_t > ( edge.first ) & 0xFFFu ) << 12 ) | static_cast < uint32_t > ( edge.second ) );

		return;

	}

	if ( best.separation > MANIFOLDS_FACE_TOLERANCE * depth + MANIFOLDS_SLOP * 0.5f ) {

		stock::vector3 reference = room.normals [ best.face ];
		mesh_lean lean = meshes_lean ( face, -reference );

		if ( lean == mesh_lean::DROP )
			return;

		if ( lean == mesh_lean::KEEP ) {

			manifolds_clip_faces ( room.points.data ( ), solid.edges, solid.faces [ best.face ].edge, reference, corners, meshing_edges, 0, static_cast < uint32_t > ( best.face + 1 ) << 22, room );
			manifolds_keep ( room, reference, room.offsets [ best.face ], false, at, margin, out );

			return;

		}

	}

	int32_t incident = 0;
	float least = FRAMES_HUGE;

	for ( int32_t f = 0; f < solid.face_count; f++ ) {

		float along = stock::dot ( room.normals [ f ], face.normal );

		if ( along < least ) {

			least = along;
			incident = f;

		}

	}

	manifolds_clip_faces ( corners, meshing_edges, 0, face.normal, room.points.data ( ), solid.edges, solid.faces [ incident ].edge, MANIFOLDS_FROM_B, room );
	manifolds_keep ( room, face.normal, face.offset, true, at, margin, out );

}
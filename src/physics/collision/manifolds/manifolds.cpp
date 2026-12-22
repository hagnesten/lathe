#include "physics/collision/manifolds/manifolds.h"
#include "physics/collision/boxes/boxes.h"
#include "physics/geometry/distance/distance.h"
#include "stock/math/scalar/scalar.h"

void physics::manifolds_collide ( const shape& a, const hull* hull_a, const pose& at_a, const shape& b, const hull* hull_b, const pose& at_b, float margin, collide_room& room, manifold& out ) {

	box_hull box_a;
	box_hull box_b;

	out = manifold ( );

	if ( a.kind == shape_kind::SPHERE ) {

		if ( b.kind == shape_kind::SPHERE )
			manifolds_spheres ( at_a.position, a.radius, at_b.position, b.radius, margin, out );
		else if ( b.kind == shape_kind::CAPSULE )
			manifolds_sphere_capsule ( at_a.position, a.radius, b, at_b, margin, out );
		else
			manifolds_sphere_hull ( at_a.position, a.radius, shapes_hull_view ( b, hull_b, box_b ), at_b, margin, out );

		return;

	}

	if ( a.kind == shape_kind::CAPSULE ) {

		if ( b.kind == shape_kind::SPHERE ) {

			manifolds_sphere_capsule ( at_b.position, b.radius, a, at_a, margin, out );
			manifolds_flip ( out );

		} else if ( b.kind == shape_kind::CAPSULE ) {

			manifolds_capsules ( a, at_a, b, at_b, margin, out );

		} else {

			manifolds_capsule_hull ( a, at_a, shapes_hull_view ( b, hull_b, box_b ), at_b, margin, out );

		}

		return;

	}

	if ( a.kind == shape_kind::BOX && b.kind == shape_kind::BOX ) {

		boxes_collide ( a.half, at_a, b.half, at_b, margin, room, out );

		return;

	}

	hull_view view_a = shapes_hull_view ( a, hull_a, box_a );

	if ( b.kind == shape_kind::SPHERE ) {

		manifolds_sphere_hull ( at_b.position, b.radius, view_a, at_a, margin, out );
		manifolds_flip ( out );

	} else if ( b.kind == shape_kind::CAPSULE ) {

		manifolds_capsule_hull ( b, at_b, view_a, at_a, margin, out );
		manifolds_flip ( out );

	} else {

		manifolds_hulls ( view_a, at_a, shapes_hull_view ( b, hull_b, box_b ), at_b, margin, room, out );

	}

}

void physics::manifolds_flip ( manifold& out ) {

	out.normal = -out.normal;

}

void physics::manifolds_add ( manifold& out, stock::vector3 point, float separation, uint32_t id ) {

	if ( out.count >= MANIFOLDS_POINTS_MOST )
		return;

	manifold_point& made = out.points [ out.count++ ];

	made = manifold_point ( );
	made.point = point;
	made.separation = separation;
	made.id = id;

}

void physics::manifolds_spheres ( stock::vector3 center_a, float radius_a, stock::vector3 center_b, float radius_b, float margin, manifold& out ) {

	stock::vector3 apart = center_b - center_a;
	float length = stock::length ( apart );
	float separation = length - radius_a - radius_b;

	if ( separation > margin )
		return;

	stock::vector3 normal = length > FRAMES_TINY ? apart / length : stock::vector3 { 0.0f, 1.0f, 0.0f };
	stock::vector3 on_a = center_a + normal * radius_a;
	stock::vector3 on_b = center_b - normal * radius_b;

	out.normal = normal;
	manifolds_add ( out, ( on_a + on_b ) * 0.5f, separation, 0 );

}

void physics::manifolds_sphere_capsule ( stock::vector3 center, float radius, const shape& capsule, const pose& at, float margin, manifold& out ) {

	stock::vector3 from = pose_point ( at, { 0.0f, -capsule.half_height, 0.0f } );
	stock::vector3 to = pose_point ( at, { 0.0f, capsule.half_height, 0.0f } );
	float along = 0.0f;
	stock::vector3 nearest = frames_closest_on_segment ( center, from, to, along );

	manifolds_spheres ( center, radius, nearest, capsule.radius, margin, out );

}

void physics::manifolds_capsules ( const shape& a, const pose& at_a, const shape& b, const pose& at_b, float margin, manifold& out ) {

	stock::vector3 p1 = pose_point ( at_a, { 0.0f, -a.half_height, 0.0f } );
	stock::vector3 q1 = pose_point ( at_a, { 0.0f, a.half_height, 0.0f } );
	stock::vector3 p2 = pose_point ( at_b, { 0.0f, -b.half_height, 0.0f } );
	stock::vector3 q2 = pose_point ( at_b, { 0.0f, b.half_height, 0.0f } );
	float s = 0.0f;
	float t = 0.0f;
	stock::vector3 c1;
	stock::vector3 c2;

	frames_closest_segments ( p1, q1, p2, q2, s, t, c1, c2 );

	stock::vector3 apart = c2 - c1;
	float length = stock::length ( apart );
	stock::vector3 axis_a = q1 - p1;
	stock::vector3 axis_b = q2 - p2;
	stock::vector3 normal;

	if ( length > FRAMES_TINY ) {

		normal = apart / length;

	} else {

		normal = stock::normalize ( stock::cross ( axis_a, axis_b ) );

		if ( stock::length_squared ( normal ) == 0.0f )
			normal = stock::any_perpendicular ( stock::length_squared ( axis_a ) > 0.0f ? axis_a : stock::vector3 { 0.0f, 1.0f, 0.0f } );

		if ( stock::dot ( normal, at_b.position - at_a.position ) < 0.0f )
			normal = -normal;

	}

	float separation = length - a.radius - b.radius;

	if ( separation > margin )
		return;

	out.normal = normal;

	float size_a = stock::length ( axis_a );
	float size_b = stock::length ( axis_b );

	if ( size_a > FRAMES_TINY && size_b > FRAMES_TINY && stock::abs ( stock::dot ( axis_a, axis_b ) ) > MANIFOLDS_PARALLEL * size_a * size_b ) {

		stock::vector3 unit = axis_a / size_a;
		float first = stock::dot ( p2 - p1, unit );
		float second = stock::dot ( q2 - p1, unit );
		float low = stock::max ( 0.0f, stock::min ( first, second ) );
		float high = stock::min ( size_a, stock::max ( first, second ) );

		if ( high - low > 0.01f * size_a ) {

			const float ends [ 2 ] = { low, high };

			for ( int32_t k = 0; k < 2; k++ ) {

				stock::vector3 on_a = p1 + unit * ends [ k ];
				float along = 0.0f;
				stock::vector3 on_b = frames_closest_on_segment ( on_a, p2, q2, along );
				float depth = stock::dot ( on_b - on_a, normal ) - a.radius - b.radius;

				if ( depth <= margin )
					manifolds_add ( out, ( on_a + normal * a.radius + on_b - normal * b.radius ) * 0.5f, depth, static_cast < uint32_t > ( k ) );

			}

			if ( out.count > 0 )
				return;

		}

	}

	manifolds_add ( out, ( c1 + normal * a.radius + c2 - normal * b.radius ) * 0.5f, separation, 0 );

}

void physics::manifolds_sphere_hull ( stock::vector3 center, float radius, const hull_view& solid, const pose& at, float margin, manifold& out ) {

	stock::vector3 local = pose_point_back ( at, center );
	proxy point;
	proxy body;

	point.points = &local;
	point.count = 1;
	body.points = solid.points;
	body.count = solid.point_count;

	distance_result near = distance_between ( point, body, pose ( ) );
	stock::vector3 normal;
	stock::vector3 on_hull;
	float separation = 0.0f;

	if ( !near.overlap && near.distance > 1.0e-6f ) {

		separation = near.distance - radius;

		if ( separation > margin )
			return;

		normal = near.normal;
		on_hull = near.point_b;

	} else {

		face_query best;

		for ( int32_t f = 0; f < solid.face_count; f++ ) {

			float above = stock::dot ( solid.faces [ f ].normal, local ) - solid.faces [ f ].offset;

			if ( above > best.separation ) {

				best.separation = above;
				best.face = f;

			}

		}

		if ( best.face < 0 )
			return;

		separation = best.separation - radius;

		if ( separation > margin )
			return;

		normal = -solid.faces [ best.face ].normal;
		on_hull = local + normal * best.separation;

	}

	stock::vector3 on_sphere = local + normal * radius;

	out.normal = pose_vector ( at, normal );
	manifolds_add ( out, pose_point ( at, ( on_sphere + on_hull ) * 0.5f ), separation, 0 );

}

bool physics::manifolds_clip_segment ( const hull_view& solid, int32_t face, stock::vector3& from, stock::vector3& to ) {

	const hull_face& plane = solid.faces [ face ];
	int32_t edge = plane.edge;
	int32_t steps = 0;

	do {

		stock::vector3 start = solid.points [ solid.edges [ edge ].origin ];
		stock::vector3 end = solid.points [ solid.edges [ solid.edges [ edge ].next ].origin ];
		stock::vector3 side = stock::cross ( end - start, plane.normal );
		float offset = stock::dot ( side, start );
		float a = stock::dot ( side, from ) - offset;
		float b = stock::dot ( side, to ) - offset;

		if ( a > 0.0f && b > 0.0f )
			return false;

		if ( a > 0.0f )
			from = from + ( to - from ) * ( a / ( a - b ) );
		else if ( b > 0.0f )
			to = to + ( from - to ) * ( b / ( b - a ) );

		edge = solid.edges [ edge ].next;
		steps++;

	} while ( edge != plane.edge && steps < solid.edge_count );

	return true;

}

void physics::manifolds_capsule_hull ( const shape& capsule, const pose& at_capsule, const hull_view& solid, const pose& at, float margin, manifold& out ) {

	pose relative = pose_between ( at, at_capsule );
	float r = capsule.radius;
	stock::vector3 ends [ 2 ] = { pose_point ( relative, { 0.0f, -capsule.half_height, 0.0f } ), pose_point ( relative, { 0.0f, capsule.half_height, 0.0f } ) };
	stock::vector3 axis = ends [ 1 ] - ends [ 0 ];
	float axis_length = stock::length ( axis );
	stock::vector3 unit = axis_length > FRAMES_TINY ? axis / axis_length : stock::vector3 { 0.0f, 1.0f, 0.0f };
	proxy segment;
	proxy body;

	segment.points = ends;
	segment.count = 2;
	segment.radius = r;
	body.points = solid.points;
	body.count = solid.point_count;

	distance_result near = distance_between ( segment, body, pose ( ) );

	if ( !near.overlap && near.distance + r > 1.0e-6f ) {

		if ( near.distance > margin )
			return;

		stock::vector3 normal = near.normal;
		int32_t facing = -1;
		float best = -FRAMES_HUGE;

		for ( int32_t f = 0; f < solid.face_count; f++ ) {

			float along = -stock::dot ( solid.faces [ f ].normal, normal );

			if ( along > best ) {

				best = along;
				facing = f;

			}

		}

		if ( facing >= 0 && best > MANIFOLDS_FACING && stock::abs ( stock::dot ( unit, solid.faces [ facing ].normal ) ) < MANIFOLDS_FLAT ) {

			stock::vector3 from = ends [ 0 ];
			stock::vector3 to = ends [ 1 ];
			const hull_face& plane = solid.faces [ facing ];

			if ( manifolds_clip_segment ( solid, facing, from, to ) ) {

				const stock::vector3 kept [ 2 ] = { from, to };

				for ( int32_t k = 0; k < 2; k++ ) {

					float height = stock::dot ( plane.normal, kept [ k ] ) - plane.offset;
					float depth = height - r;

					if ( depth <= margin )
						manifolds_add ( out, pose_point ( at, kept [ k ] - plane.normal * ( ( r + height ) * 0.5f ) ), depth, static_cast < uint32_t > ( ( facing << 1 ) | k ) );

				}

				if ( out.count > 0 ) {

					out.normal = pose_vector ( at, -plane.normal );

					return;

				}

			}

		}

		out.normal = pose_vector ( at, normal );
		manifolds_add ( out, pose_point ( at, ( near.point_a + near.point_b ) * 0.5f ), near.distance, 0 );

		return;

	}

	face_query face;
	edge_query edge;
	stock::vector3 middle = ( ends [ 0 ] + ends [ 1 ] ) * 0.5f;

	for ( int32_t f = 0; f < solid.face_count; f++ ) {

		const hull_face& plane = solid.faces [ f ];
		float depth = stock::min ( stock::dot ( plane.normal, ends [ 0 ] ), stock::dot ( plane.normal, ends [ 1 ] ) ) - plane.offset - r;

		if ( depth > face.separation ) {

			face.separation = depth;
			face.face = f;

		}

	}

	if ( face.face < 0 || face.separation > margin )
		return;

	for ( int32_t e = 0; e < solid.edge_count; e++ ) {

		const hull_edge& one = solid.edges [ e ];

		if ( one.twin < e )
			continue;

		stock::vector3 v0 = solid.points [ one.origin ];
		stock::vector3 v1 = solid.points [ solid.edges [ one.next ].origin ];
		stock::vector3 across = stock::cross ( axis, v1 - v0 );
		float size = stock::length ( across );

		if ( !( size > 1.0e-3f * axis_length * stock::length ( v1 - v0 ) ) )
			continue;

		across = across / size;

		if ( stock::dot ( across, middle - solid.centroid ) < 0.0f )
			across = -across;

		float most = -FRAMES_HUGE;

		for ( int32_t i = 0; i < solid.point_count; i++ )
			most = stock::max ( most, stock::dot ( across, solid.points [ i ] ) );

		float depth = stock::min ( stock::dot ( across, ends [ 0 ] ), stock::dot ( across, ends [ 1 ] ) ) - most - r;

		if ( depth > edge.separation ) {

			edge.separation = depth;
			edge.first = e;
			edge.axis = across;

		}

	}

	if ( edge.first >= 0 && edge.separation > margin )
		return;

	if ( edge.first >= 0 && edge.separation > face.separation + MANIFOLDS_SLOP ) {

		const hull_edge& one = solid.edges [ edge.first ];
		float s = 0.0f;
		float t = 0.0f;
		stock::vector3 c1;
		stock::vector3 c2;

		frames_closest_segments ( ends [ 0 ], ends [ 1 ], solid.points [ one.origin ], solid.points [ solid.edges [ one.next ].origin ], s, t, c1, c2 );
		out.normal = pose_vector ( at, -edge.axis );
		manifolds_add ( out, pose_point ( at, ( c1 - edge.axis * r + c2 ) * 0.5f ), edge.separation, MANIFOLDS_EDGES | static_cast < uint32_t > ( edge.first ) );

		return;

	}

	const hull_face& plane = solid.faces [ face.face ];
	stock::vector3 from = ends [ 0 ];
	stock::vector3 to = ends [ 1 ];

	out.normal = pose_vector ( at, -plane.normal );

	if ( manifolds_clip_segment ( solid, face.face, from, to ) ) {

		const stock::vector3 kept [ 2 ] = { from, to };

		for ( int32_t k = 0; k < 2; k++ ) {

			float height = stock::dot ( plane.normal, kept [ k ] ) - plane.offset;
			float depth = height - r;

			if ( depth <= margin )
				manifolds_add ( out, pose_point ( at, kept [ k ] - plane.normal * ( ( r + height ) * 0.5f ) ), depth, static_cast < uint32_t > ( ( face.face << 1 ) | k ) );

		}

	}

	if ( out.count == 0 ) {

		int32_t deeper = stock::dot ( plane.normal, ends [ 0 ] ) < stock::dot ( plane.normal, ends [ 1 ] ) ? 0 : 1;
		float height = stock::dot ( plane.normal, ends [ deeper ] ) - plane.offset;

		manifolds_add ( out, pose_point ( at, ends [ deeper ] - plane.normal * ( ( r + height ) * 0.5f ) ), height - r, static_cast < uint32_t > ( ( face.face << 1 ) | deeper ) );

	}

}

bool physics::manifolds_minkowski_face ( stock::vector3 a, stock::vector3 b, stock::vector3 c, stock::vector3 d ) {

	stock::vector3 b_a = stock::cross ( b, a );
	stock::vector3 d_c = stock::cross ( d, c );
	float cba = stock::dot ( c, b_a );
	float dba = stock::dot ( d, b_a );
	float adc = stock::dot ( a, d_c );
	float bdc = stock::dot ( b, d_c );

	return cba * dba < 0.0f && adc * bdc < 0.0f && cba * bdc > 0.0f;

}

float physics::manifolds_edge_separation ( stock::vector3 p1, stock::vector3 e1, stock::vector3 p2, stock::vector3 e2, stock::vector3 center, stock::vector3& axis ) {

	stock::vector3 across = stock::cross ( e1, e2 );
	float size = stock::length ( across );

	if ( size < 0.005f * stock::sqrt ( stock::length_squared ( e1 ) * stock::length_squared ( e2 ) ) )
		return -FRAMES_HUGE;

	across = across / size;

	if ( stock::dot ( across, p1 - center ) < 0.0f )
		across = -across;

	axis = across;

	return stock::dot ( across, p2 - p1 );

}

void physics::manifolds_ensure ( collide_room& room, int32_t points, int32_t faces ) {

	if ( room.points.count ( ) < points )
		room.points.resize ( points );

	if ( room.normals.count ( ) < faces )
		room.normals.resize ( faces );

	if ( room.offsets.count ( ) < faces )
		room.offsets.resize ( faces );

}

void physics::manifolds_clip_faces ( const stock::vector3* ref_points, const hull_edge* ref_edges, int32_t ref_face_edge, stock::vector3 ref_normal, const stock::vector3* incident_points, const hull_edge* incident_edges, int32_t incident_face_edge, uint32_t base, collide_room& room ) {

	int32_t edge = incident_face_edge;
	int32_t steps = 0;

	room.first.clear ( );

	do {

		clip_point made;

		made.point = incident_points [ incident_edges [ edge ].origin ];
		made.id = base | ( static_cast < uint32_t > ( incident_edges [ edge ].origin ) & 0x3FFu );
		room.first.push ( made );
		edge = incident_edges [ edge ].next;
		steps++;

	} while ( edge != incident_face_edge && steps < HULLS_EDGES_MOST );

	edge = ref_face_edge;
	steps = 0;

	do {

		stock::vector3 start = ref_points [ ref_edges [ edge ].origin ];
		stock::vector3 end = ref_points [ ref_edges [ ref_edges [ edge ].next ].origin ];
		stock::vector3 side = stock::cross ( end - start, ref_normal );

		manifolds_clip_plane ( room, side, stock::dot ( side, start ), base, steps );
		edge = ref_edges [ edge ].next;
		steps++;

	} while ( edge != ref_face_edge && steps < HULLS_EDGES_MOST );

}

void physics::manifolds_clip_plane ( collide_room& room, stock::vector3 side, float offset, uint32_t base, int32_t step ) {

	int32_t count = room.first.count ( );
	bool inside = true;

	for ( const clip_point& one : room.first )
		inside = inside && stock::dot ( side, one.point ) <= offset;

	if ( inside )
		return;

	room.second.clear ( );

	for ( int32_t k = 0; k < count; k++ ) {

		const clip_point& p = room.first [ k ];
		const clip_point& q = room.first [ ( k + 1 ) % count ];
		float dp = stock::dot ( side, p.point ) - offset;
		float dq = stock::dot ( side, q.point ) - offset;

		if ( dp <= 0.0f )
			room.second.push ( p );

		if ( ( dp < 0.0f && dq > 0.0f ) || ( dp > 0.0f && dq < 0.0f ) ) {

			clip_point made;
			uint32_t mixed = ( p.id ^ ( q.id * 31u ) ) & 0x7FFu;

			made.point = p.point + ( q.point - p.point ) * ( dp / ( dp - dq ) );
			made.id = base | MANIFOLDS_CLIPPED | ( mixed << 10 ) | ( static_cast < uint32_t > ( step ) & 0x3FFu );
			room.second.push ( made );

		}

	}

	stock::swap ( room.first, room.second );

}

void physics::manifolds_keep ( collide_room& room, stock::vector3 reference, float offset, bool from_b, const pose& at, float margin, manifold& out ) {

	room.second.clear ( );

	for ( clip_point one : room.first ) {

		one.separation = stock::dot ( reference, one.point ) - offset;

		if ( one.separation <= margin )
			room.second.push ( one );

	}

	manifolds_reduce ( room.second, reference );
	out.normal = pose_vector ( at, from_b ? -reference : reference );

	for ( const clip_point& one : room.second )
		manifolds_add ( out, pose_point ( at, one.point - reference * ( one.separation * 0.5f ) ), one.separation, one.id );

}

void physics::manifolds_reduce ( stock::list < clip_point >& points, stock::vector3 normal ) {

	int32_t count = points.count ( );

	if ( count <= MANIFOLDS_POINTS_MOST )
		return;

	int32_t picks [ 4 ] = { 0, -1, -1, -1 };

	for ( int32_t i = 1; i < count; i++ )
		if ( points [ i ].separation < points [ picks [ 0 ] ].separation )
			picks [ 0 ] = i;

	float farthest = -1.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		float size = stock::length_squared ( points [ i ].point - points [ picks [ 0 ] ].point );

		if ( i != picks [ 0 ] && size > farthest ) {

			farthest = size;
			picks [ 1 ] = i;

		}

	}

	auto area = [ & ] ( int32_t i ) {

		stock::vector3 a = points [ picks [ 0 ] ].point - points [ i ].point;
		stock::vector3 b = points [ picks [ 1 ] ].point - points [ i ].point;

		return stock::dot ( stock::cross ( a, b ), normal );

	};

	float widest = -1.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		float size = stock::abs ( area ( i ) );

		if ( i != picks [ 0 ] && i != picks [ 1 ] && size > widest ) {

			widest = size;
			picks [ 2 ] = i;

		}

	}

	float side = area ( picks [ 2 ] ) >= 0.0f ? -1.0f : 1.0f;
	float best = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		float size = side * area ( i );

		if ( i != picks [ 0 ] && i != picks [ 1 ] && i != picks [ 2 ] && size > best ) {

			best = size;
			picks [ 3 ] = i;

		}

	}

	clip_point kept [ 4 ];
	int32_t used = 0;

	for ( int32_t pick : picks )
		if ( pick >= 0 )
			kept [ used++ ] = points [ pick ];

	points.clear ( );
	points.add ( kept, used );

}

void physics::manifolds_hulls ( const hull_view& a, const pose& at_a, const hull_view& b, const pose& at_b, float margin, collide_room& room, manifold& out ) {

	pose relative = pose_between ( at_a, at_b );

	manifolds_ensure ( room, b.point_count, b.face_count );

	stock::vector3* points = room.points.data ( );
	stock::vector3* normals = room.normals.data ( );
	float* offsets = room.offsets.data ( );

	for ( int32_t i = 0; i < b.point_count; i++ )
		points [ i ] = pose_point ( relative, b.points [ i ] );

	for ( int32_t f = 0; f < b.face_count; f++ ) {

		normals [ f ] = stock::rotate ( relative.rotation, b.faces [ f ].normal );
		offsets [ f ] = b.faces [ f ].offset + stock::dot ( normals [ f ], relative.position );

	}

	face_query face_a;

	for ( int32_t f = 0; f < a.face_count; f++ ) {

		stock::vector3 normal = a.faces [ f ].normal;
		float least = FRAMES_HUGE;

		for ( int32_t i = 0; i < b.point_count; i++ )
			least = stock::min ( least, stock::dot ( normal, points [ i ] ) );

		float separation = least - a.faces [ f ].offset;

		if ( separation > face_a.separation ) {

			face_a.separation = separation;
			face_a.face = f;

		}

	}

	if ( face_a.separation > margin )
		return;

	face_query face_b;

	for ( int32_t f = 0; f < b.face_count; f++ ) {

		float least = FRAMES_HUGE;

		for ( int32_t i = 0; i < a.point_count; i++ )
			least = stock::min ( least, stock::dot ( normals [ f ], a.points [ i ] ) );

		float separation = least - offsets [ f ];

		if ( separation > face_b.separation ) {

			face_b.separation = separation;
			face_b.face = f;

		}

	}

	if ( face_b.separation > margin )
		return;

	edge_query edge;

	for ( int32_t i = 0; i < a.edge_count; i++ ) {

		const hull_edge& one = a.edges [ i ];

		if ( one.twin < i )
			continue;

		stock::vector3 p1 = a.points [ one.origin ];
		stock::vector3 u1 = a.points [ a.edges [ one.next ].origin ] - p1;
		stock::vector3 n1 = a.faces [ one.face ].normal;
		stock::vector3 n2 = a.faces [ a.edges [ one.twin ].face ].normal;

		for ( int32_t j = 0; j < b.edge_count; j++ ) {

			const hull_edge& two = b.edges [ j ];

			if ( two.twin < j )
				continue;

			if ( !manifolds_minkowski_face ( n1, n2, -normals [ two.face ], -normals [ b.edges [ two.twin ].face ] ) )
				continue;

			stock::vector3 p2 = points [ two.origin ];
			stock::vector3 axis;
			float separation = manifolds_edge_separation ( p1, u1, p2, points [ b.edges [ two.next ].origin ] - p2, a.centroid, axis );

			if ( separation > edge.separation ) {

				edge.separation = separation;
				edge.first = i;
				edge.second = j;
				edge.axis = axis;

			}

		}

	}

	if ( edge.first >= 0 && edge.separation > margin )
		return;

	float face_most = stock::max ( face_a.separation, face_b.separation );

	if ( edge.first >= 0 && edge.separation > MANIFOLDS_EDGE_TOLERANCE * face_most + MANIFOLDS_SLOP * 0.5f ) {

		const hull_edge& one = a.edges [ edge.first ];
		const hull_edge& two = b.edges [ edge.second ];
		float s = 0.0f;
		float t = 0.0f;
		stock::vector3 c1;
		stock::vector3 c2;

		frames_closest_segments ( a.points [ one.origin ], a.points [ a.edges [ one.next ].origin ], points [ two.origin ], points [ b.edges [ two.next ].origin ], s, t, c1, c2 );
		out.normal = pose_vector ( at_a, edge.axis );
		manifolds_add ( out, pose_point ( at_a, ( c1 + c2 ) * 0.5f ), edge.separation, MANIFOLDS_EDGES | ( ( static_cast < uint32_t > ( edge.first ) & 0xFFFu ) << 12 ) | ( static_cast < uint32_t > ( edge.second ) & 0xFFFu ) );

		return;

	}

	stock::vector3 reference;

	if ( face_b.separation > MANIFOLDS_FACE_TOLERANCE * face_a.separation + MANIFOLDS_SLOP * 0.5f ) {

		reference = normals [ face_b.face ];

		int32_t incident = 0;
		float least = FRAMES_HUGE;

		for ( int32_t f = 0; f < a.face_count; f++ ) {

			float along = stock::dot ( a.faces [ f ].normal, reference );

			if ( along < least ) {

				least = along;
				incident = f;

			}

		}

		manifolds_clip_faces ( points, b.edges, b.faces [ face_b.face ].edge, reference, a.points, a.edges, a.faces [ incident ].edge, MANIFOLDS_FROM_B | ( ( static_cast < uint32_t > ( face_b.face ) & 0x1FFu ) << 22 ), room );
		manifolds_keep ( room, reference, offsets [ face_b.face ], true, at_a, margin, out );

	} else {

		reference = a.faces [ face_a.face ].normal;

		int32_t incident = 0;
		float least = FRAMES_HUGE;

		for ( int32_t f = 0; f < b.face_count; f++ ) {

			float along = stock::dot ( normals [ f ], reference );

			if ( along < least ) {

				least = along;
				incident = f;

			}

		}

		manifolds_clip_faces ( a.points, a.edges, a.faces [ face_a.face ].edge, reference, points, b.edges, b.faces [ incident ].edge, ( static_cast < uint32_t > ( face_a.face ) & 0x1FFu ) << 22, room );
		manifolds_keep ( room, reference, a.faces [ face_a.face ].offset, false, at_a, margin, out );

	}

}
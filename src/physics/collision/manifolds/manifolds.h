#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/shapes/shapes.h"

#define MANIFOLDS_POINTS_MOST 4
#define MANIFOLDS_SLOP 0.005f
#define MANIFOLDS_EDGE_TOLERANCE 0.9f
#define MANIFOLDS_FACE_TOLERANCE 0.95f
#define MANIFOLDS_PARALLEL 0.995f
#define MANIFOLDS_FLAT 0.1f
#define MANIFOLDS_FACING 0.98f
#define MANIFOLDS_FROM_B 0x80000000u
#define MANIFOLDS_CLIPPED 0x00200000u
#define MANIFOLDS_EDGES 0x60000000u

namespace physics {

	struct manifold_point {

		stock::vector3 point;
		float separation = 0.0f;
		uint32_t id = 0;
		float normal_impulse = 0.0f;
		float tangent_impulse [ 2 ] = { };
		float most_impulse = 0.0f;

	};

	struct manifold {

		stock::vector3 normal;
		manifold_point points [ MANIFOLDS_POINTS_MOST ];
		int32_t count = 0;

	};

	struct clip_point {

		stock::vector3 point;
		uint32_t id = 0;
		float separation = 0.0f;

	};

	struct face_query {

		int32_t face = -1;
		float separation = -FRAMES_HUGE;

	};

	struct edge_query {

		int32_t first = -1;
		int32_t second = -1;
		float separation = -FRAMES_HUGE;
		stock::vector3 axis;

	};

	struct collide_room {

		stock::list < stock::vector3 > points;
		stock::list < stock::vector3 > normals;
		stock::list < float > offsets;
		stock::list < clip_point > first;
		stock::list < clip_point > second;

	};

	void manifolds_collide ( const shape& a, const hull* hull_a, const pose& at_a, const shape& b, const hull* hull_b, const pose& at_b, float margin, collide_room& room, manifold& out );

	void manifolds_flip ( manifold& out );

	void manifolds_add ( manifold& out, stock::vector3 point, float separation, uint32_t id );

	void manifolds_spheres ( stock::vector3 center_a, float radius_a, stock::vector3 center_b, float radius_b, float margin, manifold& out );

	void manifolds_sphere_capsule ( stock::vector3 center, float radius, const shape& capsule, const pose& at, float margin, manifold& out );

	void manifolds_capsules ( const shape& a, const pose& at_a, const shape& b, const pose& at_b, float margin, manifold& out );

	void manifolds_sphere_hull ( stock::vector3 center, float radius, const hull_view& solid, const pose& at, float margin, manifold& out );

	void manifolds_capsule_hull ( const shape& capsule, const pose& at_capsule, const hull_view& solid, const pose& at, float margin, manifold& out );

	void manifolds_hulls ( const hull_view& a, const pose& at_a, const hull_view& b, const pose& at_b, float margin, collide_room& room, manifold& out );

	bool manifolds_clip_segment ( const hull_view& solid, int32_t face, stock::vector3& from, stock::vector3& to );

	bool manifolds_minkowski_face ( stock::vector3 a, stock::vector3 b, stock::vector3 c, stock::vector3 d );

	float manifolds_edge_separation ( stock::vector3 p1, stock::vector3 e1, stock::vector3 p2, stock::vector3 e2, stock::vector3 center, stock::vector3& axis );

	void manifolds_clip_faces ( const stock::vector3* ref_points, const hull_edge* ref_edges, int32_t ref_face_edge, stock::vector3 ref_normal, const stock::vector3* incident_points, const hull_edge* incident_edges, int32_t incident_face_edge, uint32_t base, collide_room& room );

	void manifolds_clip_plane ( collide_room& room, stock::vector3 side, float offset, uint32_t base, int32_t step );

	void manifolds_keep ( collide_room& room, stock::vector3 reference, float offset, bool from_b, const pose& at, float margin, manifold& out );

	void manifolds_reduce ( stock::list < clip_point >& points, stock::vector3 normal );

	void manifolds_ensure ( collide_room& room, int32_t points, int32_t faces );

}
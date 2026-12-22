#pragma once

#include "stock/essentials/integers/integers.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/geometry/meshes/meshes.h"
#include "physics/collision/manifolds/manifolds.h"

#define MESHING_EDGE_ROOM 0.01f

namespace physics {

	extern const hull_edge meshing_edges [ 3 ];

	void meshing_collide ( const shape& solid, const hull* form, const pose& at_solid, const mesh& ground, int32_t part, const pose& at_ground, float margin, collide_room& room, manifold& out );

	void meshing_sphere ( stock::vector3 center, float radius, const mesh_face& face, const stock::vector3* corners, const pose& at, float margin, manifold& out );

	void meshing_capsule ( const shape& solid, const pose& local, const mesh_face& face, const stock::vector3* corners, const pose& at, float margin, manifold& out );

	bool meshing_clip ( const mesh_face& face, const stock::vector3* corners, stock::vector3& from, stock::vector3& to );

	void meshing_hull ( const hull_view& solid, const pose& local, const mesh_face& face, const stock::vector3* corners, const pose& at, float margin, collide_room& room, manifold& out );

	edge_query meshing_hull_edges ( const hull_view& solid, stock::vector3 middle, const mesh_face& face, const stock::vector3* corners, const collide_room& room );

}
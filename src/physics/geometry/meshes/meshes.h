#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"

#define MESHES_NONE -1
#define MESHES_LEAF 4
#define MESHES_POINTS_MOST 0x1000000
#define MESHES_FLAT 0.01f
#define MESHES_LEAN 0.001f

namespace physics {

	enum class mesh_edge : uint8_t {

		OPEN,
		FLAT,
		RIDGE

	};

	enum class mesh_lean : uint8_t {

		KEEP,
		FACE,
		DROP

	};

	struct mesh_face {

		int32_t corners [ 3 ] = { };
		int32_t source = 0;
		stock::vector3 normal;
		float offset = 0.0f;
		mesh_edge edges [ 3 ] = { };
		stock::vector3 sides [ 3 ];
		stock::vector3 far [ 3 ];
		stock::vector3 past [ 3 ];

	};

	struct mesh_node {

		bounds box;
		int32_t next = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct mesh_level {

		int32_t first = 0;
		int32_t columns = 0;
		int32_t rows = 0;

	};

	struct mesh_reach {

		float low = FRAMES_HUGE;
		float high = -FRAMES_HUGE;

	};

	struct mesh_field {

		int32_t columns = 0;
		int32_t rows = 0;
		stock::vector2 cell;
		stock::list < float > heights;
		stock::list < uint8_t > holes;
		stock::list < mesh_level > levels;
		stock::list < mesh_reach > spans;

	};

	struct mesh {
		stock::list < stock::vector3 > points;
		stock::list < mesh_face > faces;
		stock::list < mesh_node > nodes;
		mesh_field field;
		stock::vector3 center;
		stock::vector3 half;

	};

	struct mesh_half_edge {

		uint64_t key = 0;
		int32_t face = 0;
		int32_t side = 0;

	};

	struct mesh_span {

		int32_t from = 0;
		int32_t to = 0;

	};

	bool meshes_build ( const stock::vector3* points, int32_t point_count, const int32_t* corners, int32_t face_count, mesh& out, stock::text& why );

	void meshes_weld ( const stock::vector3* points, int32_t count, mesh& out, stock::list < int32_t >& where );

	void meshes_join ( mesh& of );

	void meshes_sort ( mesh& of );

	int32_t meshes_split ( mesh& of, int32_t from, int32_t to );

	int32_t meshes_count ( const mesh& of );

	bool meshes_hole ( const mesh& of, int32_t face );

	const mesh_face& meshes_face ( const mesh& of, int32_t face, mesh_face& room );

	stock::vector3 meshes_point ( const mesh& of, int32_t point );

	mesh_edge meshes_edge ( stock::vector3 mine, stock::vector3 beside, stock::vector3 along );

	stock::vector3 meshes_middle ( const mesh& of, const mesh_face& face );

	void meshes_corners ( const mesh& of, int32_t face, stock::vector3* out );

	void meshes_find ( const mesh& of, const bounds& area, stock::list < int32_t >& out );

	void meshes_find_along ( const mesh& of, stock::vector3 from, stock::vector3 way, stock::list < int32_t >& out );

	bool meshes_ray ( const mesh& of, int32_t face, stock::vector3 from, stock::vector3 way, float& fraction, bool& front );

	mesh_lean meshes_lean ( const mesh_face& face, stock::vector3 direction );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/matrices/matrices.h"
#include "physics/geometry/frames/frames.h"

#define HULLS_INPUT_MOST 4096
#define HULLS_POINTS_MOST 256
#define HULLS_FACES_MOST 512
#define HULLS_EDGES_MOST 1536
#define HULLS_SIDES_MOST 64
#define HULLS_MERGE_COSINE 0.99999f
#define HULLS_SLIVER 64.0f
#define HULLS_LEVEL 0.000002f
#define HULLS_STEPS 1048576.0f
#define HULLS_WRAP_CORNERS 48
#define HULLS_WRAP_STEPS 6

namespace physics {

	struct hull_edge {

		int32_t next = 0;
		int32_t twin = 0;
		int32_t origin = 0;
		int32_t face = 0;

	};

	struct hull_face {

		stock::vector3 normal;
		float offset = 0.0f;
		int32_t edge = 0;

	};

	struct hull {

		stock::list < stock::vector3 > points;
		stock::list < hull_edge > edges;
		stock::list < hull_face > faces;
		stock::vector3 centroid;
		float volume = 0.0f;
		stock::matrix3 inertia;
		bounds box;
		float tolerance = 0.0f;

	};

	struct hull_view {

		const stock::vector3* points = nullptr;
		const hull_edge* edges = nullptr;
		const hull_face* faces = nullptr;
		int32_t point_count = 0;
		int32_t edge_count = 0;
		int32_t face_count = 0;
		stock::vector3 centroid;

	};

	struct box_hull {

		stock::vector3 points [ 8 ];
		hull_face faces [ 6 ];

	};

	struct hull_cell {

		int64_t x = 0;
		int64_t y = 0;
		int64_t z = 0;

	};

	struct hull_triangle {

		int32_t corners [ 3 ] = { };
		hull_cell way;
		double scale = 0.0;
		stock::vector3 normal;
		float width = 0.0f;
		bool alive = true;

	};

	struct hull_edge_key {

		uint64_t key = 0;
		int32_t edge = 0;

	};

	extern const hull_edge hulls_box_edges [ 24 ];

	bool hulls_build ( const stock::vector3* points, int32_t count, hull& out, stock::text& why, int32_t corners_most = HULLS_INPUT_MOST );

	bool hulls_wrap ( const stock::vector3* points, int32_t count, hull& out, stock::text& why );

	bool hulls_from_loops ( const stock::list < stock::vector3 >& points, const stock::list < int32_t >& loops, const stock::list < int32_t >& sizes, hull& out, stock::text& why );

	bool hulls_prism ( float radius, float height, int32_t sides, hull& out );

	bool hulls_pyramid ( float radius, float height, int32_t sides, hull& out );

	double hulls_cell_length ( const hull_cell& cell );

	bool hulls_triangle_plane ( const hull_cell* cells, float step, hull_triangle& face );

	int64_t hulls_triangle_side ( const hull_cell* cells, const hull_triangle& face, int32_t point );

	float hulls_triangle_above ( const hull_cell* cells, const hull_triangle& face, int32_t point );

	int32_t hulls_triangle_with_edge ( const stock::list < hull_triangle >& faces, int32_t from, int32_t to );

	void hulls_mass ( hull& one );

	bool hulls_check ( const hull& one, stock::text& why );

	void hulls_box ( stock::vector3 half, box_hull& out );

	hull_view hulls_box_view ( const box_hull& box );

	hull_view hulls_view ( const hull& one );

	int32_t hulls_support ( const hull_view& view, stock::vector3 direction );

}
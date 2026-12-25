#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/collada/document/document.h"
#include "models/gathering/gathering.h"

#define COLLADA_FACES_POLYLIST 0
#define COLLADA_FACES_TRIANGLES 1
#define COLLADA_FACES_POLYGONS 2
#define COLLADA_FACES_FANS 3
#define COLLADA_FACES_STRIPS 4
#define COLLADA_CORNERS_MOST 65536

namespace models {

	struct collada_faces {

		stock::text symbol;
		stock::list < gathered_corner > corners;
		stock::list < int32_t > counts;

	};

	struct collada_shape {

		int32_t node = XML_NO_NODE;
		stock::text name;
		stock::list < float > positions;
		stock::list < float > uvs;
		stock::list < float > normals;
		stock::list < stock::vector4 > tints;
		stock::list < collada_faces > faces;

	};

	struct collada_inputs {

		int32_t stride = 0;
		int32_t position = -1;
		int32_t normal = -1;
		int32_t uv = -1;
		int32_t tint = -1;
		int32_t uv_set = 0;
		int32_t normals_base = 0;
		int32_t normals_count = 0;
		int32_t uvs_base = 0;
		int32_t uvs_count = 0;
		int32_t tints_base = 0;
		int32_t tints_count = 0;

	};

	struct collada_place_of {

		int32_t source = XML_NO_NODE;
		int32_t base = 0;
		int32_t count = 0;

	};

	struct collada_shape_run {

		int32_t points = 0;
		stock::list < collada_place_of > uvs;
		stock::list < collada_place_of > normals;
		stock::list < collada_place_of > tints;

	};

	collada_place_of collada_values_add ( const collada_file& file, int32_t source, int32_t width, stock::list < collada_place_of >& known, stock::list < float >& out );

	collada_place_of collada_tints_add ( const collada_file& file, int32_t source, stock::list < collada_place_of >& known, stock::list < stock::vector4 >& out );

	bool collada_shape_read ( const collada_file& file, int32_t geometry, collada_shape& out, stock::text& why );

	void collada_input_read ( const collada_file& file, int32_t input, bool shared, collada_shape_run& run, collada_shape& out, collada_inputs& made );

	bool collada_faces_read ( const collada_file& file, int32_t primitive, int32_t kind, collada_shape_run& run, collada_shape& out, stock::text& why );

	bool collada_face_add ( const stock::list < int32_t >& indices, int32_t first, int32_t count, const collada_inputs& inputs, const collada_shape_run& run, collada_faces& out );

}
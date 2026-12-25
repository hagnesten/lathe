#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/json/json.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/model/model.h"

#define GLB_BYTES_MOST 0x70000000ll
#define GLB_VERTICES 34962
#define GLB_INDICES 34963

namespace models {

	struct glb_span {

		int32_t offset = 0;
		int32_t length = 0;
		int32_t target = 0;

	};

	struct glb_list {

		int32_t span = -1;
		int32_t component = 0;
		int32_t count = 0;
		int32_t parts = 1;
		bool bounded = false;
		bool normalized = false;
		stock::list < float > low;
		stock::list < float > high;

	};

	struct glb_target {

		int32_t positions = -1;
		int32_t normals = -1;

	};

	struct glb_part {

		int32_t part = -1;
		int32_t material = -1;
		int32_t indices = -1;
		int32_t positions = -1;
		int32_t normals = -1;
		int32_t tangents = -1;
		int32_t uvs = -1;
		int32_t tints = -1;
		int32_t joints = -1;
		int32_t weights = -1;
		stock::list < glb_target > targets;

	};

	struct glb_extra {

		int32_t parent = -1;
		int32_t camera = -1;
		int32_t lamp = -1;
		stock::vector3 ahead;
		stock::vector3 up;

	};

	struct glb_picture {

		int32_t span = -1;
		bool jpeg = false;
		stock::text name;

	};

	struct glb_file {

		const model* from = nullptr;
		stock::json_writer json;
		stock::list < uint8_t > bytes;
		stock::list < glb_span > spans;
		stock::list < glb_list > lists;
		stock::list < glb_part > parts;
		stock::list < glb_extra > extras;
		stock::list < int32_t > materials;
		stock::list < int32_t > images;
		stock::list < glb_picture > pictures;
		stock::list < int32_t > holders;
		stock::list < int32_t > binds;
		bool loose = false;
		stock::list < stock::list < int32_t > > keys;
		stock::list < stock::list < int32_t > > values;
		stock::text why;

	};

	bool glb_save ( const model& from, const stock::text& path, stock::text& why );

	bool glb_write ( const model& from, const char* side, stock::list < uint8_t >& out, stock::list < uint8_t >& beside, stock::text& why );

	int32_t glb_span_add ( glb_file& file, const void* bytes, int64_t length, int32_t target );

	int32_t glb_floats ( glb_file& file, const stock::list < float >& values, int32_t parts, int32_t target, bool bounded );

	bool glb_part_add ( glb_file& file, int32_t part, stock::list < int32_t >& places );

	void glb_corners ( glb_file& file, const model_part& part, bool mirrored, stock::list < int32_t >& places, stock::list < int32_t >& used, glb_part& made );

	int32_t glb_shorts ( glb_file& file, const stock::list < uint16_t >& values, int32_t parts, bool normalized );

	void glb_vertices ( glb_file& file, const model_part& part, const stock::list < int32_t >& used, glb_part& made );

	void glb_targets ( glb_file& file, const model_part& part, const stock::list < int32_t >& places, int32_t count, glb_part& made );

	int32_t glb_material_of ( glb_file& file, int32_t part );

	bool glb_image_add ( glb_file& file, int32_t image );

	void glb_fixtures ( glb_file& file );

	void glb_motion ( glb_file& file );

	void glb_print ( glb_file& file, const char* side );

	void glb_print_nodes ( glb_file& file );

	void glb_print_node ( glb_file& file, int32_t node );

	void glb_print_place ( glb_file& file, const stock::transform& place );

	void glb_print_meshes ( glb_file& file );

	void glb_print_part ( glb_file& file, const glb_part& one );

	void glb_print_materials ( glb_file& file );

	void glb_print_texture ( glb_file& file, const char* name, int32_t image, const char* extra, float value );

	void glb_print_images ( glb_file& file );

	void glb_print_skins ( glb_file& file );

	void glb_print_clips ( glb_file& file );

	void glb_print_cameras ( glb_file& file );

	void glb_print_lamps ( glb_file& file );

	void glb_print_lists ( glb_file& file );

	void glb_numbers ( stock::json_writer& json, const char* name, const float* values, int32_t count );

	int32_t glb_node_of ( const model& from, int32_t node );

	bool glb_moved ( const model& from, int32_t node );

	stock::text glb_uri ( const char* name );

	const char* glb_shape ( int32_t parts );

}
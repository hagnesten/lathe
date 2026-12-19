#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/fbx/objects/objects.h"

#define FBX_MAP_NONE 0
#define FBX_MAP_CORNER 1
#define FBX_MAP_POINT 2
#define FBX_MAP_POLYGON 3
#define FBX_MAP_SAME 4
#define FBX_EARS_MOST 256
#define FBX_SLOTS_MOST 4096
#define FBX_INDICES_MOST 536870912

namespace models {

	struct fbx_layer {

		int32_t mapping = FBX_MAP_NONE;
		const fbx_value* data = nullptr;
		const fbx_value* index = nullptr;
		int32_t width = 3;
		int32_t items = 0;

	};

	struct fbx_corner {

		int32_t point = 0;
		float normal [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float uv [ 2 ] = { 0.0f, 0.0f };
		float tangent [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	struct fbx_mesh_run {

		const fbx_value* points = nullptr;
		const fbx_value* corners = nullptr;
		int32_t point_count = 0;
		int32_t corner_count = 0;
		int32_t base = 0;
		fbx_layer normals;
		fbx_layer uvs;
		fbx_layer tangents;
		fbx_layer binormals;
		fbx_layer slots;
		stock::list < int32_t > starts;
		stock::list < int32_t > slot_of;
		stock::list < int32_t > materials;
		stock::lookup seen;
		stock::list < int32_t > chain;
		stock::list < fbx_corner > made;
		stock::list < int32_t > point_of;
		stock::list < int32_t > ring;
		stock::list < float > flat;
		stock::list < int32_t > triangles;

	};

	bool fbx_meshes ( fbx_file& file, model& out, stock::text& why );

	bool fbx_mesh ( fbx_file& file, int32_t geometry, int32_t model_object, model& out, stock::text& why );

	void fbx_layer_read ( const fbx_document& from, int32_t geometry, const char* layer, const char* data, const char* index, int32_t width, fbx_layer& out );

	bool fbx_layer_check ( const fbx_document& from, const fbx_layer& layer, int32_t corners, int32_t points, int32_t polygons );

	int32_t fbx_layer_item ( const fbx_document& from, const fbx_layer& layer, int32_t corner, int32_t point, int32_t polygon );

	int32_t fbx_point_of ( const fbx_document& from, const fbx_mesh_run& run, int32_t corner );

	bool fbx_polygons ( const fbx_document& from, fbx_mesh_run& run, stock::text& why );

	void fbx_slots ( const fbx_document& from, fbx_mesh_run& run );

	float fbx_number ( const fbx_document& from, const fbx_value* array, int32_t at );

	void fbx_corner_read ( const fbx_document& from, const fbx_mesh_run& run, int32_t corner, int32_t polygon, fbx_corner& out );

	int32_t fbx_vertex_find ( const fbx_document& from, fbx_mesh_run& run, const fbx_corner& corner, model& out );

	void fbx_triangulate ( const fbx_document& from, fbx_mesh_run& run, int32_t first, int32_t count );

	float fbx_turning ( const float* a, const float* b, const float* c );

	bool fbx_ear_blocked ( const fbx_mesh_run& run, int32_t a, int32_t b, int32_t c );

	bool fbx_mesh_build ( fbx_file& file, fbx_mesh_run& run, int32_t node, int32_t skin, model& out, stock::text& why );

}
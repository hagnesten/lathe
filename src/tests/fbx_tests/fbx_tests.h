#pragma once

#include "tests/suite/suite.h"
#include "tests/fbx_tools/fbx_tools.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

#define FBX_TESTS_SECOND 46186158000ll
#define FBX_TESTS_MUTATIONS 200
#define FBX_TESTS_BASES 9
#define FBX_LAYERS_ADDS 0
#define FBX_LAYERS_OVER 1
#define FBX_LAYERS_MUTED 2
#define FBX_LAYERS_ALONE 3
#define FBX_LAYERS_SUMS 4
#define FBX_LAYERS_FADES 5

namespace tests {

	int32_t fbx_mesh_add ( fbx_out& tree, int64_t id, const char* name, const double* points, int32_t point_count, const int64_t* corners, int32_t corner_count );

	int32_t fbx_layer_add ( fbx_out& tree, int32_t geometry, const char* layer, int64_t number, const char* mapping, const char* reference, const char* data, const double* values, int32_t count, const char* index, const int64_t* indexes, int32_t index_count );

	void fbx_slots_add ( fbx_out& tree, int32_t geometry, const char* mapping, const int64_t* slots, int32_t count );

	int32_t fbx_model_add ( fbx_out& tree, int64_t id, const char* name, const char* kind, int64_t parent );

	int32_t fbx_curve_add ( fbx_out& tree, int64_t id, int64_t holder, const char* part, const int64_t* times, const double* values, int32_t keys, int64_t flags );

	bool fbx_tree_read ( const fbx_out& tree, int32_t version, bool ascii, const stock::text& folder, models::model& out, stock::text& why );

	bool fbx_near ( const float* got, float x, float y, float z );

	bool fbx_same_models ( const models::model& a, const models::model& b );

	int32_t fbx_vertex_at ( const models::model& made, float x, float y, float z, int32_t skip );

	bool fbx_winding_agrees ( const models::model& made, int32_t first_index );

	int32_t fbx_part_of ( const models::model& made, const char* node );

	void fbx_cube_tree ( fbx_out& tree, int32_t version, bool broken );

	void fbx_strip_tree ( fbx_out& tree, int32_t variant );

	void fbx_axes_tree ( fbx_out& tree, int64_t up, int64_t up_sign, int64_t front, int64_t front_sign, int64_t coord, int64_t coord_sign, double unit );

	void fbx_nodes_tree ( fbx_out& tree );

	void fbx_bend_tree ( fbx_out& tree, int32_t damage );

	void fbx_shapes_tree ( fbx_out& tree, bool broken );

	void fbx_layers_tree ( fbx_out& tree, int32_t kind );

	void fbx_textures_tree ( fbx_out& tree, const stock::list < uint8_t >& png );

	void fbx_pose_vertex ( const models::model& made, int32_t clip, float time, int32_t vertex, float* out );

	void fbx_reads_a_cube_with_two_materials ( check& report );

	void fbx_reads_every_array_form_the_same ( check& report );

	void fbx_maps_normals_uvs_and_tangents_every_way ( check& report );

	void fbx_turns_axes_and_units_into_meters_y_up ( check& report );

	void fbx_places_a_node_tree ( check& report );

	void fbx_bends_a_skin_with_its_clips ( check& report );

	void fbx_reads_blend_shapes_and_their_clips ( check& report );

	void fbx_layers_add_up ( check& report );

	void fbx_degrees_undo_every_order ( check& report );

	void fbx_finds_embedded_and_outside_textures ( check& report );

	void fbx_refuses_damaged_files ( check& report );

	void fbx_survives_mutated_files ( check& report );

	void fbx_loads_through_the_model_loader ( check& report );

	void fbx_tests ( suite& into );

}
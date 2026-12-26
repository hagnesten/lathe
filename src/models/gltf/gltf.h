#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "stock/math/matrices/matrices.h"
#include "models/model/model.h"
#include "models/draco/reading/reading.h"

#define GLTF_MAGIC 0x46546C67u
#define GLTF_JSON_CHUNK 0x4E4F534Au
#define GLTF_BIN_CHUNK 0x004E4942u
#define GLTF_FILE_MOST 1073741824ll
#define GLTF_FILLED_MOST 268435456ll
#define GLTF_WOVEN_FACES_MOST 8388608
#define GLTF_DEPTH_MOST 64
#define GLTF_COPIES_MOST 65536
#define GLTF_BYTE 5120
#define GLTF_UNSIGNED_BYTE 5121
#define GLTF_SHORT 5122
#define GLTF_UNSIGNED_SHORT 5123
#define GLTF_UNSIGNED_INT 5125
#define GLTF_FLOAT 5126
#define GLTF_DIM_SUN 0.1f
#define GLTF_DIM_LAMP 0.25f
#define GLTF_TRIANGLES 4
#define GLTF_TRIANGLE_STRIP 5
#define GLTF_TRIANGLE_FAN 6

namespace models {

	struct gltf_file {

		stock::json_document json;
		stock::list < stock::list < uint8_t > > buffers;
		stock::list < int32_t > unpacked;
		stock::list < int32_t > filled;
		stock::text folder;

	};

	struct gltf_unwrap {

		int32_t set = 0;
		float across [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float down [ 3 ] = { 0.0f, 1.0f, 0.0f };

	};

	struct gltf_view {

		const uint8_t* data = nullptr;
		int32_t count = 0;
		int32_t stride = 0;
		int32_t component = GLTF_FLOAT;
		int32_t components = 1;
		bool normalized = false;

	};

	bool gltf_load ( const stock::text& path, model& out, stock::text& why );

	void gltf_side_files ( const stock::text& path, stock::list < stock::text >& out );

	bool gltf_document ( const uint8_t* bytes, int64_t size, gltf_file& file, const uint8_t*& binary, int64_t& binary_size, stock::text& why );

	bool gltf_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why );

	bool gltf_split ( const uint8_t* bytes, int64_t size, const char*& json, int32_t& json_size, const uint8_t*& binary, int64_t& binary_size, stock::text& why );

	bool gltf_buffers ( gltf_file& file, const uint8_t* binary, int64_t binary_size, stock::text& why );

	bool gltf_uri_bytes ( const gltf_file& file, const char* uri, stock::list < uint8_t >& out, stock::text& why );

	bool gltf_uri_file ( const char* uri, stock::text& relative, stock::text& why );

	int32_t gltf_component_size ( int32_t component );

	int32_t gltf_type_size ( const char* type );

	int32_t gltf_packing ( const gltf_file& file, int32_t object );

	bool gltf_needs_met ( const gltf_file& file, stock::text& why );

	bool gltf_unpack ( gltf_file& file, stock::text& why );

	bool gltf_woven ( gltf_file& file, stock::text& why );

	bool gltf_woven_one ( gltf_file& file, int32_t primitive, int32_t packing, int64_t& total, stock::text& why );

	bool gltf_woven_put ( gltf_file& file, int32_t index, const draco_mesh& made, const draco_attribute* from, int64_t& total );

	bool gltf_put ( int32_t component, double value, uint8_t* out );

	bool gltf_fill ( gltf_file& file, stock::text& why );

	bool gltf_span ( const gltf_file& file, int32_t view, int64_t offset, int32_t count, gltf_view& out );

	int32_t gltf_source ( const gltf_file& file, int32_t use, int32_t set );

	int32_t gltf_uv_set ( const gltf_file& file, int32_t use );

	void gltf_unwrap_of ( const gltf_file& file, int32_t material, gltf_unwrap& out );

	bool gltf_accessor ( const gltf_file& file, int32_t index, gltf_view& out, stock::text& why );

	float gltf_value ( const gltf_view& view, int32_t element, int32_t part );

	uint32_t gltf_index ( const gltf_view& view, int32_t element );

	int32_t gltf_child ( const stock::json_document& json, int32_t object, const char* name, int32_t fallback );

	stock::matrix4 gltf_node_matrix ( const gltf_file& file, int32_t node );

	bool gltf_hidden ( const gltf_file& file, int32_t node, const model& made );

	bool gltf_node ( const gltf_file& file, int32_t node, const stock::matrix4& parent, int32_t depth, model& out, stock::text& why );

	bool gltf_mesh ( const gltf_file& file, int32_t mesh, int32_t node, int32_t skin, const stock::matrix4& world, model& out, stock::text& why );

	void gltf_nodes ( const gltf_file& file, model& out );

	bool gltf_animations ( const gltf_file& file, model& out, stock::text& why );

	bool gltf_places ( const gltf_file& file, int32_t node, const stock::matrix4& world, stock::list < stock::matrix4 >& out, stock::text& why );

	bool gltf_tints ( const gltf_file& file, int32_t accessor, int32_t count, gltf_view& out, stock::text& why );

	bool gltf_primitive ( const gltf_file& file, int32_t primitive, const stock::matrix4& world, int32_t skin, model& out, stock::text& why );

	bool gltf_targets ( const gltf_file& file, int32_t primitive, int32_t base, int32_t count, const stock::matrix4* world, model& out, stock::text& why );

	void gltf_morph_weights ( const gltf_file& file, int32_t mesh, int32_t node, int32_t first_morph, model& out );

	void gltf_binds ( const gltf_view* joints, const gltf_view* weights, int32_t sets, int32_t skin, int32_t base, model& out );

	bool gltf_skins ( const gltf_file& file, model& out, stock::text& why );

	void gltf_fixtures ( const gltf_file& file, int32_t node, model& out );

	void gltf_lamp ( const gltf_file& file, int32_t light, model_lamp& made );

	void gltf_lamps_measure ( model& out );

	void gltf_material ( const gltf_file& file, int32_t material, int32_t set, model_part& part, model& made );

	void gltf_gloss ( const gltf_file& file, int32_t gloss, int32_t material, int32_t set, model_part& part, model& made );

	bool gltf_material_has ( const gltf_file& file, int32_t material, const char* extension );

	void gltf_unlit ( model_part& part );

	int32_t gltf_image ( const gltf_file& file, int32_t source, model& made );

}
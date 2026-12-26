#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "graphics/instances/instances.h"
#include "graphics/sampling/sampling.h"
#include "models/model/model.h"

#define SKINNING_INSTANCE_BYTES 144
#define SKINNING_BONES_BYTES 32
#define SKINNING_ROW_FLOATS 12
#define SKINNING_POINT_FLOATS 14
#define SKINNING_POINT_BYTES 56
#define SKINNING_SETS_MOST 16
#define SKINNING_MESH_DRAW_DATA 128
#define SKINNING_SHADOW_DRAW_DATA 128
#define SKINNING_FLAT 0.000001f
#define SKINNING_WHOLE 0.005f

namespace graphics {

	extern const char* const skinning_mesh_source;

	extern const char* const skinning_shadow_source;

	struct skin_box {

		float low [ 3 ] = { };
		float high [ 3 ] = { };
		bool any = false;

	};

	struct skin_file {

		gpu::buffer bound;
		gpu::buffer bones;
		stock::list < skin_box > boxes;
		stock::list < skin_box > reaches;
		stock::list < int32_t > firsts;
		int32_t joint_count = 0;
		stock::list < models::model_morph > morphs;
		stock::list < float > stretches;
		stock::list < float > rest;
		stock::list < float > bind;
		bool skinned = false;

	};

	struct skin_spot {

		int32_t slot = -1;
		uint64_t key = 0;
		bool bound = false;
		uint32_t buffer = 0;
		int64_t offset = 0;
		int32_t first = 0;

	};

	struct skin_set {

		uint32_t buffer = 0;
		int64_t size = 0;
		gpu::bind_set set;

	};

	struct skin_state {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader shadow_vertex;
		gpu::bind_layout layout;
		sampled_pipeline mesh;
		sampled_pipeline glass [ 2 ];
		sampled_pipeline shine [ 2 ];
		sampled_pipeline mixed [ 2 ];
		gpu::pipeline_desc shadow_desc;
		gpu::pipeline shadow;
		int32_t binding = 0;
		instance_memory rows;
		instance_memory shapes;
		stock::list < skin_spot > posed;
		stock::list < skin_spot > shaped;
		uint64_t frame = ~0ull;
		stock::list < skin_set > sets;
		int32_t posed_count = 0;
		int32_t shaped_count = 0;
		stock::text problem;

	};

	bool skinning_begin ( skin_state& state, gpu::device on, gpu::shader pixel, const gpu::bind_layout* layouts, gpu::format color, gpu::format depth );

	bool skinning_shadows_begin ( skin_state& state, gpu::shader pixel, const gpu::bind_layout* layouts );

	void skinning_end ( skin_state& state );

	void skinning_streams ( gpu::pipeline_desc& desc );

	void skinning_boxes ( const models::model& data, const stock::list < int32_t >& firsts, int32_t joints, stock::list < skin_box >& out );

	void skinning_file_fill ( skin_state& state, skin_file& made, const models::model& data );

	bool skinning_file_upload ( skin_state& state, skin_file& file, gpu::commands list, const models::model& data, const stock::list < float >& points );

	void skinning_file_drop ( skin_state& state, skin_file& file );

	void skinning_frame ( skin_state& state );

	int32_t skinning_rows ( skin_state& state, int32_t slot, uint64_t key, const skin_file& file, const stock::list < models::model_skin >& skins, const stock::list < models::model_node >& nodes, const stock::list < stock::matrix4 >& deltas );

	void skinning_box_take ( skin_box& box, const float* at );

	void skinning_reaches ( const models::model& data, const stock::list < int32_t >& firsts, int32_t joints, stock::list < skin_box >& out );

	bool skinning_ball ( const stock::list < skin_box >& reaches, const stock::list < stock::matrix4 >& joints, const float* model, float* middle, float& radius );

	void skinning_joints ( const stock::list < models::model_skin >& skins, const stock::list < models::model_node >& nodes, const stock::list < stock::matrix4 >& deltas, stock::list < stock::matrix4 >& out );

	void skinning_row_write ( const stock::matrix4& joint, float* out );

	gpu::bind_set skinning_set ( skin_state& state );

	bool skinning_weighted ( const skin_file& file, const stock::list < float >& weights, const stock::list < int32_t >& firsts );

	float skinning_stretch ( const skin_file& file, const stock::list < float >& weights, const stock::list < int32_t >& firsts );

	bool skinning_points ( skin_state& state, int32_t slot, uint64_t key, const skin_file& file, const stock::list < float >& weights, const stock::list < int32_t >& firsts, bool bound, gpu::buffer& buffer, int64_t& offset );

	void skinning_morph ( const models::model_morph& morph, float weight, bool bound, float* points );

	void skinning_normals ( const stock::list < models::model_morph >& morphs, const stock::list < float >& weights, const stock::list < int32_t >& firsts, bool bound, float* points );

	void skinning_instance ( const float* model, const float* color, const float* surface, const float* glow, const float* own, const float* lit, int32_t first, uint8_t* out );

	uint64_t skinning_hash ( uint64_t hash, const void* bytes, int64_t size );

}
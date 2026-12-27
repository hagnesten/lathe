#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"

#define MODEL_VERTICES_MOST 16777216
#define MODEL_FLAT_NORMAL 0.000001f
#define MODEL_MOVE 0
#define MODEL_TURN 1
#define MODEL_SIZE 2
#define MODEL_WEIGHTS 3
#define MODEL_STEP 0
#define MODEL_LINEAR 1
#define MODEL_CUBIC 2
#define MODEL_DEPTH_MOST 64
#define MODEL_INFLUENCES 4
#define MODEL_JOINTS_MOST 1024
#define MODEL_MORPHS_MOST 256
#define MODEL_THIN_THROUGH 0.6f
#define MODEL_FIXTURES_MOST 4096
#define MODEL_LEVELS_MOST 6
#define MODEL_TINT_WHOLE 65535

namespace models {

	struct model_node {

		int32_t parent = -1;
		stock::text name;
		stock::transform rest;
		bool fixed = false;
		stock::matrix4 matrix;
		stock::matrix4 rest_world;
		stock::matrix4 rest_inverse;
		stock::list < float > weights;
		stock::list < stock::text > morph_names;

	};

	struct model_channel {

		int32_t node = -1;
		int32_t path = MODEL_MOVE;
		int32_t blend = MODEL_LINEAR;
		int32_t parts = 0;
		stock::list < float > times;
		stock::list < float > values;

	};

	struct model_morph {

		int32_t node = -1;
		int32_t target = 0;
		int32_t first_vertex = 0;
		int32_t count = 0;
		bool bound = false;
		stock::list < int32_t > points;
		stock::list < float > positions;
		stock::list < float > normals;

	};

	struct model_clip {

		stock::text name;
		float length = 0.0f;
		float start = 0.0f;
		float rate = 0.0f;
		stock::list < model_channel > channels;

	};

	struct model_vertex {

		float position [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float uv [ 2 ] = { 0.0f, 0.0f };
		float tangent [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
		uint16_t tint [ 4 ] = { MODEL_TINT_WHOLE, MODEL_TINT_WHOLE, MODEL_TINT_WHOLE, MODEL_TINT_WHOLE };

	};

	struct model_level {

		int32_t first_index = 0;
		int32_t index_count = 0;
		float error = 0.0f;

	};

	struct model_flake {

		float middle [ 3 ] = { };
		uint32_t first_index = 0;
		float half [ 3 ] = { };
		uint32_t index_count = 0;
		float own [ 4 ] = { };
		float parent [ 4 ] = { };
		float own_error = 0.0f;
		float parent_error = 0.0f;
		float spare [ 2 ] = { };

	};

	static_assert ( sizeof ( model_flake ) == 80, "the shaders read five float4 of a flake" );

	struct model_part {

		int32_t first_index = 0;
		int32_t index_count = 0;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;
		stock::text material;
		int32_t image = -1;
		int32_t bumps = -1;
		int32_t finish = -1;
		float bump_scale = 1.0f;
		int32_t node = -1;
		int32_t skin = -1;
		float glow [ 3 ] = { 0.0f, 0.0f, 0.0f };
		int32_t glow_image = -1;
		int32_t shade_image = -1;
		float shade_strength = 1.0f;
		float cutout = 0.0f;
		int32_t level_count = 0;
		model_level levels [ MODEL_LEVELS_MOST ];
		bool thin = false;
		bool cards = false;
		stock::list < int32_t > faces;
		int32_t first_flake = 0;
		int32_t flake_count = 0;

	};

	struct model_bind {

		float position [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float tangent [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
		int32_t joints [ MODEL_INFLUENCES ] = { 0, 0, 0, 0 };
		float weights [ MODEL_INFLUENCES ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		int32_t skin = -1;

	};

	struct model_skin {

		stock::text name;
		stock::list < int32_t > joints;
		stock::list < stock::matrix4 > inverse_binds;

	};

	struct model_sway {

		float trunk = 0.0f;
		float branch = 0.0f;
		float phase = 0.0f;
		float leaf = 0.0f;

	};

	struct model_image {

		int32_t source = -1;
		stock::text name;
		stock::list < uint8_t > bytes;

	};

	enum class lamp_kind : int32_t {

		SUN,
		POINT,
		SPOT

	};

	struct model_camera {

		int32_t node = -1;
		stock::vector3 ahead = { 0.0f, 0.0f, -1.0f };
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		float field = 60.0f;
		float near = 0.1f;
		float far = 1000.0f;
		float shift [ 2 ] = { 0.0f, 0.0f };

	};

	struct model_lamp {

		int32_t node = -1;
		lamp_kind kind = lamp_kind::SUN;
		stock::vector3 ahead = { 0.0f, 0.0f, -1.0f };
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float strength = 1.0f;
		float range = 10.0f;
		float cone = 45.0f;
		float inner = 30.0f;

	};

	struct model {

		stock::list < model_vertex > vertices;
		stock::list < uint32_t > indices;
		stock::list < model_part > parts;
		stock::list < model_image > images;
		stock::list < model_node > nodes;
		stock::list < model_clip > clips;
		stock::list < model_bind > binds;
		stock::list < model_skin > skins;
		stock::list < model_morph > morphs;
		stock::list < model_sway > sways;
		stock::list < model_camera > cameras;
		stock::list < model_lamp > lamps;
		stock::list < int32_t > pieces;
		stock::list < model_flake > flakes;
		stock::list < uint32_t > flake_indices;
		int32_t far = 0;
		float low [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float high [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float unit = 1.0f;
		stock::text remark;

	};

	void model_bounds ( model& made );

	uint16_t model_tint ( float share );

	float model_tint_share ( uint16_t tint );

	stock::vector4 model_tint_color ( const model_vertex& of );

	bool model_tinted ( const model& made, int32_t first_vertex, int32_t count );

	void model_normals ( model& made, int32_t first_vertex, int32_t first_index );

	void model_tangents ( model& made, int32_t first_vertex, int32_t first_index );

	void model_place ( model& made, int32_t first_vertex, const stock::matrix4& world );

	stock::vector3 model_bend ( const stock::matrix3& turning, stock::vector3 normal, stock::vector3 bend );

	bool model_valid ( const model& made, stock::text& why );

	int32_t model_clip_find ( const model& made, const stock::text& name );

	int32_t model_channel_parts ( const model_channel& channel );

	void model_sample ( const model_channel& channel, float time, float* out );

	int32_t model_morph_vertex ( const model_morph& morph, int32_t point );

	void model_locals ( const stock::list < model_node >& nodes, const model_clip* clip, float time, stock::list < stock::transform >& out );

	void model_pose ( const stock::list < model_node >& nodes, const model_clip* clip, float time, stock::list < stock::matrix4 >& deltas );

	void model_deltas ( const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, stock::list < stock::matrix4 >& deltas );

	void model_worlds ( const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, stock::list < stock::matrix4 >& out );

	void model_world_fill ( const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, int32_t node, int32_t depth, stock::list < stock::matrix4 >& out, stock::list < uint8_t >& done );

	stock::matrix4 model_world ( const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, int32_t node, int32_t depth );

	int32_t model_weight_firsts ( const stock::list < model_node >& nodes, stock::list < int32_t >& out );

	void model_weights ( const stock::list < model_node >& nodes, const model_clip* clip, float time, stock::list < float >& out );

	void model_skin_matrices ( const model_skin& skin, const stock::list < model_node >& nodes, const stock::list < stock::matrix4 >& deltas, stock::list < stock::matrix4 >& out );

	void model_skin_vertex ( const model_bind& bind, const stock::list < stock::matrix4 >& joints, model_vertex& out );

	void model_skin_rest ( model& made );

	void model_influences_keep ( int32_t* joints, float* weights, int32_t count );

	stock::transform model_split ( const stock::matrix4& local );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "stock/math/vectors/vectors.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/shelf/shelf.h"

#define ROVING_FILE_MOST 1048576
#define ROVING_CLIPS_MOST 256
#define ROVING_JOINTS_MOST 8
#define ROVING_FRAMES_MOST 262144
#define ROVING_RATE 30.0f
#define ROVING_AHEAD 3
#define ROVING_PATH ( ROVING_AHEAD * 2 )
#define ROVING_MOVES ( ROVING_PATH + 2 )
#define ROVING_JOINT_PARTS 6
#define ROVING_WIDTH_MOST ( ROVING_MOVES + ROVING_JOINTS_MOST * ROVING_JOINT_PARTS )
#define ROVING_BLOCK 16
#define ROVING_NEAR 0.2f
#define ROVING_MARGIN ( 2.0f / ROVING_RATE )
#define ROVING_STILL 1.0e-4f
#define ROVING_WORTH 0.01f
#define ROVING_LOOPS 0.02f

namespace animation {

	struct rove_clip {

		stock::text clip;
		bool loop = true;
		float bias = 0.0f;
		float going [ 2 ] = { 0.0f, 0.0f };
		int32_t clip_at = -1;

	};

	struct roving {

		float every = 0.1f;
		float fade = 0.25f;
		float response = 0.1f;
		float keep = 0.15f;
		float travel = 1.0f;
		float pose = 0.35f;
		stock::list < stock::text > joints;
		stock::list < rove_clip > clips;

	};

	struct rove_frame {

		int32_t from = -1;
		float time = 0.0f;
		bool open = true;

	};

	struct rove_table {

		int32_t width = 0;
		stock::list < int32_t > joints;
		stock::list < int32_t > firsts;
		stock::list < rove_frame > frames;
		stock::list < float > values;
		stock::list < float > moves;
		stock::list < float > low;
		stock::list < float > high;
		float scales [ ROVING_WIDTH_MOST ] = { };

	};

	struct rove_ask {

		int32_t now = -1;
		bool must = true;
		stock::vector3 wanted;

	};

	struct rove_pick {

		int32_t frame = -1;
		float cost = 0.0f;
		float staying = 0.0f;
		int32_t compared = 0;

	};

	struct shelf_roving {

		stock::text path;
		stock::text full;
		const shelf_model* model = nullptr;
		uint64_t stamp = 0;
		bool failed = false;
		stock::text problem;
		roving made;
		rove_table table;

	};

	extern const float roving_ahead [ ROVING_AHEAD ];

	bool roving_read ( const char* letters, int32_t size, roving& out, stock::text& why );

	bool roving_read_clip ( const stock::json_document& json, int32_t node, roving& into, stock::text& why );

	bool roving_fine ( const roving& of, stock::text& why );

	void roving_write ( const roving& from, stock::text& out );

	int32_t roving_clip_find ( const roving& in, const char* clip );

	bool roving_build ( const shelf_model& model, roving& of, rove_table& out, stock::text& why );

	bool roving_joints ( const shelf_model& model, const roving& of, rove_table& out, stock::text& why );

	float roving_least ( const roving& of );

	int32_t roving_steps ( const rove_clip& one, float length );

	void roving_clip_build ( const shelf_model& model, const roving& of, int32_t which, rove_table& out );

	stock::vector3 roving_travel ( const shelf_model& model, const rove_clip& one, int32_t root, float time, float ahead );

	void roving_scale ( const roving& of, rove_table& out );

	void roving_scale_part ( rove_table& out, int32_t first, int32_t count, float weight );

	void roving_blocks ( rove_table& out );

	int32_t roving_frame ( const roving& of, const rove_table& in, int32_t clip, float time );

	stock::vector3 roving_led ( const rove_table& in, int32_t frame, int32_t ahead );

	stock::vector3 roving_going ( const rove_table& in, const rove_ask& ask );

	void roving_lead ( const roving& of, stock::vector3 going, stock::vector3 wanted, float* out );

	int32_t roving_question ( const roving& of, const rove_table& in, const rove_ask& ask, float* out );

	float roving_cost ( const roving& of, const rove_table& in, const float* question, int32_t width, int32_t frame );

	float roving_block_least ( const rove_table& in, const float* question, int32_t width, int32_t block );

	float roving_limit ( const roving& of, const rove_ask& ask, float staying );

	bool roving_beside ( const roving& of, const rove_table& in, int32_t a, int32_t b );

	rove_pick roving_search ( const roving& of, const rove_table& in, const rove_ask& ask );

	bool roving_loops ( const shelf_model& model, int32_t clip );

	void roving_list ( const shelf_model& model, roving& into );

	const shelf_roving* shelf_roving_find ( const shelf_model* model, const char* path );

}
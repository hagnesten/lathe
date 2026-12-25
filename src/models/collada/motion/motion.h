#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/collada/document/document.h"
#include "models/collada/scene/scene.h"
#include "models/model/model.h"

#define COLLADA_CURVE_LINEAR 0
#define COLLADA_CURVE_STEP 1
#define COLLADA_CURVE_BEZIER 2
#define COLLADA_CURVE_HERMITE 3
#define COLLADA_FRAME 0.03333333333333333
#define COLLADA_TURN_STEP 45.0f
#define COLLADA_SAMPLES_MOST 1048576
#define COLLADA_SOLVE_STEPS 24
#define COLLADA_ALL -1

namespace models {

	struct collada_curve {

		int32_t width = 1;
		stock::list < float > times;
		stock::list < float > values;
		stock::list < float > arriving;
		stock::list < float > leaving;
		stock::list < uint8_t > kinds;
		int32_t tangent = 0;

	};

	struct collada_channel {

		int32_t owner = XML_NO_NODE;
		int32_t node = -1;
		int32_t step = -1;
		int32_t part = COLLADA_ALL;
		collada_curve curve;

	};

	struct collada_span {

		stock::text name;
		float start = 0.0f;
		float end = 0.0f;
		stock::list < int32_t > owners;

	};

	bool collada_clips ( collada_scene& in, model& out, stock::text& why );

	bool collada_curve_read ( const collada_file& file, int32_t sampler, collada_curve& out );

	bool collada_target ( const collada_scene& in, const stock::text& target, collada_channel& out );

	int32_t collada_part ( const stock::text& member, collada_step_kind kind );

	void collada_channels ( const collada_scene& in, stock::list < collada_channel >& out );

	stock::text collada_motion_name ( const collada_file& file, int32_t animation );

	void collada_spans ( const collada_file& file, const stock::list < collada_channel >& channels, stock::list < collada_span >& out );

	float collada_curve_value ( const collada_curve& curve, float time, int32_t part );

	float collada_curve_bend ( const collada_curve& curve, int32_t key, float time, int32_t part );

	bool collada_in_span ( const collada_file& file, const collada_channel& channel, const collada_span& span );

	void collada_times ( const collada_scene& in, const stock::list < collada_channel >& channels, const stock::list < int32_t >& used, const collada_span& span, stock::list < float >& out );

	void collada_bake ( const collada_scene& in, const stock::list < collada_channel >& channels, const stock::list < int32_t >& used, const collada_span& span, model_clip& clip );

	void collada_bake_weights ( const collada_scene& in, const stock::list < collada_channel >& channels, const stock::list < int32_t >& used, const collada_span& span, const model& made, model_clip& clip );

}
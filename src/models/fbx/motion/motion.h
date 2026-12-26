#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/fbx/curves/curves.h"
#include "models/fbx/layers/layers.h"
#include "models/fbx/morphs/morphs.h"
#include "models/fbx/objects/objects.h"

#define FBX_SAMPLES_MOST 1048576
#define FBX_STEPS_MOST 4096
#define FBX_TURN_STEP 45.0
#define FBX_COMPONENTS 9

namespace models {

	struct fbx_track_part {

		int32_t layer = 0;
		fbx_curve curves [ FBX_COMPONENTS ];
		bool moving [ FBX_COMPONENTS ] = { false, false, false, false, false, false, false, false, false };
		bool given [ FBX_COMPONENTS / 3 ] = { false, false, false };
		double base [ FBX_COMPONENTS ] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0 };

	};

	struct fbx_track {

		int32_t node = -1;
		int32_t order = 0;
		bool layered = false;
		bool stepped = true;
		double rest [ FBX_COMPONENTS ] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0 };
		stock::list < fbx_track_part > parts;

	};
	bool fbx_clips ( fbx_file& file, model& out, stock::text& why );

	bool fbx_clip ( fbx_file& file, int32_t stack, model& out, stock::text& why );

	bool fbx_layer_read ( const fbx_file& file, const stock::list < fbx_motion_layer >& layers, int32_t at, stock::list < fbx_track >& tracks, stock::list < int32_t >& track_of, stock::list < fbx_morph_track >& shaped, fbx_range& range, stock::text& why );

	fbx_track_part& fbx_track_part_of ( fbx_track& track, const fbx_motion_layer& layer, int32_t at );

	int32_t fbx_track_find ( const fbx_file& file, int32_t holder, stock::list < fbx_track >& tracks, stock::list < int32_t >& track_of, int32_t& offset );

	int32_t fbx_track_open ( const fbx_file& file, int32_t node, stock::list < fbx_track >& tracks, stock::list < int32_t >& track_of );

	void fbx_times_join ( stock::list < int64_t >& times, const stock::list < int64_t >& more );

	void fbx_track_sample ( const fbx_document& from, const stock::list < fbx_motion_layer >& layers, const fbx_track& track, int64_t time, double* out );

	void fbx_track_times ( const fbx_document& from, const stock::list < fbx_motion_layer >& layers, const fbx_track& track, int64_t start, int64_t stop, double frames, stock::list < int64_t >& out );

	void fbx_track_bake ( const fbx_file& file, const stock::list < fbx_motion_layer >& layers, const fbx_track& track, const fbx_track* above, int32_t parent, const stock::list < int64_t >& times, int64_t start, model_clip& clip );

	bool fbx_channel_still ( const model_channel& channel, const float* rest, int32_t parts );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/fbx/objects/objects.h"

#define FBX_SAMPLES_MOST 1048576
#define FBX_STEPS_MOST 4096
#define FBX_TURN_STEP 45.0
#define FBX_KEY_CONSTANT 0x00000002
#define FBX_KEY_LINEAR 0x00000004
#define FBX_KEY_CUBIC 0x00000008
#define FBX_KEY_NEXT 0x00000100
#define FBX_COMPONENTS 9

namespace models {

	struct fbx_curve {

		const fbx_value* times = nullptr;
		const fbx_value* values = nullptr;
		const fbx_value* flags = nullptr;
		const fbx_value* data = nullptr;
		stock::list < int32_t > attrs;
		int32_t keys = 0;
		bool cubic = false;
		bool stepped = true;

	};

	struct fbx_track {

		int32_t node = -1;
		fbx_curve curves [ FBX_COMPONENTS ];
		bool moving [ FBX_COMPONENTS ] = { false, false, false, false, false, false, false, false, false };
		double base [ FBX_COMPONENTS ] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0 };

	};

	struct fbx_range {

		int64_t first = 0;
		int64_t last = 0;
		bool keyed = false;

	};

	void fbx_range_add ( const fbx_document& from, const fbx_curve& curve, fbx_range& range );

	bool fbx_clips ( fbx_file& file, model& out, stock::text& why );

	bool fbx_clip ( fbx_file& file, int32_t stack, model& out, stock::text& why );

	int32_t fbx_track_find ( fbx_file& file, int32_t holder, stock::list < fbx_track >& tracks, stock::list < int32_t >& track_of, int32_t& offset );

	bool fbx_curve_load ( const fbx_file& file, int32_t curve, fbx_curve& out, stock::text& why );

	int32_t fbx_curve_flags ( const fbx_document& from, const fbx_curve& curve, int32_t key );

	double fbx_curve_value ( const fbx_document& from, const fbx_curve& curve, int64_t time );

	void fbx_track_sample ( const fbx_document& from, const fbx_track& track, int64_t time, double* out );

	void fbx_track_times ( const fbx_document& from, const fbx_track& track, int64_t start, int64_t stop, double frames, stock::list < int64_t >& out );

	void fbx_track_bake ( const fbx_file& file, const fbx_track& track, const stock::list < int64_t >& times, int64_t start, model_clip& clip );

	bool fbx_channel_still ( const model_channel& channel, const float* rest, int32_t parts );

}
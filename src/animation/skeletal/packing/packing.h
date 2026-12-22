#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define PACKING_FLOATS 0
#define PACKING_SHORTS 1
#define PACKING_DEPTH 10
#define PACKING_WHOLE 65535.0f
#define PACKING_KEYS_MOST 1048576

namespace animation {

	struct packing_limits {

		float move = 0.0005f;
		float turn = 0.001f;
		float size = 0.0005f;
		float weight = 0.002f;

	};

	struct packed_track {

		int32_t node = -1;
		int32_t path = MODEL_MOVE;
		int32_t blend = MODEL_LINEAR;
		int32_t parts = 3;
		int32_t form = PACKING_FLOATS;
		int32_t first_key = 0;
		int32_t keys = 0;
		int32_t first_range = 0;
		int64_t values_at = 0;

	};

	struct packed_clip {

		stock::text name;
		float length = 0.0f;
		stock::list < packed_track > tracks;
		stock::list < float > times;
		stock::list < float > ranges;
		stock::list < uint8_t > values;

	};

	float packing_limit ( const packing_limits& limits, int32_t path );

	void packing_pack ( const models::model_clip& from, const packing_limits& limits, packed_clip& out );

	void packing_dense ( const models::model_channel& channel, float tolerance, stock::list < float >& times, stock::list < float >& values );

	void packing_dense_span ( const models::model_channel& channel, float from, float to, const float* low, const float* high, float tolerance, int32_t depth, stock::list < float >& times, stock::list < float >& values );

	void packing_between ( int32_t path, const float* a, const float* b, float share, int32_t parts, float* out );

	float packing_gap ( int32_t path, const float* a, const float* b, int32_t parts );

	bool packing_fits ( const models::model_channel& channel, int32_t blend, float tolerance, const stock::list < float >& times, const stock::list < float >& values, int32_t from, int32_t to );

	void packing_reduce ( const models::model_channel& channel, int32_t blend, float tolerance, const stock::list < float >& times, const stock::list < float >& values, stock::list < int32_t >& kept );

	void packing_store ( packed_clip& into, packed_track& track, float tolerance, const stock::list < float >& times, const stock::list < float >& values, const stock::list < int32_t >& kept );

	void packing_values ( const packed_clip& clip, const packed_track& track, int32_t key, float* out );

	void packing_key ( const packed_clip& clip, const packed_track& track, int32_t key, float* out );

	int32_t packing_low ( const float* times, int32_t keys, float time );

	void packing_track_sample ( const packed_clip& clip, const packed_track& track, float time, float* out );

	void packing_hold ( const skeleton& on, const packed_clip& clip, pose& into );

	void packing_move ( const skeleton& on, const packed_clip& clip, float time, pose& into );

	void packing_sample ( const skeleton& on, const packed_clip& clip, float time, pose& into );

	float packing_error ( const models::model_clip& from, const packed_clip& packed, int32_t path, int32_t samples );

	int64_t packing_bytes ( const packed_clip& clip );

	int64_t packing_source_bytes ( const models::model_clip& clip );

}
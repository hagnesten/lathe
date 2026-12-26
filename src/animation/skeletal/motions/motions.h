#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "models/model/model.h"
#include "animation/clips/clips.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/packing/packing.h"

#define MOTIONS_CLIPS_MOST 1024
#define MOTIONS_TRACKS_MOST 4096
#define MOTIONS_KEYS_MOST 65536
#define MOTIONS_LENGTH_MOST 3600.0f
#define MOTIONS_SMOOTH 3u
#define MOTIONS_CURVES 4u
#define MOTIONS_CHANNELS 3
#define MOTIONS_SAMPLES 60.0f
#define MOTIONS_SAME 0.0005f
#define MOTIONS_STEP_GAP 0.0001f

static_assert ( MOTIONS_SMOOTH == CLIPS_CURVES );

namespace animation {

	struct motion_key {

		float time = 0.0f;
		float value [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		uint32_t curve = CLIPS_LINEAR;
		float handles [ 4 ] = { 0.33333334f, 0.0f, 0.6666667f, 1.0f };

	};

	struct motion_track {

		stock::text joint;
		int32_t channel = MODEL_TURN;
		stock::list < motion_key > keys;

	};

	struct motion_clip {

		stock::text name;
		stock::text of;
		float start = 0.0f;
		float length = 1.0f;
		stock::list < motion_track > tracks;

	};

	struct motion_set {

		stock::list < motion_clip > clips;

	};

	bool motions_read ( const char* letters, int32_t size, motion_set& out, stock::text& why );

	bool motions_read_clip ( const stock::json_document& json, int32_t node, motion_clip& out, stock::text& why );

	bool motions_read_track ( const stock::json_document& json, int32_t node, const stock::text& clip, motion_track& out, stock::text& why );

	bool motions_read_key ( const stock::json_document& json, int32_t node, int32_t channel, motion_key& out );

	bool motions_check ( const motion_set& made, stock::text& why );

	bool motions_check_track ( const motion_track& track, float length );

	void motions_write ( const motion_set& from, stock::text& out );

	void motions_write_key ( stock::json_writer& to, const motion_key& key, int32_t channel );

	const char* motions_channel_name ( int32_t channel );

	int32_t motions_channel_find ( const char* name );

	const char* motions_curve_name ( uint32_t curve );

	bool motions_curve_find ( const char* name, uint32_t& out );

	int32_t motions_parts ( int32_t channel );

	int32_t motions_clip_find ( const motion_set& in, const char* name );

	int32_t motions_track_find ( const motion_clip& in, const char* joint, int32_t channel );

	int32_t motions_key_find ( const motion_track& in, float time );

	int32_t motions_key_put ( motion_track& into, const motion_key& key );

	void motions_unit ( float* value, const float* beside );

	void motions_slope ( const motion_track& on, int32_t key, float* out );

	int32_t motions_key_before ( const motion_track& in, float time );

	void motions_between ( const motion_track& on, int32_t key, float time, float* out );

	void motions_sample ( const motion_track& on, float time, float* out );

	void motions_channel ( const motion_track& from, int32_t joint, models::model_channel& out );

	void motions_lay ( const motion_clip& from, const skeleton& bones, models::model_clip& into );

	void motions_cut ( const models::model_clip& from, float start, float length, models::model_clip& out );

	void motions_cut_channel ( const models::model_channel& from, float start, float length, models::model_channel& out );

	void motions_apply ( const motion_set& from, const skeleton& bones, stock::list < models::model_clip >& into );

	const models::model_channel* motions_channel_of ( const models::model_clip& in, int32_t joint, int32_t channel );

	void motions_value ( const models::model_clip* in, const skeleton& bones, int32_t joint, int32_t channel, float time, float* out );

	void motions_track_copy ( const models::model_clip& from, int32_t joint, int32_t channel, const skeleton& bones, float tolerance, motion_track& out );

	int32_t motions_thin ( motion_track& on, float tolerance );

	void motions_thin_stretch ( const motion_track& on, int32_t first, int32_t last, float tolerance, stock::list < motion_key >& kept );

}
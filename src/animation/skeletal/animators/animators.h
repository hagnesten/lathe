#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/marks/marks.h"
#include "animation/skeletal/shelf/shelf.h"

#define ANIMATORS_KEYS 16
#define ANIMATORS_HEAD_BYTES 16
#define ANIMATORS_LAYER_BYTES 24
#define ANIMATORS_CHOICE_SHIFT 16
#define ANIMATORS_STATE_BITS 0xffff
#define ANIMATORS_HEARD_MOST 64
#define ANIMATORS_SHORTEST 0.0001f
#define ANIMATORS_EMPTY_LENGTH 1.0f

namespace animation {

	struct animator_layer {

		int32_t state = 0;
		float phase = 0.0f;
		int32_t previous = MACHINES_NONE;
		float previous_phase = 0.0f;
		float faded = 0.0f;
		float blend = 0.0f;
		int32_t choice = MACHINES_NONE;
		int32_t previous_choice = MACHINES_NONE;

	};

	struct animator_run {

		uint64_t stamp = 0;
		stock::list < animator_layer > layers;

	};

	struct animator_input {

		stock::text clip;
		stock::text next;
		float time = 0.0f;
		float speed = 1.0f;
		float next_time = 0.0f;
		float fade = 0.25f;
		float faded = 0.0f;
		bool loop = true;
		bool playing = true;
		bool root_motion = false;
		uint32_t keys [ ANIMATORS_KEYS ] = { };
		float values [ ANIMATORS_KEYS ] = { };

	};

	struct animator_heard {

		uint32_t clip = 0;
		uint32_t key = 0;
		float time = 0.0f;

	};

	struct animator_output {

		stock::vector3 moved;
		stock::list < animator_heard > heard;

	};

	struct animator_mask {

		const shelf_model* on = nullptr;
		const stock::list < stock::text >* of = nullptr;
		stock::list < float > shares;

	};

	struct animator_scratch {

		pose sample;
		pose mirrored;
		pose fading;
		pose layer;
		stock::list < animator_mask > masks;
		stock::list < pose > nodes;

	};

	bool animators_run_read ( const uint8_t* bytes, int32_t size, animator_run& out );

	void animators_run_write ( const animator_run& from, stock::list < uint8_t >& out );

	float animators_value ( const animator_input& input, const machine& made, int32_t parameter );

	bool animators_value_own ( const animator_input& input, uint32_t key );

	void animators_value_set ( animator_input& input, uint32_t key, float value );

	void animators_value_clear ( animator_input& input, uint32_t key );

	void animators_settle ( animator_input& input );

	void animators_reset ( const machine& made, animator_run& run );

	bool animators_fits ( const machine& made, const animator_run& run );

	int32_t animators_clip ( const shelf_model& model, const char* name );

	int32_t animators_place_pack ( int32_t state, int32_t choice );

	void animators_place_unpack ( int32_t packed, int32_t& state, int32_t& choice );

	int32_t animators_pick ( const machine_state& state, const machine& made, const animator_input& input );

	void animators_weights ( const machine_state& state, const machine& made, const animator_input& input, int32_t choice, float* out );

	float animators_length ( const shelf_model& model, const machine& made, const machine_state& state, const float* weights );

	float animators_seconds ( const shelf_model& model, const machine& made, const machine_state& state, const float* weights, float phase );

	float animators_phase ( const shelf_model& model, const machine& made, const machine_state& state, const float* weights, float seconds );

	void animators_sample ( const shelf_model& model, int32_t clip, float time, pose& out );

	void animators_state_pose ( const shelf_model& model, const machine& made, const machine_layer& layer, int32_t state, int32_t choice, const animator_input& input, float phase, animator_scratch& scratch, pose& out );

	void animators_spread_pose ( const shelf_model& model, const machine& made, const machine_state& state, const float* weights, float phase, bool additive, animator_scratch& scratch, pose& out );

	float animators_carry ( const shelf_model& model, const machine& made, const machine_state& from, float phase, const machine_state& to );

	bool animators_transition ( const shelf_model& model, const machine& made, const machine_layer& layer, animator_input& input, animator_layer& run );

	void animators_advance ( const shelf_model& model, const machine& made, const machine_layer& layer, int32_t state, int32_t choice, const animator_input& input, float step, float& phase, bool& wrapped, float& length );

	int32_t animators_root ( const shelf_model& model, const machine* made );

	stock::vector3 animators_root_at ( const shelf_model& model, int32_t clip, int32_t root, float time );

	stock::vector3 animators_root_moved ( const shelf_model& model, int32_t clip, int32_t root, float from, float to, bool wrapped );

	stock::vector3 animators_travel ( const shelf_model& model, const machine_state& state, const float* weights, int32_t root, const mark_span* spans );

	void animators_root_take ( const shelf_model& model, int32_t root, pose& posed );

	void animators_hear ( const machine& made, const machine_point& point, float from, float to, bool wrapped, float length, stock::list < animator_heard >& out );

	float animators_share ( const animator_layer& run );

	float animators_layer_weight ( const machine& made, const machine_layer& layer, const animator_input& input );

	void animators_step_machine ( const shelf_model& model, const machine& made, animator_input& input, animator_run& run, float step, animator_output& out );

	const stock::list < float >* animators_mask_of ( const shelf_model& model, const stock::list < stock::text >& mask, animator_scratch& scratch );

	void animators_layer_pose ( const shelf_model& model, const machine& made, int32_t layer, const animator_input& input, const animator_run& run, animator_scratch& scratch, pose& out );

	float animators_layer_cover ( const machine_layer& layer, const animator_layer& run );

	void animators_lay ( const shelf_model& model, const machine_layer& layer, float weight, animator_scratch& scratch, pose& out );

	void animators_pose_machine ( const shelf_model& model, const machine& made, const animator_input& input, const animator_run& run, animator_scratch& scratch, pose& out );

	int32_t animators_plain_clip ( const shelf_model& model, const animator_input& input );

	float animators_plain_share ( const animator_input& input );

	void animators_step_plain ( const shelf_model& model, animator_input& input, float step, animator_output& out );

	void animators_pose_plain ( const shelf_model& model, const animator_input& input, animator_scratch& scratch, pose& out );

}
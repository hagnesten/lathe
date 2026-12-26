#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/dolls/dolls.h"
#include "workshop/faces/faces.h"
#include "animation/clips/clips.h"
#include "animation/fields/fields.h"

#define KEYFRAMES_NAME "Clip"
#define KEYFRAMES_DRAG_NONE 0
#define KEYFRAMES_DRAG_SCRUB 1
#define KEYFRAMES_DRAG_KEYS 2
#define KEYFRAMES_DRAG_VALUE 3
#define KEYFRAMES_DRAG_HANDLE 4
#define KEYFRAMES_DRAG_BOX 5

namespace workshop {

	enum class figure_page : uint8_t {

		KEYS,
		BODY,
		RAGDOLL

	};

	struct key_pick {

		int32_t track = -1;
		float time = 0.0f;

	};

	struct kept_value {

		uint64_t id = 0;
		animation::field_place place;
		animation::field_bits own;
		animation::field_bits posed;
		float shown = 0.0f;

	};

	struct key_copy {

		stock::text filter;
		stock::text times;
		float first = 0.0f;

	};

	struct sheet_zoom {

		float zoom = 1.0f;
		float offset = 0.0f;
		bool panning = false;
		float from = 0.0f;
		float start = 0.0f;
		float asked_from = 0.0f;
		float asked_to = 0.0f;

	};

	struct shown_figure {

		uint64_t id = 0;
		stock::text clip;
		stock::text state;
		int32_t layer = 0;
		bool probed = false;
		float probe [ 2 ] = { 0.0f, 0.0f };
		float time = 0.0f;
		bool playing = false;

	};

	struct cue_pick {

		int32_t row = 0;
		int32_t index = -1;
		bool dragging = false;
		float from = 0.0f;
		float time = 0.0f;

	};

	struct joint_pick {

		int32_t joint = -1;
		int32_t channel = -1;
		float time = 0.0f;

	};

	struct joint_sheet {

		uint64_t id = 0;
		stock::text clip;
		bool active = false;
		bool every = false;
		stock::list < int32_t > open;
		stock::list < joint_pick > picked;
		stock::list < joint_pick > copied;
		stock::text copied_clip;
		int32_t joint = -1;
		int32_t channel = -1;
		int32_t drag = KEYFRAMES_DRAG_NONE;
		bool adding = false;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float to_x = 0.0f;
		float to_y = 0.0f;
		float at = 0.0f;
		float by = 0.0f;
		sheet_zoom near;
		bool trying = false;
		float tried [ 3 ] = { };
		int32_t part = 0;
		int32_t handle = 0;
		int32_t hidden = 0;
		float held [ 4 ] = { };
		float bent [ 4 ] = { };
		bool revealing = false;
		bool making = false;
		bool cutting = false;
		bool removing = false;
		int32_t bending = -1;

	};

	struct animation_state {

		uint64_t clip = 0;
		float time = 0.0f;
		bool playing = false;
		bool recording = false;
		bool curves = false;
		stock::list < key_pick > picked;
		int32_t curve_track = -1;
		stock::list < key_copy > copied;
		uint64_t copied_clip = 0;
		sheet_zoom near;
		bool active = false;
		int32_t drag = KEYFRAMES_DRAG_NONE;
		bool drag_adding = false;
		float drag_x = 0.0f;
		float drag_y = 0.0f;
		float drag_to_x = 0.0f;
		float drag_to_y = 0.0f;
		float drag_time = 0.0f;
		int32_t drag_key = -1;
		int32_t drag_handle = -1;
		stock::text drag_before;
		bool posed = false;
		stock::list < kept_value > kept;
		bool settled = false;
		double clock = 0.0;
		float rows_scroll = 0.0f;
		shown_figure figure;
		bool figure_scrubbing = false;
		float figure_scroll = 0.0f;
		double figure_clock = 0.0;
		cue_pick figure_cue;
		joint_sheet joints;
		figure_page page = figure_page::KEYS;
		doll_sheet doll;
		int32_t body_part = 0;
		bool body_browse = false;
		bool outfit_open = false;
		stock::text outfit_browse;
		face_sheet face;
		stock::text fit;

	};

	void keyframes_register ( action_registry& registry );

	world::entity keyframes_animator ( const world::world& in, world::entity clip );

	world::entity keyframes_clip ( action_context& at, const action_values& given, uint64_t& id, world::entity& animator, animation::clip_data& data, action_result& out );

	bool keyframes_store ( action_context& at, uint64_t id, const animation::clip_data& data, const char* title );

	bool keyframes_channel ( action_context& at, animation::clip_data& data, const char* name, bool add, uint32_t& channel, action_result& out );

	float keyframes_near ( const world::type_registry& types, const animation::clip_data& data, uint32_t target, uint32_t channel, float time, float value );

	void keyframes_key_put ( animation::clip_data& data, uint32_t target, uint32_t channel, const animation::clip_key& key );

	bool keyframes_channels ( const world::world& in, world::entity one, uint32_t target, const char* names, animation::clip_data& data, stock::list < uint32_t >& out );

	bool keyframes_stepped ( const world::type_registry& types, const animation::clip_data& data, uint32_t channel );

	bool keyframes_curve ( const char* name, uint32_t& out );

	const char* keyframes_curve_name ( uint32_t curve );

	bool keyframes_target ( action_context& at, const action_values& given, world::entity animator, animation::clip_data& data, uint32_t& target, action_result& out );

	void keyframes_lead ( action_context& at );

	void keyframes_pose ( action_context& at );

	uint64_t keyframes_clip_make ( document& doc, uint64_t root, const char* name, double length, double rate, bool loop );

	bool keyframes_clip_create ( action_context& at, const action_values& given, action_result& out );

	void keyframes_open ( action_context& at, uint64_t clip );

	bool keyframes_edit ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_time ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_play ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_record ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_zoom ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_curves ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_key ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_key_set ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_key_delete ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_keys_move ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_keys_copy ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_curve_set ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_event ( action_context& at, const action_values& given, action_result& out );

	bool keyframes_capture ( action_context& at, uint64_t id, const uint32_t* channels, int32_t count, stock::text& why );

	bool keyframes_times ( const char* list, stock::list < float >& out );

	bool keyframes_matches ( const animation::clip_data& data, const animation::clip_track& track, int32_t target, int32_t channel );

	bool keyframes_only ( action_context& at, const action_values& given, world::entity animator, animation::clip_data& data, int32_t& target, int32_t& channel, action_result& out );

	bool keyframes_put ( const animation::clip_data& from, const animation::clip_track& track, const animation::clip_key& key, animation::clip_data& into );

}
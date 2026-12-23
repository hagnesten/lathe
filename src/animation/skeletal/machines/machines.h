#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"

#define MACHINES_PARAMETERS_MOST 16
#define MACHINES_LAYERS_MOST 8
#define MACHINES_STATES_MOST 64
#define MACHINES_POINTS_MOST 16
#define MACHINES_TRANSITIONS_MOST 256
#define MACHINES_CONDITIONS_MOST 8
#define MACHINES_EVENTS_MOST 1024
#define MACHINES_MARKS_MOST 16
#define MACHINES_POSES_MOST 32
#define MACHINES_POSE_SLOTS 4
#define MACHINES_ANY -2
#define MACHINES_NONE -1
#define MACHINES_KEY_START 2166136261u
#define MACHINES_KEY_STEP 16777619u
#define MACHINES_FILE_MOST 4194304
#define MACHINES_ROW 4
#define MACHINES_ACROSS 200.0f
#define MACHINES_DOWN 80.0f

namespace animation {

	enum class machine_test : uint8_t {

		ABOVE,
		BELOW,
		AT_LEAST,
		AT_MOST,
		EQUAL,
		NOT_EQUAL,
		SET,
		UNSET

	};

	enum class machine_value : uint8_t {

		NUMBER,
		TRIGGER

	};

	struct machine_parameter {

		stock::text name;
		uint32_t key = 0;
		machine_value kind = machine_value::NUMBER;
		float value = 0.0f;

	};

	struct machine_condition {

		int32_t parameter = MACHINES_NONE;
		machine_test test = machine_test::ABOVE;
		float value = 0.0f;

	};

	struct machine_point {

		stock::text clip;
		float x = 0.0f;
		float y = 0.0f;
		float speed = 1.0f;
		bool mirror = false;
		stock::list < machine_condition > conditions;

	};

	struct machine_state {

		stock::text name;
		stock::list < machine_point > points;
		int32_t x = MACHINES_NONE;
		int32_t y = MACHINES_NONE;
		float speed = 1.0f;
		int32_t speed_parameter = MACHINES_NONE;
		bool picks = false;
		bool loop = true;
		float place [ 2 ] = { 0.0f, 0.0f };

	};

	struct machine_transition {

		int32_t from = MACHINES_ANY;
		int32_t to = 0;
		stock::list < machine_condition > conditions;
		float exit = -1.0f;
		float blend = 0.2f;
		bool sync = false;

	};

	struct machine_layer {

		stock::text name;
		stock::text from;
		stock::list < stock::text > mask;
		bool additive = false;
		float weight = 1.0f;
		int32_t weight_parameter = MACHINES_NONE;
		int32_t start = 0;
		stock::list < machine_state > states;
		stock::list < machine_transition > transitions;

	};

	struct machine_event {

		stock::text clip;
		float time = 0.0f;
		stock::text name;
		uint32_t key = 0;
		uint32_t across = 0;

	};

	struct machine_section {

		stock::text name;
		uint32_t key = 0;
		stock::text clip;
		stock::text leads;
		float from = 0.0f;
		float to = 0.0f;
		float speed = 1.0f;
		float arrive_from = 0.0f;
		float arrive_to = 0.0f;
		int32_t next = MACHINES_NONE;

	};

	struct machine_gesture {

		uint32_t key = 0;
		machine_layer layer;
		float in = 0.15f;
		float out = 0.2f;
		float between = 0.1f;
		bool root_motion = false;
		stock::list < machine_section > sections;

	};

	enum class pose_kind : uint8_t {

		LAYER,
		CLIP,
		REST,
		BLEND,
		ADD,
		DIFFERENCE,
		AMONG,
		MIRROR

	};

	struct pose_node {

		stock::text name;
		pose_kind kind = pose_kind::REST;
		int32_t inputs [ MACHINES_POSE_SLOTS ] = { MACHINES_NONE, MACHINES_NONE, MACHINES_NONE, MACHINES_NONE };
		int32_t layer = MACHINES_NONE;
		stock::text clip;
		float amount = 1.0f;
		int32_t parameter = MACHINES_NONE;
		stock::list < stock::text > mask;
		float place [ 2 ] = { 0.0f, 0.0f };

	};

	struct machine_swap {

		stock::text clip;
		stock::text to;

	};

	struct machine {

		stock::text from;
		stock::list < machine_swap > swaps;
		stock::list < machine_parameter > parameters;
		stock::list < machine_layer > layers;
		stock::list < machine_gesture > gestures;
		stock::list < machine_event > events;
		stock::list < machine_event > marks;
		stock::list < pose_node > nodes;
		int32_t result = MACHINES_NONE;
		int32_t own_events = 0;
		int32_t own_marks = 0;
		stock::text root;
		uint64_t stamp = 0;

	};

	uint32_t machines_key ( const char* name );

	const char* machines_test_name ( machine_test test );

	bool machines_test_find ( const char* name, machine_test& out );

	bool machines_read ( const char* letters, int32_t size, machine& out, stock::text& why );

	bool machines_read_swaps ( const stock::json_document& json, machine& out, stock::text& why );

	bool machines_read_layer ( const stock::json_document& json, int32_t node, machine& into, machine_layer& out, stock::text& why );

	void machines_place ( machine_state& state, int32_t index );

	bool machines_read_state ( const stock::json_document& json, int32_t node, const machine& into, machine_state& out, stock::text& why );

	bool machines_read_transition ( const stock::json_document& json, int32_t node, const machine& into, const machine_layer& layer, machine_transition& out, stock::text& why );

	bool machines_read_conditions ( const stock::json_document& json, int32_t when, const machine& into, const stock::text& holder, stock::list < machine_condition >& out, stock::text& why );

	bool machines_read_events ( const stock::json_document& json, const char* list, const char* kind, stock::list < machine_event >& out, stock::text& why );

	void machines_event_name ( machine_event& into, const char* name );

	bool machines_check ( const machine& made, stock::text& why );

	bool machines_check_shared ( const machine& made, stock::text& why );

	bool machines_check_marks ( const machine& made, stock::text& why );

	bool machines_check_events ( const stock::list < machine_event >& events, const char* kind, stock::text& why );

	void machines_write ( const machine& from, stock::text& out );

	void machines_write_swaps ( stock::json_writer& to, const machine& from );

	void machines_write_events ( stock::json_writer& to, const char* list, const stock::list < machine_event >& events );

	void machines_write_state ( stock::json_writer& to, const machine& from, const machine_state& state );

	void machines_write_mirror ( stock::json_writer& to, const machine_point& point );

	void machines_write_conditions ( stock::json_writer& to, const machine& from, const stock::list < machine_condition >& conditions );

	void machines_write_transition ( stock::json_writer& to, const machine& from, const machine_layer& layer, const machine_transition& one );

	int32_t machines_parameter_find ( const machine& in, const char* name );

	int32_t machines_state_find ( const machine_layer& in, const char* name );

	int32_t machines_layer_find ( const machine& in, const char* name );

	int32_t machines_point_move ( machine_state& in, int32_t index, const machine_point& to );

	bool machines_holds ( const machine_condition& condition, float value );

	uint64_t machines_stamp ( const char* letters, int32_t size );

}
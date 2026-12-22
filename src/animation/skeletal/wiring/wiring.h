#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/grips/grips.h"
#include "animation/skeletal/shelf/shelf.h"

#define WIRING_NODES_MOST 256
#define WIRING_CONTROLS_MOST 64
#define WIRING_SLOTS 6
#define WIRING_KINDS 21
#define WIRING_FILE_MOST 1048576
#define WIRING_ACROSS 200.0f
#define WIRING_DOWN 120.0f
#define WIRING_ROW 5

namespace animation {

	enum class wiring_kind : uint8_t {

		JOINT,
		TIME,
		ADD,
		SUBTRACT,
		MULTIPLY,
		MIX,
		LIMIT,
		REMAP,
		SINE,
		LENGTH,
		COMBINE,
		ANGLE,
		TURN_BY,
		TURNED,
		MOVE,
		TURN,
		PLACE,
		FACE,
		REACH,
		POINT,
		FOLLOW

	};

	enum class wiring_from : uint8_t {

		FIXED,
		CONTROL,
		NODE

	};

	enum class wiring_part : uint8_t {

		WHOLE,
		X,
		Y,
		Z,
		TURN

	};

	struct wiring_slot {

		const char* name = nullptr;
		float value [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		bool spread = true;

	};

	struct wiring_shape {

		const char* name = nullptr;
		const char* tip = nullptr;
		bool joint = false;
		bool source = false;
		wiring_slot slots [ WIRING_SLOTS ];

	};

	struct wiring_input {

		wiring_from from = wiring_from::FIXED;
		int32_t index = -1;
		wiring_part part = wiring_part::WHOLE;
		float value [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		bool spread = true;

	};

	struct wiring_control {

		stock::text name;
		uint32_t key = 0;
		float value = 0.0f;
		float least = 0.0f;
		float most = 1.0f;

	};

	struct wiring_node {

		stock::text name;
		wiring_kind kind = wiring_kind::ADD;
		stock::text joint;
		stock::text source;
		wiring_input inputs [ WIRING_SLOTS ];
		float place [ 2 ] = { 0.0f, 0.0f };
		int32_t joint_at = -1;
		int32_t source_at = -1;

	};

	struct wiring {

		stock::list < wiring_control > controls;
		stock::list < wiring_node > nodes;
		stock::list < wiring_grip > grips;

	};

	struct wiring_value {

		float whole [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		stock::quaternion turn;

	};

	struct shelf_wiring {

		stock::text path;
		stock::text full;
		const shelf_model* model = nullptr;
		uint64_t stamp = 0;
		bool failed = false;
		stock::text problem;
		wiring made;

	};

	extern const wiring_shape wiring_shapes [ WIRING_KINDS ];

	const wiring_shape& wiring_shape_of ( wiring_kind kind );

	bool wiring_kind_find ( const char* name, wiring_kind& out );

	int32_t wiring_slots ( wiring_kind kind );

	bool wiring_read ( const char* letters, int32_t size, wiring& out, stock::text& why );

	bool wiring_read_control ( const stock::json_document& json, int32_t node, wiring& into, stock::text& why );

	bool wiring_read_node ( const stock::json_document& json, int32_t node, wiring& into, stock::text& why );

	bool wiring_read_input ( const stock::json_document& json, int32_t node, const wiring& in, wiring_input& out );

	bool wiring_refer ( const wiring& in, const char* words, wiring_input& out );

	bool wiring_name_fine ( const wiring& in, const char* name, stock::text& why );

	void wiring_node_start ( wiring_node& into, wiring_kind kind, int32_t index );

	void wiring_write ( const wiring& from, stock::text& out );

	void wiring_write_input ( stock::json_writer& to, const wiring& in, const wiring_input& input );

	stock::text wiring_reference ( const wiring& in, const wiring_input& input );

	int32_t wiring_control_find ( const wiring& in, const char* name );

	int32_t wiring_node_find ( const wiring& in, const char* name );

	int32_t wiring_slot_find ( wiring_kind kind, const char* name );

	wiring_input wiring_input_start ( wiring_kind kind, int32_t slot );

	void wiring_drop ( wiring& from, wiring_from kind, int32_t index );

	bool wiring_put_ahead ( wiring& in, int32_t& needed, int32_t& reader );

	bool wiring_bind ( wiring& in, const skeleton& bones, stock::text& why );

	const shelf_wiring* shelf_wiring_find ( const shelf_model* model, const char* path );

	void wiring_run ( const wiring& in, const skeleton& bones, const float* controls, float time, float weight, pose& posed, stock::list < wiring_value >& values );

	void wiring_node_run ( const wiring_node& one, const skeleton& bones, const wiring_value* inputs, float time, float weight, pose& posed, wiring_value& out );

	void wiring_joint_run ( const wiring_node& one, const skeleton& bones, const wiring_value* inputs, float weight, pose& posed );

	stock::transform wiring_place ( const skeleton& bones, const pose& posed, int32_t joint );

	wiring_value wiring_input_value ( const wiring_input& input, const float* controls, const stock::list < wiring_value >& values );

	stock::vector3 wiring_vector ( const wiring_value& from );

}
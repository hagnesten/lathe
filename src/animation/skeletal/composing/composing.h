#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/shelf/shelf.h"

#define COMPOSING_KINDS 8
#define COMPOSING_ROW 4
#define COMPOSING_ACROSS 200.0f
#define COMPOSING_DOWN 150.0f

namespace animation {

	struct pose_shape {

		const char* name = nullptr;
		const char* tip = nullptr;
		const char* slots [ MACHINES_POSE_SLOTS ] = { };
		bool layer = false;
		bool clip = false;
		bool amount = false;
		bool mask = false;

	};

	extern const pose_shape composing_shapes [ COMPOSING_KINDS ];

	const pose_shape& composing_shape ( pose_kind kind );

	bool composing_kind_find ( const char* name, pose_kind& out );

	int32_t composing_slots ( pose_kind kind );

	int32_t composing_slot_find ( pose_kind kind, const char* name );

	int32_t composing_find ( const machine& in, const char* name );

	void composing_place ( pose_node& node, int32_t index );

	bool composing_read ( const stock::json_document& json, machine& out, stock::text& why );

	bool composing_read_node ( const stock::json_document& json, int32_t at, machine& into, stock::text& why );

	bool composing_read_inputs ( const stock::json_document& json, int32_t at, machine& into, pose_node& node, stock::text& why );

	bool composing_sort ( machine& in, stock::text& why );

	bool composing_check ( const machine& made, stock::text& why );

	void composing_write ( stock::json_writer& to, const machine& from );

	void composing_write_node ( stock::json_writer& to, const machine& from, const pose_node& node );

	void composing_drop ( machine& from, int32_t node );

	void composing_drop_layer ( machine& from, int32_t layer );

	float composing_amount ( pose_kind kind );

	float composing_value ( const machine& made, const pose_node& node, const animator_input& input );

	float composing_weight ( const machine& made, const pose_node& node, const animator_input& input );

	float composing_among ( const machine& made, const pose_node& node, const animator_input& input );

	bool composing_uses ( const machine& made, const pose_node& node, int32_t slot, const animator_input& input );

	void composing_needs ( const machine& made, const animator_input& input, uint8_t* needed );

	float composing_time ( const machine& made, const pose_node& node, const animator_input& input, const animator_run& run, float length );

	void composing_node_pose ( const shelf_model& model, const machine& made, int32_t index, const animator_input& input, const animator_run& run, animator_scratch& scratch );

	void composing_pose ( const shelf_model& model, const machine& made, const animator_input& input, const animator_run& run, animator_scratch& scratch, pose& out );

}
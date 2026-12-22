#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/bodies/bodies.h"
#include "animation/skeletal/faces/faces.h"

#define FACES_TURN_USUAL 15.0f
#define FACES_MOVE_USUAL 0.01f

namespace workshop {

	struct face_sheet {

		stock::text path;
		stock::text control;
		animation::face_channel channel = animation::face_channel::WEIGHT;

	};

	struct face_edit {

		body_edit body;
		const animation::shelf_face* face = nullptr;
		animation::face_map map;

	};

	void faces_register ( action_registry& registry );

	bool faces_open ( action_context& at, const action_values& given, face_edit& out, action_result& result );

	bool faces_store ( action_context& at, face_edit& edit, const char* title, action_result& out );

	bool faces_control ( const action_values& given, const char* name, const char* channel, animation::face_control& out, action_result& result );

	animation::face_source faces_usual ( const animation::shelf_face& face, const animation::face_control& of, animation::face_channel to );

	stock::text faces_said ( const animation::face_control& of );

	bool faces_set ( action_context& at, const action_values& given, action_result& out );

	bool faces_remove ( action_context& at, const action_values& given, action_result& out );

	bool faces_reset ( action_context& at, const action_values& given, action_result& out );

	bool faces_list ( action_context& at, const action_values& given, action_result& out );

	bool faces_show ( action_context& at, const action_values& given, action_result& out );

}
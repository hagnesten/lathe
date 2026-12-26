#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "workshop/actions/actions.h"

#define MAKING_FIELDS 8
#define MAKING_AIRY_MENU "Sky and weather"

namespace workshop {

	struct making_field {

		const char* path = nullptr;
		const char* value = nullptr;

	};

	struct making_starter {

		const char* kind = nullptr;
		const char* title = nullptr;
		making_field fields [ MAKING_FIELDS ];
		const char* picture = nullptr;
		const char* depth = "0";

	};

	void making_register ( action_registry& registry );

	bool making_object ( action_context& at, const action_values& given, action_result& out );

	bool making_airy ( const char* kind );

	bool making_cable ( action_context& at, uint64_t id );

	making_starter making_solid_starter ( const char* kind );

	making_starter making_flat_starter ( const char* kind );

	bool making_fields ( action_context& at, const making_starter& from, uint64_t id );

	bool making_model ( action_context& at, const action_values& given, action_result& out );

	bool making_scan ( action_context& at, const stock::text& root, const stock::text& relative, uint64_t parent, action_result& out );

	uint64_t making_fixture ( action_context& at, const models::model& shape, int32_t node, stock::vector3 ahead, stock::vector3 up, const char* fallback, uint64_t parent );

	bool making_camera ( action_context& at, const models::model& shape, const models::model_camera& camera, uint64_t parent );

	bool making_lamp ( action_context& at, const models::model& shape, const models::model_lamp& lamp, uint64_t parent );

	bool making_sprite ( action_context& at, const action_values& given, action_result& out );

	bool making_inside ( const char* path, stock::text& why );

	bool making_relative ( const stock::text& root, const stock::text& path, stock::text& out );

	bool making_file ( action_context& at, const char* path, const char* ending, const char* letters, stock::text& relative, stock::text& full, action_result& out );

	bool making_flat ( action_context& at, const action_values& given, action_result& out );

}
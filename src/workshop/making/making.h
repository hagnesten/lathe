#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define MAKING_FIELDS 8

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

	};

	struct making_collider {

		uint32_t shape = 0;
		const char* name = "";

	};

	void making_register ( action_registry& registry );

	bool making_object ( action_context& at, const action_values& given, action_result& out );

	making_starter making_solid_starter ( const char* kind );

	making_starter making_flat_starter ( const char* kind );

	bool making_fields ( action_context& at, const making_starter& from, uint64_t id );

	bool making_model ( action_context& at, const action_values& given, action_result& out );

	bool making_sprite ( action_context& at, const action_values& given, action_result& out );

	bool making_relative ( const stock::text& root, const stock::text& path, stock::text& out );

	bool making_body ( action_context& at, const action_values& given, action_result& out );

	bool making_body_flat ( action_context& at, uint64_t id, uint32_t kind, action_result& out );

	bool making_body_solid ( action_context& at, uint64_t id, uint32_t kind, action_result& out );

	bool making_flat ( action_context& at, const action_values& given, action_result& out );

}
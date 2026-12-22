#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define MAKING_KINDS 12
#define MAKING_SUN 6
#define MAKING_SPOT 8
#define MAKING_SKY 10
#define MAKING_SPRITE 11
#define MAKING_FLAT_KINDS 7
#define MAKING_FLAT_SPRITE 2
#define MAKING_FLAT_TILES 3
#define MAKING_FLAT_LIGHT 4
#define MAKING_FLAT_GLOBAL 5
#define MAKING_FLAT_CAMERA 6

namespace workshop {

	void making_register ( action_registry& registry );

	bool making_object ( action_context& at, const action_values& given, action_result& out );

	int32_t making_kind ( const char* name );

	bool making_model ( action_context& at, const action_values& given, action_result& out );

	bool making_sprite ( action_context& at, const action_values& given, action_result& out );

	bool making_relative ( const stock::text& root, const stock::text& path, stock::text& out );

	bool making_body ( action_context& at, const action_values& given, action_result& out );

	bool making_flat ( action_context& at, const action_values& given, action_result& out );

	int32_t making_flat_kind ( const char* name );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define CONFIGURING_ZOOM_LEAST 50
#define CONFIGURING_ZOOM_MOST 200
#define CONFIGURING_CHECK "check_"
#define CONFIGURING_FULL "full"
#define CONFIGURING_WINDOW "window"

namespace workshop {

	void configuring_register ( action_registry& registry );

	bool configuring_show ( action_context& at, const action_values& given, action_result& out );

	bool configuring_zoom ( action_context& at, const action_values& given, action_result& out );

	bool configuring_checking ( action_context& at, const action_values& given, action_result& out );

	bool configuring_project ( action_context& at, const action_values& given, action_result& out );

	bool configuring_store ( project& game, project& changed, stock::text& why );

	bool configuring_change ( project& changed, const stock::text& field, const stock::text& value, stock::text& why );

	bool configuring_keep ( const action_context& at, project& changed, action_result& out );

	bool configuring_layer ( const action_values& given, const char* argument, const project& in, int32_t& layer, action_result& out );

	bool configuring_layer_name ( action_context& at, const action_values& given, action_result& out );

	bool configuring_layer_touch ( action_context& at, const action_values& given, action_result& out );

	bool configuring_system ( action_context& at, const action_values& given, action_result& out );

}
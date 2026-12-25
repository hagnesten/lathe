#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/bindings/bindings.h"
#include "workshop/starter/starter.h"

#define ENLISTING_ENTITIES_MOST 16

namespace workshop {

	struct enlisting_line {

		uint64_t id = 0;
		stock::text field;
		stock::text values;

	};

	void enlisting_register ( action_registry& registry );

	bool enlisting_add ( action_context& at, const action_values& given, action_result& out );

	bool enlisting_place ( action_context& at, const action_values& given, action_result& out );

	const starter_kit* enlisting_kit ( const action_values& given, action_result& out );

	bool enlisting_known ( const document& doc, const starter_kit& kit );

	bool enlisting_controls ( bindings_edit& edit, const starter_kit& kit, stock::text& parts, stock::text& why );

	bool enlisting_code ( action_context& at, const starter_kit& kit, const stock::text& parts, action_result& out );

	bool enlisting_file ( action_context& at, const stock::text& path, const stock::text& letters, stock::text& why );

	bool enlisting_write ( const stock::text& path, const stock::text& letters, stock::text& why );

	stock::text enlisting_named ( const char* letters, const starter_kit& kit );

	stock::text enlisting_swap ( const stock::text& in, const char* from, const char* to );

	bool enlisting_read ( const starter_kit& kit, int32_t& at, enlisting_line& out );

	bool enlisting_player ( const starter_kit& kit, uint64_t id );

	uint64_t enlisting_twin ( const stock::list < uint64_t >& from, const stock::list < uint64_t >& made, uint64_t id );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/paints/paints.h"
#include "models/wires/files/files.h"
#include "models/wires/kinds/kinds.h"
#include "models/wires/weaving/weaving.h"
#include "workshop/actions/actions.h"
#include "workshop/compiling/compiling.h"
#include "workshop/project/project.h"

#define GRAPHING_SPIRV_HEAD 5
#define GRAPHING_SPIRV_FUNCTION 54
#define GRAPHING_SPIRV_PARAMETER 55
#define GRAPHING_SPIRV_FUNCTION_END 56
#define GRAPHING_SPIRV_VARIABLE 59
#define GRAPHING_SPIRV_LABEL 248
#define GRAPHING_DRAG_NONE 0
#define GRAPHING_DRAG_PAN 1
#define GRAPHING_DRAG_MOVE 2
#define GRAPHING_DRAG_LINK 3

namespace workshop {

	struct graphing_edit {

		stock::text path;
		stock::text file;
		stock::text before;
		models::wire_graph made;

	};

	struct graphing_ports {

		uint64_t id = 0;
		stock::list < models::wire_socket > inputs;
		stock::list < models::wire_socket > outputs;

	};

	struct graphing_sheet {

		stock::text path;
		stock::text shown;
		stock::text steered;
		stock::list < stock::text > files;
		int64_t stamp = 0;
		stock::text problem;
		models::wire_graph graph;
		stock::list < graphing_ports > ports;
		graphics::paint_program paint;
		compile_bench bench;
		bool whole = false;
		models::wire_use use = models::wire_use::MATERIAL;
		int32_t cost = 0;
		uint64_t picked = 0;
		stock::text sought;
		stock::text browse;
		stock::text held;
		float held_values [ 4 ] = { };
		float box [ 4 ] = { };
		float pan [ 2 ] = { };
		float zoom = 1.0f;
		int32_t drag = GRAPHING_DRAG_NONE;
		float drag_x = 0.0f;
		float drag_y = 0.0f;
		uint64_t drag_node = 0;
		stock::text drag_output;
		uint64_t drag_to = 0;
		stock::text drag_input;

	};

	void graphing_register ( action_registry& registry );

	bool graphing_open ( const action_context& at, const action_values& given, graphing_edit& out, stock::text& why );

	void graphing_pick ( const action_context& at, const graphing_edit& edit, uint64_t node );

	bool graphing_store ( action_context& at, const graphing_edit& edit, const char* title, action_result& out );

	models::wire_node* graphing_node ( graphing_edit& edit, const action_values& given, const char* argument, stock::text& why );

	bool graphing_ports_of ( const action_context& at, const models::wire_node& of, graphing_ports& out, stock::text& why );

	bool graphing_has ( const stock::list < models::wire_socket >& sockets, const stock::text& name );

	bool graphing_setting ( const models::wire_kind& kind, const stock::text& part );

	bool graphing_new ( action_context& at, const action_values& given, action_result& out );

	bool graphing_show ( action_context& at, const action_values& given, action_result& out );

	bool graphing_add ( action_context& at, const action_values& given, action_result& out );

	bool graphing_remove ( action_context& at, const action_values& given, action_result& out );

	bool graphing_move ( action_context& at, const action_values& given, action_result& out );

	bool graphing_fit ( models::wire_node& node, const stock::text& formula, stock::text& why );

	bool graphing_set ( action_context& at, const action_values& given, action_result& out );

	bool graphing_link ( action_context& at, const action_values& given, action_result& out );

	int32_t graphing_cost ( const stock::list < uint32_t >& words );

	int64_t graphing_stamp ( const graphing_sheet& sheet );

	void graphing_look ( graphing_sheet& sheet, const project* game );

	void graphing_load ( graphing_sheet& sheet, const project& game );

}
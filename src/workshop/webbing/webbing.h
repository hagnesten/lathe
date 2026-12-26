#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "animation/molds/molds.h"
#include "animation/skins/skins.h"
#include "animation/webs/webs.h"
#include "image/picture/picture.h"
#include "image/silhouette/silhouette.h"
#include "workshop/actions/actions.h"

namespace workshop {

	struct webbing_work {

		animation::skin_data skin;
		animation::mold_data shapes;
		bool shaped = false;

	};

	struct webbing_before {

		stock::text skin;
		stock::text shapes;

	};

	void webbing_register ( action_registry& registry );

	bool webbing_read ( const world::world& in, world::entity one, webbing_work& out, stock::text& why );

	bool webbing_store ( world::world& in, world::entity one, const webbing_work& work, stock::text& why );

	void webbing_capture ( const world::world& in, world::entity one, webbing_before& out );

	bool webbing_record ( document& doc, uint64_t id, const webbing_before& before, const char* title );

	bool webbing_ready ( document& doc, uint64_t id, stock::text& why );

	bool webbing_place ( const world::world& in, world::entity one, const animation::skin_data& skin, double x, double y, stock::vector2& out );

	bool webbing_add ( webbing_work& work, stock::vector2 at, stock::text& why );

	bool webbing_remove ( webbing_work& work, int32_t which, stock::text& why );

	bool webbing_shift ( const world::world& in, world::entity one, const animation::skin_data& skin, int32_t which, double across, double up, stock::vector2& out );

	void webbing_swap ( webbing_work& work, const animation::web& mesh );

	bool webbing_picture ( const world::world& in, world::entity one, const stock::text& root, image::picture& out, image::silhouette_window& window );

	bool webbing_begin ( action_context& at, const action_values& given, uint64_t& id, world::entity& one, webbing_work& work, webbing_before& before, action_result& out );

	bool webbing_finish ( action_context& at, uint64_t id, const webbing_work& work, const webbing_before& before, const char* title, action_result& out );

	bool webbing_outline ( action_context& at, const action_values& given, action_result& out );

	bool webbing_point_add ( action_context& at, const action_values& given, action_result& out );

	bool webbing_point_move ( action_context& at, const action_values& given, action_result& out );

	bool webbing_point_remove ( action_context& at, const action_values& given, action_result& out );

	bool webbing_points ( action_context& at, const action_values& given, action_result& out );

	bool webbing_edit ( action_context& at, const action_values& given, action_result& out );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"

#define COLUMNING_MOST 4
#define COLUMNING_OFFERED 14
#define COLUMNING_VALUES 4
#define COLUMNING_PARTS "components"
#define COLUMNING_CHILDREN "children"

namespace workshop {

	void columning_register ( action_registry& registry );

	bool columning_set ( action_context& at, const action_values& given, action_result& out );

	bool columning_field ( const world::world& in, const stock::text& name, int32_t& type, world::field_record& part, const world::field_record*& field );

	stock::text columning_title ( const world::world& in, const stock::text& name );

	stock::text columning_cell ( const world::world& in, world::entity one, const stock::text& name );

	void columning_offer ( const world::world& in, world::entity picked, const stock::list < stock::text >& shown, stock::list < stock::text >& out );

	stock::text columning_join ( const stock::list < stock::text >& columns );

	void columning_split ( const stock::text& words, stock::list < stock::text >& out );

	stock::text columning_toggled ( const stock::list < stock::text >& shown, const stock::text& name );

}
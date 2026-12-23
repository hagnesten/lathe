#pragma once

#include "workshop/shell/shell.h"
#include "workshop/views/inspector/inspector.h"

namespace workshop {

	void views_mask_names ( const world::world& in, int32_t boxes, stock::list < stock::text >& out );

	stock::text views_mask_brief ( uint32_t mask, const stock::list < stock::text >& names );

	void views_mask_drawer ( shell& made, const world::world& in, const world::field_record& field, const inspector_value& value );

	void views_mask_boxes ( shell& made, const world::world& in, const world::field_record& field, const inspector_value& value, stock::text& pending );

	bool views_mask_box ( shell& made, const char* name, bool ticked, int32_t index );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"
#include "workshop/views/inspector/inspector.h"

#define ITEMS_PAGE 100
#define ITEMS_LINE 2.0f

namespace workshop {

	void views_items ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& field, const uint8_t* cell, inspector_keying& keying, stock::text& pending );

	bool views_items_wide ( const world::world& in, const world::field_record& field, const uint8_t* items );

	world::field_record views_items_member ( const world::field_record& item, const world::field_record& member );

	void views_items_members ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& item, const uint8_t* items, inspector_keying& keying, stock::text& pending );

	void views_items_one ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& item, const uint8_t* items, bool keyed, inspector_keying& keying, stock::text& pending );

	void views_items_head ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& field, int32_t count, inspector_keying& keying, stock::text& pending );

	void views_items_pages ( shell& made, const stock::text& key, int32_t count, int32_t& first );

	void views_items_tools ( shell& made, const world::world& in, int32_t type, const world::field_record& field, int32_t row, int32_t name, stock::text& pending );

	const uint8_t* views_items_base ( const world::world& in, world::entity one, int32_t type, const stock::text& name );

	int32_t views_items_count ( const world::world& in, world::entity one, int32_t type, const world::field_record& field );

	bool views_items_target ( const shell& made, int32_t& place, dock_box& edge );

	void views_items_drag ( shell& made );

	void views_items_marks ( shell& made );

	void views_items_places ( shell& made );

}
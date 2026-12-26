#include "workshop/views/items/items.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/naming/naming.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::views_items ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& field, const uint8_t* cell, inspector_keying& keying, stock::text& pending ) {

	stock::text key = stock::writer ( ).add ( in.types.types [ type ].name ).letter ( '.' ).add ( field.name ).take ( );
	int32_t size = world::field_item_size ( in.types, field );
	int32_t count = views_items_count ( in, one, type, field );
	int32_t first = 0;

	for ( uint64_t id : made.chosen )
		if ( id != made.selected )
			count = stock::min ( count, views_items_count ( in, world::scenes_find ( in, id ), type, field ) );

	views_items_head ( made, in, one, type, field, count, keying, pending );

	if ( count <= 0 || !made.opened_lists.has ( key ) )
		return;

	if ( count > ITEMS_PAGE )
		views_items_pages ( made, key, count, first );

	world::store_handle handle;

	stock::bytes_copy ( &handle, cell + field.offset, sizeof ( handle ) );

	const uint8_t* items = world::store_bytes ( in.data, handle );

	for ( int32_t i = first; i < count && i < first + ITEMS_PAGE; i++ ) {

		world::field_record item = world::field_items ( in.types, field, size );

		item.name = stock::writer ( ).add ( field.name ).letter ( '.' ).number ( i ).take ( );
		item.offset = i * size;
		item.tip = field.tip;
		views_items_one ( made, in, one, type, item, items, field.keyed, keying, pending );

	}

}

bool workshop::views_items_wide ( const world::world& in, const world::field_record& field, const uint8_t* items ) {

	stock::list < stock::text > parts;
	bool whole = false;
	int32_t style = views_field_style ( in, field, views_field_text ( in, field, items + field.offset ), parts, whole );

	return style == INSPECTOR_GRADIENT || style == INSPECTOR_CURVE || ( style == INSPECTOR_TEXT && field.kind == world::field_kind::RECORD );

}

world::field_record workshop::views_items_member ( const world::field_record& item, const world::field_record& member ) {

	world::field_record made = member;

	made.name = stock::writer ( ).add ( item.name ).letter ( '.' ).add ( member.name ).take ( );
	made.offset = item.offset + member.offset;

	return made;

}

void workshop::views_items_members ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& item, const uint8_t* items, inspector_keying& keying, stock::text& pending ) {

	const world::type_record* record = world::types_at ( in.types, item.record );

	if ( !record || item.record == in.types.gradient || item.record == in.types.curve ) {

		views_inspector_field ( made, in, one, type, item, items, keying, pending );

		return;

	}

	for ( const world::field_record& member : record->fields )
		views_inspector_field ( made, in, one, type, views_items_member ( item, member ), items, keying, pending );

}

void workshop::views_items_one ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& item, const uint8_t* items, bool keyed, inspector_keying& keying, stock::text& pending ) {

	const world::type_record* entry = keyed ? world::types_at ( in.types, item.record ) : nullptr;
	bool wide = views_items_wide ( in, item, items );
	bool live = views_inspector_live ( made, in, type );
	gui::context& ui = made.ui;

	if ( !entry && ( !wide || item.record == in.types.gradient || item.record == in.types.curve ) ) {

		views_inspector_field ( made, in, one, type, item, items, keying, pending );

		return;

	}

	world::field_record key = entry ? views_items_member ( item, entry->fields [ 0 ] ) : item;
	world::field_record held = entry ? views_items_member ( item, entry->fields.back ( ) ) : item;
	float inset = ( PAINT_ARROW + made.look.space_small ) * 2.0f;

	wide = views_items_wide ( in, held, items );

	int32_t row = gui::row ( ui, item.name.get ( ), made.look.space );

	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t name = gui::row ( ui, "key", 0.0f );

	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, made.look.control_height );
	gui::align ( ui, name, gui::node_align::CENTER );
	gui::size ( ui, gui::column ( ui, "inset" ), inset, 0.0f );
	gui::end ( ui );

	if ( entry ) {

		inspector_value value;

		views_inspector_read ( made, in, type, key, items, value );

		if ( live )
			views_inspector_edit ( made, in, key, items, value, pending );
		else
			views_inspector_played ( made, in, key, items, value );

		if ( !value.typed.empty ( ) )
			pending = value.typed;

	} else {

		int32_t slot = 0;

		world::types_listed ( in.types, type, item.name, slot );
		gui::label ( ui, stock::writer ( ).number ( slot ).get ( ), gui::tone::TEXT_DIM );

	}

	gui::end ( ui );

	inspector_value value;

	if ( wide ) {

		gui::space ( ui, "rest", 1.0f );

	} else {

		views_inspector_read ( made, in, type, held, items, value );

		if ( live )
			views_inspector_edit ( made, in, held, items, value, pending );
		else
			views_inspector_played ( made, in, held, items, value );

	}

	views_inspector_key ( made, in, one, keying, item.name.get ( ), false, pending );
	views_items_tools ( made, in, type, item, row, name, pending );
	gui::end ( ui );

	if ( !value.typed.empty ( ) )
		pending = value.typed;

	if ( wide )
		views_items_members ( made, in, one, type, held, items, keying, pending );

}

void workshop::views_items_head ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& field, int32_t count, inspector_keying& keying, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::text key = stock::writer ( ).add ( in.types.types [ type ].name ).letter ( '.' ).add ( field.name ).take ( );
	int32_t opened = made.opened_lists.find ( key );
	int32_t row = gui::row ( ui, field.name.get ( ), made.look.space );

	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t name = gui::row ( ui, "name", made.look.space_small );

	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, made.look.control_height );
	gui::align ( ui, name, gui::node_align::CENTER );
	gui::icon ( ui, "fold", opened >= 0 && count > 0 ? gui::glyph::DOWN : gui::glyph::RIGHT, PAINT_ARROW, count > 0 ? gui::tone::TEXT_DIM : gui::tone::BORDER );

	int32_t title = gui::label_name ( ui, naming_label ( field.name.get ( ) ).get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, title, 1.0f );
	gui::keep_start ( ui, title );
	gui::tip ( ui, title, field.tip.get ( ) );
	gui::end ( ui );

	if ( ui.pointer.down && !ui.was_down && ui.nodes [ name ].hovered && count > 0 ) {

		if ( opened >= 0 )
			made.opened_lists.remove ( opened );
		else
			made.opened_lists.push ( key );

	}

	if ( views_inspector_revert ( made, key.get ( ), pending ) ) {

		ui.nodes [ name ].want_width = INSPECTOR_NAME_WIDTH - SHELL_TOOL_SIDE - made.look.space;
		ui.nodes [ title ].ink = gui::tone::TEXT;

	}

	bool differs = false;

	for ( uint64_t id : made.chosen )
		differs = differs || views_items_count ( in, world::scenes_find ( in, id ), type, field ) != count;

	stock::text said = count <= 0 && !differs ? stock::text ( "Empty" ) : stock::writer ( ).number ( count ).add ( count == 1 ? " item" : " items" ).add ( made.chosen.count ( ) > 1 && differs ? " in all" : "" ).take ( );
	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	gui::keep_start ( ui, words );
	views_inspector_key ( made, in, one, keying, key.get ( ), false, pending );

	if ( views_inspector_live ( made, in, type ) && shell_icon_tool ( made, "Add item", "list_add", gui::glyph::ADD, gui::tone::NONE ) ) {

		pending = action_line ( "list_add" ).text ( "field", key ).take ( );

		if ( made.chosen.count ( ) <= 1 )
			pending = action_line ( "list_add" ).entity ( "id", made.selected ).text ( "field", key ).take ( );

		if ( opened < 0 && !made.opened_lists.has ( key ) )
			made.opened_lists.push ( key );

	}

	gui::end ( ui );

}

void workshop::views_items_pages ( shell& made, const stock::text& key, int32_t count, int32_t& first ) {

	gui::context& ui = made.ui;
	list_page* page = nullptr;

	for ( list_page& one : made.list_pages )
		if ( one.key == key )
			page = &one;

	if ( !page ) {

		made.list_pages.push ( list_page ( ) );
		page = &made.list_pages.back ( );
		page->key = key;

	}

	int32_t last = ( count - 1 ) / ITEMS_PAGE * ITEMS_PAGE;
	int32_t row = gui::row ( ui, "pages", made.look.space );

	page->first = stock::max ( 0, stock::min ( page->first, last ) );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t words = gui::label ( ui, stock::writer ( ).number ( page->first ).add ( " to " ).number ( stock::min ( count, page->first + ITEMS_PAGE ) - 1 ).add ( " of " ).number ( count ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ words ].inset = PAINT_ARROW + made.look.space_small;
	gui::grow ( ui, words, 1.0f );
	gui::keep_start ( ui, words );

	if ( gui::button ( ui, "Previous" ) )
		page->first = stock::max ( 0, page->first - ITEMS_PAGE );

	if ( gui::button ( ui, "Next" ) )
		page->first = stock::min ( last, page->first + ITEMS_PAGE );

	gui::end ( ui );
	first = page->first;

}

void workshop::views_items_tools ( shell& made, const world::world& in, int32_t type, const world::field_record& field, int32_t row, int32_t name, stock::text& pending ) {

	gui::context& ui = made.ui;
	int32_t slot = 0;
	const world::field_record* listed = world::types_listed ( in.types, type, field.name, slot );

	if ( !listed || !views_inspector_live ( made, in, type ) )
		return;

	if ( field.name.find_last ( '.' ) != field.name.find ( "." ) ) {

		gui::size ( ui, gui::column ( ui, "no tool" ), SHELL_TOOL_SIDE, 0.0f );
		gui::end ( ui );

		return;

	}

	stock::text key = stock::writer ( ).add ( in.types.types [ type ].name ).letter ( '.' ).add ( listed->name ).take ( );
	item_place place;

	place.key = key;
	place.slot = slot;
	place.node = row;

	if ( !listed->keyed )
		made.items_building.push ( stock::move ( place ) );

	if ( shell_icon_tool ( made, "Remove item", "list_remove", gui::glyph::CLOSE, gui::tone::TEXT_DIM ) ) {

		action_line line ( "list_remove" );

		if ( made.chosen.count ( ) <= 1 )
			line.entity ( "id", made.selected );

		pending = line.text ( "field", key ).number ( "from", slot ).take ( );

	}

	if ( listed->keyed || !ui.pointer.down || ui.was_down || !ui.nodes [ name ].hovered )
		return;

	made.item_dragging = item_drag ( );
	made.item_dragging.key = key;
	made.item_dragging.from = slot;
	made.item_dragging.from_x = ui.pointer.x;
	made.item_dragging.from_y = ui.pointer.y;

}

const uint8_t* workshop::views_items_base ( const world::world& in, world::entity one, int32_t type, const stock::text& name ) {

	const uint8_t* cell = one.valid ( ) ? world::world_read ( in, one, type ) : nullptr;
	int32_t slot = 0;
	const world::field_record* listed = cell ? world::types_listed ( in.types, type, name, slot ) : nullptr;

	if ( !listed )
		return cell;

	if ( slot >= views_items_count ( in, one, type, *listed ) )
		return nullptr;

	world::store_handle handle;

	stock::bytes_copy ( &handle, cell + listed->offset, sizeof ( handle ) );

	return world::store_bytes ( in.data, handle );

}

int32_t workshop::views_items_count ( const world::world& in, world::entity one, int32_t type, const world::field_record& field ) {

	const uint8_t* cell = one.valid ( ) ? world::world_read ( in, one, type ) : nullptr;
	int32_t size = world::field_item_size ( in.types, field );
	world::store_handle handle;

	if ( !cell || size <= 0 )
		return 0;

	stock::bytes_copy ( &handle, cell + field.offset, sizeof ( handle ) );

	return world::store_size ( in.data, handle ) / size;

}

bool workshop::views_items_target ( const shell& made, int32_t& place, dock_box& edge ) {

	const item_drag& drag = made.item_dragging;
	float nearest = 0.0f;
	bool found = false;

	for ( const item_place& one : made.items ) {

		if ( !( one.key == drag.key ) )
			continue;

		for ( int32_t side = 0; side < 2; side++ ) {

			float y = one.box.y + ( side ? one.box.height : 0.0f );
			float away = stock::abs ( made.ui.pointer.y - y );

			if ( y < one.top || y > one.bottom || ( found && away >= nearest ) )
				continue;

			found = true;
			nearest = away;
			place = one.slot + side;
			edge = one.box;
			edge.y = stock::round ( y - ITEMS_LINE * 0.5f );
			edge.height = ITEMS_LINE;

		}

	}

	if ( found && place > drag.from )
		place--;

	return found;

}

void workshop::views_items_drag ( shell& made ) {

	gui::context& ui = made.ui;
	item_drag& drag = made.item_dragging;

	if ( drag.from < 0 )
		return;

	if ( ui.keys.escape ) {

		drag = item_drag ( );

		return;

	}

	if ( ui.pointer.down ) {

		float across = ui.pointer.x - drag.from_x;
		float down = ui.pointer.y - drag.from_y;

		drag.moving = drag.moving || across * across + down * down >= SHELL_DRAG_START * SHELL_DRAG_START;

		return;

	}

	int32_t place = drag.from;
	dock_box edge;

	if ( drag.moving && views_items_target ( made, place, edge ) && place != drag.from ) {

		action_line line ( "list_move" );

		if ( made.chosen.count ( ) <= 1 )
			line.entity ( "id", made.selected );

		shell_act ( made, line.text ( "field", drag.key ).number ( "from", drag.from ).number ( "place", place ).take ( ).get ( ) );

	}

	drag = item_drag ( );

}

void workshop::views_items_marks ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t place = made.item_dragging.from;
	dock_box edge;

	if ( !made.item_dragging.moving || !views_items_target ( made, place, edge ) || place == made.item_dragging.from )
		return;

	gui::overlay ( ui, "item drop", edge.x, edge.y, edge.width, edge.height, gui::tone::ACCENT );
	gui::end ( ui );

}

void workshop::views_items_places ( shell& made ) {

	made.items.clear ( );

	for ( item_place& one : made.items_building ) {

		const gui::node& row = made.ui.nodes [ one.node ];

		one.box.x = row.x;
		one.box.y = row.y;
		one.box.width = row.width;
		one.box.height = row.height;
		one.top = row.clip_y;
		one.bottom = row.clip_bottom;
		made.items.push ( stock::move ( one ) );

	}

	made.items_building.clear ( );

}
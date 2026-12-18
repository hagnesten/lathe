#include "gui/widgets/menu/menu.h"

bool gui::menu_title ( context& ui, const char* key, const char* words, bool open ) {

	int32_t at = nodes_add ( ui, node_kind::SELECTABLE, key, 0 );
	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;

	one.words = stock::text ( words ? words : "" );
	one.selected = open;
	one.ink = open ? tone::ACCENT_TEXT : tone::TEXT;
	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;
	nodes_press ( ui, at );

	return started && one.hovered;

}

bool gui::menu_item ( context& ui, const char* key, const char* words, const char* keys, bool enabled, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::MENU_ITEM, key, index );
	node& one = ui.nodes [ at ];

	one.words = stock::text ( words ? words : "" );
	one.hint = stock::text ( keys ? keys : "" );
	one.selected = enabled;
	one.ink = enabled ? tone::TEXT : tone::TEXT_DIM;
	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;

	if ( !enabled ) {

		one.hovered = false;

		return false;

	}

	return nodes_press ( ui, at );

}
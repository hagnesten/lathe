#include "gui/widgets/keys/keys.h"

bool gui::keys_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::FIELD, key, index );

	if ( ui.focus == ui.nodes [ at ].id && ui.keys.chord == KEYS_CANCEL ) {

		ui.focus = 0;
		ui.keys.chord = stock::text ( );

	}

	return keys_listen ( ui, at, ui.keys.chord, KEYS_WAITING, shown, out );

}

bool gui::key_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index ) {

	return keys_listen ( ui, nodes_add ( ui, node_kind::FIELD, key, index ), ui.keys.pressed, KEYS_WAITING_ONE, shown, out );

}

bool gui::keys_listen ( context& ui, int32_t at, const stock::text& got, const char* waiting, const char* shown, stock::text& out ) {

	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;
	bool pressed = false;

	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;

	if ( ui.focus == one.id ) {

		if ( started && !one.hovered ) {

			ui.focus = 0;

		} else if ( !got.empty ( ) ) {

			out = got;
			ui.focus = 0;
			pressed = true;

		}

	} else if ( started && one.hovered ) {

		ui.focus = one.id;
		ui.editing = stock::text ( );

	}

	one.focused = ui.focus == one.id;
	one.words = stock::text ( one.focused ? waiting : shown ? shown : "" );
	one.ink = one.focused ? tone::ACCENT : tone::TEXT;
	one.caret = -1;

	return pressed;

}
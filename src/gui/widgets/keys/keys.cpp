#include "gui/widgets/keys/keys.h"

bool gui::keys_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::FIELD, key, index );
	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;
	bool pressed = false;

	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;

	if ( ui.focus == one.id ) {

		if ( ( started && !one.hovered ) || ui.keys.chord == KEYS_CANCEL ) {

			ui.focus = 0;

		} else if ( !ui.keys.chord.empty ( ) ) {

			out = ui.keys.chord;
			ui.focus = 0;
			pressed = true;

		}

	} else if ( started && one.hovered ) {

		ui.focus = one.id;
		ui.editing = stock::text ( );

	}

	one.focused = ui.focus == one.id;
	one.words = stock::text ( one.focused ? KEYS_WAITING : shown ? shown : "" );
	one.ink = one.focused ? tone::ACCENT : tone::TEXT;
	one.caret = -1;

	return pressed;

}
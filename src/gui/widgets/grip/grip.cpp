#include "gui/widgets/grip/grip.h"

bool gui::grip ( context& ui, const char* key, bool across, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::GRIP, key, index );
	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;
	float thick = ui.look ? ui.look->space_small : 4.0f;

	one.axis = across ? node_axis::ROW : node_axis::COLUMN;

	if ( across )
		one.want_width = thick;
	else
		one.want_height = thick;

	if ( one.hovered && started )
		ui.active = one.id;

	one.pressed = ui.active == one.id && ui.pointer.down;

	return one.pressed;

}
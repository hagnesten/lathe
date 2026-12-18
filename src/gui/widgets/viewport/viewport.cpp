#include "gui/widgets/viewport/viewport.h"

int32_t gui::viewport ( context& ui, const char* key, viewport_draw draw, void* given ) {

	int32_t at = nodes_add ( ui, node_kind::VIEWPORT, key, 0 );

	ui.nodes [ at ].draw = draw;
	ui.nodes [ at ].given = given;
	ui.nodes [ at ].grow = 1.0f;

	return at;

}
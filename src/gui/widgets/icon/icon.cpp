#include "gui/widgets/icon/icon.h"

int32_t gui::icon ( context& ui, const char* key, glyph shape, float size, tone ink, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::ICON, key, index );
	node& one = ui.nodes [ at ];

	one.shape = shape;
	one.ink = ink;
	one.want_width = size;
	one.want_height = size;

	return at;

}
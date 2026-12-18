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

int32_t gui::picture ( context& ui, const char* key, const char* path, float size, tone ink, int32_t index ) {

	int32_t at = icon ( ui, key, glyph::PICTURE, size, ink, index );

	ui.nodes [ at ].kind = node_kind::PICTURE;
	ui.nodes [ at ].words = stock::text ( path ? path : "" );

	return at;

}
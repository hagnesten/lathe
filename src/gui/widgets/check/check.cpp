#include "gui/widgets/check/check.h"

bool gui::check ( context& ui, const char* key, bool value, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::CHECK, key, index );
	node& one = ui.nodes [ at ];

	one.selected = value;
	one.want_width = CHECK_SIZE;
	one.want_height = CHECK_SIZE;

	return nodes_press ( ui, at );

}

int32_t gui::swatch ( context& ui, const char* key, const float* color, float size, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::SWATCH, key, index );
	node& one = ui.nodes [ at ];

	for ( int32_t i = 0; color && i < 4; i++ )
		one.color [ i ] = color [ i ];

	one.want_width = size;
	one.want_height = size;

	return at;

}
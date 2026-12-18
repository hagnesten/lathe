#include "gui/widgets/button/button.h"

bool gui::button ( context& ui, const char* words, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::BUTTON, words, index );
	node& one = ui.nodes [ at ];

	one.words = stock::text ( words ? words : "" );
	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;

	return nodes_press ( ui, at );

}
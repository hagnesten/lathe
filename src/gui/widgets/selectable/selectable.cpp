#include "gui/widgets/selectable/selectable.h"

bool gui::selectable ( context& ui, const char* words, bool selected, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::SELECTABLE, words, index );
	node& one = ui.nodes [ at ];

	one.words = stock::text ( words ? words : "" );
	one.selected = selected;
	one.ink = selected ? tone::ACCENT_TEXT : tone::TEXT;
	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;

	return nodes_press ( ui, at );

}
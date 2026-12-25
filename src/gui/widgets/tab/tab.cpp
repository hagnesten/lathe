#include "gui/widgets/tab/tab.h"
#include "gui/languages/phrases/phrases.h"

bool gui::tab ( context& ui, const char* key, const char* words, bool shown, bool marked, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::TAB, key, index );
	node& one = ui.nodes [ at ];

	one.words = stock::text ( words ? phrases_say ( ui.phrases, words ) : "" );
	one.selected = shown;
	one.focused = shown && marked;
	one.ink = shown ? tone::TEXT : tone::TEXT_DIM;
	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;
	one.shrink = 1.0f;

	return nodes_press ( ui, at );

}
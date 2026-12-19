#include "gui/widgets/progress/progress.h"
#include "stock/math/scalar/scalar.h"

int32_t gui::progress ( context& ui, const char* key, float amount, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::PROGRESS, key, index );
	node& one = ui.nodes [ at ];

	one.amount = stock::clamp ( amount, 0.0f, 1.0f );
	one.want_width = PROGRESS_WIDTH;
	one.want_height = ui.look ? ui.look->space : 8.0f;

	return at;

}
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"

bool gui::fold ( context& ui, const char* key, const char* title, const char* told, const char* total, bool open, int32_t index ) {

	const theme plain;
	const theme& look = ui.look ? *ui.look : plain;
	int32_t bar = row ( ui, key, look.space, look.space_small, index );
	bool pressed = ui.pointer.down && !ui.was_down && ui.nodes [ bar ].hovered && !nodes_over_block ( ui );

	align ( ui, bar, node_align::CENTER );
	ui.nodes [ bar ].fill = tone::RAISED;
	ui.nodes [ bar ].radius = look.radius;
	ui.nodes [ bar ].want_height = look.control_height;
	icon ( ui, "fold", open ? glyph::DOWN : glyph::RIGHT, FOLD_ICON, tone::TEXT_DIM );
	label ( ui, title );

	int32_t words = label ( ui, told, tone::TEXT_DIM );

	grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	label ( ui, total, tone::TEXT_DIM );
	end ( ui );

	return pressed;

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "gui/nodes/nodes.h"
#include "fonts/text/layout/layout.h"

#define PAINT_LOGO_UNITS 117.0f
#define PAINT_LOGO_TEETH 12
#define PAINT_DOTS "..."
#define PAINT_DECIMALS_MOST 6
#define PAINT_MARK 2.0f
#define PAINT_ARROW 10.0f
#define PAINT_RING 2.0f

namespace gui {

	void paint_all ( const context& ui, graphics::canvas& paint );

	void paint_area ( const context& ui, const block& area, graphics::canvas& paint );

	void paint_node ( const context& ui, int32_t at, graphics::canvas& paint );

	void paint_rules ( const context& ui, const node& one, graphics::canvas& paint );

	float paint_bar_place ( float whole, float content, float hidden, float scroll, float& length );

	void paint_self ( const context& ui, const node& one, graphics::canvas& paint );

	void paint_selection ( const context& ui, const node& one, float edge, const float* color, graphics::canvas& paint );

	void paint_caret ( const context& ui, const node& one, float edge, float thick, const float* color, graphics::canvas& paint );

	void paint_words ( const context& ui, const node& one, const stock::text& words, tone ink, graphics::canvas& paint, bool centered );

	void paint_words_in ( const context& ui, const node& one, const stock::text& words, const float* ink, graphics::canvas& paint, bool centered );

	bool paint_flag ( const node& one, float x, graphics::canvas& paint );

	bool paint_skinned ( const context& ui, const node& one, graphics::canvas& paint );

	bool paint_focus_skinned ( const context& ui, const node& one );

	void paint_box ( const node& one, float radius, const skin_mix& mixed, graphics::canvas& paint );

	stock::text paint_fit ( const context& ui, const stock::text& words, float size, float room, bool from_end = false, bool both_ends = false, const fonts::face* font = nullptr );

	stock::text paint_fit_number ( const context& ui, const stock::text& words, float size, float room, const fonts::face* font = nullptr );

	stock::text paint_fit_middle ( const context& ui, const stock::text& words, float size, float room, const fonts::face* font = nullptr );

	void paint_keys ( const context& ui, const node& one, tone ink, graphics::canvas& paint );

	void paint_glyph ( const context& ui, const node& one, const float* ink, graphics::canvas& paint );

	bool paint_rooted ( const node& one, graphics::canvas& paint );

	void paint_icon ( const context& ui, glyph shape, float x, float y, float size, const float* ink, graphics::canvas& paint );

	void paint_hexagon ( graphics::canvas& paint, float cx, float cy, float radius, const float* ink );

	void paint_drawn ( glyph shape, float x, float y, float size, const float* ink, graphics::canvas& paint );

	void paint_logo ( const theme& look, float x, float y, float size, graphics::canvas& paint );

	bool paint_shade ( const theme& look, const node& one, tone rest, float* out );

	float paint_across ( const context& ui, const node& one );

	void paint_back ( const theme& look, const node& one, tone rest, graphics::canvas& paint );

	float paint_ease ( float amount );

	float paint_text_top ( const context& ui, float size, float top, float height, const fonts::text_layout& made, const fonts::face* given = nullptr );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define INTERFACE_VIEW_SIDE 300.0f
#define INTERFACE_VIEW_NARROW 640.0f
#define INTERFACE_VIEW_TIGHT 480.0f
#define INTERFACE_VIEW_BELOW 0.45f
#define INTERFACE_VIEW_BESIDE 224.0f
#define INTERFACE_VIEW_NAME 72.0f
#define INTERFACE_VIEW_ROW 22.0f
#define INTERFACE_VIEW_SWATCH 14.0f
#define INTERFACE_VIEW_SHADE 0.45f
#define INTERFACE_VIEW_TINT 0.18f
#define INTERFACE_VIEW_FAINT 0.55f
#define INTERFACE_VIEW_FACTS 9
#define INTERFACE_VIEW_WORDS 5

namespace workshop {

	void views_interface ( shell& made );

	void views_interface_bar ( shell& made, bool narrow );

	int32_t views_interface_mark ( shell& made, const char* words, const char* what, const char* note, bool shown, gui::glyph shape );

	void views_interface_tree ( shell& made );

	float views_interface_facts_height ( const shell& made );

	void views_interface_facts ( shell& made, bool beside );

	void views_interface_fact ( shell& made, const char* name, const char* value, const float* color );

	void views_interface_colors ( const gui::stage& on, const gui::node& one, float* fill, float* ink );

	stock::text views_interface_hex ( const float* color );

	void views_interface_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_interface_marks ( const shell& made, graphics::canvas& paint );

	void views_interface_box ( const previewing_state& kept, int32_t trace, float* out );

}
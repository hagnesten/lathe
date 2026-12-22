#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "sound/tones/tone/tone.h"
#include "sound/tones/mending/mending.h"
#include "workshop/shell/shell.h"

#define TONE_BOX 160.0f
#define TONE_WORD 60.0f
#define TONE_SIDE 256.0f
#define TONE_SIDE_LEAST 216.0f
#define TONE_SIDE_SHARE 0.4f
#define TONE_PICTURE_HEIGHT 72.0f
#define TONE_MARGIN 16.0f
#define TONE_PIN 4.0f
#define TONE_PIN_REACH 8.0f
#define TONE_SNAP 8.0f
#define TONE_DRAG_START 4.0f
#define TONE_WIRE_PARTS 16
#define TONE_NUMBER "Number"
#define TONE_SILENT "Nothing"
#define TONE_BOTH "Both sides"

namespace workshop {

	void views_tone ( shell& made );

	void views_tone_bar ( shell& made, stock::text& wanted );

	void views_tone_side ( shell& made, float width, stock::text& wanted );

	void views_tone_node ( shell& made, const sound::tone_node& one, stock::text& wanted );

	void views_tone_input ( shell& made, const sound::tone_node& one, int32_t input, stock::text& wanted );

	void views_tone_whole ( shell& made, stock::text& wanted );

	void views_tone_knobs ( shell& made, stock::text& wanted );

	void views_tone_waves ( shell& made, stock::text& wanted );

	void views_tone_name ( shell& made, const char* key, const stock::text& name, const stock::text& line, stock::text& wanted, int32_t index = 0 );

	void views_tone_number ( shell& made, const char* words, float value, float least, float most, const stock::text& line, stock::text& wanted );

	stock::text views_tone_line ( const shell& made, const char* action );

	void views_tone_box ( const shell& made, int32_t node, float x, float y, float& left, float& top );

	int32_t views_tone_at ( const shell& made, float x, float y, float px, float py );

	int32_t views_tone_row ( const shell& made, int32_t node, float x, float y, float py );

	void views_tone_wire ( graphics::canvas& paint, float x0, float y0, float x1, float y1, float width, const float* color );

	void views_tone_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_tone_draw_box ( shell& made, graphics::canvas& paint, int32_t node, float left, float top );

	void views_tone_picture ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_tone_drop ( shell& made, float x, float y );

	void views_tone_pointer ( shell& made, float x, float y, float width, float height );

}
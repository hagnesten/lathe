#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/shell/shell.h"

#define GESTURES_ROW 68.0f
#define GESTURES_TITLE 20.0f
#define GESTURES_STRIP 40.0f
#define GESTURES_EDGE 5.0f
#define GESTURES_SNAP 0.01f
#define GESTURES_LEAST 0.02f
#define GESTURES_UNKNOWN 1.0f
#define GESTURES_LABELS 200

namespace workshop {

	struct gesture_box {

		float left = 0.0f;
		float width = 0.0f;
		float top = 0.0f;
		float scale = 1.0f;

	};

	const animation::shelf_model* views_gestures_model ( const shell& made );

	float views_gestures_end ( const animation::shelf_model* model, const animation::machine_section& section );

	float views_gestures_scale ( const shell& made, const animation::machine& shown, float width );

	gesture_box views_gestures_box ( const shell& made, const animation::machine& shown, int32_t gesture, int32_t section, float x, float y, float width );

	bool views_gestures_hit ( const shell& made, const animation::machine& shown, float x, float y, float width, int32_t& gesture, int32_t& section, bool& edge );

	void views_gestures_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	stock::text views_gestures_words ( const animation::machine_gesture& gesture, int32_t section );

	void views_gestures_input ( shell& made, float x, float y, float width, float height );

	void views_gestures_bar ( shell& made, const animation::machine& shown, stock::text& wanted );

	bool views_gestures_field ( shell& made, const char* title, const char* value, bool held, int32_t index, stock::text& typed );

	void views_gestures_number ( shell& made, const char* title, const char* argument, float value, bool held, int32_t index, const stock::text& target, stock::text& wanted );

	void views_gestures_truth ( shell& made, const char* title, const char* argument, bool value, bool held, int32_t index, const stock::text& target, stock::text& wanted );

	void views_gestures_side ( shell& made, const animation::machine& shown, float width, stock::text& wanted );

	bool views_gestures_key ( shell& made, const world::world& in, world::entity one, const world::field_record& field, stock::text& pending );

	void views_gestures_section ( shell& made, const animation::machine& shown, const animation::machine_gesture& gesture, stock::text& wanted );

}
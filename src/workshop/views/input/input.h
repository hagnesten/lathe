#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "input/actions/actions.h"
#include "workshop/shell/shell.h"

#define INPUT_LIST_SHARE 0.36f
#define INPUT_LIST_LEAST 180.0f
#define INPUT_LIST_MOST 340.0f
#define INPUT_BESIDE 480.0f
#define INPUT_STACK_SHARE 1.5f
#define INPUT_CONTROL_SHARE 0.5f
#define INPUT_NAMED_BUTTONS static_cast < int32_t > ( os::pad_button::EXTRA )
#define INPUT_MOUSE_SCALE 0.002f
#define INPUT_DRAG_SCALE 0.005f
#define INPUT_STICK_DEAD 0.2f
#define INPUT_SOURCES 13

namespace workshop {

	struct input_number {

		float least = 0.0f;
		float most = 1.0f;
		double step = 0.01;

	};

	struct input_source {

		input::bind_source source = input::bind_source::KEY;
		const char* name = nullptr;
		bool button = false;
		bool axis = false;
		bool stick = false;

	};

	extern constinit const input_source input_sources [ INPUT_SOURCES ];

	void views_input ( shell& made );

	void views_input_missing ( shell& made, stock::text& wanted );

	void views_input_bar ( shell& made, stock::text& wanted );

	void views_input_list ( shell& made, float width, stock::text& wanted );

	void views_input_row ( shell& made, int32_t action );

	stock::text views_input_reading ( shell& made, int32_t action, bool& held );

	void views_input_context ( shell& made, int32_t context, stock::text& wanted );

	void views_input_action ( shell& made, int32_t action, stock::text& wanted );

	void views_input_timing ( shell& made, input::action& one, stock::text& wanted );

	void views_input_binding ( shell& made, input::action& one, int32_t place, stock::text& wanted );

	bool views_input_controls ( shell& made, input::binding& bound );

	bool views_input_shaping ( shell& made, const input::action& one, input::binding& bound );

	bool views_input_chord ( shell& made, input::binding& bound );

	bool views_input_key ( shell& made, const char* name, int32_t& code, int32_t index );

	bool views_input_mouse ( shell& made, const char* name, int32_t& code, int32_t index );

	bool views_input_pad ( shell& made, const char* name, int32_t& code, int32_t index );

	bool views_input_stick ( shell& made, const char* name, int32_t& code, int32_t index );

	bool views_input_choice ( shell& made, const char* name, const char* shown, const stock::list < stock::text >& choices, int32_t& picked, int32_t index = 0 );

	bool views_input_value ( shell& made, const char* name, const char* tip, float& value, const input_number& how );

	bool views_input_check ( shell& made, const char* name, const char* tip, bool value );

	input::binding views_input_fresh ( input::bind_source source );

	bool views_input_offered ( const input_source& one, const input::action& of );

	stock::text views_input_use ( const input::action& one );

	stock::text views_input_free ( const shell& made, const char* stem );

}
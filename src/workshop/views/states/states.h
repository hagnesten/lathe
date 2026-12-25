#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define STATES_WHEN_WIDTH 132.0f
#define STATES_FIELD_WIDTH 144.0f
#define STATES_BESIDE 640.0f
#define STATES_LIST_SHARE 0.42f
#define STATES_VERSION_WIDTH 168.0f

namespace workshop {

	struct states_value {

		stock::text field;
		stock::text before;
		stock::text after;

	};

	void views_states ( shell& made );

	void views_states_bar ( shell& made, stock::text& wanted );

	void views_states_list ( shell& made, stock::text& wanted );

	void views_states_compared ( shell& made, bool alone, stock::text& wanted );

	void views_states_row ( shell& made, const shelved_state& one, stock::text& wanted );

	void views_states_heading ( shell& made, const char* words, int32_t count );

	void views_states_version ( shell& made, const scene_version& one, stock::text& wanted );

	void views_states_changed ( shell& made, const compared_difference& one, int32_t index );

	void views_states_difference ( shell& made, const compared_difference& one, int32_t index );

	void views_states_values ( const stock::text& type, const stock::text& lines, bool now, stock::list < states_value >& out );

	void views_states_value ( shell& made, const char* key, const stock::text& words, const char* missing, gui::tone tone );

	stock::text views_states_compact ( const stock::text& lines );

}
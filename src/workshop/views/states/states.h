#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define STATES_WHEN_WIDTH 132.0f
#define STATES_CHANGE_WIDTH 72.0f
#define STATES_TYPE_WIDTH 128.0f
#define STATES_LIST_MOST 160.0f
#define STATES_VERSION_WIDTH 168.0f

namespace workshop {

	void views_states ( shell& made );

	void views_states_bar ( shell& made, stock::text& wanted );

	void views_states_list ( shell& made, stock::text& wanted );

	void views_states_compared ( shell& made, stock::text& wanted );

	void views_states_row ( shell& made, const shelved_state& one, stock::text& wanted );

	void views_states_heading ( shell& made, const char* words, int32_t count );

	void views_states_version ( shell& made, const scene_version& one, stock::text& wanted );

	void views_states_difference ( shell& made, const compared_difference& one, int32_t index );

	stock::text views_states_compact ( const stock::text& lines );

}
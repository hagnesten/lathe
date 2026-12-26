#pragma once

#include "stock/essentials/integers/integers.h"
#include "match/trials/trials.h"
#include "workshop/shell/shell.h"

#define TRIALS_ICON 16.0f
#define TRIALS_TIME_WIDTH 72.0f
#define TRIALS_NAME_WIDTH 240.0f

namespace workshop {

	void views_trials ( shell& made );

	stock::text views_trials_bar ( shell& made );

	bool views_trials_shows ( const shell& made, const match::trial_result& one, const stock::text& filter );

	void views_trials_row ( shell& made, const match::trial_result& one, int32_t index, bool started, stock::text& opening );

	void views_trials_fault ( shell& made, const match::trial_result& of, const match::trial_fault& one, int32_t index, bool started, stock::text& opening );

	gui::glyph views_trials_glyph ( match::trial_state state );

	gui::tone views_trials_tone ( match::trial_state state );

}
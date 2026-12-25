#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define CHANGES_MARK_WIDTH 14.0f
#define CHANGES_DIFF_HEIGHT 0.45f

namespace workshop {

	void views_changes ( shell& made );

	void views_changes_start ( shell& made, stock::text& wanted );

	void views_changes_commit ( shell& made, stock::text& wanted );

	void views_changes_said ( shell& made );

	void views_changes_bar ( shell& made );

	void views_changes_list ( shell& made, bool staged, stock::text& wanted );

	void views_changes_diff ( shell& made, stock::text& wanted );

	gui::tone views_changes_tone ( char mark );

}
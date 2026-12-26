#pragma once

#include "workshop/shell/shell.h"

namespace workshop {

	int32_t shell_dock ( shell& made, int32_t part, int32_t depth );

	int32_t shell_group ( shell& made, int32_t group );

	void shell_tabs_fit ( shell& made, int32_t group, int32_t strip, const stock::list < int32_t >& tabs, const stock::list < int32_t >& views, int32_t shown );

	bool shell_drop_fine ( const shell& made, int32_t group, dock_side side );

	void shell_view ( shell& made, int32_t view );

	void shell_drag ( shell& made );

	void shell_detach ( shell& made, int32_t view, float x, float y );

	void shell_drop_marks ( shell& made );

	bool shell_place_at ( const shell& made, float x, float y, dock_place& out );

	void shell_places ( shell& made );

}
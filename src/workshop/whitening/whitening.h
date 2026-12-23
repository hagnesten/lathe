#pragma once

#include "graphics/canvas/canvas.h"
#include "workshop/actions/actions.h"
#include "workshop/shell/shell.h"

namespace workshop {

	void whitening_register ( action_registry& registry );

	bool whitening_pick ( action_context& at, const action_values& given, action_result& out );

	void whitening_aim ( shell& made, bool on );

	bool whitening_point ( shell& made, bool hovered, bool started );

	void whitening_look ( shell& made, graphics::canvas& paint );

}
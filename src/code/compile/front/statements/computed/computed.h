#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand computed_label ( translation& t );

	void computed_goto ( translation& t );

	void computed_finish ( translation& t );

}
#pragma once

#include "workshop/shell/shell.h"

namespace workshop {

	void shell_finder ( shell& made );

	void shell_finder_pick ( shell& made, const find_hit& hit );

	void shell_reference_pick ( shell& made, const find_hit& hit );

	void shell_row_marks ( shell& made );

	void shell_rows ( shell& made );

}
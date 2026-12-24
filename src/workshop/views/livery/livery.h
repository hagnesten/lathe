#pragma once

#include "workshop/shell/shell.h"

namespace workshop {

	void views_livery ( shell& made, stock::text& wanted );

	void views_livery_row ( shell& made, int32_t part, stock::text& wanted );

	stock::text views_livery_line ( const shell& made, int32_t part, const stock::text& color );

}
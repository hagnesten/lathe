#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

namespace workshop {

	void views_presets ( shell& made );

	void views_presets_bar ( shell& made, stock::text& wanted );

	void views_presets_row ( shell& made, const preset_file& file, const preset_record& one, stock::text& wanted );

}
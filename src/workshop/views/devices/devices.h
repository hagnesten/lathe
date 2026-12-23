#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

namespace workshop {

	void views_devices ( shell& made );

	void views_devices_pad ( shell& made, int32_t pad );

	void views_devices_recent ( shell& made );

	void views_devices_line ( shell& made, const char* name, const char* words );

}
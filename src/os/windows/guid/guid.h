#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

namespace os {

	struct win32_guid {

		uint32_t first;
		uint16_t second;
		uint16_t third;
		uint8_t rest [ 8 ];

	};

}

#endif
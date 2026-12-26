#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define COMPUTERS_GIGABYTE 1073741824.0
#define COMPUTERS_HIGH_MEMORY 5.5
#define COMPUTERS_MEMORY_SLACK 0.5

#if defined ( _WIN32 )
#define COMPUTERS_SYSTEM lathe::QUALITY_FOR_WINDOWS
#elif defined ( __APPLE__ )
#define COMPUTERS_SYSTEM lathe::QUALITY_FOR_MAC
#else
#define COMPUTERS_SYSTEM lathe::QUALITY_FOR_LINUX
#endif

namespace play {

	struct computer {

		gpu::adapter_kind card = gpu::adapter_kind::OTHER;
		uint32_t system = COMPUTERS_SYSTEM;
		stock::text name;
		double memory = 0.0;

	};

	computer computers_now ( );

	uint32_t computers_level ( const computer& of );

	bool computers_named ( const char* name, const char* part );

	bool computers_fit ( const computer& of, const lathe::quality_for& rule, const char* name );

}
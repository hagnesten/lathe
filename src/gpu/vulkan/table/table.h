#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/backend/backend.h"

namespace gpu {

	extern const backend_calls vulkan_table;

	void* vulkan_device_open ( const device_options& options, adapter& chosen, limits& limit, features& feature, stock::text& reason );

	void vulkan_device_close ( void* native );

}
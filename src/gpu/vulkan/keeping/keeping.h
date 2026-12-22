#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/vulkan/opening/opening.h"

namespace gpu {

	bool vulkan_kept_fits ( const stock::list < uint8_t >& bytes, const vulkan_physical_device_properties& card );

	void vulkan_kept_open ( vulkan_state& state, const stock::list < uint8_t >* given );

	bool vulkan_kept_copy ( void* native, stock::list < uint8_t >& out );

	int32_t vulkan_kept_found ( void* native );

}
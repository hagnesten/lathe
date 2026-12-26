#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "gpu/vulkan_api/vulkan_api.h"
#include "gpu/vulkan/calls/calls.h"
#include "gpu/device/device.h"

namespace gpu {

	struct vulkan_feature_chain {

		vulkan_features_2 base;
		vulkan_features_11 eleven;
		vulkan_features_12 twelve;
		vulkan_features_13 thirteen;
		vulkan_ray_structure_features rays;
		vulkan_ray_query_features queries;

	};

	struct vulkan_instance_wishes {

		bool surface = false;
		bool win32_surface = false;
		bool names = false;
		bool color_spaces = false;

	};

	struct vulkan_candidate {

		vulkan_physical_device physical = nullptr;
		adapter facts;
		uint32_t family = 0;
		uint32_t timestamp_bits = 0;
		vulkan_physical_device_properties properties;
		vulkan_memory_properties memory;
		vulkan_feature_chain chain;
		bool swapchain = false;
		bool hdr_metadata = false;
		bool rays = false;

	};

	struct vulkan_state {

		vulkan_calls calls;
		vulkan_instance_wishes instance_has;
		uint32_t family = 0;
		uint32_t timestamp_bits = 0;
		bool host_query_reset = false;
		vulkan_queue queue = nullptr;
		vulkan_physical_device_properties properties;
		vulkan_memory_properties memory;
		vulkan_pipeline_cache kept = nullptr;
		stock::atomic < int32_t > found;
		stock::atomic < int32_t > lost;
		bool swapchain = false;
		bool hdr_metadata = false;
		bool rays = false;

	};

	void vulkan_chain_link ( vulkan_feature_chain& chain, bool rays );

	bool vulkan_instance_open ( const char* application, bool overlays_off, vulkan_calls& calls, vulkan_instance_wishes& got, stock::text& reason );

	bool vulkan_candidates ( vulkan_calls& calls, stock::list < vulkan_candidate >& into, stock::text& reason );

	void vulkan_candidate_read ( vulkan_calls& calls, vulkan_physical_device physical, int32_t index, vulkan_candidate& into );

	int32_t vulkan_kind_rank ( adapter_kind kind );

	int32_t vulkan_candidate_pick ( const stock::list < vulkan_candidate >& found, const device_options& options, stock::text& reason );

	void vulkan_features_wanted ( vulkan_feature_chain& chain, bool rays );

	void vulkan_limits_fill ( const vulkan_candidate& from, limits& into );

	void vulkan_features_fill ( const vulkan_candidate& from, const vulkan_instance_wishes& instance_has, features& into );

	bool vulkan_adapters ( bool overlays_off, stock::list < adapter >& into, stock::text& reason );

	vulkan_state* vulkan_open ( const device_options& options, adapter& chosen, limits& limit, features& feature, stock::text& reason );

	void vulkan_close ( vulkan_state* state );

	bool vulkan_extension_listed ( const stock::list < vulkan_extension_properties >& found, const char* name );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/handles/handles.h"

#define GPU_RAY_ITEMS_MOST 65536
#define GPU_RAY_ITEM_BYTES 64

namespace gpu {

	struct ray_mesh_desc {

		buffer points;
		int64_t points_offset = 0;
		int32_t point_bytes = 12;
		int32_t point_count = 0;
		buffer indices;
		int64_t indices_offset = 0;
		int32_t index_count = 0;
		bool wide = true;
		const char* name = "";

	};

	struct ray_item {

		float place [ 12 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0 };
		ray_mesh mesh;

	};

	struct ray_mesh_native {

		void* points = nullptr;
		int64_t points_offset = 0;
		int32_t point_bytes = 12;
		int32_t point_count = 0;
		void* indices = nullptr;
		int64_t indices_offset = 0;
		int32_t index_count = 0;
		bool wide = true;

	};

	struct ray_item_native {

		float place [ 12 ] = { };
		void* mesh = nullptr;

	};

	struct ray_mesh_record {

		ray_mesh_desc desc;
		void* native = nullptr;
		int64_t scratch_bytes = 0;
		bool built = false;

	};

	struct ray_scene_record {

		void* native = nullptr;
		buffer scratch;
		int32_t most = 0;

	};

	struct device_record;

	ray_mesh ray_mesh_make ( device on, const ray_mesh_desc& desc );

	void ray_mesh_destroy ( device on, ray_mesh which );

	bool ray_mesh_built ( device on, ray_mesh which );

	bool ray_mesh_build ( commands list, ray_mesh which );

	ray_scene ray_scene_make ( device on, int32_t most, const char* name );

	void ray_scene_destroy ( device on, ray_scene which );

	bool ray_scene_build ( commands list, ray_scene which, const ray_item* items, int32_t count );

	bool ray_mesh_native_of ( device_record& record, const ray_mesh_desc& desc, ray_mesh_native& out );

	buffer ray_scratch_make ( device on, int64_t bytes );

}
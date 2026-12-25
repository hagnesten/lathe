#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/backend/backend.h"
#include "gpu/device/device.h"
#include "jobs/pool/pool.h"
#include "shade/processor/module/module.h"

#define REFERENCE_MIPS_MOST 16

namespace gpu {

	struct reference_device {

		uint64_t submitted = 0;
		stock::list < void* > lists [ GPU_FRAMES_IN_FLIGHT ];
		stock::list < void* > spare;
		stock::list < uint64_t > stamps [ GPU_FRAMES_IN_FLIGHT ];
		memory_totals used;
		jobs::pool rows;
		bool plain = false;

	};

	struct reference_buffer {

		buffer_desc desc;
		stock::list < uint8_t > bytes;

	};

	struct reference_texture {

		texture_desc desc;
		int32_t planes = 1;
		stock::list < uint8_t > bytes;
		int64_t layer_bytes = 0;
		int64_t mip_at [ REFERENCE_MIPS_MOST ] = { };

	};

	struct reference_view {

		reference_texture* texture = nullptr;
		view_desc desc;

	};

	struct reference_sampler {

		sampler_desc desc;

	};

	struct reference_shader {

		shader_stage stage = shader_stage::VERTEX;
		shade::processor_module module;

	};

	struct reference_layout {

		bind_layout_desc desc;

	};

	struct reference_shelf {

		int32_t slot = 0;
		stock::list < reference_view* > views;

	};

	struct reference_set {

		reference_layout* layout = nullptr;
		stock::list < bind_native > items;
		stock::list < reference_shelf > tables;

	};

	struct reference_pipeline {

		pipeline_desc desc;
		reference_shader* shaders [ 3 ] = { };
		reference_layout* layouts [ 4 ] = { };
		bool compute = false;

	};

	int32_t reference_mip_size ( int32_t size, int32_t mip );

	int64_t reference_texel_at ( const reference_texture& texture, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip );

	void* reference_buffer_make ( void* native, const buffer_desc& desc, const char* name, uint8_t*& mapped );

	void reference_buffer_drop ( void* native, void* object );

	void reference_buffer_invalidate ( void* native, void* object, int64_t offset, int64_t size );

	void* reference_texture_make ( void* native, const texture_desc& desc, const char* name );

	void reference_texture_drop ( void* native, void* object );

	void* reference_view_make ( void* native, void* texture_object, const texture_desc& texture, const view_desc& desc );

	void reference_view_drop ( void* native, void* object );

	void* reference_sampler_make ( void* native, const sampler_desc& desc, const char* name );

	void reference_sampler_drop ( void* native, void* object );

	void* reference_shader_make ( void* native, const shader_desc& desc, const char* name );

	void reference_shader_drop ( void* native, void* object );

	void* reference_layout_make ( void* native, const bind_layout_desc& desc );

	void reference_layout_drop ( void* native, void* object );

	void* reference_set_make ( void* native, void* layout_object, const bind_native* items, int32_t count );

	void reference_table_put ( void* native, void* set_object, int32_t slot, int32_t at, void* view_object );

	void reference_set_drop ( void* native, void* object );

	void* reference_pipeline_make ( void* native, const pipeline_desc& desc, void* const* shaders, void* const* layouts, const char* name );

	void reference_pipeline_drop ( void* native, void* object );

}
#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/drawing/drawing.h"
#include "gpu/surfaces/surfaces.h"
#include "gpu/rays/rays.h"

namespace gpu {

	struct bind_native {

		int32_t slot = 0;
		bind_kind kind = bind_kind::UNIFORM_BUFFER;
		void* buffer_object = nullptr;
		int64_t offset = 0;
		int64_t size = 0;
		void* view_object = nullptr;
		void* texture_object = nullptr;
		void* sampler_object = nullptr;
		void* rays_object = nullptr;

	};

	struct target_native {

		void* view_object = nullptr;
		void* texture_object = nullptr;
		const texture_desc* texture = nullptr;
		const view_desc* view = nullptr;
		load_choice load = load_choice::CLEAR;
		store_choice store = store_choice::STORE;
		clear_value clear;
		void* resolve_view = nullptr;
		void* resolve_texture = nullptr;

	};

	struct pass_native {

		target_native colors [ 8 ];
		int32_t color_count = 0;
		target_native depth;
		bool has_depth = false;
		int32_t left = 0;
		int32_t top = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct device_options;

	struct adapter;

	struct limits;

	struct features;

	struct backend_calls {

		void* ( *open ) ( const device_options& options, adapter& chosen, limits& limit, features& feature, stock::text& reason ) = nullptr;
		void ( *close ) ( void* native ) = nullptr;
		void ( *wait_idle ) ( void* native ) = nullptr;
		bool ( *device_lost ) ( void* native ) = nullptr;
		bool ( *format_usable ) ( void* native, format which, uint32_t uses ) = nullptr;
		void ( *memory_used ) ( void* native, memory_totals& into ) = nullptr;
		void* ( *buffer_make ) ( void* native, const buffer_desc& desc, const char* name, uint8_t*& mapped ) = nullptr;
		void ( *buffer_drop ) ( void* native, void* object ) = nullptr;
		void ( *buffer_invalidate ) ( void* native, void* object, int64_t offset, int64_t size ) = nullptr;
		void* ( *texture_make ) ( void* native, const texture_desc& desc, const char* name ) = nullptr;
		void ( *texture_drop ) ( void* native, void* object ) = nullptr;
		void* ( *view_make ) ( void* native, void* texture_object, const texture_desc& texture, const view_desc& desc ) = nullptr;
		void ( *view_drop ) ( void* native, void* object ) = nullptr;
		void* ( *sampler_make ) ( void* native, const sampler_desc& desc, const char* name ) = nullptr;
		void ( *sampler_drop ) ( void* native, void* object ) = nullptr;
		uint64_t ( *completed ) ( void* native ) = nullptr;
		bool ( *wait_for ) ( void* native, uint64_t value, int64_t timeout ) = nullptr;
		void ( *slot_reset ) ( void* native, int32_t slot ) = nullptr;
		void* ( *commands_begin ) ( void* native, int32_t slot ) = nullptr;
		uint64_t ( *commands_submit ) ( void* native, void* list ) = nullptr;
		uint64_t ( *signal ) ( void* native ) = nullptr;
		void ( *copy_buffer ) ( void* native, void* list, void* from, int64_t from_offset, void* to, int64_t to_offset, int64_t size ) = nullptr;
		void ( *fill_buffer ) ( void* native, void* list, void* target, int64_t offset, int64_t size, uint32_t value ) = nullptr;
		void ( *copy_buffer_texture ) ( void* native, void* list, void* buffer_object, void* texture_object, const texture_desc& texture, const texture_copy& region, bool into_texture ) = nullptr;
		void ( *clear_texture ) ( void* native, void* list, void* texture_object, const texture_desc& texture, const clear_value& value ) = nullptr;
		void* ( *shader_make ) ( void* native, const shader_desc& desc, const char* name ) = nullptr;
		void ( *shader_drop ) ( void* native, void* object ) = nullptr;
		void* ( *layout_make ) ( void* native, const bind_layout_desc& desc ) = nullptr;
		void ( *layout_drop ) ( void* native, void* object ) = nullptr;
		void* ( *set_make ) ( void* native, void* layout_object, const bind_native* items, int32_t count ) = nullptr;
		void ( *set_drop ) ( void* native, void* object ) = nullptr;
		void ( *table_put ) ( void* native, void* set_object, int32_t slot, int32_t at, void* view_object ) = nullptr;
		void* ( *pipeline_make ) ( void* native, const pipeline_desc& desc, void* const* shaders, void* const* layouts, const char* name ) = nullptr;
		void ( *pipeline_drop ) ( void* native, void* object ) = nullptr;
		void ( *pass_begin ) ( void* native, void* list, const pass_native& pass ) = nullptr;
		void ( *pass_end ) ( void* native, void* list ) = nullptr;
		void ( *pipeline_set ) ( void* native, void* list, void* pipeline_object ) = nullptr;
		void ( *set_use ) ( void* native, void* list, void* pipeline_object, int32_t index, void* set_object ) = nullptr;
		void ( *draw_data ) ( void* native, void* list, void* pipeline_object, const void* data, int32_t size ) = nullptr;
		void ( *vertices_set ) ( void* native, void* list, int32_t stream, void* buffer_object, int64_t offset ) = nullptr;
		void ( *indices_set ) ( void* native, void* list, void* buffer_object, int64_t offset, bool wide ) = nullptr;
		void ( *viewport_set ) ( void* native, void* list, float x, float y, float width, float height, float near, float far ) = nullptr;
		void ( *scissor_set ) ( void* native, void* list, int32_t x, int32_t y, int32_t width, int32_t height ) = nullptr;
		void ( *draw ) ( void* native, void* list, int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance ) = nullptr;
		void ( *draw_indexed ) ( void* native, void* list, int32_t indices, int32_t instances, int32_t first_index, int32_t vertex_offset, int32_t first_instance ) = nullptr;
		void ( *draw_indirect ) ( void* native, void* list, void* buffer_object, int64_t offset, int32_t count, int32_t stride, bool indexed ) = nullptr;
		void ( *dispatch ) ( void* native, void* list, int32_t x, int32_t y, int32_t z ) = nullptr;
		void ( *dispatch_indirect ) ( void* native, void* list, void* buffer_object, int64_t offset ) = nullptr;
		void ( *label_begin ) ( void* native, void* list, const char* name ) = nullptr;
		void ( *label_end ) ( void* native, void* list ) = nullptr;
		void* ( *surface_make ) ( void* native, const surface_desc& desc, surface_images& images, stock::text& reason ) = nullptr;
		void ( *surface_drop ) ( void* native, void* object ) = nullptr;
		int32_t ( *surface_acquire ) ( void* native, void* object, surface_images& images, bool& remade ) = nullptr;
		void ( *surfaces_present ) ( void* native, void* const* objects, const int32_t* indices, int32_t count ) = nullptr;
		bool ( *timestamps_ready ) ( void* native, stock::text& why ) = nullptr;
		bool ( *timestamp_write ) ( void* native, void* list, int32_t slot, int32_t index ) = nullptr;
		bool ( *timestamps_read ) ( void* native, int32_t slot, int32_t count, uint64_t* into ) = nullptr;
		bool ( *surface_metadata ) ( void* native, void* object, const hdr_metadata& given ) = nullptr;
		bool ( *pipelines_copy ) ( void* native, stock::list < uint8_t >& out ) = nullptr;
		int32_t ( *pipelines_found ) ( void* native ) = nullptr;
		void* ( *ray_mesh_make ) ( void* native, const ray_mesh_native& from, const char* name, int64_t& scratch_bytes ) = nullptr;
		void* ( *ray_scene_make ) ( void* native, int32_t most, const char* name, int64_t& scratch_bytes ) = nullptr;
		void ( *rays_drop ) ( void* native, void* object ) = nullptr;
		void ( *ray_mesh_build ) ( void* native, void* list, void* object, const ray_mesh_native& from, void* scratch ) = nullptr;
		void ( *ray_item_write ) ( const ray_item_native& item, uint8_t* into ) = nullptr;
		void ( *ray_scene_build ) ( void* native, void* list, void* object, void* items, int64_t offset, int32_t count, void* scratch ) = nullptr;

	};

}
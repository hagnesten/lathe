#include "gpu/vulkan/table/table.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"
#include "gpu/vulkan/opening/opening.h"
#include "gpu/vulkan/memory/memory.h"
#include "gpu/vulkan/objects/objects.h"
#include "gpu/vulkan/submit/submit.h"
#include "gpu/vulkan/pipelines/pipelines.h"
#include "gpu/vulkan/drawing/drawing.h"
#include "gpu/vulkan/surfaces/surfaces.h"
#include "gpu/vulkan/timing/timing.h"
#include "gpu/vulkan/keeping/keeping.h"
#include "gpu/vulkan/rays/rays.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

constinit const gpu::backend_calls gpu::vulkan_table = {

	gpu::vulkan_device_open,
	gpu::vulkan_device_close,
	gpu::vulkan_wait_idle,
	gpu::vulkan_device_lost,
	gpu::vulkan_format_usable,
	gpu::vulkan_memory_used,
	gpu::vulkan_buffer_make,
	gpu::vulkan_buffer_drop,
	gpu::vulkan_buffer_invalidate,
	gpu::vulkan_texture_make,
	gpu::vulkan_texture_drop,
	gpu::vulkan_view_make,
	gpu::vulkan_view_drop,
	gpu::vulkan_sampler_make,
	gpu::vulkan_sampler_drop,
	gpu::vulkan_completed,
	gpu::vulkan_wait_for,
	gpu::vulkan_slot_reset,
	gpu::vulkan_commands_begin,
	gpu::vulkan_commands_submit,
	gpu::vulkan_signal,
	gpu::vulkan_copy_buffer,
	gpu::vulkan_fill_buffer,
	gpu::vulkan_copy_buffer_texture,
	gpu::vulkan_clear_texture,
	gpu::vulkan_shader_make,
	gpu::vulkan_shader_drop,
	gpu::vulkan_layout_make,
	gpu::vulkan_layout_drop,
	gpu::vulkan_set_make,
	gpu::vulkan_set_drop,
	gpu::vulkan_table_put,
	gpu::vulkan_pipeline_make,
	gpu::vulkan_pipeline_drop,
	gpu::vulkan_pass_begin,
	gpu::vulkan_pass_end,
	gpu::vulkan_pipeline_set,
	gpu::vulkan_set_use,
	gpu::vulkan_draw_data,
	gpu::vulkan_vertices_set,
	gpu::vulkan_indices_set,
	gpu::vulkan_viewport_set,
	gpu::vulkan_scissor_set,
	gpu::vulkan_draw,
	gpu::vulkan_draw_indexed,
	gpu::vulkan_draw_indirect,
	gpu::vulkan_dispatch,
	gpu::vulkan_dispatch_indirect,
	gpu::vulkan_label_begin,
	gpu::vulkan_label_end,
	gpu::vulkan_surface_make,
	gpu::vulkan_surface_drop,
	gpu::vulkan_surface_acquire,
	gpu::vulkan_surfaces_present,
	gpu::vulkan_timestamps_ready,
	gpu::vulkan_timestamp_write,
	gpu::vulkan_timestamps_read,
	gpu::vulkan_surface_metadata,
	gpu::vulkan_kept_copy,
	gpu::vulkan_kept_found,
	gpu::vulkan_ray_mesh_make,
	gpu::vulkan_ray_scene_make,
	gpu::vulkan_rays_drop,
	gpu::vulkan_ray_mesh_build,
	gpu::vulkan_ray_item_write,
	gpu::vulkan_ray_scene_build

};

void* gpu::vulkan_device_open ( const device_options& options, adapter& chosen, limits& limit, features& feature, stock::text& reason ) {

	vulkan_state* opened = vulkan_open ( options, chosen, limit, feature, reason );

	if ( !opened )
		return nullptr;

	vulkan_device_state* state = stock::construct < vulkan_device_state > ( stock::allocate ( sizeof ( vulkan_device_state ), stock::memory_tag::GPU ) );

	state->opened = opened;

	if ( !vulkan_submit_open ( *state ) ) {

		reason = stock::text ( "the device opened but its command pools or timeline semaphore could not be made" );
		vulkan_device_close ( state );

		return nullptr;

	}

	return state;

}

void gpu::vulkan_device_close ( void* native ) {

	vulkan_device_state* state = static_cast < vulkan_device_state* > ( native );

	if ( !state )
		return;

	state->opened->calls.device_wait ( state->opened->calls.device );
	vulkan_timestamps_close ( *state );
	vulkan_pools_close ( *state );
	vulkan_submit_close ( *state );
	vulkan_memory_close ( *state );
	vulkan_close ( state->opened );
	stock::destruct ( state );
	stock::release ( state );

}
#include "gpu/vulkan/table/table.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"
#include "gpu/vulkan/opening/opening.h"
#include "gpu/vulkan/memory/memory.h"
#include "gpu/vulkan/objects/objects.h"
#include "gpu/vulkan/submit/submit.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

constinit const gpu::backend_calls gpu::vulkan_table = {

	gpu::vulkan_device_open,
	gpu::vulkan_device_close,
	gpu::vulkan_wait_idle,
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
	gpu::vulkan_clear_texture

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
	vulkan_submit_close ( *state );
	vulkan_memory_close ( *state );
	vulkan_close ( state->opened );
	stock::destruct ( state );
	stock::release ( state );

}
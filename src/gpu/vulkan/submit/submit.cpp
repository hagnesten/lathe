#include "gpu/vulkan/submit/submit.h"
#include "gpu/vulkan/objects/objects.h"
#include "gpu/vulkan/timing/timing.h"

bool gpu::vulkan_submit_open ( vulkan_device_state& state ) {

	vulkan_calls& calls = state.opened->calls;
	vulkan_semaphore_type_create_info timeline;
	vulkan_semaphore_create_info info;

	timeline.semaphore_type = VULKAN_SEMAPHORE_TIMELINE;
	timeline.first_value = 0;
	info.next = &timeline;

	if ( calls.create_semaphore ( calls.device, &info, nullptr, &state.timeline ) != VULKAN_SUCCESS )
		return false;

	for ( vulkan_slot& slot : state.slots ) {

		vulkan_command_pool_create_info pool;

		pool.flags = VULKAN_COMMAND_POOL_TRANSIENT;
		pool.family = state.opened->family;

		if ( calls.create_command_pool ( calls.device, &pool, nullptr, &slot.pool ) != VULKAN_SUCCESS )
			return false;

	}

	return true;

}

void gpu::vulkan_submit_close ( vulkan_device_state& state ) {

	vulkan_calls& calls = state.opened->calls;

	for ( vulkan_slot& slot : state.slots ) {

		if ( slot.pool )
			calls.destroy_command_pool ( calls.device, slot.pool, nullptr );

		slot.pool = nullptr;
		slot.lists.clear ( );
		slot.used = 0;

	}

	if ( state.timeline )
		calls.destroy_semaphore ( calls.device, state.timeline, nullptr );

	state.timeline = nullptr;

}

void gpu::vulkan_texture_use ( vulkan_device_state& state, vulkan_command_buffer list, vulkan_texture_object& texture, uint32_t layout, uint64_t stages, uint64_t access ) {

	const uint64_t writes = VULKAN_ACCESS_SHADER_WRITE | VULKAN_ACCESS_COLOR_WRITE | VULKAN_ACCESS_DEPTH_WRITE | VULKAN_ACCESS_TRANSFER_WRITE | VULKAN_ACCESS_HOST_WRITE | VULKAN_ACCESS_MEMORY_WRITE | VULKAN_ACCESS_STORAGE_WRITE;

	if ( texture.layout == layout && ( texture.access & writes ) == 0 && ( access & writes ) == 0 ) {

		texture.stages |= stages;
		texture.access |= access;

		return;

	}

	vulkan_image_barrier barrier;
	vulkan_dependency_info info;

	barrier.stages_before = texture.stages == VULKAN_STAGE_NONE ? VULKAN_STAGE_NONE : texture.stages;
	barrier.access_before = texture.access & writes;
	barrier.stages_after = stages;
	barrier.access_after = access;
	barrier.layout_before = texture.layout;
	barrier.layout_after = layout;
	barrier.image = texture.image;
	barrier.range.aspects = texture.aspects;
	barrier.range.mips = static_cast < uint32_t > ( texture.mips );
	barrier.range.layers = static_cast < uint32_t > ( texture.layers );
	info.image_count = 1;
	info.images = &barrier;
	state.opened->calls.command_barrier ( list, &info );
	texture.layout = layout;
	texture.stages = stages;
	texture.access = access;

}

bool gpu::vulkan_level_alone ( const vulkan_texture_object& texture, const view_desc& view ) {

	return texture.sampled && texture.mips > 1 && view.mips == 1;

}

void gpu::vulkan_level_turn ( vulkan_device_state& state, vulkan_command_buffer list, const vulkan_texture_object& texture, const view_desc& view, bool drawing ) {

	const uint64_t readers = VULKAN_STAGE_ALL_GRAPHICS | VULKAN_STAGE_COMPUTE_SHADER;
	const uint64_t writes = VULKAN_ACCESS_COLOR_READ | VULKAN_ACCESS_COLOR_WRITE;
	vulkan_image_barrier barrier;
	vulkan_dependency_info info;

	barrier.stages_before = drawing ? readers : VULKAN_STAGE_COLOR_OUTPUT;
	barrier.access_before = drawing ? VULKAN_ACCESS_NONE : writes;
	barrier.stages_after = drawing ? VULKAN_STAGE_COLOR_OUTPUT : readers;
	barrier.access_after = drawing ? writes : VULKAN_ACCESS_SHADER_READ;
	barrier.layout_before = drawing ? VULKAN_LAYOUT_SHADER_READ : VULKAN_LAYOUT_COLOR_TARGET;
	barrier.layout_after = drawing ? VULKAN_LAYOUT_COLOR_TARGET : VULKAN_LAYOUT_SHADER_READ;
	barrier.image = texture.image;
	barrier.range.aspects = texture.aspects;
	barrier.range.first_mip = static_cast < uint32_t > ( view.first_mip );
	barrier.range.mips = 1;
	barrier.range.layers = static_cast < uint32_t > ( texture.layers );
	info.image_count = 1;
	info.images = &barrier;
	state.opened->calls.command_barrier ( list, &info );

}

void gpu::vulkan_texture_settle ( vulkan_device_state& state, vulkan_command_buffer list, vulkan_texture_object& texture ) {

	if ( texture.sampled )
		vulkan_texture_use ( state, list, texture, VULKAN_LAYOUT_SHADER_READ, VULKAN_STAGE_ALL_GRAPHICS | VULKAN_STAGE_COMPUTE_SHADER, VULKAN_ACCESS_SHADER_READ );

}

void gpu::vulkan_textures_settle ( vulkan_device_state& state, vulkan_command_buffer list ) {

	for ( vulkan_texture_object* each : state.unsettled )
		if ( each->layout == VULKAN_LAYOUT_UNDEFINED || each->layout == VULKAN_LAYOUT_GENERAL )
			vulkan_texture_settle ( state, list, *each );

	state.unsettled.clear ( );

}

void gpu::vulkan_set_turn ( vulkan_device_state& state, vulkan_command_buffer list, const vulkan_set_object& set ) {

	for ( vulkan_texture_object* each : state.unsettled )
		if ( each->layout == VULKAN_LAYOUT_UNDEFINED )
			vulkan_texture_settle ( state, list, *each );

	for ( const vulkan_set_picture& each : set.pictures ) {

		if ( !each.written ) {

			vulkan_texture_settle ( state, list, *each.texture );

			continue;

		}

		vulkan_texture_use ( state, list, *each.texture, VULKAN_LAYOUT_GENERAL, VULKAN_STAGE_COMPUTE_SHADER, VULKAN_ACCESS_SHADER_READ | VULKAN_ACCESS_SHADER_WRITE );

		if ( each.texture->sampled && state.unsettled.find ( each.texture ) < 0 )
			state.unsettled.push ( each.texture );

	}

}

void gpu::vulkan_memory_fence ( vulkan_device_state& state, vulkan_command_buffer list, uint64_t stages_before, uint64_t access_before, uint64_t stages_after, uint64_t access_after ) {

	vulkan_memory_barrier barrier;
	vulkan_dependency_info info;

	barrier.stages_before = stages_before;
	barrier.access_before = access_before;
	barrier.stages_after = stages_after;
	barrier.access_after = access_after;
	info.memory_count = 1;
	info.memory = &barrier;
	state.opened->calls.command_barrier ( list, &info );

}

int32_t gpu::vulkan_heed ( vulkan_device_state& state, int32_t result ) {

	if ( result == VULKAN_ERROR_DEVICE_LOST )
		state.opened->lost.store ( 1 );

	return result;

}

bool gpu::vulkan_device_lost ( void* native ) {

	return static_cast < vulkan_device_state* > ( native )->opened->lost.load ( ) != 0;

}

uint64_t gpu::vulkan_completed ( void* native ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	uint64_t value = 0;

	vulkan_heed ( state, state.opened->calls.semaphore_value ( state.opened->calls.device, state.timeline, &value ) );

	return value;

}

bool gpu::vulkan_wait_for ( void* native, uint64_t value, int64_t timeout ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_semaphore_wait_info info;

	if ( value == 0 )
		return true;

	info.count = 1;
	info.semaphores = &state.timeline;
	info.values = &value;

	return vulkan_heed ( state, state.opened->calls.wait_semaphores ( state.opened->calls.device, &info, timeout < 0 ? ~0ull : static_cast < uint64_t > ( timeout ) ) ) == VULKAN_SUCCESS;

}

void gpu::vulkan_wait_idle ( void* native ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );

	vulkan_heed ( state, state.opened->calls.device_wait ( state.opened->calls.device ) );

}

void gpu::vulkan_slot_reset ( void* native, int32_t slot ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_slot& used = state.slots [ slot ];

	state.opened->calls.reset_command_pool ( state.opened->calls.device, used.pool, 0 );
	used.used = 0;
	state.current_slot = slot;
	vulkan_timestamps_reset ( state, slot );

}

void* gpu::vulkan_commands_begin ( void* native, int32_t slot ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_slot& from = state.slots [ slot ];

	if ( from.used == from.lists.count ( ) ) {

		vulkan_command_buffer_allocate_info info;
		vulkan_command_buffer made = nullptr;

		info.pool = from.pool;
		info.count = 1;

		if ( calls.allocate_command_buffers ( calls.device, &info, &made ) != VULKAN_SUCCESS )
			return nullptr;

		from.lists.push ( made );

	}

	vulkan_command_buffer list = from.lists [ from.used++ ];
	vulkan_command_buffer_begin_info begin;

	begin.flags = VULKAN_COMMAND_ONE_TIME;

	if ( calls.begin_command_buffer ( list, &begin ) != VULKAN_SUCCESS )
		return nullptr;

	return list;

}

uint64_t gpu::vulkan_commands_submit ( void* native, void* list ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );

	vulkan_textures_settle ( state, commands );
	vulkan_memory_fence ( state, commands, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_WRITE, VULKAN_STAGE_HOST, VULKAN_ACCESS_HOST_READ );
	calls.end_command_buffer ( commands );

	vulkan_command_buffer_submit_info command;
	vulkan_semaphore_submit_info signal;
	vulkan_submit_info submit;

	vulkan_semaphore_submit_info gate;

	command.commands = commands;
	signal.semaphore = state.timeline;
	signal.value = ++state.submitted;
	signal.stages = VULKAN_STAGE_ALL_COMMANDS;
	gate.semaphore = state.timeline;
	gate.value = state.gate;
	gate.stages = VULKAN_STAGE_ALL_COMMANDS;
	submit.wait_count = state.gate > 0 ? 1u : 0u;
	submit.waits = &gate;
	submit.command_count = 1;
	submit.commands = &command;
	submit.signal_count = 1;
	submit.signals = &signal;
	vulkan_heed ( state, calls.queue_submit ( state.opened->queue, 1, &submit, nullptr ) );

	return state.submitted;

}

uint64_t gpu::vulkan_signal ( void* native ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_semaphore_submit_info signal;
	vulkan_submit_info submit;

	signal.semaphore = state.timeline;
	signal.value = ++state.submitted;
	signal.stages = VULKAN_STAGE_ALL_COMMANDS;
	submit.signal_count = 1;
	submit.signals = &signal;
	vulkan_heed ( state, state.opened->calls.queue_submit ( state.opened->queue, 1, &submit, nullptr ) );

	return state.submitted;

}

void gpu::vulkan_copy_buffer ( void* native, void* list, void* from, int64_t from_offset, void* to, int64_t to_offset, int64_t size ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );
	vulkan_buffer_copy region;

	region.source_offset = static_cast < uint64_t > ( from_offset );
	region.target_offset = static_cast < uint64_t > ( to_offset );
	region.size = static_cast < uint64_t > ( size );
	vulkan_memory_fence ( state, commands, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_WRITE, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_READ | VULKAN_ACCESS_TRANSFER_WRITE );
	state.opened->calls.command_copy_buffer ( commands, static_cast < vulkan_buffer_object* > ( from )->handle, static_cast < vulkan_buffer_object* > ( to )->handle, 1, &region );
	vulkan_memory_fence ( state, commands, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_WRITE, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_READ | VULKAN_ACCESS_MEMORY_WRITE );

}

void gpu::vulkan_fill_buffer ( void* native, void* list, void* target, int64_t offset, int64_t size, uint32_t value ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );

	vulkan_memory_fence ( state, commands, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_WRITE, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_WRITE );
	state.opened->calls.command_fill_buffer ( commands, static_cast < vulkan_buffer_object* > ( target )->handle, static_cast < uint64_t > ( offset ), static_cast < uint64_t > ( size ), value );
	vulkan_memory_fence ( state, commands, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_WRITE, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_READ | VULKAN_ACCESS_MEMORY_WRITE );

}

void gpu::vulkan_copy_buffer_texture ( void* native, void* list, void* buffer_object, void* texture_object, const texture_desc& texture, const texture_copy& region, bool into_texture ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );
	vulkan_buffer_object& buffer = *static_cast < vulkan_buffer_object* > ( buffer_object );
	vulkan_texture_object& image = *static_cast < vulkan_texture_object* > ( texture_object );
	vulkan_buffer_image_copy copy;

	copy.buffer_offset = static_cast < uint64_t > ( region.buffer_offset );
	copy.row_length = static_cast < uint32_t > ( region.row_pixels );
	copy.image_height = static_cast < uint32_t > ( region.rows );
	copy.image.aspects = format_is_depth ( texture.pixels ) ? vulkan_part_aspect ( region.part ) : VULKAN_ASPECT_COLOR;
	copy.image.mip = static_cast < uint32_t > ( region.mip );
	copy.image.first_layer = static_cast < uint32_t > ( region.first_layer );
	copy.image.layers = static_cast < uint32_t > ( region.layers );
	copy.image_offset.x = region.x;
	copy.image_offset.y = region.y;
	copy.image_offset.z = region.z;
	copy.image_extent.width = static_cast < uint32_t > ( region.width );
	copy.image_extent.height = static_cast < uint32_t > ( region.height );
	copy.image_extent.depth = static_cast < uint32_t > ( region.depth );
	vulkan_memory_fence ( state, commands, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_WRITE, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_READ | VULKAN_ACCESS_TRANSFER_WRITE );

	if ( into_texture ) {

		vulkan_texture_use ( state, commands, image, VULKAN_LAYOUT_TRANSFER_TARGET, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_WRITE );
		state.opened->calls.command_copy_buffer_to_image ( commands, buffer.handle, image.image, VULKAN_LAYOUT_TRANSFER_TARGET, 1, &copy );
		vulkan_texture_settle ( state, commands, image );

	} else {

		vulkan_texture_use ( state, commands, image, VULKAN_LAYOUT_TRANSFER_SOURCE, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_READ );
		state.opened->calls.command_copy_image_to_buffer ( commands, image.image, VULKAN_LAYOUT_TRANSFER_SOURCE, buffer.handle, 1, &copy );

	}

	vulkan_memory_fence ( state, commands, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_WRITE, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_READ | VULKAN_ACCESS_MEMORY_WRITE );

}

void gpu::vulkan_clear_texture ( void* native, void* list, void* texture_object, const texture_desc& texture, const clear_value& value ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_command_buffer commands = static_cast < vulkan_command_buffer > ( list );
	vulkan_texture_object& image = *static_cast < vulkan_texture_object* > ( texture_object );
	vulkan_subresource_range range;

	range.aspects = image.aspects;
	range.mips = static_cast < uint32_t > ( image.mips );
	range.layers = static_cast < uint32_t > ( image.layers );
	vulkan_texture_use ( state, commands, image, VULKAN_LAYOUT_TRANSFER_TARGET, VULKAN_STAGE_TRANSFER, VULKAN_ACCESS_TRANSFER_WRITE );

	if ( format_is_depth ( texture.pixels ) ) {

		vulkan_clear_depth_stencil depth;

		depth.depth = value.depth;
		depth.stencil = value.stencil;
		state.opened->calls.command_clear_depth ( commands, image.image, VULKAN_LAYOUT_TRANSFER_TARGET, &depth, 1, &range );
		vulkan_texture_settle ( state, commands, image );

		return;

	}

	vulkan_clear_color color;
	format_number number = format_about ( texture.pixels ).number;

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( number == format_number::UINT )
			color.natural [ i ] = value.natural [ i ];
		else if ( number == format_number::SINT )
			color.whole [ i ] = value.whole [ i ];
		else
			color.real [ i ] = value.real [ i ];

	}

	state.opened->calls.command_clear_color ( commands, image.image, VULKAN_LAYOUT_TRANSFER_TARGET, &color, 1, &range );
	vulkan_texture_settle ( state, commands, image );

}
#include "graphics/instances/instances.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "stock/essentials/basics/basics.h"

int64_t graphics::instances_room ( int64_t bytes ) {

	return stock::max < int64_t > ( bytes + bytes / 4, INSTANCES_FIRST_BYTES );

}

void graphics::instances_turn ( gpu::device on, instance_memory& memory, uint64_t frame ) {

	static_assert ( GPU_FRAMES_IN_FLIGHT == 2 );
	instances_release ( on, memory );
	stock::swap ( memory.buffer, memory.resting );
	stock::swap ( memory.capacity, memory.resting_capacity );
	memory.most = stock::max ( memory.most, memory.taken );
	memory.needed = stock::max ( memory.needed, memory.most );

	if ( ++memory.frames == INSTANCES_SETTLE_FRAMES ) {

		memory.needed = memory.most;
		memory.most = 0;
		memory.frames = 0;

	}

	if ( memory.capacity > instances_room ( memory.needed ) * 2 ) {

		gpu::buffer_destroy ( on, memory.buffer );
		memory.buffer = gpu::buffer ( );
		memory.capacity = 0;

	}

	memory.frame = frame;
	memory.used = 0;
	memory.taken = 0;

}

uint8_t* graphics::instances_take ( gpu::device on, instance_memory& memory, int64_t bytes, int64_t& offset ) {

	uint64_t frame = gpu::frame_number ( on );

	if ( frame != memory.frame )
		instances_turn ( on, memory, frame );

	int64_t step = stock::max < int64_t > ( memory.alignment, 1 );

	memory.used = ( memory.used + step - 1 ) / step * step;
	memory.taken += bytes + step - 1;

	if ( memory.used + bytes > memory.capacity ) {

		gpu::buffer_desc desc;

		desc.size = instances_room ( stock::max ( memory.needed, memory.taken ) );
		desc.uses = memory.uses;
		desc.memory = gpu::memory_kind::UPLOAD;
		desc.name = memory.name;

		if ( memory.buffer.value && memory.retired_count < INSTANCES_RETIRED )
			memory.retired [ memory.retired_count++ ] = memory.buffer;
		else
			gpu::buffer_destroy ( on, memory.buffer );

		memory.buffer = gpu::buffer_make ( on, desc );
		memory.capacity = memory.buffer.value ? desc.size : 0;
		memory.used = 0;

	}

	uint8_t* mapped = memory.buffer.value ? gpu::buffer_mapped ( on, memory.buffer ) : nullptr;

	if ( !mapped )
		return nullptr;

	offset = memory.used;
	memory.used += bytes;

	return mapped + offset;

}

void graphics::instances_release ( gpu::device on, instance_memory& memory ) {

	for ( int32_t i = 0; i < memory.retired_count; i++ )
		gpu::buffer_destroy ( on, memory.retired [ i ] );

	memory.retired_count = 0;

}

void graphics::instances_drop ( gpu::device on, instance_memory& memory ) {

	instances_release ( on, memory );
	gpu::buffer_destroy ( on, memory.buffer );
	gpu::buffer_destroy ( on, memory.resting );
	memory = instance_memory ( );

}
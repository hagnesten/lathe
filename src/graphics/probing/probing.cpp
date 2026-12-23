#include "graphics/probing/probing.h"
#include "gpu/device/device.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"

void graphics::probing_ask ( light_probe& probe, float x, float y ) {

	probe.state = probe_state::ASKED;
	probe.x = x;
	probe.y = y;

}

bool graphics::probing_copy ( gpu::device on, gpu::commands list, gpu::texture light, int32_t width, int32_t height, float across, float down, light_probe& probe ) {

	if ( !probe.back.value ) {

		gpu::buffer_desc desc;

		desc.size = PROBING_SIDE * PROBING_SIDE * 8;
		desc.uses = GPU_BUFFER_COPY_TARGET;
		desc.memory = gpu::memory_kind::READBACK;
		desc.name = "light probe";
		probe.back = gpu::buffer_make ( on, desc );

	}

	gpu::texture_copy region;

	region.width = stock::min ( width, PROBING_SIDE );
	region.height = stock::min ( height, PROBING_SIDE );
	region.x = stock::clamp ( static_cast < int32_t > ( across * static_cast < float > ( width ) ) - PROBING_SIDE / 2, 0, width - region.width );
	region.y = stock::clamp ( static_cast < int32_t > ( down * static_cast < float > ( height ) ) - PROBING_SIDE / 2, 0, height - region.height );
	probe.width = region.width;
	probe.height = region.height;
	probe.frame = gpu::frame_number ( on );
	probe.state = probe_state::COPIED;

	return probe.back.value && gpu::copy_to_buffer ( list, light, probe.back, region );

}

graphics::probe_state graphics::probing_take ( gpu::device on, light_probe& probe, float* light ) {

	uint16_t halves [ PROBING_SIDE * PROBING_SIDE * 4 ];
	probe_state state = probe.state;

	if ( state == probe_state::MISSED )
		probe.state = probe_state::NONE;

	if ( state != probe_state::COPIED || gpu::frame_number ( on ) <= probe.frame + GPU_FRAMES_IN_FLIGHT )
		return state;

	int32_t count = probe.width * probe.height;

	probe.state = probe_state::NONE;

	if ( !gpu::read ( on, probe.back, 0, 0, halves, count * 8 ) )
		return probe_state::MISSED;

	for ( int32_t c = 0; c < 3; c++ ) {

		light [ c ] = 0.0f;

		for ( int32_t i = 0; i < count; i++ )
			light [ c ] += stock::half_to_float ( halves [ i * 4 + c ] );

		light [ c ] /= static_cast < float > ( count );

	}

	return probe_state::FOUND;

}
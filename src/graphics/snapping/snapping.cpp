#include "graphics/snapping/snapping.h"
#include "graphics/showing/showing.h"
#include "gpu/frames/frames.h"

bool graphics::snapping_fits ( gpu::format pixels ) {

	return pixels == gpu::format::RGBA8_UNORM || pixels == gpu::format::RGBA8_SRGB || pixels == gpu::format::BGRA8_UNORM || pixels == gpu::format::BGRA8_SRGB;

}

bool graphics::snapping_draw ( snap_run& run, canvas& paint, gpu::commands list ) {

	if ( run.pending || !snapping_fits ( paint.format ) || paint.width <= 0 || paint.height <= 0 )
		return false;

	if ( run.width != paint.width || run.height != paint.height || run.pixels != paint.format || !run.target.value || !run.back.value ) {

		gpu::texture_desc target;
		gpu::buffer_desc back;

		snapping_drop ( run, paint.on );
		target.width = paint.width;
		target.height = paint.height;
		target.pixels = paint.format;
		target.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;
		target.name = "photo";
		back.size = static_cast < int64_t > ( paint.width ) * paint.height * 4;
		back.uses = GPU_BUFFER_COPY_TARGET;
		back.memory = gpu::memory_kind::READBACK;
		back.name = "photo";
		run.target = gpu::texture_make ( paint.on, target );
		run.back = gpu::buffer_make ( paint.on, back );
		run.width = paint.width;
		run.height = paint.height;
		run.pixels = paint.format;

		if ( !run.target.value || !run.back.value )
			return false;

	}

	gpu::texture_copy region;

	region.width = run.width;
	region.height = run.height;
	run.pending = showing_draw ( paint, list, run.target, nullptr, "photo" ) && gpu::copy_to_buffer ( list, run.target, run.back, region );

	return run.pending;

}

bool graphics::snapping_take ( snap_run& run, gpu::device on, stock::list < uint8_t >& pixels, bool wait ) {

	int64_t size = static_cast < int64_t > ( run.width ) * run.height * 4;

	if ( !run.pending )
		return false;

	pixels.resize ( static_cast < int32_t > ( size ) );

	if ( !gpu::read ( on, run.back, run.ticket, 0, pixels.data ( ), size, wait ) )
		return false;

	bool turned = run.pixels == gpu::format::BGRA8_UNORM || run.pixels == gpu::format::BGRA8_SRGB;

	for ( int32_t i = 0; i < pixels.count ( ); i += 4 ) {

		uint8_t first = pixels [ i ];

		if ( turned ) {

			pixels [ i ] = pixels [ i + 2 ];
			pixels [ i + 2 ] = first;

		}

		pixels [ i + 3 ] = 255;

	}

	run.pending = false;

	return true;

}

void graphics::snapping_drop ( snap_run& run, gpu::device on ) {

	if ( run.target.value )
		gpu::texture_destroy ( on, run.target );

	if ( run.back.value )
		gpu::buffer_destroy ( on, run.back );

	run = snap_run ( );

}
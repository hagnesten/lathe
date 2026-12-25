#include "graphics/offscreen/offscreen.h"
#include "graphics/showing/showing.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool graphics::offscreen_draw ( gpu::device on, int32_t width, int32_t height, const float* clear, offscreen_fill fill, void* given, stock::list < uint8_t >& pixels, stock::text& why, int32_t frames, int32_t last, offscreen_next next ) {

	canvas paint;

	if ( width <= 0 || height <= 0 || !fill ) {

		why = stock::text ( "nothing to draw" );

		return false;

	}

	if ( !canvas_start ( paint, on, gpu::format::RGBA8_UNORM ) ) {

		why = paint.problem;

		return false;

	}

	gpu::texture_desc target_desc;
	gpu::buffer_desc back_desc;

	target_desc.width = width;
	target_desc.height = height;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;
	target_desc.name = "offscreen";
	back_desc.size = static_cast < int64_t > ( width ) * height * 4;
	back_desc.uses = GPU_BUFFER_COPY_TARGET;
	back_desc.memory = gpu::memory_kind::READBACK;

	gpu::texture target = gpu::texture_make ( on, target_desc );
	gpu::buffer back = gpu::buffer_make ( on, back_desc );
	bool fine = target.value && back.value;
	int32_t most = stock::max ( frames, 1 );
	int32_t again = INKING_AGAIN;
	int32_t size = width * height * 4;
	int32_t taken = 0;

	paint.pictures.at_once = true;

	for ( int32_t f = 0; fine && f < most; f++ ) {

		canvas_begin ( paint, width, height );
		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::texture_copy region;

		fine = fill ( paint, list, given ) && canvas_upload ( paint, list ) && showing_draw ( paint, list, target, clear, "offscreen" );
		region.width = width;
		region.height = height;
		fine = fine && gpu::copy_to_buffer ( list, target, back, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );

		if ( frames == OFFSCREEN_SETTLED && ( !next || taken == 0 ) )
			most = offscreen_frames ( paint );

		if ( f >= most - 1 && again > 0 && inking_wanting ( paint.pictures ) ) {

			most = f + 2;
			again--;

		}

		if ( f < most - last )
			continue;

		int32_t held = stock::min ( taken, last - 1 ) * size;

		if ( taken >= last )
			stock::bytes_move ( pixels.data ( ), pixels.data ( ) + size, held );

		pixels.resize ( held + size );
		fine = fine && gpu::read ( on, back, ticket, 0, pixels.data ( ) + held, back_desc.size, true );
		taken++;

		if ( fine && next && next ( pixels, given ) )
			most = f + 2;

	}

	if ( !fine && why.empty ( ) )
		why = !paint.problem.empty ( ) ? paint.problem : !paint.meshes.problem.empty ( ) ? paint.meshes.problem : stock::text ( "the frame could not be drawn" );

	canvas_stop ( paint );
	gpu::texture_destroy ( on, target );
	gpu::buffer_destroy ( on, back );

	return fine;

}

int32_t graphics::offscreen_frames ( const canvas& paint ) {

	int32_t most = 1;

	for ( const steady_eye& eye : paint.steadied )
		most = stock::max ( most, eye.places * OFFSCREEN_ROUNDS );

	for ( const scene_target& one : paint.targets )
		most = stock::max ( most, one.met.width > 0 || one.spilling.width > 0 || one.sunning.width > 0 || one.lamping.width > 0 ? OFFSCREEN_TRACED : 1 );

	return most;

}
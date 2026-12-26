#include "play/picture/picture.h"
#include "graphics/offscreen/offscreen.h"
#include "fonts/builtin/pixel/pixel.h"
#include "gpu/device/device.h"
#include "image/png/png.h"
#include "stock/memory/bytes/bytes.h"

bool play::play_picture ( play_state& state, int32_t width, int32_t height, stock::list < uint8_t >& pixels, stock::text& why, graphics::still_order* still, bool plain, bool bare ) {

	if ( !state.playing || !state.in ) {

		why = stock::text ( "nothing is playing" );

		return false;

	}

	if ( width < PICTURE_LEAST || height < PICTURE_LEAST || width > PICTURE_MOST || height > PICTURE_MOST ) {

		why = stock::text ( "a picture is 16 to 8192 pixels on each side" );

		return false;

	}

	stock::list < uint8_t > font_bytes;
	fonts::face font;
	picture_job job;
	gpu::device_options options;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	options.overlays_off = true;
	options.backend = gpu::backend_kind::REFERENCE;

	if ( !fonts::pixel_font_open ( font_bytes, font ) ) {

		why = stock::text ( "the pixel font could not be built" );

		return false;

	}

	job.play = &state;
	job.screen.font = &font;
	job.screen.stage = bare ? nullptr : &state.stage;
	job.width = static_cast < float > ( width );
	job.height = static_cast < float > ( height );
	job.still = still;

	if ( gpu::device_only ( ) && gpu::device_only ( )->in_frame ) {

		why = stock::text ( "a picture cannot be drawn in the middle of a frame" );

		return false;

	}

	bool aside = plain && gpu::device_only ( ) && gpu::device_only ( )->backend != gpu::backend_kind::REFERENCE;
	gpu::device_registry kept;

	if ( aside )
		kept = gpu::device_aside ( );

	gpu::device on = gpu::device_now ( );
	bool borrowed = gpu::device_valid ( on );

	if ( !borrowed )
		on = gpu::device_open ( options, why );

	bool drawn = gpu::device_valid ( on ) && graphics::offscreen_draw ( on, width, height, clear, picture_fill, &job, pixels, why, OFFSCREEN_SETTLED );

	if ( still && gpu::device_valid ( on ) )
		graphics::developing_end ( *still, on );

	if ( !borrowed )
		gpu::device_close ( on );

	if ( aside )
		gpu::device_back ( kept );

	return drawn;

}

bool play::picture_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	picture_job& job = *static_cast < picture_job* > ( given );
	play_state& state = *job.play;

	if ( paint.content_root.empty ( ) )
		paint.content_root = state.hearing.root;

	paint.pictures.patient = true;
	paint.still = job.still;

	if ( prelude_running ( state.prelude ) )
		prelude_draw ( state.prelude, paint, 0.0f, 0.0f, job.width, job.height );
	else
		play_draw ( *state.in, state.plan, state.host, job.screen, paint, 0.0f, 0.0f, job.width, job.height, play_shown_time ( state ), &state.smooth );

	return true;

}

bool play::picture_png ( const stock::list < uint8_t >& pixels, int32_t width, int32_t height, stock::list < uint8_t >& out ) {

	image::picture shot;

	if ( pixels.count ( ) < static_cast < int64_t > ( width ) * height * 4 || !shot.create ( width, height, image::layout::RGBA8 ) )
		return false;

	stock::bytes_copy ( shot.pixels, pixels.data ( ), shot.bytes ( ) );

	return image::png_write ( shot, out );

}
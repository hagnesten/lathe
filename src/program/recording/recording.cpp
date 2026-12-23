#include "program/recording/recording.h"
#include "program/editing/editing.h"
#include "graphics/offscreen/offscreen.h"
#include "image/apng/apng.h"
#include "gui/style/style.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

int32_t program::recording_run ( workshop::shell& made, const recording_plan& plan ) {

	gpu::device_options options;
	stock::text why;
	stock::writer out;
	gui::pointer_state away;
	stock::list < uint8_t > pixels;
	stock::list < uint8_t > file;
	image::apng_writer writer;
	float wide = static_cast < float > ( plan.width ) / made.zoom;
	float high = static_cast < float > ( plan.height ) / made.zoom;
	int32_t every = stock::clamp ( plan.every, 1, RECORDING_EVERY_MOST );
	int32_t frames = stock::max ( 1, stock::clamp ( plan.ticks, 1, RECORDING_TICKS_MOST ) / every );
	const float* clear = gui::style_color ( made.look, gui::tone::BACKGROUND );
	int64_t began = os::clock_now ( );

	options.overlays_off = true;
	options.backend = plan.reference ? gpu::backend_kind::REFERENCE : gpu::backend_kind::VULKAN;

	if ( !made.play.playing )
		workshop::shell_play ( made, true );

	made.play.paused = false;

	gpu::device on = gpu::device_open ( options, why );
	bool fine = gpu::device_valid ( on ) && image::apng_begin ( writer, plan.width, plan.height, static_cast < uint16_t > ( every ), RECORDING_RATE );

	writer.tolerance = stock::clamp ( plan.tolerance, 0, RECORDING_TOLERANCE_MOST );

	for ( int32_t f = 0; fine && f < frames; f++ ) {

		editing_picture picture;

		if ( f > 0 )
			workshop::shell_play_ticks ( made, every );

		workshop::shell_frame ( made, wide, high, away );
		workshop::shell_frame ( made, wide, high, away );
		picture.made = &made;
		fine = graphics::offscreen_draw ( on, plan.width, plan.height, clear, editing_fill, &picture, pixels, why, OFFSCREEN_SETTLED ) && image::apng_add ( writer, pixels.data ( ) );

		if ( !fine && why.empty ( ) )
			why = stock::text ( "a frame could not be added" );

	}

	if ( gpu::device_valid ( on ) )
		gpu::device_close ( on );
	else if ( why.empty ( ) )
		why = stock::text ( "no device" );

	if ( fine && !( image::apng_finish ( writer, 0, file ) && os::file_save ( stock::text ( plan.path ), file ) == os::file_error::NONE ) ) {

		fine = false;
		why = stock::text ( "cannot write the file" );

	}

	if ( !fine ) {

		out.add ( "the recording failed: " ).add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	out.add ( "recorded " ).add ( plan.path ).add ( ", " ).number ( plan.width ).letter ( 'x' ).number ( plan.height ).add ( ", " ).number ( frames ).add ( " frames over " ).number ( frames * every ).add ( " ticks, " ).number ( writer.frames ).add ( " kept, " ).number ( file.count ( ) / 1024 ).add ( " KB in " ).fixed ( static_cast < double > ( os::clock_now ( ) - began ) / 1.0e9, 1 ).add ( " s\n" );
	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}
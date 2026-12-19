#include "tests/window_scale_tests/window_scale_tests.h"
#include "tests/window_tests/window_tests.h"
#include "os/window/window_null/window_null.h"
#include "os/window/monitors/monitors.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

tests::window_scale_seen tests::window_scale_events ( const os::window* on ) {

	stock::list < os::event > got;
	stock::list < stock::text > texts;
	window_scale_seen seen;

	window_null_events ( got, texts );

	for ( const os::event& one : got ) {

		if ( one.from != on )
			continue;

		if ( one.kind == os::event_kind::DPI_CHANGED ) {

			seen.changes++;
			seen.dpi = one.code;
			seen.scale = one.scale;

		} else if ( one.kind == os::event_kind::RESIZED ) {

			seen.width = one.width;
			seen.height = one.height;

		} else if ( one.kind == os::event_kind::MOUSE_MOVED ) {

			seen.mouse_x = one.x;
			seen.mouse_y = one.y;

		}

	}

	return seen;

}

void tests::wayland_window_draws_sharp_at_fractional_scales ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe scale", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < uint32_t > picture;
		os::window_null_look look;
		window_scale_seen seen;

		os::window_null_settle ( );
		report.expect ( opened->dpi == 96 && opened->width == 320 && opened->height == 200, "at 100 percent the window is drawn one to one" );
		os::window_null_scale ( 180, 2 );
		seen = window_scale_events ( opened );
		report.same ( seen.changes, 1, "the compositor asking for 150 percent is one scale change" );
		report.same ( seen.dpi, 144u, "of 144 dots per inch" );
		report.close ( seen.scale, 1.5, 0.0001, "and a scale of 1.5" );
		report.expect ( seen.width == 480 && seen.height == 300 && opened->width == 480 && opened->height == 300, "the window keeps its size on the desktop and grows in its own pixels, 480 by 300" );
		report.close ( os::monitor_primary ( ).scale, 1.5, 0.0001, "the monitor reports the scale too" );
		picture.fill ( 480 * 300, 0x00336699u );
		report.expect ( os::window_present ( opened, picture.data ( ), 480, 300 ), "a frame of the new size is taken" );
		os::window_null_settle ( );
		report.expect ( os::window_null_view ( opened, look ) && look.width == 480 && look.height == 300 && look.buffer_scale == 1, "it reaches the compositor whole, one buffer pixel for each pixel drawn" );
		report.expect ( look.viewed && look.fractional && look.destination_width == 320 && look.destination_height == 200, "and is shown on 320 by 200 of the desktop through the viewport" );
		os::window_null_point ( opened, 10, 20 );
		seen = window_scale_events ( opened );
		report.expect ( seen.mouse_x == 15 && seen.mouse_y == 30, "the pointer moves in the window's own pixels" );
		os::window_null_offer ( opened, 640, 360, false );
		seen = window_scale_events ( opened );
		report.expect ( seen.width == 960 && seen.height == 540, "a size the compositor offers is scaled the same way" );
		os::window_resize ( opened, 900, 600 );
		seen = window_scale_events ( opened );
		picture.fill ( 900 * 600, 0x00336699u );
		os::window_present ( opened, picture.data ( ), 900, 600 );
		os::window_null_settle ( );
		report.expect ( os::window_null_view ( opened, look ) && look.width == 900 && look.destination_width == 600 && look.destination_height == 400, "a size Lathe asks for is shown at its size on the desktop" );
		os::window_null_offer ( opened, 640, 360, false );
		os::window_null_scale ( 150, 2 );
		seen = window_scale_events ( opened );
		report.expect ( seen.dpi == 120u && seen.width == 800 && seen.height == 450, "125 percent is 120 dots per inch and 800 by 450 pixels" );
		os::window_null_scale ( 240, 2 );
		seen = window_scale_events ( opened );
		report.expect ( seen.dpi == 192u && seen.width == 1280 && seen.height == 720, "200 percent is 192 dots per inch and 1280 by 720 pixels" );
		os::window_null_scale ( 120, 1 );
		seen = window_scale_events ( opened );
		report.expect ( seen.dpi == 96u && seen.width == 640 && seen.height == 360 && opened->scale == 1.0f, "and back at 100 percent it is one to one again" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::wayland_window_uses_whole_buffer_scales_without_fractions ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	report.expect ( os::window_null_hide ( WINDOW_NULL_NO_VIEWPORTER | WINDOW_NULL_NO_FRACTIONS ), "the null compositor leaves out viewports and fractional scales" );

	os::window* opened = window_null_open ( "Lathe whole scale", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < uint32_t > picture;
		os::window_null_look look;
		window_scale_seen seen;

		os::window_null_settle ( );
		os::window_null_scale ( 120, 2 );
		seen = window_scale_events ( opened );
		report.expect ( seen.changes == 1 && seen.dpi == 192u && opened->width == 640 && opened->height == 400, "an output at scale 2 doubles the window's pixels" );
		picture.fill ( 640 * 400, 0x00663399u );
		report.expect ( os::window_present ( opened, picture.data ( ), 640, 400 ), "a frame of the new size is taken" );
		os::window_null_settle ( );
		report.expect ( os::window_null_view ( opened, look ) && look.width == 640 && look.height == 400 && look.buffer_scale == 2 && !look.viewed, "and goes to the compositor with a buffer scale of 2" );
		os::window_null_point ( opened, 10, 20 );
		seen = window_scale_events ( opened );
		report.expect ( seen.mouse_x == 20 && seen.mouse_y == 40, "the pointer moves in the window's own pixels" );
		os::window_null_scale ( 120, 1 );
		seen = window_scale_events ( opened );
		picture.fill ( 320 * 200, 0x00663399u );
		os::window_present ( opened, picture.data ( ), 320, 200 );
		os::window_null_settle ( );
		report.expect ( seen.dpi == 96u && os::window_null_view ( opened, look ) && look.width == 320 && look.buffer_scale == 1, "back at scale 1 the buffer scale is 1 again" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::window_scale_tests ( suite& into ) {

	into.add ( "wayland_window_draws_sharp_at_fractional_scales", wayland_window_draws_sharp_at_fractional_scales );
	into.add ( "wayland_window_uses_whole_buffer_scales_without_fractions", wayland_window_uses_whole_buffer_scales_without_fractions );

}
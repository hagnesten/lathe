#include "tests/window_tests/window_tests.h"
#include "os/window/window_feed/window_feed.h"
#include "os/window/monitors/monitors.h"
#include "os/process/machine/machine.h"
#include "os/window/window_null/window_null.h"
#include "os/window/window_input/window_input.h"
#include "os/linux/x11_raw/x11_raw.h"
#include "stock/math/scalar/scalar.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"

bool tests::window_able ( check& report ) {

	if ( os::window_system_available ( ) )
		return true;

	report.skip ( "there is no window system here to open windows on" );

	return false;

}

os::window_options tests::window_quiet ( int32_t width, int32_t height ) {

	os::window_options options;
	os::monitor primary = os::monitor_primary ( );

	options.title = "Lathe test";
	options.x = primary.work_x + 40;
	options.y = primary.work_y + 60;
	options.width = width;
	options.height = height;
	options.visible = false;
	options.activate = false;
	options.focusable = false;
	options.behind = true;

	return options;

}

int32_t tests::window_drain ( os::event_kind kind, const os::window* from ) {

	os::event got;
	int32_t found = 0;

	os::window_pump ( );

	while ( os::event_next ( got ) )
		if ( got.kind == kind && ( !from || got.from == from ) )
			found++;

	return found;

}

void tests::window_opens_hidden_with_its_size_title_and_handle ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window_options options = window_quiet ( 320, 200 );
	const char* title = "Lathe \xC3\xA9 \xE6\xBC\xA2 \xF0\x9F\x98\x80";

	options.title = title;

	os::window* opened = os::window_open ( options );

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	os::window_native native = os::window_native_handle ( opened );

	report.same ( opened->width, 320, "the client area is as wide as asked" );
	report.same ( opened->height, 200, "and as tall" );
	report.same ( opened->x, options.x, "the client area starts where asked" );
	report.same ( opened->y, options.y, "on both axes" );
	report.expect ( !opened->visible && !opened->focused, "a hidden window is not visible and has no focus" );
	report.expect ( native.handle != nullptr && native.module != nullptr, "the native handle and module are there for the GPU layer" );
	report.expect ( opened->scale >= 0.5f && opened->dpi >= 48, "the window has a scale" );
	report.same ( os::window_title ( opened ), title, "a UTF-8 title with a surrogate pair comes back the same" );
	os::window_set_title ( opened, "renamed" );
	report.same ( os::window_title ( opened ), "renamed", "the title can be changed" );
	report.same ( os::window_count ( ), 1, "one window is open" );
	report.same ( window_drain ( os::event_kind::RESIZED, nullptr ), 0, "opening a window does not report a resize" );
	os::window_close ( opened );
	report.same ( os::window_count ( ), 0, "no window is open after closing it" );
	os::window_close ( nullptr );
	os::window_pump ( );

}

void tests::window_moves_and_resizes_with_events ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 300, 200 ) );

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	int32_t x = opened->x + 17;
	int32_t y = opened->y + 23;
	os::event got;
	int32_t resized = 0;
	int32_t moved = 0;

	os::window_resize ( opened, 410, 270 );
	os::window_pump ( );

	while ( os::event_next ( got ) ) {

		if ( got.kind == os::event_kind::RESIZED && got.from == opened ) {

			resized++;
			report.expect ( got.width == 410 && got.height == 270, "the resize event carries the new client size" );

		}

	}

	report.same ( resized, 1, "one resize event" );
	report.expect ( opened->width == 410 && opened->height == 270, "the window knows its new size" );
	os::window_move ( opened, x, y );
	os::window_pump ( );

	while ( os::event_next ( got ) ) {

		if ( got.kind == os::event_kind::MOVED && got.from == opened ) {

			moved++;
			report.expect ( got.x == x && got.y == y, "the move event carries the new client position" );

		}

	}

	report.same ( moved, 1, "one move event" );
	report.expect ( opened->x == x && opened->y == y, "the window knows its new position" );
	os::window_resize ( opened, 410, 270 );
	report.same ( window_drain ( os::event_kind::RESIZED, opened ), 0, "resizing to the same size reports nothing" );
	os::window_close ( opened );

}

void tests::windows_get_their_own_events ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* first = os::window_open ( window_quiet ( 200, 120 ) );
	os::window* second = os::window_open ( window_quiet ( 220, 140 ) );
	os::window* third = os::window_open ( window_quiet ( 240, 160 ) );

	if ( !report.expect ( first && second && third, "three windows open at once" ) ) {

		os::window_close ( first );
		os::window_close ( second );
		os::window_close ( third );

		return;

	}

	os::event got;
	int32_t closes = 0;
	bool right = true;

	report.same ( os::window_count ( ), 3, "three windows are open" );
	os::window_feed_close ( second );
	os::window_feed_close ( third );
	os::window_feed_close ( third );
	os::window_pump ( );

	while ( os::event_next ( got ) ) {

		if ( got.kind != os::event_kind::CLOSE_REQUESTED )
			continue;

		closes++;
		right = right && ( got.from == second || got.from == third );

	}

	report.same ( closes, 3, "every close request arrives" );
	report.expect ( right, "each one names the window it was meant for" );
	report.same ( os::window_count ( ), 3, "a close request does not close the window by itself" );
	os::window_close ( second );
	report.same ( os::window_count ( ), 2, "closing one leaves the others" );
	os::window_resize ( third, 260, 170 );
	report.same ( window_drain ( os::event_kind::RESIZED, third ), 1, "the others still get their events" );
	os::window_close ( first );
	os::window_close ( third );

}

void tests::window_shown_without_activation_never_takes_focus ( check& report ) {

	if ( !window_able ( report ) )
		return;

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		report.skip ( "an X window manager may give a shown window focus, so the test does not show one there" );

		return;

	}

	os::window_options options = window_quiet ( 160, 90 );
	os::monitor primary = os::monitor_primary ( );

	options.x = primary.work_x + primary.work_width - 160;
	options.y = primary.work_y + primary.work_height - 90;
	options.decorated = false;
	options.visible = true;

	os::window* opened = os::window_open ( options );

	if ( !report.expect ( opened != nullptr, "a window opens shown without activation" ) )
		return;

	report.expect ( opened->visible, "it is visible" );
	report.expect ( !opened->focused, "it has no focus" );
	report.same ( window_drain ( os::event_kind::FOCUS_GAINED, opened ), 0, "and it never gains focus" );
	os::window_minimize ( opened );
	report.same ( window_drain ( os::event_kind::MINIMIZED, opened ), 1, "minimizing reports it once" );
	report.expect ( opened->minimized, "the window knows it is minimized" );
	os::window_restore ( opened );
	report.same ( window_drain ( os::event_kind::RESTORED, opened ), 1, "restoring reports it once" );
	report.expect ( !opened->minimized && opened->width == 160 && opened->height == 90, "the restored window has its size back" );
	os::window_hide ( opened );
	report.expect ( !opened->visible, "a hidden window says so" );
	report.same ( window_drain ( os::event_kind::FOCUS_GAINED, opened ), 0, "focus never came" );
	report.expect ( !opened->focused, "and the window still has none" );
	os::window_close ( opened );

}

void tests::window_translates_maximize_restore_and_dpi_changes ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 300, 200 ) );

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	uint32_t dpi = opened->dpi;
	os::event got;
	int32_t changes = 0;

	os::window_feed_size ( opened, os::window_size_kind::MAXIMIZED, 300, 200 );
	report.same ( window_drain ( os::event_kind::MAXIMIZED, opened ), 1, "a maximize is reported" );
	report.expect ( opened->maximized, "the window knows it is maximized" );
	os::window_feed_size ( opened, os::window_size_kind::RESTORED, 300, 200 );
	report.same ( window_drain ( os::event_kind::RESTORED, opened ), 1, "leaving maximized is a restore" );
	os::window_feed_size ( opened, os::window_size_kind::MINIMIZED, 0, 0 );
	os::window_feed_size ( opened, os::window_size_kind::MINIMIZED, 0, 0 );
	report.same ( window_drain ( os::event_kind::MINIMIZED, opened ), 1, "minimizing twice is reported once" );
	report.expect ( opened->width == 300 && opened->height == 200, "a minimized window keeps its last size" );
	os::window_feed_size ( opened, os::window_size_kind::RESTORED, 300, 200 );
	report.same ( window_drain ( os::event_kind::RESTORED, opened ), 1, "coming back from minimized is a restore" );
	os::window_feed_dpi ( opened, dpi * 2 );
	os::window_pump ( );

	while ( os::event_next ( got ) ) {

		if ( got.kind != os::event_kind::DPI_CHANGED || got.from != opened )
			continue;

		changes++;
		report.same ( got.code, dpi * 2, "the event carries the new dots per inch" );
		report.close ( got.scale, static_cast < double > ( dpi * 2 ) / 96.0, 0.0001, "and the new scale" );

	}

	report.same ( changes, 1, "one scale change" );
	report.close ( opened->scale, static_cast < double > ( dpi * 2 ) / 96.0, 0.0001, "the window keeps the new scale" );
	os::window_feed_dpi ( opened, dpi );
	report.same ( window_drain ( os::event_kind::DPI_CHANGED, opened ), 1, "and changes back" );
	report.same ( opened->dpi, dpi, "to the monitor's own" );
	os::window_close ( opened );

}

void tests::monitors_list_the_primary_first_with_work_areas ( check& report ) {

	if ( !window_able ( report ) )
		return;

	stock::list < os::monitor > found;
	bool sane = true;

	os::monitors_list ( found );

	if ( !report.expect ( !found.empty ( ), "there is at least one monitor" ) )
		return;

	report.expect ( found [ 0 ].primary, "the primary monitor comes first" );

	for ( const os::monitor& each : found ) {

		sane = sane && each.width > 0 && each.height > 0 && each.id != 0;
		sane = sane && each.work_x >= each.x && each.work_y >= each.y && each.work_x + each.work_width <= each.x + each.width && each.work_y + each.work_height <= each.y + each.height;
		sane = sane && each.scale >= 0.5f && each.scale <= 8.0f && each.refresh >= 0.0f && each.refresh < 1000.0f;

	}

	report.expect ( sane, "every monitor has a size, a work area inside it, a scale and a refresh rate" );

	os::monitor again;

	report.expect ( os::monitor_find ( found [ 0 ].id, again ) && again.width == found [ 0 ].width && again.primary, "a monitor is found again by its id" );
	report.expect ( !os::monitor_find ( 0, again ), "no monitor has the id zero" );

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	report.same ( static_cast < int64_t > ( os::window_monitor ( opened ).id ), static_cast < int64_t > ( found [ 0 ].id ), "a window on the primary monitor says so" );
	report.same ( static_cast < int64_t > ( opened->monitor_id ), static_cast < int64_t > ( found [ 0 ].id ), "and keeps its monitor's id" );
	os::window_close ( opened );

}

void tests::window_goes_fullscreen_on_a_monitor_and_back ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 320, 180 ) );

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	os::monitor primary = os::monitor_primary ( );
	int32_t x = opened->x;
	int32_t y = opened->y;

	report.expect ( os::window_fullscreen ( opened, primary.id ), "the window goes borderless full screen" );
	report.expect ( opened->fullscreen, "and says so" );
	report.expect ( opened->x == primary.x && opened->y == primary.y, "it starts at the monitor's corner" );
	report.expect ( opened->width == primary.width && opened->height == primary.height, "and covers the whole monitor" );
	report.same ( window_drain ( os::event_kind::RESIZED, opened ), 1, "the size change is reported" );
	report.expect ( os::window_fullscreen ( opened, 0 ), "asking again on its own monitor is fine" );
	os::window_leave_fullscreen ( opened );
	report.expect ( !opened->fullscreen, "it leaves full screen" );
	report.expect ( opened->width == 320 && opened->height == 180, "with its old size" );
	report.expect ( opened->x == x && opened->y == y, "and its old place" );
	report.expect ( !os::window_fullscreen ( opened, 1 ), "a monitor that does not exist is refused" );
	report.expect ( !opened->visible && !opened->focused, "nothing showed the window or focused it" );
	os::window_close ( opened );

}

void tests::window_closed_with_events_waiting_drops_them ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* kept = os::window_open ( window_quiet ( 200, 100 ) );
	os::window* closing = os::window_open ( window_quiet ( 200, 100 ) );

	if ( !report.expect ( kept && closing, "two windows open" ) ) {

		os::window_close ( kept );
		os::window_close ( closing );

		return;

	}

	os::window_resize ( closing, 230, 110 );
	os::window_resize ( kept, 230, 110 );
	os::window_close ( closing );

	os::event got;
	int32_t left = 0;
	bool stale = false;

	while ( os::event_next ( got ) ) {

		left++;
		stale = stale || got.from == closing;

	}

	report.expect ( !stale, "no event names a closed window" );
	report.same ( left, 1, "the other window's event is still there" );
	os::window_close ( kept );
	report.same ( os::events_waiting ( ), 0, "nothing waits once every window is closed" );

}

void tests::presented_pictures_arrive_whole_by_every_route ( check& report ) {

	if ( !window_able ( report ) )
		return;

	if ( !os::window_present_readable ( ) ) {

		report.skip ( "this window system cannot read a picture back" );

		return;

	}

	const int32_t sizes [ 4 ] = { 97, 61, 700, 500 };

	for ( int32_t s = 0; s < 2; s++ ) {

		int32_t width = sizes [ s * 2 ];
		int32_t height = sizes [ s * 2 + 1 ];
		stock::list < uint32_t > picture;

		for ( int32_t y = 0; y < height; y++ )
			for ( int32_t x = 0; x < width; x++ )
				picture.push ( static_cast < uint32_t > ( ( ( x * 7 + y * 3 ) & 0xFF ) | ( ( ( x ^ y ) & 0xFF ) << 8 ) | ( ( ( x + y * 5 ) & 0xFF ) << 16 ) ) );

		for ( int32_t shared = 0; shared < 2; shared++ ) {

			stock::list < uint32_t > back;
			os::present_route used = os::present_route::NONE;
			bool fine = os::window_present_trial ( picture.data ( ), width, height, shared == 1, back, used );
			int32_t wrong = 0;

			report.expect ( fine && back.count ( ) == picture.count ( ), "a picture goes to the window system and is read back" );
			report.expect ( shared == 1 ? used != os::present_route::NONE : used == os::present_route::COPIED, "asking for a copy copies, and asking to share shares when the system can" );

			for ( int32_t i = 0; i < back.count ( ) && i < picture.count ( ); i++ )
				wrong += ( back [ i ] & 0xFFFFFFu ) != ( picture [ i ] & 0xFFFFFFu ) ? 1 : 0;

			report.same ( wrong, 0, "every pixel comes back as it went, whatever the size" );

		}

	}

	stock::list < uint32_t > back;
	os::present_route used = os::present_route::COPIED;

	report.expect ( !os::window_present_trial ( nullptr, 10, 10, true, back, used ) && used == os::present_route::NONE && back.empty ( ), "no picture is refused" );
	report.same ( os::window_count ( ), 0, "no window is left open" );

}

void tests::a_window_takes_frames_of_changing_size ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 320, 200 ) );

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	stock::list < uint32_t > picture;
	const int32_t sizes [ 6 ] = { 320, 200, 640, 360, 64, 48 };
	int32_t shown = 0;

	picture.fill ( 640 * 360, 0x00336699u );
	report.expect ( opened->route == os::present_route::NONE, "a window has shown no frame at first" );

	for ( int32_t round = 0; round < 9; round++ ) {

		int32_t at = ( round / 3 ) * 2;

		shown += os::window_present ( opened, picture.data ( ), sizes [ at ], sizes [ at + 1 ] ) ? 1 : 0;
		os::window_pump ( );

	}

	report.expect ( shown == 0 || shown == 9, "every frame of three sizes is taken the same way" );
	report.expect ( shown == 0 || opened->route != os::present_route::NONE, "the window says how its frames arrive" );
	report.expect ( !os::window_present ( opened, nullptr, 10, 10 ) && !os::window_present ( opened, picture.data ( ), 0, 10 ) && !os::window_present ( nullptr, picture.data ( ), 10, 10 ), "an empty frame is refused" );
	os::window_close ( opened );
	report.same ( os::window_count ( ), 0, "the window closes with its frames" );

}

bool tests::window_null_able ( check& report, stock::text& folder ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-wayland-test", folder ) == os::file_error::NONE, "a scratch folder is made in the temp folder" ) )
		return false;

	if ( os::window_count ( ) == 0 && os::window_null_start ( folder ) )
		return true;

	os::folder_remove_tree ( folder );
	report.skip ( "Lathe's null compositor speaks the Wayland protocol, which only the Linux window layer uses" );

	return false;

}

void tests::window_null_done ( check& report, const stock::text& folder ) {

	os::window_null_stop ( );
	report.same ( os::window_count ( ), 0, "no window is left open" );
	report.expect ( os::folder_remove_tree ( folder ) == os::file_error::NONE && !os::file_exists ( folder ), "the scratch folder is removed" );

}

os::window* tests::window_null_open ( const char* title, bool own_frame ) {

	os::window_options options = window_quiet ( 320, 200 );

	options.title = title;
	options.visible = true;
	options.own_frame = own_frame;

	return os::window_open ( options );

}

void tests::window_null_events ( stock::list < os::event >& out, stock::list < stock::text >& texts ) {

	os::event got;

	out.clear ( );
	texts.clear ( );
	os::window_null_settle ( );
	os::window_pump ( );

	while ( os::event_next ( got ) ) {

		out.push ( got );
		texts.push ( stock::text ( got.kind == os::event_kind::TEXT && os::event_text ( got ) ? os::event_text ( got ) : "" ) );

	}

}

void tests::wayland_window_shows_frames_and_follows_the_compositor ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe test", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < uint32_t > picture;
		stock::list < uint32_t > back;
		int32_t width = 0;
		int32_t height = 0;
		int32_t shown = 0;
		int32_t wrong = 0;

		os::window_null_settle ( );
		report.same ( os::window_null_title ( opened ), "Lathe test", "the title reaches the compositor" );
		report.expect ( os::monitor_primary ( ).width == 1920 && os::monitor_primary ( ).height == 1080 && os::monitor_primary ( ).refresh > 59.0f, "the compositor's output is the monitor" );

		for ( int32_t y = 0; y < 200; y++ )
			for ( int32_t x = 0; x < 320; x++ )
				picture.push ( static_cast < uint32_t > ( ( x & 0xFF ) | ( ( y & 0xFF ) << 8 ) | ( ( ( x + y ) & 0xFF ) << 16 ) ) );

		for ( int32_t round = 0; round < 4; round++ ) {

			picture [ 0 ] = static_cast < uint32_t > ( round + 1 );
			shown += os::window_present ( opened, picture.data ( ), 320, 200 ) ? 1 : 0;
			os::window_null_settle ( );

		}

		report.same ( shown, 4, "four frames in a row are taken" );
		report.expect ( os::window_null_picture ( opened, back, width, height ) && width == 320 && height == 200, "the last frame is on the compositor's surface" );

		for ( int32_t i = 0; i < back.count ( ) && i < picture.count ( ); i++ )
			wrong += ( back [ i ] & 0xFFFFFFu ) != ( picture [ i ] & 0xFFFFFFu ) ? 1 : 0;

		report.same ( wrong, 0, "every pixel of it arrived" );
		report.expect ( opened->route == os::present_route::SHARED, "frames go through shared memory" );
		os::window_null_offer ( opened, 640, 360, false );
		os::window_null_settle ( );
		report.same ( window_drain ( os::event_kind::RESIZED, opened ), 1, "a size the compositor offers is a resize" );
		report.expect ( opened->width == 640 && opened->height == 360, "and the window takes it" );
		picture.fill ( 640 * 360, 0x00203040u );
		report.expect ( os::window_present ( opened, picture.data ( ), 640, 360 ), "a frame of the new size is taken" );
		os::window_null_settle ( );
		report.expect ( os::window_null_picture ( opened, back, width, height ) && width == 640 && height == 360 && ( back [ 1000 ] & 0xFFFFFFu ) == 0x203040u, "and shown at that size" );
		os::window_null_offer ( opened, 1920, 1080, true );
		os::window_null_settle ( );
		report.same ( window_drain ( os::event_kind::MAXIMIZED, opened ), 1, "a maximized offer is reported as such" );
		report.expect ( opened->maximized && opened->width == 1920, "and the window knows it" );
		os::window_set_title ( opened, "renamed" );
		os::window_null_settle ( );
		report.same ( os::window_null_title ( opened ), "renamed", "a new title reaches the compositor" );
		report.same ( os::window_title ( opened ), "renamed", "and reads back" );
		os::window_null_ask_close ( opened );
		os::window_null_settle ( );
		report.same ( window_drain ( os::event_kind::CLOSE_REQUESTED, opened ), 1, "the compositor's close button asks to close" );
		report.expect ( os::window_count ( ) == 1, "but does not close the window by itself" );
		os::window_hide ( opened );
		os::window_null_settle ( );
		report.expect ( !os::window_null_picture ( opened, back, width, height ) || width == 0, "hiding the window takes its picture away" );
		report.expect ( os::window_present ( opened, picture.data ( ), 640, 360 ), "a hidden window still takes frames" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::wayland_keyboard_types_through_the_compositor_keymap ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe keys", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < os::event > got;
		stock::list < stock::text > texts;
		int32_t focus = 0;
		int32_t downs = 0;
		stock::text typed;

		os::window_null_key ( opened, os::key::A, true );
		window_null_events ( got, texts );

		for ( int32_t i = 0; i < got.count ( ); i++ ) {

			focus += got [ i ].kind == os::event_kind::FOCUS_GAINED ? 1 : 0;
			downs += got [ i ].kind == os::event_kind::KEY_DOWN && got [ i ].pressed == os::key::A ? 1 : 0;
			typed = got [ i ].kind == os::event_kind::TEXT ? texts [ i ] : typed;

		}

		report.same ( focus, 1, "the first key brings keyboard focus" );
		report.same ( downs, 1, "the key goes down" );
		report.same ( typed, "a", "and types its letter from the compositor's keymap" );
		report.expect ( os::key_down ( opened, os::key::A ), "the key is held" );
		os::window_null_key ( opened, os::key::A, false );
		os::window_null_key ( opened, os::key::SHIFT_LEFT, true );
		os::window_null_key ( opened, os::key::A, true );
		os::window_null_key ( opened, os::key::A, false );
		os::window_null_key ( opened, os::key::SHIFT_LEFT, false );
		os::window_null_key ( opened, os::key::DIGIT_1, true );
		window_null_events ( got, texts );

		stock::writer all;

		for ( int32_t i = 0; i < got.count ( ); i++ )
			if ( got [ i ].kind == os::event_kind::TEXT )
				all.add ( texts [ i ] );

		report.same ( stock::text ( all.get ( ), all.size ( ) ), "A1", "shift gives the capital, and a digit types itself" );
		report.expect ( !os::key_down ( opened, os::key::A ) && !os::key_down ( opened, os::key::SHIFT_LEFT ), "released keys are up" );
		os::window_null_key ( opened, os::key::DIGIT_1, false );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::wayland_fingers_and_pens_touch ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe touch", true );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < os::event > got;
		stock::list < os::event > touched;
		stock::list < stock::text > texts;
		os::contact finger;
		os::contact pen;

		finger.id = 3;
		finger.x = 10.5f;
		finger.y = 20.0f;
		os::window_null_contact ( opened, os::event_kind::CONTACT_DOWN, finger );
		finger.x = 40.25f;
		os::window_null_contact ( opened, os::event_kind::CONTACT_MOVED, finger );
		os::window_null_contact ( opened, os::event_kind::CONTACT_UP, finger );
		os::window_null_contact ( opened, os::event_kind::CONTACT_DOWN, finger );
		os::window_null_contact ( opened, os::event_kind::CONTACT_CANCELED, finger );
		pen.tool = os::contact_tool::PEN;
		pen.x = 70.0f;
		pen.y = 50.0f;
		pen.pressure = 0.5f;
		pen.tilt_x = 30.0f;
		os::window_null_contact ( opened, os::event_kind::CONTACT_DOWN, pen );
		pen.pressure = 1.0f;
		os::window_null_contact ( opened, os::event_kind::CONTACT_MOVED, pen );
		os::window_null_contact ( opened, os::event_kind::CONTACT_UP, pen );
		window_null_events ( got, texts );

		for ( const os::event& one : got )
			if ( one.kind >= os::event_kind::CONTACT_DOWN && one.kind <= os::event_kind::CONTACT_CANCELED )
				touched.push ( one );

		if ( report.same ( touched.count ( ), 8, "a finger's five steps and a pen's three arrive" ) ) {

			report.expect ( touched [ 0 ].kind == os::event_kind::CONTACT_DOWN && touched [ 0 ].touch.id == 3 && touched [ 0 ].touch.x == 10.5f && touched [ 0 ].touch.y == 20.0f, "the finger lands to a part of a pixel" );
			report.expect ( touched [ 1 ].kind == os::event_kind::CONTACT_MOVED && touched [ 1 ].touch.x == 40.25f && touched [ 2 ].kind == os::event_kind::CONTACT_UP && touched [ 2 ].touch.x == 40.25f, "it moves, and lifts where it was last" );
			report.expect ( touched [ 4 ].kind == os::event_kind::CONTACT_CANCELED && touched [ 4 ].touch.id == 3, "the compositor can take it back" );
			report.expect ( touched [ 5 ].kind == os::event_kind::CONTACT_DOWN && touched [ 5 ].touch.tool == os::contact_tool::PEN && touched [ 5 ].touch.x == 70.0f, "the pen lands" );
			report.close ( touched [ 5 ].touch.pressure, 0.5, 0.0001, "with half its pressure" );
			report.expect ( touched [ 5 ].touch.tilt_x == 30.0f && touched [ 5 ].touch.tilt_y == -30.0f, "and leans as far as it is held" );
			report.expect ( touched [ 6 ].touch.pressure == 1.0f && touched [ 6 ].touch.down && touched [ 7 ].kind == os::event_kind::CONTACT_UP && touched [ 7 ].touch.pressure == 0.0f, "it presses harder and lifts" );

		}

		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::wayland_holds_the_pointer_and_tells_how_far_it_moves ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe looking", true );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < os::event > got;
		stock::list < stock::text > texts;

		auto turned = [ & ] ( float x, float y, float& across, float& down ) {

			across = 0.0f;
			down = 0.0f;
			os::window_null_turn ( opened, x, y );
			os::window_null_turn ( opened, x, y );
			window_null_events ( got, texts );

			for ( const os::event& one : got ) {

				across += one.kind == os::event_kind::MOUSE_MOTION ? one.delta_x : 0.0f;
				down += one.kind == os::event_kind::MOUSE_MOTION ? one.delta_y : 0.0f;

			}

			return os::window_null_locked ( opened );

		};

		float x = 0.0f;
		float y = 0.0f;

		os::window_null_point ( opened, 30, 40 );
		os::window_capture_mouse ( opened, true );
		report.expect ( !turned ( 2.5f, -1.0f, x, y ) && x == 0.0f, "a window without the keyboard does not hold the pointer" );
		os::window_null_key ( opened, os::key::W, true );
		window_null_events ( got, texts );
		report.expect ( turned ( 2.5f, -1.0f, x, y ), "with the keyboard it does" );
		report.expect ( x == 5.0f && y == -2.0f, "and hears how far the mouse itself moved, half steps kept for the next" );
		os::window_null_point ( opened, 90, 90 );
		window_null_events ( got, texts );
		report.expect ( opened->input.mouse_x == 30 && opened->input.mouse_y == 40, "while the pointer stays where it was" );
		os::window_note_focus ( opened, false );
		report.expect ( !turned ( 2.5f, -1.0f, x, y ) && x == 0.0f, "losing the keyboard lets go" );
		os::window_note_focus ( opened, true );
		report.expect ( turned ( 1.0f, 1.0f, x, y ) && x == 2.0f, "getting it back holds again" );
		os::window_capture_mouse ( opened, false );
		report.expect ( !turned ( 1.0f, 1.0f, x, y ) && x == 0.0f, "until the window no longer asks" );
		os::window_close ( opened );

	}

	os::window_null_hide ( WINDOW_NULL_NO_CONSTRAINTS );
	opened = window_null_open ( "Lathe looking", true );

	if ( report.expect ( opened != nullptr, "a window opens where the pointer cannot be locked" ) ) {

		stock::list < os::event > got;
		stock::list < stock::text > texts;

		os::window_null_key ( opened, os::key::W, true );
		window_null_events ( got, texts );
		os::window_capture_mouse ( opened, true );
		report.expect ( os::window_null_settle ( ) && !os::window_null_locked ( opened ) && !opened->input.capture_applied, "there the pointer stays free and in sight" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::x11_tells_how_far_the_mouse_moves ( check& report ) {

#if defined ( __linux__ )

	os::x11_link link;
	stock::list < uint8_t > devices;
	stock::list < uint8_t > packet;
	uint8_t event [ X11_EVENT_SIZE ] = { };
	double travel [ 2 ] = { };

	link.raw.major = 131;
	link.raw.spot = 1;
	link.screen.width = 1920;
	link.screen.height = 1080;

	auto number = [ ] ( stock::list < uint8_t >& out, double value ) {

		int32_t whole = static_cast < int32_t > ( stock::floor ( static_cast < float > ( value ) ) );

		os::x11_put32 ( out, static_cast < uint32_t > ( whole ) );
		os::x11_put32 ( out, static_cast < uint32_t > ( ( value - whole ) * 4294967296.0 ) );

	};

	auto moved = [ & ] ( uint32_t source, double x, double y ) {

		packet.clear ( );
		os::x11_put8 ( packet, X11_GENERIC_EVENT );
		os::x11_put8 ( packet, link.raw.major );
		os::x11_put16 ( packet, 0 );
		os::x11_put32 ( packet, 13 );
		os::x11_put16 ( packet, X11_RAW_MOTION );
		os::x11_put16 ( packet, 2 );
		os::x11_put32 ( packet, 5000 );
		os::x11_put32 ( packet, 0 );
		os::x11_put16 ( packet, source );
		os::x11_put16 ( packet, 1 );
		os::x11_put32 ( packet, 0 );
		os::x11_put32 ( packet, 0 );
		os::x11_put32 ( packet, 0xBu );

		const double values [ 6 ] = { x * 4.0, y * 4.0, 1.0, x, y, 1.0 };

		for ( double value : values )
			number ( packet, value );

		bool read = os::x11_raw_pack ( link, packet.data ( ), packet.count ( ), event );

		stock::bytes_copy ( travel, event + 16, sizeof ( travel ) );

		return read;

	};

	report.expect ( moved ( 9, 2.5, -3.0 ) && travel [ 0 ] == 2.5 && travel [ 1 ] == -3.0 && os::x11_read32 ( event + 12 ) == 5000, "a mouse tells its own steps before the server speeds them up, and when" );

	bool cut = false;

	for ( int32_t size = 32; size < packet.count ( ); size++ )
		cut = cut || os::x11_raw_pack ( link, packet.data ( ), size, event );

	report.expect ( !cut, "an event cut short anywhere is dropped" );
	os::x11_put32 ( devices, 1 );
	os::x11_put32 ( devices, 0 );
	os::x11_put16 ( devices, 1 );

	while ( devices.count ( ) < 32 )
		os::x11_put8 ( devices, 0 );

	os::x11_put16 ( devices, 7 );
	os::x11_put16 ( devices, 3 );
	os::x11_put16 ( devices, 2 );
	os::x11_put16 ( devices, 3 );
	os::x11_put16 ( devices, 5 );
	os::x11_put16 ( devices, 1 );
	os::x11_put_bytes ( devices, "table\0\0\0", 8 );
	os::x11_put16 ( devices, 1 );
	os::x11_put16 ( devices, 2 );
	os::x11_put32 ( devices, 0 );

	for ( uint32_t axis = 0; axis < 2; axis++ ) {

		os::x11_put16 ( devices, X11_RAW_VALUATOR );
		os::x11_put16 ( devices, X11_RAW_VALUATOR_SIZE / 4 );
		os::x11_put16 ( devices, 7 );
		os::x11_put16 ( devices, axis );
		os::x11_put32 ( devices, 0 );
		number ( devices, 0.0 );
		number ( devices, 100.0 );
		number ( devices, 0.0 );
		os::x11_put32 ( devices, 1 );
		os::x11_put32 ( devices, X11_RAW_ABSOLUTE );

	}

	for ( int32_t size = 0; size < devices.count ( ); size++ )
		os::x11_raw_axes_read ( devices.data ( ), size, link.raw.axes );

	report.same ( link.raw.axes.count ( ), 1, "a list of devices cut short gives only what is whole" );
	os::x11_raw_axes_read ( devices.data ( ), devices.count ( ), link.raw.axes );
	report.same ( link.raw.axes.count ( ), 2, "a tablet or a virtual machine's pointer has two axes that tell a place" );
	report.expect ( moved ( 7, 10.0, 10.0 ) && travel [ 0 ] == 0.0 && travel [ 1 ] == 0.0, "its first place turns nothing" );
	moved ( 7, 20.0, 15.0 );
	report.close ( travel [ 0 ], 192.0, 1e-6, "then a tenth of its width is a tenth of the screen's 1920" );
	report.close ( travel [ 1 ], 54.0, 1e-6, "and a twentieth of its height is 54 of 1080" );

#else

	report.skip ( "X events reach only the Linux window layer" );

#endif

}

void tests::wayland_pointer_moves_presses_and_scrolls ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe pointer", true );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < os::event > got;
		stock::list < stock::text > texts;
		bool moved = false;
		bool pressed = false;
		bool released = false;
		bool right = false;
		float wheel = 0.0f;

		os::window_null_point ( opened, 10, 20 );
		os::window_null_point ( opened, 30, 40 );
		os::window_null_button ( opened, os::mouse_button::LEFT, true );
		os::window_null_button ( opened, os::mouse_button::LEFT, false );
		os::window_null_button ( opened, os::mouse_button::RIGHT, true );
		os::window_null_wheel ( opened, 1 );
		window_null_events ( got, texts );

		for ( const os::event& one : got ) {

			moved = moved || ( one.kind == os::event_kind::MOUSE_MOVED && one.x == 30 && one.y == 40 );
			pressed = pressed || ( one.kind == os::event_kind::MOUSE_DOWN && one.button == os::mouse_button::LEFT && one.x == 30 );
			released = released || ( one.kind == os::event_kind::MOUSE_UP && one.button == os::mouse_button::LEFT );
			right = right || ( one.kind == os::event_kind::MOUSE_DOWN && one.button == os::mouse_button::RIGHT );
			wheel += one.kind == os::event_kind::MOUSE_WHEEL ? one.delta_y : 0.0f;

		}

		report.expect ( moved, "the pointer moves over the window in its own pixels" );
		report.expect ( pressed && released, "the left button goes down and up where the pointer is" );
		report.expect ( right && os::mouse_down ( opened, os::mouse_button::RIGHT ), "the right button is held" );
		report.close ( wheel, 1.0, 0.001, "one wheel step up scrolls up by one" );
		os::window_null_button ( opened, os::mouse_button::RIGHT, false );

		const int32_t hole [ 4 ] = { 100, 0, 40, 30 };
		int32_t moves = 0;
		int32_t resizes = 0;
		int32_t downs = 0;

		os::window_caption ( opened, 30, hole, 1 );
		os::window_null_point ( opened, 50, 10 );
		os::window_null_button ( opened, os::mouse_button::LEFT, true );
		os::window_null_point ( opened, 110, 10 );
		os::window_null_button ( opened, os::mouse_button::LEFT, true );
		os::window_null_button ( opened, os::mouse_button::LEFT, false );
		os::window_null_point ( opened, 2, 100 );
		os::window_null_button ( opened, os::mouse_button::LEFT, true );
		window_null_events ( got, texts );

		for ( const os::event& one : got )
			downs += one.kind == os::event_kind::MOUSE_DOWN ? 1 : 0;

		report.expect ( os::window_null_settle ( ), "the compositor has read what the window asked for" );
		report.expect ( os::window_null_grabs ( opened, moves, resizes ) && moves == 1 && resizes == 1, "pressing the drawn caption moves the window and pressing its edge resizes it" );
		report.same ( downs, 1, "only the press on a caption button reaches the window" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::window_tests_hold_on_wayland_too ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	window_opens_hidden_with_its_size_title_and_handle ( report );
	window_moves_and_resizes_with_events ( report );
	windows_get_their_own_events ( report );
	window_translates_maximize_restore_and_dpi_changes ( report );
	monitors_list_the_primary_first_with_work_areas ( report );
	window_goes_fullscreen_on_a_monitor_and_back ( report );
	window_closed_with_events_waiting_drops_them ( report );
	a_window_takes_frames_of_changing_size ( report );
	window_null_done ( report, folder );

}

void tests::windows_open_every_time_the_last_one_closed ( check& report ) {

	if ( !window_able ( report ) )
		return;

	int32_t opened = 0;
	int32_t listed = 0;
	stock::list < os::monitor > found;

	for ( int32_t i = 0; i < WINDOW_TESTS_ROUNDS; i++ ) {

		os::window* one = os::window_open ( window_quiet ( 120, 80 ) );

		if ( !one )
			continue;

		opened++;
		os::window_close ( one );

	}

	for ( int32_t i = 0; i < WINDOW_TESTS_ROUNDS * 4; i++ ) {

		os::monitors_list ( found );
		listed += found.empty ( ) ? 0 : 1;

	}

	report.same ( opened, WINDOW_TESTS_ROUNDS, "a window opens every time, right after the last one closed and its connection to the window system went away" );
	report.same ( listed, WINDOW_TESTS_ROUNDS * 4, "and the monitors are read every time over a connection made and dropped at once" );

}

void tests::window_tests ( suite& into ) {

	into.add ( "window_opens_hidden_with_its_size_title_and_handle", window_opens_hidden_with_its_size_title_and_handle );
	into.add ( "window_moves_and_resizes_with_events", window_moves_and_resizes_with_events );
	into.add ( "windows_get_their_own_events", windows_get_their_own_events );
	into.add ( "window_shown_without_activation_never_takes_focus", window_shown_without_activation_never_takes_focus );
	into.add ( "window_translates_maximize_restore_and_dpi_changes", window_translates_maximize_restore_and_dpi_changes );
	into.add ( "monitors_list_the_primary_first_with_work_areas", monitors_list_the_primary_first_with_work_areas );
	into.add ( "window_goes_fullscreen_on_a_monitor_and_back", window_goes_fullscreen_on_a_monitor_and_back );
	into.add ( "window_closed_with_events_waiting_drops_them", window_closed_with_events_waiting_drops_them );
	into.add ( "presented_pictures_arrive_whole_by_every_route", presented_pictures_arrive_whole_by_every_route );
	into.add ( "a_window_takes_frames_of_changing_size", a_window_takes_frames_of_changing_size );
	into.add ( "wayland_window_shows_frames_and_follows_the_compositor", wayland_window_shows_frames_and_follows_the_compositor );
	into.add ( "wayland_keyboard_types_through_the_compositor_keymap", wayland_keyboard_types_through_the_compositor_keymap );
	into.add ( "wayland_pointer_moves_presses_and_scrolls", wayland_pointer_moves_presses_and_scrolls );
	into.add ( "wayland_fingers_and_pens_touch", wayland_fingers_and_pens_touch );
	into.add ( "wayland_holds_the_pointer_and_tells_how_far_it_moves", wayland_holds_the_pointer_and_tells_how_far_it_moves );
	into.add ( "x11_tells_how_far_the_mouse_moves", x11_tells_how_far_the_mouse_moves );
	into.add ( "window_tests_hold_on_wayland_too", window_tests_hold_on_wayland_too );
	into.add ( "windows_open_every_time_the_last_one_closed", windows_open_every_time_the_last_one_closed );

}
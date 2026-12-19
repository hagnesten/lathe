#include "tests/monitors_tests/monitors_tests.h"
#include "tests/window_tests/window_tests.h"
#include "os/window/window_null/window_null.h"
#include "os/window/window_peer/window_peer.h"
#include "os/process/environment/environment.h"
#include "os/time/clock/clock.h"
#include "stock/strings/text/text.h"

int32_t tests::monitors_events ( const os::window* on, os::event_kind kind, int32_t rounds ) {

	os::event got;
	int32_t found = 0;

	for ( int32_t i = 0; i < rounds; i++ ) {

		os::window_null_settle ( );
		os::window_pump ( );

		while ( os::event_next ( got ) )
			found += got.from == on && got.kind == kind ? 1 : 0;

	}

	return found;

}

int32_t tests::monitors_wait ( const os::window* on, os::event_kind kind ) {

	os::event got;
	int32_t found = 0;
	int64_t until = os::clock_now ( ) + MONITORS_TESTS_WAIT;

	while ( found == 0 && os::clock_now ( ) < until ) {

		os::window_pump ( );

		while ( os::event_next ( got ) )
			found += got.from == on && got.kind == kind ? 1 : 0;

		os::clock_rest ( 2000000 );

	}

	return found;

}

const os::monitor* tests::monitors_named ( const stock::list < os::monitor >& all, const char* name ) {

	for ( const os::monitor& one : all )
		if ( stock::text ( one.name ) == name )
			return &one;

	return nullptr;

}

void tests::monitors_pick_the_nearest_and_clip_work_areas ( check& report ) {

	stock::list < os::monitor > all;
	os::monitor left;
	os::monitor right;
	os::monitor below;
	const int32_t panel [ 4 ] = { 0, 40, 3840, 1040 };

	left.id = 1;
	left.width = 1920;
	left.height = 1080;
	right.id = 2;
	right.x = 1920;
	right.width = 1920;
	right.height = 1080;
	right.primary = true;
	below.id = 3;
	below.y = 1080;
	below.width = 1280;
	below.height = 720;
	below.primary = true;
	all.push ( left );
	all.push ( right );
	all.push ( below );
	os::monitors_order ( all );
	report.expect ( all.count ( ) == 3 && all [ 0 ].id == 2 && all [ 0 ].primary && !all [ 1 ].primary && !all [ 2 ].primary, "the first primary comes first and is the only primary" );
	report.same ( all [ 1 ].id, 1ull, "the others keep their order behind it" );
	report.same ( all [ os::monitors_nearest ( all, 1800, 100, 400, 300 ) ].id, 2ull, "a window across two monitors belongs to the one it covers most" );
	report.same ( all [ os::monitors_nearest ( all, 100, 1500, 200, 100 ) ].id, 3ull, "a window on the lower monitor belongs to it" );
	report.same ( all [ os::monitors_nearest ( all, -900, 300, 200, 100 ) ].id, 1ull, "a window off every monitor belongs to the nearest" );
	report.same ( all [ os::monitors_nearest ( all, 100, 5000, 0, 0 ) ].id, 3ull, "even far away and with no size" );

	for ( os::monitor& one : all ) {

		one.work_x = one.x;
		one.work_y = one.y;
		one.work_width = one.width;
		one.work_height = one.height;
		os::monitors_clip_work ( one, panel );

	}

	report.expect ( all [ 0 ].work_y == 40 && all [ 0 ].work_height == 1040 && all [ 0 ].work_x == 1920 && all [ 0 ].work_width == 1920, "a work area that spans the desktop is clipped to each monitor" );
	report.expect ( all [ 2 ].work_y == 1080 && all [ 2 ].work_height == 720, "a monitor the work area misses keeps all of itself" );

	stock::list < os::monitor > none;

	os::monitors_order ( none );
	report.expect ( none.empty ( ), "no monitors stay none" );
	none.push ( left );
	os::monitors_order ( none );
	report.expect ( none [ 0 ].primary, "a lone monitor with no primary becomes the primary" );

}

void tests::wayland_monitors_list_every_output ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe monitors", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < os::monitor > found;
		os::monitor again;

		monitors_events ( opened, os::event_kind::MONITORS_CHANGED, 2 );
		os::monitors_list ( found );
		report.expect ( found.count ( ) == 1 && found [ 0 ].primary && found [ 0 ].width == 1920 && found [ 0 ].height == 1080 && found [ 0 ].refresh > 59.0f, "the compositor's one output is the one monitor" );
		report.same ( stock::text ( found.empty ( ) ? "" : found [ 0 ].name ), "NULL-1", "named as the compositor names it" );

		uint64_t first = found.empty ( ) ? 0 : found [ 0 ].id;

		report.expect ( first != 0 && opened->monitor_id == first && os::window_monitor ( opened ).id == first, "the window is on it" );
		report.expect ( os::window_null_output_add ( 1920, 0, 2560, 1440, 180, "NULL-2" ), "a second output is plugged in" );
		report.expect ( monitors_events ( opened, os::event_kind::MONITORS_CHANGED, 3 ) >= 1, "and the window hears that the monitors changed" );
		os::monitors_list ( found );

		const os::monitor* second = monitors_named ( found, "NULL-2" );

		report.same ( found.count ( ), 2, "both outputs are monitors" );
		report.expect ( found.count ( ) == 2 && found [ 0 ].id == first && found [ 0 ].primary, "the output at the desktop's corner stays the primary, first" );
		report.expect ( second && !second->primary && second->x == 1920 && second->y == 0 && second->width == 2560 && second->height == 1440, "the second sits where the compositor put it, in its own pixels" );
		report.expect ( second && second->scale > 1.49f && second->scale < 1.51f, "with its own scale of 150 percent, from its logical size" );
		report.expect ( second && second->work_width == 2560 && second->refresh > 59.0f && second->id != first, "its whole area to work in, its refresh rate and its own id" );
		report.expect ( second && os::monitor_find ( second->id, again ) && again.width == 2560, "and it is found again by its id" );

		uint64_t other = second ? second->id : 0;

		report.expect ( os::window_null_enter ( opened, 1 ), "the window moves onto the second output" );
		report.same ( monitors_events ( opened, os::event_kind::MONITOR_CHANGED, 2 ), 1, "which is one monitor change" );
		report.expect ( other != 0 && opened->monitor_id == other && os::window_monitor ( opened ).id == other, "and the window says it is on the second monitor" );
		report.expect ( os::window_null_output_remove ( 1 ), "the second output is unplugged" );

		int32_t changed = monitors_events ( opened, os::event_kind::MONITORS_CHANGED, 3 );

		os::monitors_list ( found );
		report.expect ( changed >= 1 && found.count ( ) == 1 && found [ 0 ].id == first, "the monitors change back to the one" );
		report.expect ( opened->monitor_id == first && os::window_monitor ( opened ).id == first, "and the window falls back to it" );
		report.expect ( !os::monitor_find ( other, again ), "the unplugged monitor is gone" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::x11_monitors_come_from_randr_with_work_areas_and_scales ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );
	os::window_peer peer;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	if ( !os::window_peer_start ( peer ) ) {

		os::window_close ( opened );
		report.skip ( "RandR is read only through an X server, and this window is not on one" );

		return;

	}

	stock::list < os::monitor > found;

	os::monitors_list ( found );

	int32_t before = found.count ( );
	int32_t width = found.empty ( ) ? 0 : found [ 0 ].width;
	int32_t height = found.empty ( ) ? 0 : found [ 0 ].height;

	report.expect ( before >= 1 && found [ 0 ].primary && found [ 0 ].id != 0 && width > 0 && height > 0, "the X server's monitors are listed from RandR, the primary first" );
	report.expect ( before >= 1 && found [ 0 ].name [ 0 ] != 0, "each by its RandR name" );

	if ( !os::window_peer_private ( peer ) ) {

		os::window_peer_stop ( peer );
		os::window_close ( opened );
		report.skip ( "other programs have windows on this X server, so the test leaves its monitors alone" );

		return;

	}

	stock::text kept;
	bool had = os::environment_get ( "QT_SCREEN_SCALE_FACTORS", kept );
	const int32_t area [ 4 ] = { 0, 30, width, height - 30 };
	int32_t half = width / 2;

	os::environment_set ( "QT_SCREEN_SCALE_FACTORS", "LATHE-RIGHT=1.5;" );
	report.expect ( os::window_peer_monitor ( peer, "LATHE-LEFT", 0, 0, half, height, true ) && os::window_peer_monitor ( peer, "LATHE-RIGHT", half, 0, width - half, height, false ), "another program splits the screen into two RandR monitors" );
	report.expect ( os::window_peer_work_area ( peer, area ), "and a panel takes the top 30 pixels" );
	report.expect ( monitors_wait ( opened, os::event_kind::MONITORS_CHANGED ) >= 1, "the window hears that the monitors changed when the work area does" );
	os::monitors_list ( found );

	const os::monitor* left = monitors_named ( found, "LATHE-LEFT" );
	const os::monitor* right = monitors_named ( found, "LATHE-RIGHT" );

	report.expect ( left && right && found [ 0 ].id == left->id && left->primary && !right->primary, "both are listed by their names, the primary one first" );
	report.expect ( left && right && left->width == half && right->x == half && right->width == width - half && right->height == height, "each with its own place and size" );
	report.expect ( left && right && left->work_y == 30 && left->work_height == height - 30 && right->work_y == 30 && right->work_x == half && right->work_width == width - half, "and the work area clipped to each" );
	report.expect ( right && right->scale > 1.49f && right->scale < 1.51f, "the right one takes its scale from QT_SCREEN_SCALE_FACTORS by its name" );
	report.expect ( left && left->scale != right->scale, "and the left keeps the X server's" );

	uint64_t moved_to = right ? right->id : 0;

	os::window_move ( opened, half + 100, 200 );
	report.same ( monitors_wait ( opened, os::event_kind::MONITOR_CHANGED ), 1, "moving the window onto the right monitor is a monitor change" );
	report.expect ( opened->monitor_id == moved_to && os::window_monitor ( opened ).id == moved_to, "and the window says it is there" );
	report.same ( opened->dpi, 144u, "at that monitor's scale" );
	os::window_move ( opened, 100, 200 );
	report.same ( monitors_wait ( opened, os::event_kind::MONITOR_CHANGED ), 1, "and back onto the left" );
	os::window_peer_monitor_drop ( peer, "LATHE-LEFT" );
	os::window_peer_monitor_drop ( peer, "LATHE-RIGHT" );
	os::window_peer_work_area ( peer, nullptr );
	os::environment_set ( "QT_SCREEN_SCALE_FACTORS", had ? kept.get ( ) : nullptr );
	monitors_wait ( opened, os::event_kind::MONITORS_CHANGED );
	monitors_wait ( opened, os::event_kind::MONITORS_CHANGED );
	os::monitors_list ( found );
	report.same ( found.count ( ), before, "the screen has its own monitors back" );
	report.expect ( !monitors_named ( found, "LATHE-LEFT" ) && !monitors_named ( found, "LATHE-RIGHT" ), "with the test's ones gone" );
	os::window_peer_stop ( peer );
	os::window_close ( opened );

}

void tests::monitors_tests ( suite& into ) {

	into.add ( "monitors_pick_the_nearest_and_clip_work_areas", monitors_pick_the_nearest_and_clip_work_areas );
	into.add ( "wayland_monitors_list_every_output", wayland_monitors_list_every_output );
	into.add ( "x11_monitors_come_from_randr_with_work_areas_and_scales", x11_monitors_come_from_randr_with_work_areas_and_scales );

}
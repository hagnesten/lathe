#include "tests/window_icon_tests/window_icon_tests.h"
#include "tests/window_tests/window_tests.h"
#include "os/window/window_null/window_null.h"
#include "os/window/window_peer/window_peer.h"
#include "stock/strings/text/text.h"

void tests::window_icon_pixels ( stock::list < uint32_t >& out, int32_t size, uint32_t seed ) {

	out.clear ( );

	for ( int32_t i = 0; i < size * size; i++ )
		out.push ( 0xFF000000u | ( ( static_cast < uint32_t > ( i ) + seed ) * 2654435761u & 0x00FFFFFFu ) );

	out [ 0 ] = WINDOW_ICON_TESTS_SEE_THROUGH;

}

void tests::wayland_window_shows_its_icon ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe icon", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < uint32_t > big;
		stock::list < uint32_t > small;
		stock::list < uint32_t > shown;
		int32_t size = 0;
		int32_t wrong = 0;

		window_icon_pixels ( big, WINDOW_ICON_TESTS_BIG, 1 );
		window_icon_pixels ( small, WINDOW_ICON_TESTS_SMALL, 7 );
		os::window_null_settle ( );
		report.expect ( os::window_set_icon ( opened, big.data ( ), WINDOW_ICON_TESTS_BIG, small.data ( ), WINDOW_ICON_TESTS_SMALL ), "the icon goes to the compositor through xdg_toplevel_icon_v1" );
		os::window_null_settle ( );
		report.expect ( os::window_null_icon ( opened, shown, size ) && size == WINDOW_ICON_TESTS_BIG && shown.count ( ) == big.count ( ), "the compositor takes the larger of its two pictures" );

		for ( int32_t i = 1; i < shown.count ( ) && i < big.count ( ); i++ )
			wrong += shown [ i ] != big [ i ] ? 1 : 0;

		report.same ( wrong, 0, "every opaque pixel arrives as it was" );
		report.expect ( !shown.empty ( ) && shown [ 0 ] == WINDOW_ICON_TESTS_PREMULTIPLIED, "and a see-through one is premultiplied by its alpha, as Wayland buffers are" );
		os::window_hide ( opened );
		os::window_null_settle ( );
		os::window_show ( opened, false );
		os::window_null_settle ( );
		report.expect ( os::window_null_icon ( opened, shown, size ) && size == WINDOW_ICON_TESTS_BIG, "a window shown again keeps its icon" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::wayland_window_without_icons_says_so ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	report.expect ( os::window_null_hide ( WINDOW_NULL_NO_ICONS ), "the null compositor leaves out xdg_toplevel_icon_v1" );

	os::window* opened = window_null_open ( "Lathe no icon", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < uint32_t > big;
		stock::list < uint32_t > shown;
		int32_t size = 0;

		window_icon_pixels ( big, WINDOW_ICON_TESTS_BIG, 3 );
		report.expect ( !os::window_set_icon ( opened, big.data ( ), WINDOW_ICON_TESTS_BIG, nullptr, 0 ), "without the protocol setting an icon says it did not, and the desktop file's icon stands" );
		os::window_null_settle ( );
		report.expect ( !os::window_null_icon ( opened, shown, size ), "and the compositor has none from Lathe" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::x11_window_carries_its_icon ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );
	os::window_peer peer;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	if ( !os::window_peer_start ( peer ) ) {

		os::window_close ( opened );
		report.skip ( "_NET_WM_ICON is read by other programs only through an X server, and this window is not on one" );

		return;

	}

	stock::list < uint32_t > big;
	stock::list < uint32_t > small;
	stock::list < uint32_t > read;
	int32_t wrong = 0;

	window_icon_pixels ( big, WINDOW_ICON_TESTS_BIG, 5 );
	window_icon_pixels ( small, WINDOW_ICON_TESTS_SMALL, 9 );
	report.expect ( os::window_set_icon ( opened, big.data ( ), WINDOW_ICON_TESTS_BIG, small.data ( ), WINDOW_ICON_TESTS_SMALL ), "the icon is set" );
	report.expect ( os::window_peer_icon ( peer, opened, read ), "another program, a taskbar say, reads _NET_WM_ICON" );
	report.expect ( read.count ( ) == 4 + big.count ( ) + small.count ( ) && read [ 0 ] == WINDOW_ICON_TESTS_BIG && read [ 1 ] == WINDOW_ICON_TESTS_BIG, "it holds both pictures, the larger first, each after its width and height" );

	for ( int32_t i = 0; i < big.count ( ) && i + 2 < read.count ( ); i++ )
		wrong += read [ i + 2 ] != big [ i ] ? 1 : 0;

	for ( int32_t i = 0; i < small.count ( ) && big.count ( ) + 4 + i < read.count ( ); i++ )
		wrong += read [ big.count ( ) + 4 + i ] != small [ i ] ? 1 : 0;

	report.same ( wrong, 0, "with every pixel as it was, alpha kept straight as X wants" );
	os::window_peer_stop ( peer );
	os::window_close ( opened );

}

void tests::window_icon_tests ( suite& into ) {

	into.add ( "wayland_window_shows_its_icon", wayland_window_shows_its_icon );
	into.add ( "wayland_window_without_icons_says_so", wayland_window_without_icons_says_so );
	into.add ( "x11_window_carries_its_icon", x11_window_carries_its_icon );

}
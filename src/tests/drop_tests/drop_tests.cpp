#include "tests/drop_tests/drop_tests.h"
#include "tests/window_tests/window_tests.h"
#include "os/window/drop_paths/drop_paths.h"
#include "os/window/window_null/window_null.h"
#include "os/window/window_peer/window_peer.h"
#include "os/process/spawn/spawn.h"
#include "os/time/clock/clock.h"
#include "tests/second_program/second_program.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

tests::drop_seen tests::drop_events ( const os::window* on, bool settle ) {

	drop_seen seen;
	os::event got;
	stock::list < stock::text > texts;

	if ( settle ) {

		os::window_null_settle ( );
		os::window_null_settle ( );

	}

	os::window_pump ( );

	while ( os::event_next ( got ) ) {

		if ( got.from != on || got.kind != os::event_kind::FILES_DROPPED )
			continue;

		seen.drops++;
		seen.x = got.x;
		seen.y = got.y;
		os::event_texts ( got, seen.paths );

	}

	return seen;

}

void tests::drop_paths_come_from_uri_lists ( check& report ) {

	stock::list < stock::text > got;
	const char list [ ] = "# a comment\r\nfile:///home/ada/My%20Pictures/rock%2Epng\r\nfile://localhost/tmp/trees\r\nfile://lathe-host/srv/shared.wav\r\nfile://elsewhere/srv/far.wav\r\nhttp://example.com/a.png\r\nfile:/opt/caf%C3%A9.txt\r\n\r\n  file:///tmp/spaced  \r\nfile:///tmp/cut%zz\r\nfile:///tmp/nul%00x\r\nfile:///tmp/cut%2\r\nfile:///tmp/a%23b?query#part\r\nFILE:///tmp/LOUD";
	const char ended [ ] = "file:///a\nfile:///b\0file:///c";

	report.same ( os::drop_paths ( list, static_cast < int32_t > ( sizeof ( list ) ) - 1, "lathe-host", got ), 7, "seven of the lines are local files" );

	if ( got.count ( ) == 7 ) {

		report.same ( got [ 0 ], "/home/ada/My Pictures/rock.png", "escaped letters are decoded" );
		report.same ( got [ 1 ], "/tmp/trees", "localhost is this machine" );
		report.same ( got [ 2 ], "/srv/shared.wav", "and so is this machine's own name" );
		report.same ( got [ 3 ], "/opt/caf\xC3\xA9.txt", "file: with one slash is read too, and escaped UTF-8 comes out as UTF-8" );
		report.same ( got [ 4 ], "/tmp/spaced", "spaces around a line are dropped" );
		report.same ( got [ 5 ], "/tmp/a#b", "an escaped # stays in the name, and a query or fragment is cut" );
		report.same ( got [ 6 ], "/tmp/LOUD", "the scheme is read in any case, and a last line without an end counts" );

	}

	report.same ( os::drop_paths ( ended, static_cast < int32_t > ( sizeof ( ended ) ) - 1, nullptr, got ), 2, "lines may end with a line feed alone, and a zero ends the list" );
	report.expect ( got.count ( ) == 2 && got [ 0 ] == "/a" && got [ 1 ] == "/b", "with each path whole" );
	report.same ( os::drop_paths ( "file://lathe-host/x", 19, nullptr, got ), 0, "without a machine name only an empty host or localhost is this machine" );
	report.same ( os::drop_paths ( "", 0, "lathe-host", got ), 0, "an empty list has no files" );
	report.same ( os::drop_paths ( nullptr, 10, "lathe-host", got ), 0, "and no list has none" );

}

void tests::wayland_files_dropped_from_another_program ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe drop", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		const char* uris = "file:///tmp/lathe%20drop/rock.png\r\nfile:///tmp/lathe%20drop/trees\r\n";
		os::window_null_dragged state;
		drop_seen seen;

		drop_events ( opened, true );
		report.expect ( os::window_null_drag ( opened, 30, 40, uris, WINDOW_NULL_URIS | WINDOW_NULL_TEXT, WINDOW_NULL_COPY | WINDOW_NULL_MOVE ), "another program drags two files over the window" );
		seen = drop_events ( opened, true );
		report.same ( seen.drops, 0, "nothing is dropped while they are only over it" );
		report.expect ( os::window_null_drag_state ( state ) && state.answered && state.accepted == "text/uri-list", "the window takes them as a list of files" );
		report.expect ( state.actions == WINDOW_NULL_COPY && state.action == WINDOW_NULL_COPY, "and asks to copy them, not move them" );
		os::window_null_drag_step ( opened, WINDOW_NULL_DRAG_MOVE, 50, 60 );
		drop_events ( opened, true );
		os::window_null_drag_step ( opened, WINDOW_NULL_DROP, 0, 0 );
		seen = drop_events ( opened, true );
		report.same ( seen.drops, 1, "dropping them is one files dropped event, as on Windows" );
		report.expect ( seen.x == 50 && seen.y == 60, "where the pointer let go" );
		report.expect ( seen.paths.count ( ) == 2 && seen.paths [ 0 ] == "/tmp/lathe drop/rock.png" && seen.paths [ 1 ] == "/tmp/lathe drop/trees", "carrying each file's path" );
		report.expect ( os::window_null_drag_state ( state ) && state.receives == 1 && state.finished && state.gone, "the list is read once, the drop is finished and the offer let go" );
		report.expect ( os::window_null_drag ( opened, 10, 10, "just words", WINDOW_NULL_TEXT, WINDOW_NULL_COPY ), "another program drags only text over the window" );
		drop_events ( opened, true );
		report.expect ( os::window_null_drag_state ( state ) && state.answered && state.accepted.empty ( ) && state.action == 0, "which the window refuses" );
		os::window_null_drag_step ( opened, WINDOW_NULL_DRAG_LEAVE, 0, 0 );
		seen = drop_events ( opened, true );
		report.expect ( seen.drops == 0 && os::window_null_drag_state ( state ) && state.gone && !state.finished && state.receives == 0, "and when the drag leaves nothing is dropped and the offer is let go" );
		os::window_null_drag ( opened, 10, 10, "file:///tmp/kde%20list", WINDOW_NULL_KDE_URIS | WINDOW_NULL_URIS, WINDOW_NULL_MOVE );
		drop_events ( opened, true );
		report.expect ( os::window_null_drag_state ( state ) && state.accepted == "text/uri-list" && state.action == 0, "a program that will only move files is refused the move" );
		os::window_null_drag_step ( opened, WINDOW_NULL_DRAG_LEAVE, 0, 0 );
		drop_events ( opened, true );
		os::window_null_drag ( opened, 10, 10, "http://example.com/a.png\r\n", WINDOW_NULL_URIS, WINDOW_NULL_COPY );
		drop_events ( opened, true );
		os::window_null_drag_step ( opened, WINDOW_NULL_DROP, 0, 0 );
		seen = drop_events ( opened, true );
		report.expect ( seen.drops == 0 && os::window_null_drag_state ( state ) && state.receives == 1 && state.finished, "a list with no local files drops nothing, but the drop is still finished" );
		os::window_null_drag ( opened, 10, 10, uris, WINDOW_NULL_URIS, WINDOW_NULL_COPY );
		os::window_null_drag_step ( opened, WINDOW_NULL_DROP, 0, 0 );
		seen = drop_events ( opened, true );
		report.expect ( seen.drops == 0 && os::window_null_drag_state ( state ) && state.receives == 0 && state.gone, "files let go before the window has answered are a cancelled drag, which drops nothing" );
		os::window_null_scale ( 180, 2 );
		drop_events ( opened, true );
		os::window_null_drag ( opened, 20, 10, "file:///tmp/scaled", WINDOW_NULL_URIS, WINDOW_NULL_COPY );
		drop_events ( opened, true );
		os::window_null_drag_step ( opened, WINDOW_NULL_DROP, 0, 0 );
		seen = drop_events ( opened, true );
		report.expect ( seen.drops == 1 && seen.x == 30 && seen.y == 15 && seen.paths.count ( ) == 1 && seen.paths [ 0 ] == "/tmp/scaled", "at 150 percent the drop point is in the window's own pixels" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::x11_files_dropped_from_another_program ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );
	os::window_peer peer;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	if ( !os::window_peer_start ( peer ) ) {

		os::window_close ( opened );
		report.skip ( "another program drags files with XDND only through an X server, and this window is not on one" );

		return;

	}

	stock::text uris ( "file:///tmp/lathe%20drop/rock.png\r\nfile:///tmp/lathe%20drop/trees\r\n" );
	drop_seen seen;

	drop_events ( opened, false );
	report.expect ( os::window_peer_drag ( peer, opened, opened->x + 30, opened->y + 20, uris, 1, true ) && os::window_peer_drag_wait ( peer ), "another program drags two files onto the window with XDND and drops them" );
	report.expect ( peer.drag_status && peer.drag_accepted && peer.drag_action == peer.drag_copy, "the window says it takes them, as a copy" );
	report.expect ( peer.drag_finished && peer.drag_success && peer.drag_done_action == peer.drag_copy && peer.drag_asked == 1, "reads the list once and finishes the drop" );
	seen = drop_events ( opened, false );
	report.same ( seen.drops, 1, "the drop is one files dropped event, as on Windows" );
	report.expect ( seen.x == 30 && seen.y == 20, "where the pointer let go, in the window's pixels" );
	report.expect ( seen.paths.count ( ) == 2 && seen.paths [ 0 ] == "/tmp/lathe drop/rock.png" && seen.paths [ 1 ] == "/tmp/lathe drop/trees", "carrying each file's path" );
	report.expect ( os::window_peer_drag ( peer, opened, opened->x + 5, opened->y + 6, uris, 4, true ) && os::window_peer_drag_wait ( peer ) && peer.drag_accepted && peer.drag_success, "a program offering more than three kinds lists them in XdndTypeList, and the files still come" );
	seen = drop_events ( opened, false );
	report.expect ( seen.drops == 1 && seen.x == 5 && seen.y == 6, "at that drop's point" );
	report.expect ( os::window_peer_drag ( peer, opened, opened->x + 5, opened->y + 6, stock::text ( "just words" ), 0, true ) && os::window_peer_drag_wait ( peer ), "a drag of text only is dropped" );
	report.expect ( peer.drag_status && !peer.drag_accepted && peer.drag_finished && !peer.drag_success && peer.drag_asked == 0, "the window refuses it and says the drop failed" );
	report.expect ( os::window_peer_drag ( peer, opened, opened->x + 5, opened->y + 6, uris, 1, false ) && os::window_peer_drag_wait ( peer ) && peer.drag_accepted && !peer.drag_finished, "files dragged over and away again" );
	seen = drop_events ( opened, false );
	report.same ( seen.drops, 0, "drop nothing" );
	os::window_peer_stop ( peer );
	os::window_close ( opened );

}

tests::drop_seen tests::drop_wait ( const os::window* on, int32_t wanted ) {

	drop_seen seen;
	int64_t until = os::clock_now ( ) + DROP_TESTS_WAIT;

	while ( seen.drops < wanted && os::clock_now ( ) < until ) {

		drop_seen more = drop_events ( on, false );

		if ( more.drops > 0 ) {

			more.drops += seen.drops;
			seen = more;

		}

		if ( seen.drops < wanted )
			os::clock_rest ( SECOND_PROGRAM_TICK );

	}

	return seen;

}

bool tests::drop_from_another_program ( const os::window* to, int32_t x, int32_t y, bool wide, const char* const* paths, int32_t count ) {

	os::spawn_settings settings = second_settings ( "drop", stock::text ( ) );
	uintptr_t handle = reinterpret_cast < uintptr_t > ( os::window_native_handle ( to ).handle );
	stock::text output;
	uint32_t id = 0;

	settings.arguments.push ( stock::text ( stock::writer ( ).natural ( handle ).get ( ) ) );
	settings.arguments.push ( stock::text ( stock::writer ( ).number ( x ).get ( ) ) );
	settings.arguments.push ( stock::text ( stock::writer ( ).number ( y ).get ( ) ) );
	settings.arguments.push ( stock::text ( wide ? "wide" : "ansi" ) );

	for ( int32_t i = 0; i < count; i++ )
		settings.arguments.push ( stock::text ( paths [ i ] ) );

	return second_run ( settings, output, id );

}

void tests::windows_files_dropped_from_another_program ( check& report ) {

#if defined ( _WIN32 )

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	const char* named [ 2 ] = { "C:\\lathe drop\\rock \xC3\xA9t\xC3\xA9.png", "C:\\lathe drop\\\xE6\xBC\xA2\xE5\xAD\x97 trees \xF0\x9F\x8C\xB2" };
	const char* older [ 1 ] = { "C:\\lathe drop\\old program.txt" };
	drop_seen seen;

	drop_events ( opened, false );
	report.expect ( drop_from_another_program ( opened, 30, 20, true, named, 2 ), "another program drops two files on the window with WM_DROPFILES" );
	seen = drop_wait ( opened, 1 );
	report.same ( seen.drops, 1, "the drop is one files dropped event" );
	report.expect ( seen.x == 30 && seen.y == 20, "at the point the drop gave, in the window's pixels" );
	report.expect ( seen.paths.count ( ) == 2 && seen.paths [ 0 ] == named [ 0 ] && seen.paths [ 1 ] == named [ 1 ], "carrying each path whole as UTF-8, accents, kanji and an emoji included" );
	report.expect ( drop_from_another_program ( opened, 5, 6, false, older, 1 ), "an older program drops a list of ANSI paths" );
	seen = drop_wait ( opened, 1 );
	report.expect ( seen.drops == 1 && seen.x == 5 && seen.y == 6 && seen.paths.count ( ) == 1 && seen.paths [ 0 ] == older [ 0 ], "and the window reads that list too" );
	report.expect ( drop_from_another_program ( opened, 5, 6, true, named, 0 ), "a program drops an empty list" );
	os::clock_rest ( SECOND_PROGRAM_TICK * 25 );
	report.same ( drop_events ( opened, false ).drops, 0, "which drops nothing" );
	os::window_close ( opened );

#else

	report.skip ( "WM_DROPFILES is Windows'; Linux drops are proven by the X11 and Wayland tests" );

#endif

}

void tests::drop_tests ( suite& into ) {

	into.add ( "drop_paths_come_from_uri_lists", drop_paths_come_from_uri_lists );
	into.add ( "windows_files_dropped_from_another_program", windows_files_dropped_from_another_program );
	into.add ( "wayland_files_dropped_from_another_program", wayland_files_dropped_from_another_program );
	into.add ( "x11_files_dropped_from_another_program", x11_files_dropped_from_another_program );

}
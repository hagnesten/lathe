#include "tests/clipboard_tests/clipboard_tests.h"
#include "tests/window_tests/window_tests.h"
#include "os/window/clipboard/clipboard.h"
#include "os/window/window_null/window_null.h"
#include "os/window/window_peer/window_peer.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

void tests::wayland_clipboard_copies_and_pastes_with_other_programs ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe clipboard", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < os::event > got;
		stock::list < stock::text > texts;
		stock::list < stock::text > kinds;
		stock::text read;
		stock::text pasted;
		stock::text copied ( "Lathe \xC3\xA9t\xC3\xA9 copy\nline two" );

		os::window_null_key ( opened, os::key::A, true );
		os::window_null_key ( opened, os::key::A, false );
		window_null_events ( got, texts );
		report.expect ( os::clipboard_write ( opened, copied ), "text is copied" );
		os::window_null_settle ( );
		report.expect ( os::window_null_selection_kinds ( kinds ) && kinds.count ( ) == 5 && kinds [ 0 ] == "text/plain;charset=utf-8" && kinds.has ( stock::text ( "UTF8_STRING" ) ) && kinds.has ( stock::text ( "STRING" ) ), "the copy is offered to other programs as UTF-8 text first, under each name programs ask for" );
		report.expect ( os::window_null_paste_text ( "text/plain;charset=utf-8", pasted ) && pasted == copied, "another program pastes it whole" );
		report.expect ( os::window_null_paste_text ( "UTF8_STRING", pasted ) && pasted == copied, "by its X name too" );
		report.expect ( os::window_null_paste_text ( "STRING", pasted ) && pasted == "Lathe \xE9t\xE9 copy\nline two", "and as Latin-1 when it asks for a plain STRING" );
		report.expect ( os::clipboard_read ( opened, read ) && read == copied, "Lathe reads its own copy back" );
		os::window_null_select_text ( "from elsewhere \xE2\x9C\x93", 1u );
		os::window_null_settle ( );
		report.expect ( os::clipboard_read ( opened, read ) && read == "from elsewhere \xE2\x9C\x93", "Lathe pastes what another program copied" );
		os::window_null_select_text ( "caf\xE9", 1u << 4 );
		os::window_null_settle ( );
		report.expect ( os::clipboard_read ( opened, read ) && read == "caf\xC3\xA9", "Latin-1 text is taken when nothing better is offered" );
		os::window_null_select_text ( "plain words", 1u << 2 );
		os::window_null_settle ( );
		report.expect ( os::clipboard_read ( opened, read ) && read == "plain words", "and plain text/plain too" );
		os::window_null_select_text ( "", 0u );
		os::window_null_settle ( );
		report.expect ( !os::clipboard_read ( opened, read ) && read.empty ( ), "a copy with no text in it pastes nothing, not Lathe's older copy" );
		report.expect ( os::clipboard_write ( opened, stock::text ( "again" ) ), "Lathe copies again" );
		os::window_null_settle ( );
		report.expect ( os::window_null_paste_text ( "text/plain", pasted ) && pasted == "again", "and other programs see the new copy" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::clipboard_long_text ( stock::text& out, int32_t size ) {

	stock::writer made;

	for ( int32_t line = 0; made.size ( ) < size; line++ )
		made.add ( "line " ).number ( line ).add ( " \xC3\xA9t\xC3\xA9 of a long copy\n" );

	out = stock::text ( made.get ( ), made.size ( ) );

}

void tests::x11_clipboard_copies_and_pastes_with_other_programs ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );
	os::window_peer peer;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	if ( !os::window_peer_start ( peer ) ) {

		os::window_close ( opened );
		report.skip ( "another program shares the clipboard only through an X server, and this window is not on one" );

		return;

	}

	stock::text copied ( "Lathe \xC3\xA9t\xC3\xA9 copy\nline two" );
	stock::text long_copy;
	stock::text read;
	stock::text pasted;

	clipboard_long_text ( long_copy, CLIPBOARD_TESTS_LONG );
	report.expect ( os::clipboard_write ( opened, copied ), "text is copied" );
	report.expect ( os::window_peer_offers_text ( peer ), "another program sees it offered as UTF8_STRING and STRING" );
	report.expect ( os::window_peer_paste ( peer, WINDOW_PEER_UTF8, pasted ) && pasted == copied, "and pastes it whole as UTF-8" );
	report.expect ( os::window_peer_paste ( peer, WINDOW_PEER_STRING, pasted ) && pasted == copied, "or as Latin-1 when it asks for a plain STRING" );
	report.expect ( os::clipboard_read ( opened, read ) && read == copied, "Lathe reads its own copy back" );
	report.expect ( os::clipboard_write ( opened, long_copy ), "a copy larger than one X request is made" );
	report.expect ( os::window_peer_paste ( peer, WINDOW_PEER_UTF8, pasted ) && pasted == long_copy, "and another program gets it whole, in pieces" );
	report.expect ( os::window_peer_copy ( peer, stock::text ( "from elsewhere \xE2\x9C\x93" ), WINDOW_PEER_UTF8 | WINDOW_PEER_STRING ), "another program copies" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "from elsewhere \xE2\x9C\x93", "and Lathe pastes it" );
	report.expect ( os::window_peer_copy ( peer, stock::text ( "caf\xC3\xA9" ), WINDOW_PEER_STRING ), "a program that only gives Latin-1 copies" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "caf\xC3\xA9", "and Lathe falls back to STRING for it" );
	report.expect ( os::window_peer_copy ( peer, long_copy, WINDOW_PEER_UTF8 ), "another program copies a long text" );
	report.expect ( os::clipboard_read ( opened, read ) && read == long_copy, "and Lathe pastes all of it, in pieces" );
	report.expect ( os::clipboard_write ( opened, stock::text ( "again" ) ), "Lathe copies again" );
	report.expect ( os::window_peer_paste ( peer, WINDOW_PEER_UTF8, pasted ) && pasted == "again", "and the other program sees the new copy" );
	os::window_peer_stop ( peer );
	os::window_close ( opened );

}

void tests::wayland_primary_selection_is_shared_with_other_programs ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe selection", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		stock::list < os::event > got;
		stock::list < stock::text > texts;
		stock::list < stock::text > kinds;
		stock::text read;
		stock::text pasted;
		stock::text picked ( "picked \xC3\xA9t\xC3\xA9 words" );

		os::window_null_key ( opened, os::key::A, true );
		os::window_null_key ( opened, os::key::A, false );
		window_null_events ( got, texts );
		report.expect ( !os::clipboard_read_selection ( opened, read ) && read.empty ( ), "with nothing selected anywhere a middle click pastes nothing" );
		report.expect ( os::clipboard_select ( opened, picked ), "selecting text in Lathe makes it the primary selection" );
		os::window_null_settle ( );
		report.expect ( os::window_null_primary_kinds ( kinds ) && kinds.count ( ) == 5 && kinds [ 0 ] == "text/plain;charset=utf-8" && kinds.has ( stock::text ( "STRING" ) ), "offered through zwp_primary_selection_v1 under each text name" );
		report.expect ( os::window_null_paste_primary ( "text/plain;charset=utf-8", pasted ) && pasted == picked, "another program's middle click pastes it whole" );
		report.expect ( os::window_null_paste_primary ( "STRING", pasted ) && pasted == "picked \xE9t\xE9 words", "or as Latin-1" );
		report.expect ( os::clipboard_read_selection ( opened, read ) && read == picked, "Lathe's own middle click pastes it too" );
		report.expect ( !os::window_null_selection_kinds ( kinds ), "and the clipboard is not touched by a selection" );
		os::window_null_select_primary ( "chosen elsewhere \xE2\x9C\x93", 1u );
		os::window_null_settle ( );
		report.expect ( os::clipboard_read_selection ( opened, read ) && read == "chosen elsewhere \xE2\x9C\x93", "text selected in another program is what Lathe's middle click pastes" );
		report.expect ( !os::clipboard_read ( opened, read ), "while the clipboard stays empty" );
		os::window_null_select_primary ( "", 0u );
		os::window_null_settle ( );
		report.expect ( !os::clipboard_read_selection ( opened, read ), "a selection with no text in it pastes nothing" );
		report.expect ( os::clipboard_select ( opened, stock::text ( "again" ) ) && os::window_null_settle ( ) && os::window_null_paste_primary ( "text/plain", pasted ) && pasted == "again", "selecting in Lathe again takes the selection back" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::x11_primary_selection_is_shared_with_other_programs ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );
	os::window_peer peer;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	if ( !os::window_peer_start ( peer ) ) {

		os::window_close ( opened );
		report.skip ( "another program shares the PRIMARY selection only through an X server, and this window is not on one" );

		return;

	}

	stock::text picked ( "picked \xC3\xA9t\xC3\xA9 words" );
	stock::text long_pick;
	stock::text read;
	stock::text pasted;

	clipboard_long_text ( long_pick, CLIPBOARD_TESTS_LONG );
	peer.primary = true;
	report.expect ( os::clipboard_select ( opened, picked ), "selecting text in Lathe owns PRIMARY" );
	report.expect ( os::window_peer_paste ( peer, WINDOW_PEER_UTF8, pasted ) && pasted == picked, "another program's middle click pastes it as UTF-8" );
	report.expect ( os::window_peer_paste ( peer, WINDOW_PEER_STRING, pasted ) && pasted == picked, "or as Latin-1" );
	report.expect ( os::clipboard_read_selection ( opened, read ) && read == picked, "Lathe's own middle click pastes it" );
	report.expect ( os::clipboard_select ( opened, long_pick ) && os::window_peer_paste ( peer, WINDOW_PEER_UTF8, pasted ) && pasted == long_pick, "a selection larger than one X request goes over in pieces" );
	peer.primary = false;
	report.expect ( !os::window_peer_paste ( peer, WINDOW_PEER_UTF8, pasted ), "and CLIPBOARD is left alone" );
	peer.primary = true;
	report.expect ( os::window_peer_copy ( peer, stock::text ( "chosen elsewhere \xE2\x9C\x93" ), WINDOW_PEER_UTF8 | WINDOW_PEER_STRING ), "another program selects text" );
	report.expect ( os::clipboard_read_selection ( opened, read ) && read == "chosen elsewhere \xE2\x9C\x93", "and Lathe's middle click pastes it" );
	report.expect ( !os::clipboard_read ( opened, read ) || read != "chosen elsewhere \xE2\x9C\x93", "without it reaching the clipboard" );
	report.expect ( os::clipboard_select ( opened, stock::text ( "again" ) ) && os::window_peer_paste ( peer, WINDOW_PEER_UTF8, pasted ) && pasted == "again", "selecting in Lathe again takes PRIMARY back" );
	os::window_peer_stop ( peer );
	os::window_close ( opened );

}

void tests::clipboard_tests ( suite& into ) {

	into.add ( "wayland_clipboard_copies_and_pastes_with_other_programs", wayland_clipboard_copies_and_pastes_with_other_programs );
	into.add ( "x11_clipboard_copies_and_pastes_with_other_programs", x11_clipboard_copies_and_pastes_with_other_programs );
	into.add ( "wayland_primary_selection_is_shared_with_other_programs", wayland_primary_selection_is_shared_with_other_programs );
	into.add ( "x11_primary_selection_is_shared_with_other_programs", x11_primary_selection_is_shared_with_other_programs );

}
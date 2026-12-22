#include "tests/clipboard_tests/clipboard_tests.h"
#include "tests/window_tests/window_tests.h"
#include "tests/second_program/second_program.h"
#include "os/window/clipboard/clipboard.h"
#include "os/process/spawn/spawn.h"
#include "os/time/clock/clock.h"
#include "os/window/window_null/window_null.h"
#include "os/window/window_peer/window_peer.h"
#include "os/linux/x11_selection/x11_selection.h"
#include "os/linux/kernel/kernel.h"
#include "stock/memory/bytes/bytes.h"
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
		os::clipboard_watch ( opened, true );
		clipboard_changes ( opened );
		os::window_null_select_text ( "from elsewhere \xE2\x9C\x93", 1u );
		os::window_null_settle ( );
		report.expect ( clipboard_changes_wait ( opened ) == 1, "a window watching the clipboard hears the new selection once" );
		report.expect ( os::clipboard_read ( opened, read ) && read == "from elsewhere \xE2\x9C\x93", "Lathe pastes what another program copied" );
		os::clipboard_watch ( opened, false );
		os::window_null_select_text ( "unheard", 1u );
		os::window_null_settle ( );
		report.same ( clipboard_changes ( opened ), 0, "and nothing once it stops watching" );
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
	os::clipboard_watch ( opened, true );
	clipboard_changes ( opened );
	report.expect ( os::window_peer_copy ( peer, stock::text ( "from elsewhere \xE2\x9C\x93" ), WINDOW_PEER_UTF8 | WINDOW_PEER_STRING ), "another program copies" );
	report.expect ( clipboard_changes_wait ( opened ) >= 1, "a window watching the clipboard hears it through XFixes" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "from elsewhere \xE2\x9C\x93", "and Lathe pastes it" );
	os::clipboard_watch ( opened, false );
	report.expect ( os::window_peer_copy ( peer, stock::text ( "caf\xC3\xA9" ), WINDOW_PEER_STRING ), "a program that only gives Latin-1 copies" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "caf\xC3\xA9", "and Lathe falls back to STRING for it" );
	report.expect ( os::window_peer_copy ( peer, long_copy, WINDOW_PEER_UTF8 ), "another program copies a long text" );
	report.expect ( os::clipboard_read ( opened, read ) && read == long_copy, "and Lathe pastes all of it, in pieces" );
	report.expect ( os::clipboard_write ( opened, stock::text ( "again" ) ), "Lathe copies again" );
	report.expect ( os::window_peer_paste ( peer, WINDOW_PEER_UTF8, pasted ) && pasted == "again", "and the other program sees the new copy" );
	os::window_peer_stop ( peer );
	os::window_close ( opened );

}

void tests::x11_clipboard_waits_for_slow_programs ( check& report ) {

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

	stock::text read;

	peer.slow = 800000000ll;
	report.expect ( os::window_peer_copy ( peer, stock::text ( "slow words" ), WINDOW_PEER_UTF8 ), "a program that takes most of a second to answer copies" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "slow words", "and Lathe waits for it" );

	int64_t patience = os::window_peer_patience ( 100000000ll );

	peer.slow = 300000000ll;
	report.expect ( os::window_peer_copy ( peer, stock::text ( "late words" ), WINDOW_PEER_UTF8 ), "a program slower than Lathe waits copies" );
	report.expect ( !os::clipboard_read ( opened, read ) && read.empty ( ), "a paste gives up on it" );

	int64_t until = os::clock_now ( ) + CLIPBOARD_TESTS_WAIT * 5;

	while ( peer.answered.load ( ) < 2 && os::clock_now ( ) < until )
		os::clock_rest ( 2000000ll );

	os::window_peer_patience ( patience );
	peer.slow = 0;
	report.expect ( peer.answered.load ( ) == 2 && os::window_peer_copy ( peer, stock::text ( "fresh words" ), WINDOW_PEER_UTF8 ), "its answers come too late, and it copies again" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "fresh words", "the late answers are not taken for the new one" );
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

void tests::x11_events_behind_a_reply_are_heard_at_once ( check& report ) {

#if defined ( __linux__ )

	int32_t ends [ 2 ] = { -1, -1 };
	uint8_t sent [ 2 * X11_EVENT_SIZE ] = { };
	uint32_t window = CLIPBOARD_TESTS_WINDOW;
	uint32_t property = CLIPBOARD_TESTS_PROPERTY;
	stock::list < uint8_t > reply;
	os::x11_link link;

	if ( !report.expect ( os::linux_call ( LINUX_CALL_PIPE2, ends, LINUX_O_NONBLOCK ) == 0, "a pipe stands in for the X server" ) )
		return;

	link.socket = ends [ 0 ];
	sent [ 0 ] = X11_REPLY;
	sent [ 2 ] = CLIPBOARD_TESTS_SEQUENCE;
	sent [ X11_EVENT_SIZE ] = X11_PROPERTY_NOTIFY;
	stock::bytes_copy ( sent + X11_EVENT_SIZE + 4, &window, 4 );
	stock::bytes_copy ( sent + X11_EVENT_SIZE + 8, &property, 4 );
	sent [ X11_EVENT_SIZE + 16 ] = X11_PROPERTY_NEW;
	report.expect ( os::linux_call ( LINUX_CALL_WRITE, ends [ 1 ], sent, sizeof ( sent ) ) == static_cast < int64_t > ( sizeof ( sent ) ), "it sends a reply and an event in one piece" );
	report.expect ( os::x11_reply ( link, CLIPBOARD_TESTS_SEQUENCE, reply ) && reply.count ( ) == X11_EVENT_SIZE, "the reply is read" );

	int64_t from = os::clock_now ( );
	bool heard = os::x11_property_wait ( link, window, property, X11_PROPERTY_NEW, CLIPBOARD_TESTS_WAIT * 5 );

	report.expect ( heard && os::clock_now ( ) - from < CLIPBOARD_TESTS_WAIT, "and the event behind it is heard without waiting for the server to send more" );
	os::x11_disconnect ( link );
	os::linux_call ( LINUX_CALL_CLOSE, ends [ 1 ] );

#else

	report.skip ( "X events reach only the Linux window layer" );

#endif

}

void tests::clipboard_narrow_text_follows_its_code_page ( check& report ) {

#if defined ( _WIN32 )

	report.expect ( os::clipboard_from_narrow ( "caf\xE9 \x80 r\xE9sum\xE9", 13, 1252 ) == "caf\xC3\xA9 \xE2\x82\xAC r\xC3\xA9sum\xC3\xA9", "code page 1252 gives accents and the euro" );
	report.expect ( os::clipboard_from_narrow ( "\x8A\xBF\x8E\x9A", 4, 932 ) == "\xE6\xBC\xA2\xE5\xAD\x97", "code page 932 gives Shift-JIS kanji" );
	report.expect ( os::clipboard_from_narrow ( "\xD0\xEF\xF0", 3, 1251 ) == "\xD0\xA0\xD0\xBF\xD1\x80", "code page 1251 gives Cyrillic" );
	report.expect ( os::clipboard_from_narrow ( "a\r\nb\rc", 6, 1252 ) == "a\nb\nc", "line ends come out plain" );

#else

	report.expect ( os::clipboard_from_narrow ( "caf\xE9", 4, 1252 ) == "caf\xC3\xA9", "narrow text is read as Latin-1, as X's STRING is" );

#endif

	report.expect ( os::clipboard_from_narrow ( nullptr, 4, 1252 ).empty ( ) && os::clipboard_from_narrow ( "abc", 0, 1252 ).empty ( ), "no bytes are no text" );

}

int32_t tests::clipboard_changes ( const os::window* on ) {

	os::event got;
	int32_t found = 0;

	os::window_pump ( );

	while ( os::event_next ( got ) )
		if ( got.from == on && got.kind == os::event_kind::CLIPBOARD_CHANGED )
			found++;

	return found;

}

int32_t tests::clipboard_changes_wait ( const os::window* on ) {

	int32_t found = 0;
	int64_t until = os::clock_now ( ) + CLIPBOARD_TESTS_WAIT;

	while ( found == 0 && os::clock_now ( ) < until ) {

		found += clipboard_changes ( on );

		if ( found == 0 )
			os::clock_rest ( 2000000ll );

	}

	return found;

}

bool tests::clipboard_units_are ( const stock::list < uint16_t >& units, const stock::text& words ) {

	stock::list < wchar_t > wide;

	os::clipboard_to_wide ( words, wide );

	if ( units.count ( ) + 1 != wide.count ( ) )
		return false;

	for ( int32_t i = 0; i < units.count ( ); i++ )
		if ( units [ i ] != static_cast < uint16_t > ( wide [ i ] ) )
			return false;

	return true;

}

bool tests::clipboard_second_paste ( const os::private_desk& desk, os::desk_pasted& out, stock::writer& said ) {

	stock::text output;
	uint32_t id = 0;
	bool ran = second_run ( second_settings ( "paste", desk.name ), output, id );

	said.add ( "pid " ).number ( id ).letter ( '\n' );

	return ran && second_pasted ( output, out ) && out.wide;

}

bool tests::clipboard_second_copy ( const os::private_desk& desk, const char* kind, const stock::text& words, const char* extra, stock::writer& said ) {

	os::spawn_settings settings = second_settings ( "copy", desk.name );
	stock::text output;
	uint32_t id = 0;

	settings.arguments.push ( stock::text ( kind ) );
	settings.arguments.push ( words );

	if ( extra )
		settings.arguments.push ( stock::text ( extra ) );

	bool ran = second_run ( settings, output, id );

	said.add ( "pid " ).number ( id ).letter ( '\n' );

	return ran;

}

void tests::clipboard_inside ( check& report, const os::private_desk& desk, stock::writer& said ) {

	stock::text where;

	report.expect ( os::private_desk_current ( where ) && where.find ( "WinSta0" ) < 0 && ( where.find ( "lathe-" ) == 0 || where.find ( "Service-" ) == 0 ) && where == desk.name, "the checks run on a desktop of their own in a window station of their own, or the logon session's service station where Windows allows no other, never in the user's WinSta0" );

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );

	if ( !report.expect ( opened != nullptr, "a hidden window opens on the private desktop" ) )
		return;

	stock::text copied ( "Lathe \xC3\xA9t\xC3\xA9 \xE6\xBC\xA2\xE5\xAD\x97 \xF0\x9F\x98\x80\nline two" );
	stock::text long_copy;
	stock::text read;
	os::desk_pasted pasted;

	clipboard_long_text ( long_copy, CLIPBOARD_TESTS_LONG );
	os::clipboard_watch ( opened, true );
	report.expect ( opened->clipboard_watched, "the window listens for clipboard changes" );
	clipboard_changes ( opened );
	report.expect ( !os::clipboard_read ( opened, read ) && read.empty ( ), "Lathe pastes nothing from the emptied clipboard" );
	report.expect ( os::clipboard_write ( opened, copied ) && !os::clipboard_delayed ( ), "a short text is copied at once" );
	report.expect ( clipboard_changes ( opened ) >= 1, "and the window hears the clipboard change" );
	report.expect ( clipboard_second_paste ( desk, pasted, said ) && clipboard_units_are ( pasted.units, copied ), "another program pastes it as CF_UNICODETEXT: UTF-16 with the emoji as a surrogate pair and CR LF line ends" );
	report.expect ( pasted.narrow && pasted.bytes.count ( ) > 6 && stock::text ( pasted.bytes.data ( ), 6 ) == "Lathe ", "and a program asking for CF_TEXT gets it in its code page, made by Windows" );
	report.expect ( os::clipboard_read ( opened, read ) && read == copied, "Lathe reads its own copy back as UTF-8 with plain line ends" );
	report.expect ( clipboard_second_copy ( desk, "unicode", stock::text ( "from elsewhere \xE2\x9C\x93\r\nsecond" ), nullptr, said ), "another program copies UTF-16 text" );
	report.expect ( clipboard_changes ( opened ) >= 1, "the window hears that copy" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "from elsewhere \xE2\x9C\x93\nsecond", "and Lathe pastes it as UTF-8 with a plain line end" );
	report.expect ( clipboard_second_copy ( desk, "ansi", stock::text ( "636166e920802072e973756de9" ), "1033", said ), "a program copies only CF_TEXT in code page 1252, with an English CF_LOCALE" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "caf\xC3\xA9 \xE2\x82\xAC r\xC3\xA9sum\xC3\xA9", "Lathe pastes it with its accents and the euro" );
	report.expect ( os::clipboard_read_narrow ( opened, read ) && read == "caf\xC3\xA9 \xE2\x82\xAC r\xC3\xA9sum\xC3\xA9", "and reading CF_TEXT itself by the CF_LOCALE's code page agrees" );
	report.expect ( clipboard_second_copy ( desk, "ansi", stock::text ( "8abf8e9a" ), "1041", said ), "a program copies Shift-JIS CF_TEXT with a Japanese CF_LOCALE" );
	report.expect ( os::clipboard_read ( opened, read ) && read == "\xE6\xBC\xA2\xE5\xAD\x97", "Lathe pastes it as kanji though 932 is not this system's code page" );
	report.expect ( os::clipboard_read_narrow ( opened, read ) && read == "\xE6\xBC\xA2\xE5\xAD\x97", "and so does its own CF_TEXT reading" );
	clipboard_changes ( opened );
	report.expect ( os::clipboard_write ( opened, long_copy ) && os::clipboard_delayed ( ) && os::clipboard_now.renders == 0, "a long text is copied by delayed rendering, without making any UTF-16 yet" );
	report.expect ( os::clipboard_read ( opened, read ) && read == long_copy && os::clipboard_now.renders == 0, "Lathe pastes its own long copy straight from what it holds" );
	report.expect ( clipboard_second_paste ( desk, pasted, said ) && clipboard_units_are ( pasted.units, long_copy ), "another program pastes all of it" );
	report.same ( os::clipboard_now.renders, 1, "the UTF-16 was made once, when the other program asked for it" );
	report.expect ( clipboard_changes ( opened ) >= 1, "the window heard the long copy" );
	report.expect ( clipboard_second_copy ( desk, "long", stock::text ( stock::writer ( ).number ( CLIPBOARD_TESTS_LONG ).get ( ) ), nullptr, said ) && !os::clipboard_now.held, "another program copies a long text, and Lathe lets its own go" );
	report.expect ( os::clipboard_read ( opened, read ) && read == long_copy, "Lathe pastes all of the other program's long text" );
	report.expect ( os::clipboard_write ( opened, long_copy ) && os::clipboard_delayed ( ), "a long text is copied again" );
	os::window_close ( opened );
	report.expect ( !os::clipboard_now.held, "closing the window renders the text and lets Lathe's copy go" );
	report.expect ( clipboard_second_paste ( desk, pasted, said ) && clipboard_units_are ( pasted.units, long_copy ) && pasted.owner == 0, "so another program still pastes all of it after the window is gone" );

}

void tests::windows_clipboard_copies_and_pastes_in_the_service_window_station ( check& report ) {

#if defined ( _WIN32 )

	if ( !window_able ( report ) )
		return;

	os::window* listener = os::window_open ( window_quiet ( 120, 80 ) );

	if ( !report.expect ( listener != nullptr, "a hidden window opens to listen to the user's clipboard" ) )
		return;

	os::spawn_settings settings = second_settings ( "clipboard", stock::text ( ) );
	os::process child;
	uint32_t before = os::clipboard_sequence ( );
	int32_t changes = 0;
	int32_t ours = 0;
	stock::list < uint32_t > made;
	os::event got;

	os::clipboard_watch ( listener, true );

	if ( report.expect ( child.start ( settings ), "a second Lathe starts to run the clipboard checks" ) ) {

		int64_t until = os::clock_now ( ) + SECOND_PROGRAM_WAIT;

		made.push ( child.id ( ) );

		for ( bool done = false; !done; ) {

			done = child.wait ( SECOND_PROGRAM_TICK );
			os::window_pump ( );

			while ( os::event_next ( got ) ) {

				if ( got.from != listener || got.kind != os::event_kind::CLIPBOARD_CHANGED )
					continue;

				changes++;
				ours += made.has ( os::clipboard_owner_process ( ) ) ? 1 : 0;

			}

			if ( !done && os::clock_now ( ) > until ) {

				child.kill ( );
				child.wait ( SECOND_PROGRAM_WAIT );
				report.expect ( false, "the second Lathe finishes within a minute" );
				done = true;

			}

		}

		stock::text output = child.output_text ( );
		int32_t pids = 0;

		for ( int32_t at = 0; at < output.size ( ); ) {

			int32_t end = output.find ( "\n", at );

			if ( end < 0 )
				end = output.size ( );

			stock::text line ( output.get ( ) + at, end - at );

			if ( line.size ( ) > 5 && stock::text ( line.get ( ), 5 ) == "FAIL " )
				report.expect ( false, stock::text ( stock::writer ( ).add ( "in the service window station: " ).add ( stock::text ( line.get ( ) + 5, line.size ( ) - 5 ) ).get ( ) ).get ( ) );

			if ( line.size ( ) > 5 && stock::text ( line.get ( ), 5 ) == "skip " )
				report.skip ( stock::text ( line.get ( ) + 5, line.size ( ) - 5 ).get ( ) );

			if ( line.size ( ) > 4 && stock::text ( line.get ( ), 4 ) == "pid " ) {

				made.push ( static_cast < uint32_t > ( second_number ( stock::text ( line.get ( ) + 4, line.size ( ) - 4 ) ) ) );
				pids++;

			}

			at = end + 1;

		}

		if ( report.skipped.empty ( ) ) {

			report.expect ( output.find ( "done\n" ) >= 0, "the second Lathe ran every check" );
			report.same ( child.exit_code ( ), 0, "and every check passed" );
			report.expect ( pids >= 7, "the checks started other programs on the private desktop to copy and paste" );

		}

	}

	uint32_t after = os::clipboard_sequence ( );

	report.same ( ours, 0, "no change to the user's clipboard came from the test or the programs it started" );
	report.expect ( after == before || ( changes > 0 && ours == 0 ), "the user's clipboard is left untouched: its sequence number is the same, or each change came from the user's own programs" );
	os::window_close ( listener );

#else

	report.skip ( "window stations, each with its own clipboard, are Windows'; Linux's clipboard is proven by the X11 and Wayland tests against their own servers" );

#endif

}

void tests::clipboard_tests ( suite& into ) {

	into.add ( "clipboard_narrow_text_follows_its_code_page", clipboard_narrow_text_follows_its_code_page );
	into.add ( "windows_clipboard_copies_and_pastes_in_the_service_window_station", windows_clipboard_copies_and_pastes_in_the_service_window_station );
	into.add ( "wayland_clipboard_copies_and_pastes_with_other_programs", wayland_clipboard_copies_and_pastes_with_other_programs );
	into.add ( "x11_clipboard_copies_and_pastes_with_other_programs", x11_clipboard_copies_and_pastes_with_other_programs );
	into.add ( "x11_clipboard_waits_for_slow_programs", x11_clipboard_waits_for_slow_programs );
	into.add ( "wayland_primary_selection_is_shared_with_other_programs", wayland_primary_selection_is_shared_with_other_programs );
	into.add ( "x11_primary_selection_is_shared_with_other_programs", x11_primary_selection_is_shared_with_other_programs );
	into.add ( "x11_events_behind_a_reply_are_heard_at_once", x11_events_behind_a_reply_are_heard_at_once );

}
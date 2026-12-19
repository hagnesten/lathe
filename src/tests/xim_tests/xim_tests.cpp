#include "tests/xim_tests/xim_tests.h"
#include "tests/window_tests/window_tests.h"
#include "os/linux/x11_text/x11_text.h"
#include "os/window/window_peer/window_peer.h"
#include "os/window/window_xim_peer/window_xim_peer.h"
#include "os/window/window_input/window_input.h"
#include "os/process/environment/environment.h"
#include "os/time/clock/clock.h"
#include "stock/strings/writer/writer.h"

int32_t tests::xim_wait ( const os::window* on, typing_seen& seen, int32_t wanted ) {

	os::event got;
	int32_t found = 0;
	int64_t until = os::clock_now ( ) + XIM_TESTS_WAIT;

	seen = typing_seen ( );

	while ( found < wanted && os::clock_now ( ) < until ) {

		os::window_pump ( );

		while ( os::event_next ( got ) ) {

			if ( got.from != on )
				continue;

			found++;
			typing_take ( got, seen );

		}

		os::clock_rest ( 1000000 );

	}

	return found;

}

bool tests::xim_decoded ( const char* bytes, int32_t size, const char* wanted ) {

#if defined ( __linux__ )

	stock::text out;

	return os::x11_compound_read ( reinterpret_cast < const uint8_t* > ( bytes ), size >= 0 ? size : stock::length ( bytes ), out ) && out == wanted;

#else

	return false;

#endif

}

void tests::compound_text_decodes_the_charsets_x_uses ( check& report ) {

#if defined ( __linux__ )

	const char mixed [ ] = "\x1B$)B\xB4\xC1\x1B-A\xE9 \x1B-L\xD4 \x1B%G\xF0\x9F\x99\x82\x1B%@";
	const char koi8 [ ] = "\x1B%/1\x80\x8Ekoi8-r\x02\xD0\xD2\xC9\xD7\xC5\xD4";
	stock::text out;

	report.expect ( xim_decoded ( "plain caf\xE9", -1, "plain caf\xC3\xA9" ), "ASCII and Latin-1 are read without any escape" );
	report.expect ( xim_decoded ( "\x1B$(B\x24\x2B\x24\x73\x1B(Babc", -1, "\xE3\x81\x8B\xE3\x82\x93" "abc" ), "JIS X 0208 in the left half, then back to ASCII" );
	report.expect ( xim_decoded ( mixed, -1, "\xE6\xBC\xA2\xC3\xA9 \xD0\xB4 \xF0\x9F\x99\x82" ), "JIS X 0208 in the right half, Latin-1, ISO 8859-5 and a UTF-8 segment in one string" );
	report.expect ( xim_decoded ( "\x1B$)C\xC7\xD1", -1, "\xED\x95\x9C" ), "KS C 5601 Hangul" );
	report.expect ( xim_decoded ( "\x1B$)A\xD6\xD0", -1, "\xE4\xB8\xAD" ), "GB 2312 Hanzi" );
	report.expect ( xim_decoded ( "\x1B$B\x34\x41", -1, "\xE6\xBC\xA2" ), "the short ESC $ B form" );
	report.expect ( xim_decoded ( "\x1B(J\x5C\x1B)I\xB1", -1, "\xC2\xA5\xEF\xBD\xB1" ), "JIS X 0201 Roman and half-width katakana" );
	report.expect ( xim_decoded ( "\x1B-F\xE1\x1B-b\xA4", -1, "\xCE\xB1\xE2\x82\xAC" ), "ISO 8859-7 Greek and ISO 8859-15's euro" );
	report.expect ( xim_decoded ( koi8, static_cast < int32_t > ( sizeof ( koi8 ) ) - 1, "\xD0\xBF\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82" ), "a KOI8-R extended segment" );
	report.expect ( xim_decoded ( "\x9B" "1]abc\x9B]", -1, "abc" ), "direction marks are passed over" );
	report.expect ( !os::x11_compound_read ( reinterpret_cast < const uint8_t* > ( "\x1B$)Z\xB1\xB1" ), 6, out ), "an unknown character set is reported" );
	report.expect ( !os::x11_compound_read ( reinterpret_cast < const uint8_t* > ( "\x1B$(B\x34" ), 5, out ), "and so is a character cut in half" );

#else

	report.skip ( "compound text comes only from X input method servers, which only the Linux window layer uses" );

#endif

}

void tests::xim_run ( check& report, bool utf8, bool through_property ) {

	if ( !window_able ( report ) )
		return;

	os::window_xim_peer server;
	stock::text name ( stock::writer ( ).add ( "lathe_test_" ).number ( os::clock_now ( ) % 1000000000ll ).get ( ) );

	if ( !os::window_xim_peer_start ( server, name.get ( ), utf8, through_property ) ) {

		report.skip ( "input method servers are found through an X server, and there is none here" );

		return;

	}

	stock::text kept;
	bool had = os::environment_get ( "XMODIFIERS", kept );
	stock::text modifiers ( stock::writer ( ).add ( "@im=" ).add ( name ).get ( ) );

	os::environment_set ( "XMODIFIERS", modifiers.get ( ) );

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );
	os::window_peer peer;

	if ( report.expect ( opened != nullptr && os::window_peer_start ( peer ), "a hidden window opens with another program beside it" ) ) {

		typing_seen seen;
		uint32_t id = static_cast < uint32_t > ( reinterpret_cast < uintptr_t > ( os::window_native_handle ( opened ).handle ) );

		report.expect ( os::window_xim_peer_wait ( server, server.stage, WINDOW_XIM_PEER_CONTEXT ), "Lathe finds the input method XMODIFIERS names by its selection, connects, opens it and makes an input context" );
		report.expect ( server.context_window == id && !server.locale.empty ( ), "for its window, in its locale" );
		os::window_peer_focus ( peer, opened, true );
		report.expect ( os::window_xim_peer_wait ( server, server.focused, 1 ), "the window's focus reaches the input context" );
		os::window_text_area ( opened, 40, 50, 2, 18 );
		report.expect ( os::window_xim_peer_wait ( server, server.spot_y, 68 ) && server.spot_x.load ( ) == 40, "and window_text_area tells it where the caret is" );
		os::window_peer_key ( peer, opened, WINDOW_XIM_PEER_PREEDIT, 0, true );
		xim_wait ( opened, seen, 3 );
		report.expect ( seen.downs == 1 && seen.started == 1 && seen.updated == 1 && seen.preedit == "\xE3\x81\x8B" && seen.caret == 1, "a key the input method takes still goes down, and its text being built shows as a composition" );
		os::window_peer_key ( peer, opened, WINDOW_XIM_PEER_PREEDIT, 0, false );
		os::window_peer_key ( peer, opened, WINDOW_XIM_PEER_GROW, 0, true );
		os::window_peer_key ( peer, opened, WINDOW_XIM_PEER_GROW, 0, false );
		xim_wait ( opened, seen, 2 );
		report.expect ( seen.started == 0 && seen.updated == 1 && seen.preedit == "\xE3\x81\x8B\xE3\x82\x93" && seen.caret == 2 && seen.downs == 0, "the composition grows, and keys pressed while composing are left to the input method" );
		os::window_peer_key ( peer, opened, WINDOW_XIM_PEER_COMMIT, 0, true );
		os::window_peer_key ( peer, opened, WINDOW_XIM_PEER_COMMIT, 0, false );
		xim_wait ( opened, seen, 8 );
		report.expect ( seen.committed == 1 && seen.commit == "\xE6\xBC\xA2\xC3\xA9 \xD0\xB4 \xF0\x9F\x99\x82" && seen.typed == seen.commit && seen.ended == 1, utf8 ? "the chosen UTF-8 text is committed, typed and the composition ends" : "the chosen text, in compound text with JIS, Latin-1, Cyrillic and UTF-8 parts, is committed whole, typed and the composition ends" );
		report.expect ( os::window_xim_peer_wait ( server, server.syncs, 1 ), "and Lathe answers the input method's synchronous commit" );
		os::window_peer_key ( peer, opened, XIM_TESTS_PASS, 0, true );
		xim_wait ( opened, seen, 2 );
		report.expect ( seen.downs == 1 && seen.typed == "a", "a key the input method gives back types as it would without one" );
		os::window_peer_key ( peer, opened, XIM_TESTS_PASS, 0, false );
		xim_wait ( opened, seen, 1 );
		report.same ( seen.downs, 0, "and its release is one key up, not text" );
		report.expect ( server.forwarded.load ( ) == 4 && !os::key_down ( opened, os::key::A ), "every key press went through the input method, and none is left held" );
		os::window_text_input ( opened, false );
		report.expect ( os::window_xim_peer_wait ( server, server.focused, 0 ), "turning text input off takes the input context's focus away" );
		os::window_text_input ( opened, true );
		report.expect ( os::window_xim_peer_wait ( server, server.focused, 1 ), "and on again gives it back" );
		os::window_peer_stop ( peer );
		os::window_close ( opened );
		opened = nullptr;
		report.expect ( os::window_xim_peer_wait ( server, server.destroyed, 1 ), "closing the last window destroys its input context before Lathe lets go of the X server" );

	}

	os::window_peer_stop ( peer );
	os::window_close ( opened );
	os::window_xim_peer_stop ( server );
	os::environment_set ( "XMODIFIERS", had ? kept.get ( ) : nullptr );

}

void tests::x11_input_method_composes_and_commits_utf8_through_xim ( check& report ) {

	xim_run ( report, true, false );

}

void tests::x11_input_method_composes_and_commits_compound_text_through_xim ( check& report ) {

	xim_run ( report, false, true );

}

void tests::xim_tests ( suite& into ) {

	into.add ( "compound_text_decodes_the_charsets_x_uses", compound_text_decodes_the_charsets_x_uses );
	into.add ( "x11_input_method_composes_and_commits_utf8_through_xim", x11_input_method_composes_and_commits_utf8_through_xim );
	into.add ( "x11_input_method_composes_and_commits_compound_text_through_xim", x11_input_method_composes_and_commits_compound_text_through_xim );

}
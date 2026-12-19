#include "tests/typing_tests/typing_tests.h"
#include "tests/window_tests/window_tests.h"
#include "os/window/compose/compose.h"
#include "os/window/keysyms/keysyms.h"
#include "os/window/window_null/window_null.h"
#include "os/window/window_input/window_input.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

stock::text tests::typing_compose ( const uint32_t* keysyms, int32_t count ) {

	os::compose_state state;
	stock::writer made;

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t out [ COMPOSE_OUT ] = { };
		int32_t given = os::compose_feed ( state, keysyms [ i ], out );

		if ( given == COMPOSE_PASS ) {

			out [ 0 ] = os::keysym_letter ( keysyms [ i ] );
			given = out [ 0 ] != 0 ? 1 : 0;

		}

		for ( int32_t j = 0; j < given; j++ )
			made.code ( out [ j ] );

	}

	return stock::text ( made.get ( ), made.size ( ) );

}

void tests::typing_take ( const os::event& one, typing_seen& seen ) {

	const char* words = os::event_text ( one );
	stock::text said ( words ? words : "" );

	if ( one.kind == os::event_kind::TEXT ) {

		stock::writer joined;

		joined.add ( seen.typed ).add ( said );
		seen.typed = stock::text ( joined.get ( ), joined.size ( ) );

	} else if ( one.kind == os::event_kind::KEY_DOWN ) {

		seen.downs++;

	} else if ( one.kind == os::event_kind::COMPOSITION_STARTED ) {

		seen.started++;

	} else if ( one.kind == os::event_kind::COMPOSITION_UPDATED ) {

		seen.updated++;
		seen.preedit = said;
		seen.caret = one.caret;

	} else if ( one.kind == os::event_kind::COMPOSITION_COMMITTED ) {

		seen.committed++;
		seen.commit = said;

	} else if ( one.kind == os::event_kind::COMPOSITION_ENDED ) {

		seen.ended++;

	}

}

tests::typing_seen tests::typing_events ( const os::window* on, bool settle ) {

	typing_seen seen;
	os::event got;

	if ( settle )
		os::window_null_settle ( );

	os::window_pump ( );

	while ( os::event_next ( got ) )
		if ( got.from == on )
			typing_take ( got, seen );

	return seen;

}

void tests::typing_press ( const os::window* on, os::key which ) {

	os::window_null_key ( on, which, true );
	os::window_null_key ( on, which, false );

}

tests::typing_seen tests::typing_x11 ( os::window_peer& peer, const os::window* on, const uint32_t* presses, int32_t count, int32_t wanted ) {

	typing_seen seen;
	os::event got;
	int64_t until = os::clock_now ( ) + TYPING_TESTS_WAIT;

	for ( int32_t i = 0; i + 1 < count * 2; i += 2 ) {

		os::window_peer_key ( peer, on, static_cast < uint8_t > ( presses [ i ] ), presses [ i + 1 ], true );
		os::window_peer_key ( peer, on, static_cast < uint8_t > ( presses [ i ] ), presses [ i + 1 ], false );

	}

	while ( os::clock_now ( ) < until && stock::utf8_count ( seen.typed.get ( ), seen.typed.size ( ) ) < wanted ) {

		os::window_pump ( );

		while ( os::event_next ( got ) )
			if ( got.from == on )
				typing_take ( got, seen );

		os::clock_rest ( 1000000 );

	}

	return seen;

}

void tests::compose_builds_accented_letters_from_dead_keys_and_the_compose_key ( check& report ) {

	const uint32_t acute_e [ 2 ] = { 0xFE51u, 'e' };
	const uint32_t acute_shifted [ 3 ] = { 0xFE51u, 0xFFE1u, 'E' };
	const uint32_t umlaut_u [ 2 ] = { 0xFE57u, 'u' };
	const uint32_t caron_s [ 2 ] = { 0xFE5Au, 's' };
	const uint32_t acute_space [ 2 ] = { 0xFE51u, ' ' };
	const uint32_t acute_twice [ 2 ] = { 0xFE51u, 0xFE51u };
	const uint32_t acute_q [ 2 ] = { 0xFE51u, 'q' };
	const uint32_t acute_back [ 2 ] = { 0xFE51u, 0xFF08u };
	const uint32_t multi_e [ 3 ] = { COMPOSE_MULTI, '\'', 'e' };
	const uint32_t multi_e_after [ 3 ] = { COMPOSE_MULTI, 'e', '\'' };
	const uint32_t multi_oe [ 3 ] = { COMPOSE_MULTI, 'o', 'e' };
	const uint32_t multi_ss [ 3 ] = { COMPOSE_MULTI, 's', 's' };
	const uint32_t multi_euro [ 3 ] = { COMPOSE_MULTI, 'e', '=' };
	const uint32_t multi_dash [ 4 ] = { COMPOSE_MULTI, '-', '-', '-' };
	const uint32_t multi_ring [ 3 ] = { COMPOSE_MULTI, 'o', 'a' };
	const uint32_t multi_wrong [ 4 ] = { COMPOSE_MULTI, 'q', 'q', 'a' };
	const uint32_t plain [ 3 ] = { 'a', 0xFFE1u, 'B' };

	report.same ( typing_compose ( acute_e, 2 ), "\xC3\xA9", "a dead acute and e make e acute" );
	report.same ( typing_compose ( acute_shifted, 3 ), "\xC3\x89", "Shift pressed between them does not break the accent" );
	report.same ( typing_compose ( umlaut_u, 2 ), "\xC3\xBC", "a dead diaeresis and u make u umlaut" );
	report.same ( typing_compose ( caron_s, 2 ), "\xC5\xA1", "a dead caron and s make s caron, outside Latin-1" );
	report.same ( typing_compose ( acute_space, 2 ), "'", "a dead acute and space type the accent alone" );
	report.same ( typing_compose ( acute_twice, 2 ), "'", "and so does pressing it twice" );
	report.same ( typing_compose ( acute_q, 2 ), "'q", "a letter the accent does not fit types both" );
	report.same ( typing_compose ( acute_back, 2 ), "", "a key that types nothing drops the accent" );
	report.same ( typing_compose ( multi_e, 3 ), "\xC3\xA9", "Compose, apostrophe, e make e acute" );
	report.same ( typing_compose ( multi_e_after, 3 ), "\xC3\xA9", "in either order" );
	report.same ( typing_compose ( multi_oe, 3 ), "\xC5\x93", "Compose, o, e make the oe ligature" );
	report.same ( typing_compose ( multi_ss, 3 ), "\xC3\x9F", "Compose, s, s make sharp s" );
	report.same ( typing_compose ( multi_euro, 3 ), "\xE2\x82\xAC", "Compose, e, = make the euro sign" );
	report.same ( typing_compose ( multi_dash, 4 ), "\xE2\x80\x94", "Compose and three hyphens make an em dash" );
	report.same ( typing_compose ( multi_ring, 3 ), "\xC3\xA5", "Compose, o, a make a ring" );
	report.same ( typing_compose ( multi_wrong, 4 ), "a", "a sequence that means nothing is dropped, and typing goes on after it" );
	report.same ( typing_compose ( plain, 3 ), "aB", "keys that are not dead type as they are" );

}

void tests::wayland_dead_keys_and_the_compose_key_type_accented_letters ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe compose", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		typing_seen seen;

		typing_press ( opened, os::key::EQUAL );
		typing_press ( opened, os::key::E );
		os::window_null_key ( opened, os::key::SHIFT_LEFT, true );
		typing_press ( opened, os::key::EQUAL );
		os::window_null_key ( opened, os::key::SHIFT_LEFT, false );
		typing_press ( opened, os::key::O );
		typing_press ( opened, os::key::MENU );
		typing_press ( opened, os::key::QUOTE );
		typing_press ( opened, os::key::E );
		typing_press ( opened, os::key::MENU );
		typing_press ( opened, os::key::O );
		typing_press ( opened, os::key::E );
		typing_press ( opened, os::key::EQUAL );
		typing_press ( opened, os::key::SPACE );
		seen = typing_events ( opened, true );
		report.same ( seen.typed, "\xC3\xA9\xC3\xB6\xC3\xA9\xC5\x93'", "dead acute then e, Shift and dead diaeresis then o, Compose ' e, Compose o e and dead acute then space type e acute, o umlaut, e acute, oe and an apostrophe" );
		report.expect ( seen.downs >= 13, "every key, the dead ones too, still goes down as a key" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::wayland_input_method_shows_and_commits_text ( check& report ) {

	stock::text folder;

	if ( !window_null_able ( report, folder ) )
		return;

	os::window* opened = window_null_open ( "Lathe input method", false );

	if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

		typing_seen seen;
		int32_t area [ 4 ] = { };
		bool enabled = false;

		os::window_null_key ( opened, os::key::A, true );
		os::window_null_key ( opened, os::key::A, false );
		typing_events ( opened, true );
		os::window_null_settle ( );
		report.expect ( os::window_null_text_state ( opened, enabled, area ) && enabled, "with keyboard focus the window turns on zwp_text_input_v3" );
		os::window_text_area ( opened, 40, 50, 2, 18 );
		os::window_null_settle ( );
		report.expect ( os::window_null_text_state ( opened, enabled, area ) && area [ 0 ] == 40 && area [ 1 ] == 50 && area [ 2 ] == 2 && area [ 3 ] == 18, "and tells the input method where the caret is" );
		os::window_null_preedit ( opened, "\xE3\x81\x8B", 3 );
		seen = typing_events ( opened, true );
		report.expect ( seen.started == 1 && seen.updated == 1 && seen.preedit == "\xE3\x81\x8B" && seen.caret == 1, "text the input method is still building shows as a composition, its caret after one letter" );
		os::window_null_preedit ( opened, "\xE3\x81\x8B\xE3\x82\x93", 6 );
		seen = typing_events ( opened, true );
		report.expect ( seen.started == 0 && seen.updated == 1 && seen.preedit == "\xE3\x81\x8B\xE3\x82\x93" && seen.caret == 2, "and grows without starting again" );
		os::window_null_commit_text ( opened, "\xE6\xBC\xA2" );
		seen = typing_events ( opened, true );
		report.expect ( seen.committed == 1 && seen.commit == "\xE6\xBC\xA2" && seen.typed == "\xE6\xBC\xA2" && seen.ended == 1, "the chosen text is committed, typed and the composition ends" );
		os::window_null_commit_text ( opened, "\xF0\x9F\x99\x82" );
		seen = typing_events ( opened, true );
		report.expect ( seen.committed == 1 && seen.typed == "\xF0\x9F\x99\x82" && seen.started == 0 && seen.ended == 0, "text committed without a composition, from an emoji picker say, is just typed" );
		os::window_text_input ( opened, false );
		os::window_null_settle ( );
		report.expect ( os::window_null_text_state ( opened, enabled, area ) && !enabled, "turning text input off turns the input method off" );
		os::window_text_input ( opened, true );
		os::window_null_settle ( );
		report.expect ( os::window_null_text_state ( opened, enabled, area ) && enabled, "and on again" );
		os::window_close ( opened );

	}

	window_null_done ( report, folder );

}

void tests::x11_dead_keys_and_the_compose_key_type_accented_letters ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );
	os::window_peer peer;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	if ( !os::window_peer_start ( peer ) ) {

		os::window_close ( opened );
		report.skip ( "the X keyboard map is read only through an X server, and this window is not on one" );

		return;

	}

	const uint32_t dead [ 2 ] = { 0xFE51u, 0xFE57u };
	const uint32_t letter_e [ 2 ] = { 'e', 'E' };
	const uint32_t multi [ 1 ] = { COMPOSE_MULTI };
	const uint32_t quote [ 2 ] = { '\'', '"' };
	const uint32_t letter_o [ 2 ] = { 'o', 'O' };
	const uint32_t letter_q [ 2 ] = { 'q', 'Q' };
	const uint8_t first = TYPING_TESTS_KEYCODE;
	bool mapped = os::window_peer_remap ( first, dead, 2 ) && os::window_peer_remap ( first + 1, letter_e, 2 ) && os::window_peer_remap ( first + 2, multi, 1 );

	mapped = mapped && os::window_peer_remap ( first + 3, quote, 2 ) && os::window_peer_remap ( first + 4, letter_o, 2 ) && os::window_peer_remap ( first + 5, letter_q, 2 );

	if ( report.expect ( mapped, "Lathe's copy of the keyboard map takes dead keys and a Compose key, the X server's own map untouched" ) ) {

		const uint32_t acute_e [ 4 ] = { first, 0, first + 1u, 0 };
		const uint32_t umlaut_o [ 4 ] = { first, 1, first + 4u, 0 };
		const uint32_t multi_e [ 6 ] = { first + 2u, 0, first + 3u, 0, first + 1u, 0 };
		const uint32_t multi_oe [ 6 ] = { first + 2u, 0, first + 4u, 0, first + 1u, 0 };
		const uint32_t acute_q [ 4 ] = { first, 0, first + 5u, 0 };

		report.same ( typing_x11 ( peer, opened, acute_e, 2, 1 ).typed, "\xC3\xA9", "dead acute then e types e acute" );
		report.same ( typing_x11 ( peer, opened, umlaut_o, 2, 1 ).typed, "\xC3\xB6", "Shift and the same key give dead diaeresis, then o types o umlaut" );
		report.same ( typing_x11 ( peer, opened, multi_e, 3, 1 ).typed, "\xC3\xA9", "Compose, apostrophe, e types e acute" );
		report.same ( typing_x11 ( peer, opened, multi_oe, 3, 1 ).typed, "\xC5\x93", "Compose, o, e types the oe ligature" );
		report.same ( typing_x11 ( peer, opened, acute_q, 2, 2 ).typed, "'q", "and a dead key before a letter it does not fit types both" );

	}

	report.expect ( os::window_peer_remap_undo ( ), "Lathe reads the X server's keyboard map back" );
	os::window_peer_stop ( peer );
	os::window_close ( opened );

}

void tests::typing_tests ( suite& into ) {

	into.add ( "compose_builds_accented_letters_from_dead_keys_and_the_compose_key", compose_builds_accented_letters_from_dead_keys_and_the_compose_key );
	into.add ( "wayland_dead_keys_and_the_compose_key_type_accented_letters", wayland_dead_keys_and_the_compose_key_type_accented_letters );
	into.add ( "wayland_input_method_shows_and_commits_text", wayland_input_method_shows_and_commits_text );
	into.add ( "x11_dead_keys_and_the_compose_key_type_accented_letters", x11_dead_keys_and_the_compose_key_type_accented_letters );

}
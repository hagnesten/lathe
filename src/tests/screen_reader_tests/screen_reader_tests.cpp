#include "tests/screen_reader_tests/screen_reader_tests.h"
#include "tests/narrating_tests/narrating_tests.h"
#include "os/windows/telling/telling.h"
#include "program/recounting/recounting.h"
#include "tests/window_tests/window_tests.h"
#include "tests/second_program/second_program.h"
#include "stock/strings/writer/writer.h"
#include "os/windows/window/window.h"
#include "os/process/library/library.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"

void tests::screen_reader_sample ( stock::list < os::told >& out ) {

	const char* const names [ 5 ] = { "Options", "Title", "Back", "Volume", "Subtitles" };
	const os::told_kind kinds [ 5 ] = { os::told_kind::GROUP, os::told_kind::WORDS, os::told_kind::BUTTON, os::told_kind::SLIDER, os::told_kind::CHECK };

	for ( int32_t i = 0; i < 5; i++ ) {

		os::told one;

		one.id = static_cast < uint64_t > ( i + 1 );
		one.parent = i == 0 ? TELLING_NONE : 0;
		one.kind = kinds [ i ];
		one.name = stock::text ( names [ i ] );
		one.focusable = i >= 2;
		one.x = 10.0f;
		one.y = i == 0 ? 0.0f : static_cast < float > ( i ) * 30.0f;
		one.width = 100.0f;
		one.height = i == 0 ? 200.0f : 20.0f;
		one.amount = i == 3 ? 0.25f : 0.0f;
		one.on = i == 4;
		one.focused = i == 2;
		out.push ( one );

	}

}

void tests::screen_reader_walks_the_tree ( check& report ) {

	const uint64_t from [ 8 ] = { 0, 0, 1, 1, 2, 5, 3, 3 };
	const int32_t ways [ 8 ] = { TELLING_FIRST, TELLING_LAST, TELLING_FIRST, TELLING_LAST, TELLING_NEXT, TELLING_NEXT, TELLING_BEFORE, TELLING_PARENT };
	const uint64_t wanted [ 8 ] = { 1, 1, 2, 5, 3, 0, 2, 1 };
	os::telling_desk* desk = os::telling_open ( nullptr );
	stock::list < os::told > tree;
	uint64_t got = 0;

	if ( !report.expect ( desk, "a desk opens" ) )
		return;

	screen_reader_sample ( tree );
	os::telling_set ( desk, tree );

	for ( int32_t i = 0; i < 8; i++ ) {

		bool known = os::telling_step ( desk, from [ i ], ways [ i ], got );

		report.expect ( known && got == wanted [ i ], "each step leads to the right neighbor" );

	}

	report.expect ( !os::telling_step ( desk, 99, TELLING_NEXT, got ), "a widget that is gone leads nowhere" );
	report.expect ( os::telling_hit ( desk, 50.0f, 65.0f ) == 3, "the innermost widget under a point is found" );
	report.expect ( os::telling_hit ( desk, 50.0f, 55.0f ) == 1, "between widgets it is their group" );
	report.expect ( os::telling_hit ( desk, 500.0f, 500.0f ) == 0, "and outside it is nothing" );
	os::telling_close ( desk );

}

void tests::screen_reader_outlives_its_window ( check& report ) {

	os::telling_desk* desk = os::telling_open ( &report );
	stock::list < os::told > tree;
	os::told_act act;
	os::told one;
	int32_t at = 0;

	if ( !report.expect ( desk, "a desk opens" ) )
		return;

	os::telling_desk* kept = desk;

	screen_reader_sample ( tree );
	os::telling_set ( desk, tree );
	os::telling_hold ( kept );
	act.id = 3;

	bool asked = os::telling_ask ( kept, act );

	report.expect ( asked, "a request is taken while the window is open" );
	os::telling_close ( desk );
	report.expect ( !desk, "closing the window lets go of the desk" );
	report.expect ( !os::telling_find ( kept, 3, one, at ), "a reader that still holds it finds nothing" );
	report.expect ( !os::telling_ask ( kept, act ), "and its requests are refused" );
	os::telling_drop ( kept );

}

void tests::screen_reader_requests_reach_the_game ( check& report ) {

	interface_bench bench;
	stock::list < os::told > tree;
	os::told_act act;

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	os::telling_desk* desk = os::telling_open ( &report );

	program::recounting_begin ( desk, bench.on );
	narrating_frame ( bench, 0 );
	program::recounting_end ( desk, bench.on );
	report.expect ( bench.on.traces.empty ( ) && desk->tree.empty ( ), "without a reader nothing is written down" );
	desk->asked.store ( 1 );
	program::recounting_begin ( desk, bench.on );
	narrating_frame ( bench, 0 );
	program::recounting_end ( desk, bench.on );
	report.same ( desk->tree.count ( ), 6, "with one the whole screen is told" );

	for ( const os::told& one : desk->tree )
		if ( one.name == "Volume" )
			act.id = one.id;

	act.kind = os::told_act_kind::SLIDE;
	act.amount = 0.75f;
	os::telling_ask ( desk, act );
	program::recounting_begin ( desk, bench.on );
	narrating_frame ( bench, 0 );
	program::recounting_end ( desk, bench.on );

	bool slid = false;

	for ( const os::told& one : desk->tree )
		slid = slid || ( one.name == "Volume" && one.amount == 0.75f );

	report.expect ( slid, "a slider goes where the reader puts it" );
	act.kind = os::told_act_kind::FOCUS;
	os::telling_ask ( desk, act );
	program::recounting_begin ( desk, bench.on );
	narrating_frame ( bench, 0 );
	program::recounting_end ( desk, bench.on );
	report.expect ( desk->focus == act.id, "and the focus follows the reader" );
	report.expect ( bench.on.wish.id == 0, "a request counts once" );
	os::telling_close ( desk );

}

#if defined ( _WIN32 )

void tests::screen_reader_gets_its_answers ( check& report ) {

	os::telling_desk* desk = os::telling_open ( nullptr );
	stock::list < os::told > tree;
	void* found = nullptr;

	if ( !report.expect ( desk && os::telling_system_open ( ), "the system's own library is there" ) )
		return;

	screen_reader_sample ( tree );
	os::telling_set ( desk, tree );
	os::telling_give ( desk, 4, os::telling_part::SIMPLE, &found );

	os::telling_face* slider = static_cast < os::telling_face* > ( found );
	os::win32_variant value;
	void* range = nullptr;
	void* press = nullptr;
	void* next = nullptr;
	double amount = 0.0;

	os::telling_property ( slider, 30003, &value );
	report.expect ( value.kind == WIN32_VARIANT_WHOLE && value.held == 50015, "a slider says it is one" );
	os::telling_property ( slider, 30009, &value );
	report.expect ( value.kind == WIN32_VARIANT_BOOL && value.held == 0xFFFF, "and that it takes the focus" );
	os::telling_pattern ( slider, 10003, &range );
	os::telling_pattern ( slider, 10000, &press );

	if ( report.expect ( range && !press, "it has a value to set and no press" ) ) {

		os::telling_range_value ( static_cast < os::telling_face* > ( range ), &amount );
		report.expect ( amount == 25.0, "the value is told in percent" );
		os::telling_let ( static_cast < os::telling_face* > ( range ) );

	}

	os::telling_walk ( slider, TELLING_NEXT, &next );

	if ( report.expect ( next, "its neighbor is reached" ) ) {

		int32_t state = 0;

		os::telling_state ( static_cast < os::telling_face* > ( next ), &state );
		report.same ( state, 1, "which is a ticked box" );
		os::telling_let ( static_cast < os::telling_face* > ( next ) );

	}

	report.same ( slider->owner->holds.load ( ), 1, "everything lent was given back" );
	os::telling_let ( slider );
	report.same ( desk->holds.load ( ), 1, "and the desk is held by its window alone" );
	os::telling_close ( desk );

}

int32_t tests::second_reader ( const stock::list < stock::text >& arguments ) {

	void* core = os::library_open ( "uiautomationcore.dll" );
	int32_t ( __stdcall* look ) ( void* window, void** out ) = reinterpret_cast < int32_t ( __stdcall* ) ( void*, void** ) > ( os::library_find ( core, "UiaNodeFromHandle" ) );
	int32_t ( __stdcall* let ) ( void* node ) = reinterpret_cast < int32_t ( __stdcall* ) ( void* ) > ( os::library_find ( core, "UiaNodeRelease" ) );
	void* window = arguments.count ( ) > 3 ? reinterpret_cast < void* > ( static_cast < uintptr_t > ( second_number ( arguments [ 3 ] ) ) ) : nullptr;
	void* seen = nullptr;

	if ( !window || !look || !let || look ( window, &seen ) != 0 || !seen )
		return 1;

	let ( seen );

	return 0;

}

void tests::screen_reader_asks_a_window ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 100 ) );

	if ( !report.expect ( opened, "a hidden window opens" ) )
		return;

	report.expect ( !opened->telling, "a window nobody asks about keeps no desk" );
	SendMessageW ( opened->handle, WIN32_WM_GETOBJECT, 0, -4 );
	report.expect ( !opened->telling, "the older kind of question is left to the system" );

	os::spawn_settings settings = second_settings ( "reader", stock::text ( ) );
	stock::text output;
	uint32_t id = 0;

	settings.arguments.push ( stock::writer ( ).number ( static_cast < int64_t > ( reinterpret_cast < uintptr_t > ( opened->handle ) ) ).take ( ) );

	bool asked = second_run ( settings, output, id );

	report.expect ( asked, "another program asks the window and is answered" );

	if ( report.expect ( opened->telling && os::telling_wanted ( opened->telling ), "and from then on the window tells what it shows" ) ) {

		os::telling_desk* kept = opened->telling;

		os::telling_hold ( kept );
		os::window_close ( opened );
		report.expect ( !os::telling_window ( kept ), "a closed window is never asked for its place" );

		int64_t from = os::clock_now ( );

		while ( kept->holds.load ( ) > 1 && os::clock_now ( ) - from < SCREEN_READER_PATIENCE )
			os::thread_yield ( );

		report.same ( kept->holds.load ( ), 1, "the system lets go of a closed window" );
		os::telling_drop ( kept );

		return;

	}

	os::window_close ( opened );

}

#else

int32_t tests::second_reader ( const stock::list < stock::text >& arguments ) {

	return 2;

}

void tests::screen_reader_gets_its_answers ( check& report ) {

	report.skip ( "only Windows has this kind of screen reader" );

}

void tests::screen_reader_asks_a_window ( check& report ) {

	report.skip ( "only Windows has this kind of screen reader" );

}

#endif

void tests::screen_reader_tests ( suite& into ) {

	into.add ( "screen_reader_walks_the_tree", screen_reader_walks_the_tree );
	into.add ( "screen_reader_outlives_its_window", screen_reader_outlives_its_window );
	into.add ( "screen_reader_requests_reach_the_game", screen_reader_requests_reach_the_game );
	into.add ( "screen_reader_gets_its_answers", screen_reader_gets_its_answers );
	into.add ( "screen_reader_asks_a_window", screen_reader_asks_a_window );

}
#include "tests/trial_tests/trial_tests.h"
#include "os/window/clipboard/clipboard.h"
#include "os/window/compose_file/compose_file.h"
#include "os/window/monitors/monitors.h"
#include "os/process/environment/environment.h"
#include "os/process/spawn/spawn.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

bool tests::trial_run ( const stock::text& tools, const char* program, const stock::list < stock::text >& arguments, stock::text& out ) {

	os::spawn_settings how;
	os::process running;

	how.program = program [ 0 ] == '/' ? stock::text ( program ) : stock::path_join ( tools, stock::text ( program ) );
	how.arguments = arguments;
	out = stock::text ( );

	int64_t until = os::clock_now ( ) + TRIAL_TESTS_WAIT;

	if ( !running.start ( how ) )
		return false;

	while ( !running.wait ( TRIAL_TESTS_STEP ) ) {

		if ( os::clock_now ( ) > until ) {

			running.kill ( );

			return false;

		}

		os::window_pump ( );

	}

	out = running.output_text ( );

	return running.exit_code ( ) == 0;

}

stock::text tests::trial_monitors ( ) {

	stock::list < os::monitor > found;
	stock::writer made;

	os::monitors_list ( found );

	for ( int32_t i = 0; i < found.count ( ); i++ ) {

		const os::monitor& one = found [ i ];

		if ( i > 0 )
			made.letter ( ',' );

		made.add ( one.name ).letter ( ' ' ).number ( one.x ).letter ( ' ' ).number ( one.y ).letter ( ' ' ).number ( one.width ).letter ( 'x' ).number ( one.height ).letter ( ' ' ).fixed ( one.scale, 2 );

	}

	return stock::text ( made.get ( ), made.size ( ) );

}

stock::text tests::trial_typed ( const os::window* on, int32_t wanted ) {

	stock::writer typed;
	os::event got;
	int64_t until = os::clock_now ( ) + TRIAL_TESTS_WAIT;
	int32_t letters = 0;

	while ( letters < wanted && os::clock_now ( ) < until ) {

		os::window_pump ( );

		while ( os::event_next ( got ) ) {

			if ( got.from != on || got.kind != os::event_kind::TEXT )
				continue;

			typed.add ( os::event_text ( got ) );
			letters++;

		}

		os::clock_rest ( 2000000 );

	}

	return stock::text ( typed.get ( ), typed.size ( ) );

}

void tests::compositor_trial_shares_monitors_selections_and_compose ( check& report ) {

	stock::text tools;
	stock::text monitors;
	stock::text out;
	os::window_options options;

	if ( !os::environment_get ( TRIAL_TESTS_TOOLS, tools ) || tools.empty ( ) || !os::window_system_available ( ) ) {

		report.skip ( "runs only in the compositor trial, where LATHE_TRIAL_TOOLS names the folder of wtype and wl-clipboard beside a private compositor" );

		return;

	}

	if ( os::environment_get ( TRIAL_TESTS_MONITORS, monitors ) )
		report.same ( trial_monitors ( ), monitors.get ( ), "every output of the compositor is a monitor, placed, sized and scaled as the compositor says" );

	options.title = "Lathe trial";
	options.width = 400;
	options.height = 300;

	os::window* opened = os::window_open ( options );
	int64_t until = os::clock_now ( ) + TRIAL_TESTS_WAIT;

	if ( !report.expect ( opened != nullptr, "a window opens on the compositor" ) )
		return;

	stock::list < uint32_t > picture;

	while ( !opened->focused && os::clock_now ( ) < until ) {

		picture.fill ( opened->width * opened->height, 0x00203040u );
		os::window_present ( opened, picture.data ( ), opened->width, opened->height );
		os::window_pump ( );
		os::clock_rest ( 2000000 );

	}

	stock::list < os::event > drained;
	os::event got;

	while ( os::event_next ( got ) )
		drained.push ( got );

	stock::list < stock::text > paste;
	stock::list < stock::text > copy;
	stock::list < stock::text > keys;
	const char* sequence [ 12 ] = { "-k", "Multi_key", "-k", "e", "-k", "equal", "-k", "Multi_key", "-k", "q", "-k", "a" };

	paste.push ( stock::text ( "--primary" ) );
	paste.push ( stock::text ( "--no-newline" ) );
	copy.push ( stock::text ( "-c" ) );
	copy.push ( stock::text ( stock::writer ( ).add ( "\"" ).add ( tools ).add ( "/wl-copy\" --primary 'chosen in wl-copy \xE2\x9C\x93' > /dev/null 2>&1" ).get ( ) ) );

	for ( const char* one : sequence )
		keys.push ( stock::text ( one ) );

	report.expect ( opened->focused, "the compositor gives the window keyboard focus" );
	report.expect ( os::clipboard_select ( opened, stock::text ( "picked on sway \xC3\xA9" ) ), "text selected in Lathe is offered as the primary selection" );
	os::window_pump ( );
	report.expect ( trial_run ( tools, "wl-paste", paste, out ) && out == "picked on sway \xC3\xA9", "and wl-paste --primary reads it from Lathe through the compositor" );
	report.expect ( trial_run ( tools, "/bin/sh", copy, out ), "wl-copy --primary selects other text" );

	stock::text read;

	until = os::clock_now ( ) + TRIAL_TESTS_WAIT;

	while ( ( !os::clipboard_read_selection ( opened, read ) || read != "chosen in wl-copy \xE2\x9C\x93" ) && os::clock_now ( ) < until ) {

		os::window_pump ( );
		os::clock_rest ( 5000000 );

	}

	report.same ( read, "chosen in wl-copy \xE2\x9C\x93", "which Lathe's middle click pastes" );
	os::compose_files_forget ( );
	report.expect ( trial_run ( tools, "wtype", keys, out ), "wtype types Compose e = and Compose q a through the compositor's virtual keyboard" );
	report.same ( trial_typed ( opened, 6 ), "\xE2\x82\xAC" "quack", "the first comes from the system's Compose file, the second from the user's XCOMPOSEFILE" );
	os::window_close ( opened );

}

void tests::trial_tests ( suite& into ) {

	into.add ( "compositor_trial_shares_monitors_selections_and_compose", compositor_trial_shares_monitors_selections_and_compose );

}
#include "tests/toning_tests/toning_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/views/tone/tone.h"
#include "sound/formats/wav/wav.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text tests::toning_file ( const mixing_bench& made ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( made.root, "hum.tone" ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::toning_show ( mixing_bench& made, float width, float height, workshop::dock_view view ) {

	gui::pointer_state away;

	workshop::shell_show ( made.made, view );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::shell_frame ( made.made, width, height, away );

}

void tests::toning_drag ( mixing_bench& made, float from_x, float from_y, float to_x, float to_y ) {

	mixing_pointer ( made, from_x, from_y, false );
	mixing_pointer ( made, from_x, from_y, true );
	mixing_pointer ( made, ( from_x + to_x ) * 0.5f, ( from_y + to_y ) * 0.5f, true );
	mixing_pointer ( made, to_x, to_y, true );
	mixing_pointer ( made, to_x, to_y, false );
	mixing_pointer ( made, to_x, to_y, false );

}

void tests::toning_pin ( const mixing_bench& made, const char* node, const char* input, float& x, float& y ) {

	const sound::tone& in = made.made.toning.file;
	int32_t found = sound::tone_find ( in, node );

	x = y = 0.0f;

	for ( const gui::node& one : made.made.ui.nodes )
		if ( found >= 0 && one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_tone_draw )
			workshop::views_tone_box ( made.made, found, one.x, one.y, x, y );

	if ( found < 0 )
		return;

	const sound::tone_about& about = sound::tone_abouts [ static_cast < int32_t > ( in.nodes [ found ].kind ) ];

	if ( !input ) {

		x += TONE_BOX;
		y += MENDING_HEAD * 0.5f;

	}

	for ( int32_t i = 0; input && i < about.count; i++ )
		if ( stock::equal ( about.inputs [ i ].name, input ) )
			y += MENDING_HEAD + ( static_cast < float > ( i ) + 0.5f ) * MENDING_ROW;

}

void tests::toning_rows ( const mixing_bench& made, int32_t& rows, int32_t& off ) {

	const gui::context& ui = made.made.ui;
	float tall = made.made.look.control_height;

	for ( const gui::node& one : ui.nodes ) {

		if ( ( one.kind != gui::node_kind::FIELD && one.kind != gui::node_kind::CHOICE ) || ui.nodes [ one.parent ].height != tall )
			continue;

		const gui::node& row = ui.nodes [ one.parent ];

		rows++;
		off += one.height != tall ? 1 : 0;

		for ( int32_t part = row.first; part != NODES_NONE; part = ui.nodes [ part ].next )
			off += stock::abs ( ( ui.nodes [ part ].y + ui.nodes [ part ].height * 0.5f ) - ( row.y + row.height * 0.5f ) ) > 0.5f ? 1 : 0;

	}

}

void tests::toning_actions_edit_and_undo ( check& report ) {

	mixing_bench made;
	const char* lines [ 12 ] = {
		"tone_node_add path=hum.tone kind=saw name=buzz x=0 y=160",
		"tone_input_set path=hum.tone node=buzz input=pitch value=110",
		"tone_knob_set path=hum.tone knob=dark usual=0.25 least=0 most=1",
		"tone_node_add path=hum.tone kind=lowpass x=208 y=160",
		"tone_input_set path=hum.tone node=lowpass input=in source=buzz",
		"tone_input_set path=hum.tone node=lowpass input=cut source=dark times=4000 plus=200",
		"tone_node_add path=hum.tone kind=wave name=organ",
		"tone_wave_set path=hum.tone wave=overtones name=pipes parts=\"1 0 0.5\"",
		"tone_node_set path=hum.tone node=buzz name=growl",
		"tone_set path=hum.tone length=2 left=lowpass right=organ",
		"tone_remove path=hum.tone name=dark",
		"tone_remove path=hum.tone name=lowpass"
	};
	stock::list < stock::text > files;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	workshop::action_result begun = workshop::actions_command ( made.registry, made.at, "tone_make path=hum" );

	report.expect ( begun.fine && begun.value == "hum.tone" && toning_file ( made ).starts ( "lathe tone 1\nlength 0.5\nnode shape envelope" ), begun.message.get ( ) );

	for ( const char* line : lines ) {

		int32_t steps = made.bench.doc.at;

		files.push ( toning_file ( made ) );

		workshop::action_result done = workshop::actions_command ( made.registry, made.at, line );

		report.expect ( done.fine && made.bench.doc.at == steps + 1, stock::writer ( ).add ( line ).add ( ": " ).add ( done.message ).take ( ).get ( ) );

	}

	workshop::action_result nested = workshop::actions_command ( made.registry, made.at, "tone_make path=sounds/low/beep" );

	report.expect ( nested.fine && nested.value == "sounds/low/beep.tone", stock::writer ( ).add ( "a tone can go in a folder that is not there yet: " ).add ( nested.message ).take ( ).get ( ) );
	report.expect ( files [ 10 ].find ( "wave pipes 1.0 0.0 0.5\n" ) > 0 && files [ 10 ].find ( "node growl saw pitch 110.0 at 0.0 160.0\nnode lowpass lowpass in growl cut dark times 4000.0 plus 200.0 at 208.0 160.0\n" ) > 0 && files [ 10 ].find ( "node organ wave pipes\n" ) > 0 && files [ 10 ].ends ( "out lowpass organ\n" ), files [ 10 ].get ( ) );
	report.expect ( files [ 11 ].find ( "in growl cut 10.0 " ) > 0 && files [ 11 ].find ( "knob" ) < 0, "without its knob an input is a number inside its range" );
	report.expect ( toning_file ( made ).find ( "lowpass" ) < 0 && toning_file ( made ).ends ( "out organ\n" ), "without its left node a tone plays the other on both sides" );

	for ( int32_t i = files.count ( ) - 1; i >= 0; i-- ) {

		workshop::actions_command ( made.registry, made.at, "edit_undo" );
		report.expect ( toning_file ( made ) == files [ i ], stock::writer ( ).add ( "undo takes back " ).add ( lines [ i ] ).take ( ).get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::toning_actions_refuse_what_would_break_it ( check& report ) {

	mixing_bench made;
	const char* lines [ 9 ] [ 2 ] = {
		{ "tone_make path=hum.tone", "there is already a file" },
		{ "tone_input_set path=hum.tone node=shape input=decay source=tone", "cannot hear itself" },
		{ "tone_input_set path=hum.tone node=tone input=pitch source=tone", "cannot hear itself" },
		{ "tone_input_set path=hum.tone node=tone input=width value=1", "has no input width" },
		{ "tone_input_set path=hum.tone node=tone input=pitch times=2", "this input has none" },
		{ "tone_input_set path=hum.tone node=tone input=pitch value=90000", "a number in its range" },
		{ "tone_node_add path=hum.tone kind=noise name=shape", "already has a shape" },
		{ "tone_node_set path=hum.tone node=tone name=\"a b\"", "a name starts with a letter" },
		{ "tone_knob_set path=hum.tone knob=k usual=4", "between its least and its most" }
	};

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	workshop::actions_command ( made.registry, made.at, "tone_make path=hum.tone" );

	stock::text before = toning_file ( made );

	for ( const auto& line : lines ) {

		workshop::action_result done = workshop::actions_command ( made.registry, made.at, line [ 0 ] );

		report.expect ( !done.fine && done.message.find ( line [ 1 ] ) >= 0 && toning_file ( made ) == before, stock::writer ( ).add ( line [ 0 ] ).add ( ": " ).add ( done.message ).take ( ).get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::toning_view_wires_nodes_and_undoes ( check& report ) {

	mixing_bench made;
	float x = 0.0f;
	float y = 0.0f;
	float to_x = 0.0f;
	float to_y = 0.0f;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	build_write ( made.root, "hum.tone", "lathe tone 1\nlength 0.5\nnode shape envelope decay 0.4 at 8 8\nnode tone sine at 240 8\nout tone\n" );
	workshop::shell_act ( made.made, "tone_show path=hum.tone" );
	toning_show ( made, 1920.0f, 1080.0f );

	stock::text before = toning_file ( made );

	toning_pin ( made, "shape", nullptr, x, y );
	toning_pin ( made, "tone", "level", to_x, to_y );
	toning_drag ( made, x, y, to_x + 30.0f, to_y );
	report.expect ( toning_file ( made ).find ( "node tone sine level shape at" ) > 0, "dragging from a node's right side onto an input connects them" );
	report.expect ( made.made.toning.picture [ TONING_PICTURE / 4 ] [ 1 ] > 0.4f && made.made.toning.picture [ TONING_PICTURE / 4 ] [ 1 ] < 0.75f && made.made.toning.picture [ TONING_PICTURE - 8 ] [ 1 ] == 0.0f, "and the picture under them shows the tone as it now sounds" );
	toning_drag ( made, x - 80.0f, y, x - 40.0f, y + 60.0f );
	report.expect ( toning_file ( made ).find ( "node shape envelope decay 0.4 at 48.0 72.0\n" ) > 0, "dragging a node moves it, on the grid" );
	report.expect ( made.made.toning.node == "shape" && shell_field ( made.made, "shape" ), "and picks it, with its settings beside" );
	toning_pin ( made, "tone", "level", to_x, to_y );
	toning_drag ( made, to_x, to_y, to_x - 20.0f, to_y + 200.0f );
	report.expect ( toning_file ( made ).find ( "node tone sine at" ) > 0, "pulling a wire off an input leaves it with its usual number" );
	mixing_click ( made, shell_field ( made.made, "440.0" ) );
	mixing_type ( made, "220" );
	report.expect ( toning_file ( made ).find ( "node tone sine pitch 220.0 at" ) > 0, toning_file ( made ).get ( ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::BUTTON, "Add knob" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::CHOICE, "Number" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::MENU_ITEM, "knob" ) );
	report.expect ( toning_file ( made ).find ( "node tone sine pitch knob at" ) > 0, toning_file ( made ).get ( ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::CHOICE, "Add node" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::MENU_ITEM, "Noise" ) );
	report.expect ( toning_file ( made ).find ( "node noise noise at" ) > 0 && made.made.toning.node == "noise", "a node picked from the list is added and picked" );

	for ( int32_t i = 0; i < 7; i++ )
		workshop::shell_act ( made.made, "edit_undo" );

	toning_show ( made, 1920.0f, 1080.0f );
	report.expect ( toning_file ( made ) == before && made.made.toning.file.nodes.count ( ) == 2, "seven undos take all of it back" );
	mixing_bench_close ( made );

}

void tests::toning_view_measures_up ( check& report ) {

	mixing_bench made;
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 700.0f } };
	const char* nodes [ 4 ] = { "", "rain", "organ", "dull" };

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	build_write ( made.root, "hum.tone", "lathe tone 1\nknob weight 0.5 from 0 to 1\nwave pipes 1 0 0.5 0 0.25\nnode organ wave pipes pitch 110\nnode rain grains \"rain.wav\"\nnode dull lowpass in organ cut weight times 4000 plus 200\nout dull\n" );
	workshop::shell_act ( made.made, "tone_show path=hum.tone" );

	for ( const auto& size : sizes ) {

		for ( const char* node : nodes ) {

			stock::writer said;
			int32_t off = 0;
			int32_t rows = 0;

			made.made.toning.node = stock::text ( node );
			toning_show ( made, size [ 0 ], size [ 1 ] );

			int32_t notes = shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said );

			report.same ( notes, 0, said.empty ( ) ? "nothing is cut, overlaps or spills" : said.get ( ) );

			toning_rows ( made, rows, off );
			report.expect ( rows > 5 && off == 0, stock::writer ( ).number ( rows ).add ( " fields and pickers are one control tall and centered on their rows" ).take ( ).get ( ) );

		}

	}

	mixing_bench_close ( made );

}

void tests::toning_tries_a_sound_in_the_editor ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	build_write ( made.root, "hum.tone", "lathe tone 1\nnode tone sine\nout tone\n" );
	workshop::shell_act ( made.made, "sound_try path=hum.tone" );

	workshop::trying_state& state = made.made.trying;
	float frames [ 960 ];

	state.hearing.mixer.mix ( frames, 480 );

	report.expect ( workshop::trying_plays ( state, stock::text ( "hum.tone" ) ) && !state.hearing.aloud, "a tone plays in the editor, and in a test nobody hears it" );
	toning_show ( made, 1920.0f, 1080.0f );
	report.expect ( state.hearing.mixer.started ( ), "it plays on while the editor draws" );
	workshop::shell_act ( made.made, "sound_try_stop" );
	report.expect ( !state.hearing.mixer.started ( ), "until it is stopped, which closes the sound" );
	workshop::shell_act ( made.made, "sound_try path=none.wav" );
	report.expect ( made.made.status_wrong && made.made.status.find ( "none.wav" ) >= 0, made.made.status.get ( ) );
	mixing_bench_close ( made );

}

void tests::toning_reads_text_aloud_in_the_editor ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	workshop::trying_state& state = made.made.trying;
	stock::text file = stock::path_join ( made.root, "said/hello.wav" );
	stock::list < uint8_t > bytes;
	sound::clip heard;
	sound::wav_facts facts;
	float frames [ 960 ];

	workshop::shell_act ( made.made, "sound_say words=\"Hello there.\"" );
	state.hearing.mixer.mix ( frames, 480 );
	report.expect ( state.hearing.mixer.counts ( ).playing == 1 && !state.hearing.aloud, "the words play in the editor, and in a test nobody hears them" );
	workshop::shell_act ( made.made, "sound_try_stop" );
	workshop::shell_act ( made.made, "sound_say words=\"Hello there.\" speed=1.5 out=said/hello" );

	bool fine = os::file_load ( file, bytes ) == os::file_error::NONE && sound::wav_read ( bytes.data ( ), bytes.count ( ), heard, facts ) == sound::wav_status::OK;

	report.expect ( fine && heard.sample_rate == 24000, "they are written to a WAV file" );
	workshop::shell_act ( made.made, "sound_say words=Again out=said/hello.wav" );
	report.expect ( made.made.status_wrong, "a file that is there is left alone" );
	workshop::shell_act ( made.made, "sound_say words=\"...\"" );
	report.expect ( made.made.status_wrong, made.made.status.get ( ) );
	mixing_bench_close ( made );

}

void tests::toning_tests ( suite& into ) {

	into.add ( "toning_actions_edit_and_undo", toning_actions_edit_and_undo );
	into.add ( "toning_actions_refuse_what_would_break_it", toning_actions_refuse_what_would_break_it );
	into.add ( "toning_view_wires_nodes_and_undoes", toning_view_wires_nodes_and_undoes );
	into.add ( "toning_view_measures_up", toning_view_measures_up );
	into.add ( "toning_tries_a_sound_in_the_editor", toning_tries_a_sound_in_the_editor );
	into.add ( "toning_reads_text_aloud_in_the_editor", toning_reads_text_aloud_in_the_editor );

}
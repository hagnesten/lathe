#include "tests/drives_tests/drives_tests.h"
#include "tests/desk_tests/desk_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/mixing_tests/mixing_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "sound/mixing/altering/altering.h"
#include "sound/mixing/drives/drives.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::drives_read_and_write_back ( check& report ) {

	const char* file = "lathe mixer 1\nbus world\neffect world low_pass\nbus music\ndrive world low_pass frequency value depth at 0.0 18000.0 at 10.0 400.0 over 0.3\ndrive music gain level world at -40.0 0.0 at -10.0 -12.0\ndrive world gain every 4.0 at 0.0 -3.0 at 0.5 0.0 at 1.0 -3.0\n";
	sound::desk made;
	stock::text why;

	if ( !report.expect ( desk_from ( file, made, why ), why.empty ( ) ? "drives read" : why.get ( ) ) )
		return;

	report.expect ( made.drives.count ( ) == 3 && made.drives [ 0 ].by == sound::drive_by::VALUE && made.drives [ 0 ].source == "depth" && made.drives [ 0 ].over == 0.3f && made.drives [ 0 ].points [ 1 ].to == 400.0f, "a drive names what it turns, what it follows and its points" );
	report.expect ( made.drives [ 1 ].by == sound::drive_by::LEVEL && made.drives [ 2 ].by == sound::drive_by::TIME && made.drives [ 2 ].every == 4.0f, "it follows a bus's level or time too" );
	report.expect ( sound::desk_text ( made ).find ( "drive world low_pass frequency value depth at 0.0 18000.0 at 10.0 400.0 over 0.3\ndrive music gain level world at -40.0 0.0 at -10.0 -12.0\ndrive world gain every 4.0 at 0.0 -3.0 at 0.5 0.0 at 1.0 -3.0\n" ) > 0, sound::desk_text ( made ).get ( ) );
	sound::altering_bus_name ( made, 1, stock::text ( "ground" ) );
	sound::altering_effect_name ( made, 1, 0, stock::text ( "soft" ) );
	report.expect ( made.drives [ 0 ].bus == "ground" && made.drives [ 0 ].effect == "soft" && made.drives [ 1 ].source == "ground", "a renamed bus or effect is renamed in its drives" );
	sound::altering_effect_remove ( made, 1, 0 );
	report.same ( made.drives.count ( ), 2, "removing an effect takes its drive" );
	sound::altering_bus_remove ( made, 1 );
	report.same ( made.drives.count ( ), 0, "and removing a bus takes every drive on it or by it" );

}

void tests::drives_refuse_at_their_line ( check& report ) {

	const char* lines [ 9 ] [ 2 ] = {
		{ "drive sea gain value a at 0 0 at 1 1", "line 4: there is no bus named sea above this line" },
		{ "drive world low_pass wet value a at 0 0 at 1 1", "line 4: world has no wet on an effect named low_pass" },
		{ "drive world gain value a at 0 0", "line 4: a drive needs at least two points, as in at 0 400 at 1 20000" },
		{ "drive world gain value a at 1 0 at 1 1", "line 4: each point of a drive comes after the one before it" },
		{ "drive world gain value a at 0 0 at 1 40", "line 4: world gain is from -96 to 24" },
		{ "drive world gain level sea at 0 0 at 1 1", "line 4: there is no bus named sea above this line" },
		{ "drive world gain every 0 at 0 0 at 1 1", "line 4: a drive comes round every 0.05 to 3600 seconds" },
		{ "drive world gain speed at 0 0 at 1 1", "line 4: a drive follows value and a name, level and a bus, or every and seconds" },
		{ "drive world gain value a at 0 0 at 1 1\ndrive world gain value b at 0 0 at 1 1", "line 5: something already drives world gain" }
	};

	for ( const auto& line : lines ) {

		stock::text file = stock::writer ( ).add ( "lathe mixer 1\nbus world\neffect world low_pass\n" ).add ( line [ 0 ] ).add ( "\n" ).take ( );
		sound::desk made;
		stock::text why;

		report.expect ( !desk_from ( file.get ( ), made, why ) && why == line [ 1 ], why.get ( ) );

	}

}

void tests::drives_bend_between_their_points ( check& report ) {

	sound::desk made;
	stock::text why;

	desk_from ( "lathe mixer 1\nbus world\neffect world low_pass\ndrive world low_pass frequency value a at 0 400 at 2 1600\ndrive world gain value a at 0 -12 at 1 0 at 3 -6\n", made, why );
	report.expect ( sound::drives_even ( made, made.drives [ 0 ] ) && !sound::drives_even ( made, made.drives [ 1 ] ), "frequencies bend by octaves and gains by decibels" );
	report.close ( sound::drives_value ( made.drives [ 0 ], 1.0f, true ), 800.0, 0.01, "halfway over two octaves from 400 Hz is one octave up" );
	report.close ( sound::drives_value ( made.drives [ 1 ], 0.25f, false ), -9.0, 1e-5, "a quarter of the way from -12 to 0 is -9" );
	report.close ( sound::drives_value ( made.drives [ 1 ], 2.0f, false ), -3.0, 1e-5, "the next stretch has its own slope" );
	report.expect ( sound::drives_value ( made.drives [ 1 ], -5.0f, false ) == -12.0f && sound::drives_value ( made.drives [ 1 ], 50.0f, false ) == -6.0f, "outside the points the ends hold" );

	sound::desk_drive& one = made.drives [ 1 ];

	sound::drives_put ( one, { 2.0f, -20.0f } );
	sound::drives_put ( one, { 1.0f, -1.0f } );
	report.expect ( one.points.count ( ) == 4 && one.points [ 1 ].to == -1.0f && one.points [ 2 ].at == 2.0f, "a new point goes in its place, or changes the one there" );

}

void tests::drives_follow_a_value_a_level_and_time ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-drives", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "game.mixer" );
	play::hearing_state state;
	lathe::sound_request ask;
	float left = 0.0f;
	float right = 0.0f;

	hearing_tone_file ( stock::path_join ( root, "tone.wav" ) );
	hearing_write ( file, "lathe mixer 1\nbus world\nbus music\ndrive world gain value hurt at 0 0 at 1 -12.0412\ndrive music gain level world at -60 0 at -20 -12\ndrive master gain every 4 at 0 0 at 0.5 -12 at 1 0 over 0\n" );
	state.root = root;
	state.mixer_file = file;
	play::hearing_start ( state, false );
	ask.name = "tone.wav";
	ask.bus = "world";
	play::hearing_ask ( state, ask );
	play::hearing_drive ( state, 0.0 );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.expect ( stock::abs ( left - 300.0f ) < 1.0f, stock::writer ( ).add ( "a value nobody set is 0, so the bus is at full level: " ).real ( left ).take ( ).get ( ) );
	ask.act = lathe::sound_act::VALUE;
	ask.name = "hurt";
	ask.bus = nullptr;
	ask.value = 0.5f;
	report.expect ( play::hearing_ask ( state, ask ), "game code sets a value by name" );
	play::hearing_drive ( state, 0.0 );
	hearing_energy ( state, left, right );
	hearing_energy ( state, left, right );
	report.expect ( stock::abs ( left - 75.0f ) < 1.0f, stock::writer ( ).add ( "half of 12 dB down is a quarter of the energy: " ).real ( left ).take ( ).get ( ) );
	play::hearing_drive ( state, 0.0 );
	report.expect ( state.rig.buses [ 2 ].decibels == -12.0f, stock::writer ( ).add ( "a bus as loud as this one holds the music 12 dB down: " ).real ( state.rig.buses [ 2 ].decibels ).take ( ).get ( ) );
	play::hearing_drive ( state, 1.0 );
	report.close ( state.rig.buses [ 0 ].decibels, -6.0, 1e-4, "a second into a round of four is halfway to its middle" );
	play::hearing_drive ( state, 1.0 );
	report.close ( state.rig.buses [ 0 ].decibels, -12.0, 1e-4, "two seconds in is the middle" );
	play::hearing_drive ( state, 2.0 );
	report.close ( state.rig.buses [ 0 ].decibels, 0.0, 1e-4, "and four begin again" );
	hearing_write ( file, "lathe mixer 1\nbus world\nbus music\ndrive world gain value hurt at 0 0 at 1 -24.0824\n" );
	play::hearing_mixer_check ( state );
	play::hearing_drive ( state, 0.0 );
	report.close ( state.rig.buses [ 1 ].decibels, -12.0412, 1e-3, "a drive changed in the file is followed at once with the value the game had set" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::drives_are_made_in_the_mixer_view ( check& report ) {

	mixing_bench made;
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 700.0f } };

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\neffect world low_pass\n" ) )
		return;

	stock::text before = mixing_file ( made );

	mixing_show ( made, 1920.0f, 1080.0f );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::CHOICE, "Add drive" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::MENU_ITEM, "world: gain" ) );
	report.expect ( mixing_file ( made ).find ( "drive world gain value value at 0.0 0.0 at 1.0 0.0\n" ) > 0 && shell_field ( made.made, "value" ), mixing_file ( made ).get ( ) );
	mixing_click ( made, shell_field ( made.made, "value" ) );
	mixing_type ( made, "depth" );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::BUTTON, "Add point" ) );
	report.expect ( mixing_file ( made ).find ( "drive world gain value depth at 0.0 0.0 at 0.5 0.0 at 1.0 0.0\n" ) > 0, mixing_file ( made ).get ( ) );
	mixing_click ( made, shell_field ( made.made, "0.5" ) );
	mixing_type ( made, "0.25" );
	report.expect ( mixing_file ( made ).find ( "at 0.25 0.0" ) > 0 && mixing_file ( made ).find ( "at 0.5 " ) < 0, "a point is moved by its place" );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::CHOICE, "A game value" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::MENU_ITEM, "A bus's level" ) );
	report.expect ( mixing_file ( made ).find ( "drive world gain level master at -60.0 0.0 at -45.0 0.0 at 0.0 0.0\n" ) > 0, mixing_file ( made ).get ( ) );

	for ( const auto& size : sizes ) {

		stock::writer said;

		mixing_show ( made, size [ 0 ], size [ 1 ] );
		report.same ( shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said ), 0, said.empty ( ) ? "nothing is cut, overlaps or spills" : said.get ( ) );

		const gui::node* place = shell_field ( made.made, "-60.0" );
		const gui::node* follows = shell_node ( made.made, gui::node_kind::CHOICE, "A bus's level" );

		report.expect ( place && follows && place->height == made.made.look.control_height && follows->height == place->height, "points and pickers are one control tall" );

	}

	mixing_show ( made, 1920.0f, 1080.0f );

	for ( int32_t i = 0; i < 5; i++ )
		workshop::shell_act ( made.made, "edit_undo" );

	report.expect ( mixing_file ( made ) == before, "five undos take all of it back" );
	mixing_bench_close ( made );

}

void tests::drives_tests ( suite& into ) {

	into.add ( "drives_read_and_write_back", drives_read_and_write_back );
	into.add ( "drives_refuse_at_their_line", drives_refuse_at_their_line );
	into.add ( "drives_bend_between_their_points", drives_bend_between_their_points );
	into.add ( "drives_follow_a_value_a_level_and_time", drives_follow_a_value_a_level_and_time );
	into.add ( "drives_are_made_in_the_mixer_view", drives_are_made_in_the_mixer_view );

}
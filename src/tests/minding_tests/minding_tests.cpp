#include "tests/minding_tests/minding_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/saving_tests/saving_tests.h"
#include "world/scenes/scenes.h"

bool tests::minding_bench ( check& report, play::play_state& game, stock::text& folder ) {

	world::world authored;
	world::scene_set set;
	stock::list < code::module_entry > modules;

	if ( folder.empty ( ) && !report.expect ( os::folder_temp_make ( "minding", folder ) == os::file_error::NONE, "a folder for the choices" ) )
		return false;

	game.minding.path = stock::path_join ( folder, MINDING_FILE );

	return saving_house ( report, authored, set ) && report.expect ( play::play_start ( game, authored, modules ), "a game starts" );

}

bool tests::minding_sets ( play::play_state& game, lathe::choice_act act, const char* name, double number ) {

	return play::minding_hear ( &game, act, name, &number, nullptr );

}

bool tests::minding_says ( play::play_state& game, const char* name, const char* words ) {

	return play::minding_hear ( &game, lathe::choice_act::SET_WORDS, name, nullptr, &words );

}

double tests::minding_number ( play::play_state& game, lathe::choice_act act, const char* name ) {

	double number = -1.0;

	play::minding_hear ( &game, act, name, &number, nullptr );

	return number;

}

void tests::choices_come_back_in_the_next_session ( check& report ) {

	play::play_state game;
	stock::text folder;
	const char* words = nullptr;

	if ( !minding_bench ( report, game, folder ) )
		return;

	report.expect ( minding_sets ( game, lathe::choice_act::SET_NUMBER, "volume", 0.25 ), "a number is kept" );
	report.expect ( minding_sets ( game, lathe::choice_act::SET_SWITCH, "invert-look", 1.0 ), "a switch is kept" );
	report.expect ( minding_says ( game, "name", "Ada \"the\" second\nline" ), "a text with quotes and a line break is kept" );
	report.expect ( minding_sets ( game, lathe::choice_act::SET_NUMBER, "gone", 3.0 ) && minding_sets ( game, lathe::choice_act::DROP, "gone", 0.0 ), "one is dropped again" );
	play::play_stop ( game );

	if ( !minding_bench ( report, game, folder ) )
		return;

	report.expect ( minding_number ( game, lathe::choice_act::NUMBER, "volume" ) == 0.25, "the number is there in the next session" );
	report.expect ( minding_number ( game, lathe::choice_act::SWITCH, "invert-look" ) == 1.0, "so is the switch" );
	report.expect ( play::minding_hear ( &game, lathe::choice_act::WORDS, "name", nullptr, &words ) && words && stock::text ( words ) == "Ada \"the\" second\nline", "and the text" );
	report.expect ( !minding_sets ( game, lathe::choice_act::HAS, "gone", 0.0 ), "what was dropped is not" );
	report.expect ( !minding_sets ( game, lathe::choice_act::SWITCH, "volume", 0.0 ), "a number is not a switch" );
	play::play_stop ( game );
	os::folder_remove_tree ( folder );

}

void tests::choices_are_written_a_while_after_a_change ( check& report ) {

	play::play_state game;
	stock::text folder;

	if ( !minding_bench ( report, game, folder ) )
		return;

	minding_sets ( game, lathe::choice_act::SET_NUMBER, "volume", 0.5 );
	play::minding_settle ( game );
	report.expect ( !os::file_exists ( game.minding.path ), "nothing is written in the frame of the change" );
	game.minding.changed = os::clock_now ( ) - MINDING_WAIT;
	play::minding_settle ( game );
	report.expect ( os::file_exists ( game.minding.path ) && game.minding.changed == 0, "it is written once the wait is over" );
	minding_sets ( game, lathe::choice_act::SET_NUMBER, "volume", 0.5 );
	report.expect ( game.minding.changed == 0, "the same value again is no change" );
	play::play_stop ( game );
	os::folder_remove_tree ( folder );

}

void tests::choices_refuse_what_cannot_be_kept ( check& report ) {

	play::play_state game;
	stock::text folder;
	stock::text many = stock::writer ( ).repeat ( 'a', MINDING_WORDS_MOST + 1 ).take ( );
	double zero = 0.0;

	if ( !minding_bench ( report, game, folder ) )
		return;

	report.expect ( !minding_sets ( game, lathe::choice_act::SET_NUMBER, "", 1.0 ), "an empty name" );
	report.expect ( !minding_sets ( game, lathe::choice_act::SET_NUMBER, "Loud Music", 1.0 ), "a name with a space and capitals" );
	report.expect ( !minding_sets ( game, lathe::choice_act::SET_NUMBER, nullptr, 1.0 ), "no name" );
	report.expect ( !minding_sets ( game, lathe::choice_act::SET_NUMBER, "volume", zero / zero ), "a number that is none" );
	report.expect ( !minding_says ( game, "name", many.get ( ) ), "a text that is too long" );
	game.watch.on = true;
	report.expect ( !minding_sets ( game, lathe::choice_act::SET_NUMBER, "volume", 1.0 ), "a change while a recording is watched" );
	game.watch.on = false;
	report.expect ( game.minding.kept.empty ( ), "none of them is kept" );
	play::play_stop ( game );
	os::folder_remove_tree ( folder );

}

void tests::choices_read_past_damaged_lines ( check& report ) {

	const char* torn = "lathe choices 1\nnumber \"volume\" 0.5\nnumber \"volume\"\nswitch \"look\" maybe\nnumber \"Bad Name\" 1\nswitch \"look\" on\nwords \"name\" \"Ada\"\n";
	const char* newer = "lathe choices 2\nnumber \"volume\" 0.5\n";
	stock::list < play::minded > kept;

	play::minding_read ( torn, stock::text ( torn ).size ( ), kept );

	if ( !report.expect ( kept.count ( ) == 3, "the three whole lines are read" ) )
		return;

	report.expect ( kept [ 0 ].number == 0.5 && kept [ 1 ].number == 1.0 && kept [ 2 ].words == "Ada", "with their values" );

	stock::list < uint8_t > bytes;

	kept [ 0 ].number = static_cast < double > ( 0.7f );
	kept [ 1 ].kind = play::minded_kind::NUMBER;
	kept [ 1 ].number = 12.0;
	play::minding_write ( kept, bytes );

	stock::text written ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	report.expect ( written == "lathe choices 1\nnumber \"volume\" 0.7\nnumber \"look\" 12\nwords \"name\" \"Ada\"\n", written.get ( ) );
	kept.clear ( );
	play::minding_read ( newer, stock::text ( newer ).size ( ), kept );
	report.expect ( kept.empty ( ), "a file of a newer kind is not guessed at" );

}

void tests::choices_are_shared_with_a_joined_game ( check& report ) {

	play::play_state game;
	play::play_state joined;
	stock::text folder;

	if ( !minding_bench ( report, game, folder ) )
		return;

	joined.minding.owner = &play::minding_of ( game );
	minding_sets ( game, lathe::choice_act::SET_NUMBER, "volume", 0.5 );
	report.expect ( minding_number ( joined, lathe::choice_act::NUMBER, "volume" ) == 0.5, "a joined game sees what was chosen before it" );
	play::play_stop ( game );
	minding_sets ( joined, lathe::choice_act::SET_NUMBER, "speed", 2.0 );
	play::minding_forget ( joined );
	report.expect ( minding_number ( game, lathe::choice_act::NUMBER, "speed" ) == 2.0 && minding_number ( game, lathe::choice_act::NUMBER, "volume" ) == 0.5, "what is chosen in it is kept beside the rest" );
	play::minding_forget ( game );
	os::folder_remove_tree ( folder );

}

void tests::only_frame_systems_take_choices ( check& report ) {

	report.expect ( generator_refuses ( "namespace game { [[lathe::system ( tick )]] void a ( lathe::choices kept ); }", "", "the only one that knows what this player chose" ), "a tick system is refused" );
	report.expect ( generator_refuses ( "namespace game { [[lathe::system ( draw )]] void a ( lathe::choices kept ); }", "", "the only one that knows what this player chose" ), "and so is one that draws" );

}

void tests::minding_tests ( suite& into ) {

	into.add ( "choices_come_back_in_the_next_session", choices_come_back_in_the_next_session );
	into.add ( "choices_are_written_a_while_after_a_change", choices_are_written_a_while_after_a_change );
	into.add ( "choices_refuse_what_cannot_be_kept", choices_refuse_what_cannot_be_kept );
	into.add ( "choices_read_past_damaged_lines", choices_read_past_damaged_lines );
	into.add ( "choices_are_shared_with_a_joined_game", choices_are_shared_with_a_joined_game );
	into.add ( "only_frame_systems_take_choices", only_frame_systems_take_choices );

}
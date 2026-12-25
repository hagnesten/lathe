#include "tests/caption_tests/caption_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/interface_tests/interface_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "tests/speaking_tests/speaking_tests.h"
#include "gui/game/subtitles/subtitles.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/captioning/captioning.h"
#include "play/interface/interface.h"
#include "play/session/session.h"
#include "ship/bundle/bundle.h"
#include "sound/sources/captions/captions.h"
#include "stock/strings/paths/paths.h"

void tests::captions_read_and_write ( check& report ) {

	sound::caption_file made;
	stock::text why;
	stock::text good = stock::text ( "lathe captions 1\nspeech \"guard.halt\" at 0.5 for 2 by \"names.guard\"\nsound \"door.creak\"\n" );

	bool fine = sound::captions_read ( good.get ( ), good.size ( ), made, why );

	if ( !report.expect ( fine && made.lines.count ( ) == 2, why.get ( ) ) )
		return;

	report.expect ( made.lines [ 0 ].spoken && made.lines [ 0 ].key == "guard.halt" && made.lines [ 0 ].speaker == "names.guard" && made.lines [ 0 ].start == 0.5f && made.lines [ 0 ].seconds == 2.0f, "speech has a text, a start, a length and a speaker" );
	report.expect ( !made.lines [ 1 ].spoken && made.lines [ 1 ].start == 0.0f && made.lines [ 1 ].seconds == 0.0f, "a sound needs only its text" );

	stock::text again = sound::captions_text ( made );
	sound::caption_file second;

	fine = sound::captions_read ( again.get ( ), again.size ( ), second, why );
	report.expect ( fine && sound::captions_text ( second ) == again, "written and read again it is the same" );
	report.expect ( sound::captions_beside ( stock::text ( "sounds/halt.wav" ) ) == "sounds/halt.captions" && sound::captions_known ( stock::text ( "a/b.captions" ) ) && !sound::captions_known ( stock::text ( "a/b.wav" ) ), "the file has its sound's name" );

	const char* bad [ 5 ] = { "lathe sounds 1\n", "lathe captions 1\nshout \"a\"\n", "lathe captions 1\nspeech halt\n", "lathe captions 1\nspeech \"a\" for 90\n", "lathe captions 1\nspeech \"a\" until 3\n" };

	for ( const char* one : bad ) {

		fine = sound::captions_read ( one, static_cast < int32_t > ( stock::length ( one ) ), made, why );
		report.expect ( !fine && why.starts ( "line " ) && made.lines.empty ( ), one );

	}

}

void tests::captions_follow_their_sound_and_language ( check& report ) {

	play::play_state play;
	stock::text root;
	gui::stage& on = play.stage;
	play::captioning_state& captions = play.hearing.captions;

	if ( !report.expect ( os::folder_temp_make ( "lathe-captions", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	build_write ( root, "strings/en.strings", "lathe strings 1\nlanguage en \"English\"\nstring halt \"Stop right there\"\nstring guard \"Guard\"\nstring creak \"door creaks\"\n" );
	build_write ( root, "strings/fr.strings", "lathe strings 1\nlanguage fr \"French\"\nstring halt \"Ne bougez plus\"\nstring guard \"Garde\"\nstring creak \"la porte grince\"\n" );
	build_write ( root, "sounds/halt.captions", "lathe captions 1\nspeech \"halt\" for 2 by \"guard\"\nsound \"creak\" at 1 for 2\n" );
	speaking_tone ( stock::path_join ( root, "sounds/halt.wav" ), 4800 );
	speaking_tone ( stock::path_join ( root, "strings/fr/sounds/halt.wav" ), 4800 );
	play.hearing.root = root;
	play::interface_strings_load ( on, root, stock::text ( "strings" ), stock::text ( "en" ) );
	play::play_speak ( play );

	if ( !report.expect ( play::hearing_start ( play.hearing, false ), "the sound starts without a device" ) )
		return;

	report.expect ( play::hearing_play ( play.hearing, "halt", nullptr, 1.0f, 1.0f ), "the line plays" );
	play::captioning_show ( captions, on );
	report.expect ( on.captioned.count ( ) == 1 && on.captioned [ 0 ] == "Guard: Stop right there", "its text shows at once, with who says it" );

	play::captioning_pass ( captions, 1.5 );
	play::captioning_show ( captions, on );
	report.expect ( on.captioned.count ( ) == 1, "a sound is left out when only speech is wanted" );
	on.captions = lathe::ui_captions::ALL;
	play::captioning_show ( captions, on );
	report.expect ( on.captioned.count ( ) == 2 && on.captioned [ 1 ] == "[door creaks]", "and comes in brackets when all are" );
	gui::strings_pick ( on.languages, "fr" );
	play::captioning_show ( captions, on );
	report.expect ( on.captioned.count ( ) == 2 && on.captioned [ 0 ] == "Garde: Ne bougez plus", "another language changes captions already on the screen" );
	play::captioning_pass ( captions, 1.0 );
	play::captioning_show ( captions, on );
	report.expect ( on.captioned.count ( ) == 1 && on.captioned [ 0 ] == "[la porte grince]", "each goes when its time is over" );
	on.captions = lathe::ui_captions::OFF;
	play::captioning_show ( captions, on );
	report.expect ( on.captioned.empty ( ), "off shows none" );

	play::captioning_pass ( captions, 10.0 );
	on.captions = lathe::ui_captions::SPEECH;
	play::play_speak ( play );
	play::hearing_play ( play.hearing, "halt", nullptr, 1.0f, 1.0f );
	report.expect ( captions.due.count ( ) == 2, "a dubbed line without captions of its own uses the game's" );
	play::captioning_pass ( captions, 10.0 );
	build_write ( root, "strings/fr/sounds/halt.captions", "lathe captions 1\nspeech \"halt\"\n" );
	play::hearing_play ( play.hearing, "halt", nullptr, 1.0f, 1.0f );
	play::captioning_show ( captions, on );
	report.expect ( captions.due.count ( ) == 1 && on.captioned.count ( ) == 1 && captions.due [ 0 ].line.seconds == gui::subtitles_seconds ( on.captioned [ 0 ] ), "one with its own uses those, and stays as long as it takes to read" );
	play::captioning_pass ( captions, 10.0 );

	lathe::sound_request ask;

	ask.act = lathe::sound_act::CAPTION;
	ask.name = "creak";
	ask.seconds = 3.0f;
	ask.value = 0.0f;
	report.expect ( play::hearing_ask ( play.hearing, ask ), "a game shows a caption without a file" );
	play::captioning_show ( captions, on );
	report.expect ( on.captioned.empty ( ), "which follows the player's choice as well" );

	const float all = static_cast < float > ( lathe::ui_captions::ALL );
	const float wrong = 7.0f;

	gui::stage_set ( on, lathe::ui_property::CAPTIONS, &all, 1 );
	gui::stage_set ( on, lathe::ui_property::CAPTIONS, &wrong, 1 );
	play::captioning_show ( captions, on );
	report.expect ( on.captions == lathe::ui_captions::ALL && on.captioned.count ( ) == 1 && on.captioned [ 0 ] == "[la porte grince]", "the game sets that choice, and one that does not exist changes nothing" );

	build_write ( root, "sounds/bell.captions", "lathe captions 1\nspeech\n" );
	speaking_tone ( stock::path_join ( root, "sounds/bell.wav" ), 4800 );
	play::hearing_play ( play.hearing, "bell", nullptr, 1.0f, 1.0f );
	report.expect ( play.hearing.problem.starts ( "the captions bell.captions: line 2" ), play.hearing.problem.get ( ) );
	play::hearing_stop ( play.hearing );

	ship::ship_request asked;
	stock::list < stock::text > shipped;

	asked.content = root;
	ship::ship_sound_files ( asked, shipped );
	report.expect ( shipped.find ( stock::text ( "sounds/halt.captions" ) ) >= 0 && shipped.find ( stock::text ( "strings/fr/sounds/halt.captions" ) ) >= 0, "a shipped game takes its captions along" );
	os::folder_remove_tree ( root );

}

void tests::captions_are_drawn_inside_the_screen ( check& report ) {

	interface_bench bench;

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	gui::stage& on = bench.on;

	on.captioned.push ( stock::text ( "Guard: This is a long line that a guard says while the player hides behind the crates at the far end of the harbor, and it has to wrap" ) );
	on.captioned.push ( stock::text ( "[door creaks]" ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		gui::stage_begin ( on, &bench.font, 1, 640.0f, 360.0f );
		bench.screen.panel ( "left open" );
		gui::stage_end ( on );

	}

	int32_t found = 0;
	float below = 0.0f;

	for ( const gui::node& one : on.ui.nodes ) {

		if ( one.kind != gui::node_kind::TEXT )
			continue;

		found++;
		report.expect ( one.x >= 0.0f && one.x + one.width <= 640.0f && one.y >= below && one.y + one.height <= 360.0f, "each caption is on the screen, below the one before" );
		report.expect ( stock::abs ( one.x + one.width * 0.5f - 320.0f ) <= 1.0f, "and in the middle" );
		below = one.y + one.height;

	}

	report.same ( found, 2, "both captions are drawn, also over a panel the game left open" );

}

void tests::captions_are_picked_in_the_editor ( check& report ) {

	shell_bench bench;
	workshop::project open;
	gui::stage& on = bench.made.play.stage;

	shell_bench_start ( bench );
	bench.at.game = &open;
	shell_bench_open ( bench );

	workshop::action_result said = workshop::actions_command ( bench.registry, bench.at, "game_captions shown=all text=door" );

	play::captioning_show ( bench.made.play.hearing.captions, on );
	report.expect ( said.fine && on.captions == lathe::ui_captions::ALL && on.captioned.count ( ) == 1 && on.captioned [ 0 ] == "[door]", said.message.get ( ) );
	said = workshop::actions_command ( bench.registry, bench.at, "game_captions shown=speech" );
	play::captioning_show ( bench.made.play.hearing.captions, on );
	report.expect ( said.fine && on.captions == lathe::ui_captions::SPEECH && on.captioned.empty ( ), "speech leaves the sound out" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "game_captions shown=some" ).fine, "a choice that is not offered is refused" );

	play::captioning_state& captions = bench.made.play.hearing.captions;

	on.captions = lathe::ui_captions::ALL;

	for ( int32_t i = 0; i <= 4; i++ )
		play::captioning_stopped ( captions, on, 100.0 + i * 0.25 );

	report.same ( on.captioned.count ( ), 1, "with the game stopped it stays while it is read" );

	for ( int32_t i = 5; i <= 8; i++ )
		play::captioning_stopped ( captions, on, 100.0 + i * 0.25 );

	report.same ( on.captioned.count ( ), 0, "and then goes" );
	workshop::actions_command ( bench.registry, bench.at, "game_captions shown=all text=door" );
	play::hearing_stop ( bench.made.play.hearing );
	report.expect ( captions.due.empty ( ), "a game that ends leaves none behind" );

}

void tests::caption_tests ( suite& into ) {

	into.add ( "captions_read_and_write", captions_read_and_write );
	into.add ( "captions_follow_their_sound_and_language", captions_follow_their_sound_and_language );
	into.add ( "captions_are_drawn_inside_the_screen", captions_are_drawn_inside_the_screen );
	into.add ( "captions_are_picked_in_the_editor", captions_are_picked_in_the_editor );

}
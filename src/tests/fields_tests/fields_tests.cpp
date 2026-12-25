#include "tests/fields_tests/fields_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "world/scenes/scenes.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "stock/strings/writer/writer.h"

tests::fields_bench::~fields_bench ( ) {

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

bool tests::fields_start ( fields_bench& bench, check& report ) {

	stock::text file;
	stock::text why;

	if ( !report.expect ( content_bench ( bench.root, file ) && workshop::project_open ( file, bench.game, why ), why.get ( ) ) )
		return false;

	journal_bench_start ( bench.scene );
	workshop::actions_builtin ( bench.registry );
	fonts::pixel_font_open ( bench.bytes, bench.font );
	bench.at.doc = &bench.scene.doc;
	bench.at.game = &bench.game;
	bench.one = workshop::journal_create ( bench.scene.doc );
	workshop::journal_set ( bench.scene.doc, bench.one, "health.amount", "6" );
	workshop::shell_start ( bench.made, &bench.scene.doc, bench.registry, bench.at, &bench.font, true );
	bench.made.selected = bench.one;

	return true;

}

void tests::fields_show ( fields_bench& bench, const char* line ) {

	workshop::shell_act ( bench.made, line );
	shell_frame_at ( bench.made, nullptr, false );
	shell_frame_at ( bench.made, nullptr, false );

}

bool tests::fields_type ( fields_bench& bench, const char* hint, const char* words, gui::field_end how ) {

	const gui::node* found = shell_hinted ( bench.made, hint );

	if ( !found )
		found = shell_field ( bench.made, hint );

	if ( !found )
		return false;

	gui::node field = *found;

	shell_frame_at ( bench.made, &field, false );
	shell_frame_at ( bench.made, &field, true );
	shell_frame_at ( bench.made, &field, false );
	bench.made.ui.keys.chord = stock::text ( "Ctrl+A" );
	shell_frame_at ( bench.made, &field, false );
	bench.made.ui.keys.typed = stock::text ( words );
	shell_frame_at ( bench.made, &field, false );

	if ( bench.made.ui.focus != field.id || bench.made.ui.editing != words )
		return false;

	bench.made.ui.keys.enter = how == gui::field_end::ENTERED;
	bench.made.ui.keys.escape = how == gui::field_end::CANCELED;
	shell_frame_point ( bench.made, 640.0f, 716.0f, how == gui::field_end::LEFT );
	shell_frame_point ( bench.made, 640.0f, 716.0f, false );
	shell_frame_point ( bench.made, 640.0f, 716.0f, false );

	bool waits = how == gui::field_end::ENTERED && bench.made.ui.focus == field.id && bench.made.ui.editing.empty ( );

	return bench.made.ui.focus == 0 || waits;

}

void tests::fields_console_runs_only_on_enter ( check& report ) {

	const char* hint = "Run an action; Tab completes";
	fields_bench bench;

	if ( !fields_start ( bench, report ) )
		return;

	fields_show ( bench, "view_show view=console" );

	int32_t steps = bench.scene.doc.steps.count ( );

	report.expect ( fields_type ( bench, hint, "entity_create", gui::field_end::LEFT ) && bench.scene.doc.steps.count ( ) == steps, "clicking away from a typed command does not run it" );

	const gui::node* line = shell_hinted ( bench.made, hint );

	if ( !report.expect ( line && line->words == "entity_create", "and keeps it in the line" ) )
		return;

	report.expect ( fields_type ( bench, hint, "entity_create", gui::field_end::CANCELED ) && bench.scene.doc.steps.count ( ) == steps && shell_hinted ( bench.made, hint )->words.empty ( ), "Escape empties the line without running it" );
	report.expect ( fields_type ( bench, hint, "entity_create", gui::field_end::ENTERED ) && bench.scene.doc.steps.count ( ) == steps + 1 && shell_hinted ( bench.made, hint )->words.empty ( ), "Enter runs it once and empties the line" );

}

void tests::fields_that_create_act_only_on_enter ( check& report ) {

	const gui::field_end quiet [ 2 ] = { gui::field_end::LEFT, gui::field_end::CANCELED };
	fields_bench bench;

	if ( !fields_start ( bench, report ) )
		return;

	const world::world& in = bench.scene.game;
	int32_t label = bench.scene.types.label;

	fields_show ( bench, "view_show view=inspector" );

	for ( gui::field_end how : quiet )
		report.expect ( fields_type ( bench, "Add component", "label", how ) && !world::world_has ( in, world::scenes_find ( in, bench.one ), label ), "leaving or canceling Add component adds nothing" );

	report.expect ( fields_type ( bench, "Add component", "label", gui::field_end::ENTERED ) && world::world_has ( in, world::scenes_find ( in, bench.one ), label ), "Enter adds it" );

	fields_show ( bench, "view_show view=states" );

	for ( gui::field_end how : quiet )
		report.expect ( fields_type ( bench, "Name of a new state", "Camp", how ) && bench.made.shelving.listed.empty ( ), "leaving or canceling a state's name saves none" );

	report.expect ( fields_type ( bench, "Name of a new state", "Camp", gui::field_end::ENTERED ) && bench.made.shelving.listed.count ( ) == 1, "Enter saves it" );

	fields_show ( bench, "view_show view=presets" );

	for ( gui::field_end how : quiet )
		report.expect ( fields_type ( bench, "Name of a new preset", "Six", how ) && bench.made.presets.files.empty ( ), "leaving or canceling a preset's name saves none" );

	report.expect ( fields_type ( bench, "Name of a new preset", "Six", gui::field_end::ENTERED ) && bench.made.presets.files.count ( ) == 1, "Enter saves it" );

	fields_type ( bench, "Name of a new preset", "Seven", gui::field_end::LEFT );
	shell_click ( bench.made, gui::node_kind::BUTTON, "Save preset" );
	shell_frame_at ( bench.made, nullptr, false );
	report.expect ( bench.made.presets.files.count ( ) == 1 && bench.made.presets.files [ 0 ].presets.count ( ) == 2, "a name left in the field is what Save preset uses" );

}

void tests::fields_of_settings_keep_what_was_typed ( check& report ) {

	fields_bench bench;

	if ( !fields_start ( bench, report ) )
		return;

	fields_show ( bench, "settings_show page=project" );

	gui::node name = *shell_field ( bench.made, bench.game.name.get ( ) );
	gui::node width = *shell_field ( bench.made, stock::writer ( ).number ( bench.game.width ).get ( ) );

	shell_scroll_to ( bench.made, name.x, width.y, name.y );

	stock::text shown = stock::writer ( ).number ( bench.game.width ).take ( );
	workshop::project written;
	stock::text why;

	report.expect ( fields_type ( bench, shown.get ( ), "1111", gui::field_end::CANCELED ) && shell_field ( bench.made, shown.get ( ) ) != nullptr, "Escape puts a setting back" );
	report.expect ( fields_type ( bench, shown.get ( ), "1111", gui::field_end::LEFT ) && workshop::project_open ( bench.game.file, written, why ) && written.width == 1111, "clicking elsewhere writes the typed width to the project" );
	report.expect ( fields_type ( bench, "1111", "1222", gui::field_end::ENTERED ) && workshop::project_open ( bench.game.file, written, why ) && written.width == 1222, "and so does Enter" );

}

bool tests::fields_shows_words ( const fields_bench& bench, const char* words ) {

	int32_t size = stock::length ( words );

	for ( const gui::node& one : bench.made.ui.nodes ) {

		bool same = one.words.size ( ) == size;

		for ( int32_t i = 0; same && i < size; i++ )
			same = one.words [ i ] == words [ i ] || ( one.words [ i ] == '\n' && words [ i ] == ' ' );

		if ( same )
			return true;

	}

	return false;

}

void tests::fields_settings_say_when_systems_run ( check& report ) {

	fields_bench bench;
	world::schedule plan;
	world::system_record walk;
	world::system_record menu;
	world::system_record grow;

	if ( !fields_start ( bench, report ) )
		return;

	walk.name = stock::text ( "walk" );
	walk.ahead = true;
	menu.name = stock::text ( "menu" );
	menu.when = world::phase::BEFORE_TICK;
	menu.always = true;
	grow.name = stock::text ( "grow" );
	plan.systems.push ( walk );
	plan.systems.push ( menu );
	plan.systems.push ( grow );
	bench.made.authoring_plan = &plan;
	fields_show ( bench, "settings_show page=project" );
	report.expect ( fields_shows_words ( bench, "walk" ) && fields_shows_words ( bench, "menu" ) && fields_shows_words ( bench, "grow" ), "the project page lists the systems of the game before play" );
	report.expect ( fields_shows_words ( bench, "Runs in the tick phase, and before each picture" ), "it says that one runs ahead of its tick" );
	report.expect ( fields_shows_words ( bench, stock::writer ( ).add ( "Runs in the " ).add ( world::phase_name ( world::phase::BEFORE_TICK ) ).add ( " phase, paused or not" ).take ( ).get ( ) ), "and that one runs while the game is paused" );
	report.expect ( fields_shows_words ( bench, "Runs in the tick phase" ), "and nothing more of the others" );

}

void tests::fields_tests ( suite& into ) {

	into.add ( "fields_console_runs_only_on_enter", fields_console_runs_only_on_enter );
	into.add ( "fields_that_create_act_only_on_enter", fields_that_create_act_only_on_enter );
	into.add ( "fields_of_settings_keep_what_was_typed", fields_of_settings_keep_what_was_typed );
	into.add ( "fields_settings_say_when_systems_run", fields_settings_say_when_systems_run );

}
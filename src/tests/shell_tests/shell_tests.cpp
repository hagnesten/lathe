#include "tests/shell_tests/shell_tests.h"
#include "tests/modules_tests/modules_tests.h"
#include "tests/build_tests/build_tests.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "gui/audit/audit.h"
#include "gui/widgets/tree/tree.h"
#include "gui/widgets/scroller/scroller.h"
#include "workshop/naming/naming.h"
#include "workshop/viewing/viewing.h"
#include "workshop/menu_marks/menu_marks.h"
#include "os/files/files/files.h"

void tests::shell_frame_at ( workshop::shell& made, const gui::node* target, bool down ) {

	gui::pointer_state pointer;

	if ( target ) {

		pointer.x = target->x + target->width * 0.5f;
		pointer.y = target->y + target->height * 0.5f;
		pointer.inside = true;

	}

	pointer.down = down;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );

}

void tests::shell_text_shows_the_text_cursor ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	shell_frame_at ( made, nullptr, false );

	const gui::node* field = nullptr;

	for ( const gui::node& one : made.ui.nodes )
		if ( !field && one.kind == gui::node_kind::FIELD && one.width > 0.0f )
			field = &one;

	if ( !report.expect ( field != nullptr, "the editor shows a text field" ) )
		return;

	float x = field->x + field->width * 0.5f;
	float y = field->y + field->height * 0.5f;

	shell_frame_point ( made, x, y, false );
	report.expect ( made.cursor == SHELL_CURSOR_TEXT, "the pointer over a text field is the text cursor" );
	shell_frame_point ( made, 2.0f, 2.0f, false );
	report.expect ( made.cursor == SHELL_CURSOR_ARROW, "and the arrow again off it" );

}

void tests::shell_lists_and_inspects_the_scene ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t root = workshop::journal_create ( bench.doc );
	uint64_t child = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, root, "health.amount", "3.5" );
	workshop::journal_move ( bench.doc, child, root, 0 );
	shell_bench_open ( bench );
	shell_frame_at ( made, nullptr, false );

	int32_t rows = 0;

	for ( const gui::node& one : made.ui.nodes )
		rows += one.kind == gui::node_kind::SELECTABLE && one.words.starts ( "Entity " ) ? 1 : 0;

	stock::writer root_name;
	stock::writer child_name;

	root_name.add ( "Entity " ).natural ( root % 100000ull );
	child_name.add ( "Entity " ).natural ( child % 100000ull );

	const gui::node* top = shell_node ( made, gui::node_kind::SELECTABLE, root_name.get ( ) );
	const gui::node* under = shell_node ( made, gui::node_kind::SELECTABLE, child_name.get ( ) );

	report.expect ( rows == 2 && top && under, "the hierarchy lists every entity of the scene" );
	report.expect ( top && under && under->fold_at > top->fold_at && under->inset > top->inset && under->y > top->y && top->fold == TREE_OPEN && under->fold == TREE_LEAF, "a child sits under its parent, indented, the parent with an open fold" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Nothing selected" ) != nullptr, "with nothing selected the inspector says so" );

	if ( !top )
		return;

	gui::node row = *top;

	shell_frame_at ( made, &row, true );
	shell_frame_at ( made, &row, false );
	report.expect ( made.selected == root, "clicking a row selects its entity" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Health" ) && shell_node ( made, gui::node_kind::FIELD, "3.5" ) && shell_node ( made, gui::node_kind::TEXT, "Amount" ), "the inspector shows its components with their fields and values, named in title case" );

	const gui::node* section = shell_node ( made, gui::node_kind::TEXT, "Health" );

	if ( section ) {

		gui::node heading = *section;

		shell_frame_point ( made, heading.x + 2.0f, heading.y + heading.height * 0.5f, false );
		shell_frame_point ( made, heading.x + 2.0f, heading.y + heading.height * 0.5f, true );
		shell_frame_point ( made, heading.x + 2.0f, heading.y + heading.height * 0.5f, false );
		shell_frame_point ( made, 0.0f, 0.0f, false );
		report.expect ( !shell_node ( made, gui::node_kind::FIELD, "3.5" ) && made.folded_sections.find ( stock::text ( "health" ) ) >= 0, "clicking a component's header folds it" );

		shell_frame_point ( made, heading.x + 2.0f, heading.y + heading.height * 0.5f, true );
		shell_frame_point ( made, heading.x + 2.0f, heading.y + heading.height * 0.5f, false );
		shell_frame_point ( made, 0.0f, 0.0f, false );
		report.expect ( shell_node ( made, gui::node_kind::FIELD, "3.5" ) != nullptr, "and clicking it again opens it" );

	}

	bool inside = true;

	for ( const gui::node& one : made.ui.nodes )
		inside = inside && one.x >= 0.0f && one.y >= 0.0f && one.x + one.width <= 1280.0f && one.y + one.height <= 720.0f;

	report.expect ( inside, "everything fits inside the window" );

	top = shell_node ( made, gui::node_kind::SELECTABLE, root_name.get ( ) );

	if ( !top )
		return;

	row = *top;

	float fold_x = row.x + row.padding + row.fold_at + TREE_FOLD * 0.5f;
	float fold_y = row.y + row.height * 0.5f;

	made.selected = 0;
	shell_frame_point ( made, fold_x, fold_y, false );
	shell_frame_point ( made, fold_x, fold_y, true );
	shell_frame_point ( made, fold_x, fold_y, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	const gui::node* folded = shell_node ( made, gui::node_kind::SELECTABLE, root_name.get ( ) );

	report.expect ( !shell_node ( made, gui::node_kind::SELECTABLE, child_name.get ( ) ) && folded && folded->fold == TREE_CLOSED && made.selected == 0, "clicking the fold arrow hides the children without selecting" );

	shell_frame_point ( made, fold_x, fold_y, false );
	shell_frame_point ( made, fold_x, fold_y, true );
	shell_frame_point ( made, fold_x, fold_y, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::SELECTABLE, child_name.get ( ) ) != nullptr, "and clicking it again shows them" );
	report.expect ( workshop::naming_label ( "shape_2d" ) == "Shape 2D" && workshop::naming_label ( "world_transform" ) == "World Transform" && workshop::naming_label ( "value" ) == "Value" && workshop::naming_label ( "" ).empty ( ), "names are shown in title case, with 2d as 2D" );
	report.expect ( workshop::naming_label ( "glean::player" ) == "Player" && workshop::naming_label ( "game::fast_mover" ) == "Fast Mover", "a component from the game's code is shown without its namespace" );

}

void tests::shell_buttons_run_actions ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;

	shell_bench_start ( bench );
	at.actor = stock::text ( "editor" );
	workshop::shell_start ( made, &bench.doc, bench.registry, bench.at, &bench.font, false );
	shell_frame_at ( made, nullptr, false );

	gui::node create;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::BUTTON, "Create" ), "Create", create ) )
		return;

	shell_frame_at ( made, &create, false );
	shell_frame_at ( made, &create, true );
	shell_frame_at ( made, &create, false );
	report.expect ( bench.doc.steps.count ( ) == 1 && made.selected != 0 && made.status == "created", "Create runs entity_create, selects the new entity and says so" );

	shell_frame_at ( made, &create, true );
	shell_frame_at ( made, &create, false );
	report.expect ( bench.doc.steps.count ( ) == 2 && workshop::journal_entity ( bench.doc, made.selected ).valid ( ), "a second Create makes a child of the selected entity" );

	gui::node undo;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::BUTTON, "Undo" ), "Undo", undo ) )
		return;

	shell_frame_at ( made, &undo, true );
	shell_frame_at ( made, &undo, false );
	report.expect ( bench.doc.at == 1 && made.status == "undone" && made.selected == 0, "Undo runs edit_undo, and a selection that no longer exists is dropped" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "1 step" ) != nullptr && shell_node ( made, gui::node_kind::TEXT, "Not saved" ) != nullptr, "the status bar counts the steps and says the scene is not saved" );

	made.code.building = true;
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Building game code" ) != nullptr, "and shows a build of the game's code while it runs in the background" );
	made.code.building = false;
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Building game code" ) == nullptr, "until it is done" );

}

double tests::shell_x ( const world::world& in, uint64_t id ) {

	world::entity one = world::scenes_find ( in, id );
	const uint8_t* cell = one.valid ( ) && world::world_has ( in, one, in.types.position ) ? world::world_read ( in, one, in.types.position ) : nullptr;
	double x = -1.0;

	if ( cell )
		stock::bytes_copy ( &x, cell, 8 );

	return x;

}

void tests::shell_plays_a_copy_of_the_scene ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	world::schedule authoring_plan;
	code::module_host authoring;
	stock::text why;

	shell_bench_start ( bench );
	code::module_host_start ( authoring, bench.game, authoring_plan );
	report.expect ( code::module_register ( authoring, module_entry, why ), "the module's types register in the authored world" );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );

	int32_t steps = bench.doc.steps.count ( );
	stock::text before = journal_text ( bench );

	shell_bench_open ( bench );
	made.modules.push ( module_entry );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );

	gui::node play;
	gui::node section;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::BUTTON, "Play" ), "Play", play ) || !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Position" ), "Position", section ) )
		return;

	shell_frame_at ( made, &play, true );
	shell_frame_at ( made, &play, false );
	report.expect ( made.play.playing && made.play.in && at.playing, made.status.get ( ) );

	if ( !made.play.playing )
		return;

	workshop::shell_play_ticks ( made, 3 );

	double moved = shell_x ( *made.play.in, one );

	report.expect ( moved > 0.19 && moved < 0.21 && made.play.ticks == 3, "the module's systems move the entity in the play world" );
	report.expect ( shell_x ( bench.game, one ) == 0.0, "while the authored scene stays where it was" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Playing, tick 3" ) && !shell_hinted ( made, "Add component" ) && !shell_node ( made, gui::node_kind::CHECK, nullptr ), "the views show the play world, read only" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create" ).fine, "editing is refused while the game plays" );

	const gui::node* shown = shell_node ( made, gui::node_kind::TEXT, "Position" );

	report.expect ( shown && shown->place_y == section.place_y, "the inspector's rows stay where they were when play starts" );

	gui::node pause;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::BUTTON, "Pause" ), "Pause", pause ) )
		return;

	shell_frame_at ( made, &pause, true );
	shell_frame_at ( made, &pause, false );
	report.expect ( made.play.paused && shell_node ( made, gui::node_kind::BUTTON, "Step" ), "pausing offers a single step" );

	gui::node stop;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::BUTTON, "Stop" ), "Stop", stop ) )
		return;

	shell_frame_at ( made, &stop, true );
	shell_frame_at ( made, &stop, false );
	report.expect ( !made.play.playing && !made.play.in && !at.playing, "stopping throws the play world away" );
	report.expect ( journal_text ( bench ) == before.get ( ) && bench.doc.steps.count ( ) == steps, "and the scene and its steps are exactly as they were" );
	code::module_host_stop ( authoring );

}

void tests::shell_click ( workshop::shell& made, gui::node_kind kind, const char* words ) {

	const gui::node* found = shell_node ( made, kind, words );

	if ( !found )
		return;

	gui::node target = *found;

	shell_frame_at ( made, &target, false );
	found = shell_node ( made, kind, words );

	if ( !found )
		return;

	target = *found;
	shell_frame_at ( made, &target, false );
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );

}

float tests::shell_move_x ( const workshop::shell& made ) {

	if ( !made.play.in )
		return -1.0f;

	const uint8_t* cell = world::resource_read ( *made.play.in, world::types_find ( made.play.in->types, "input" ) );
	lathe::input seen;

	if ( !cell )
		return -1.0f;

	stock::bytes_copy ( &seen, cell, sizeof ( lathe::input ) );

	return seen.move.x;

}

void tests::shell_plays_with_the_keyboard ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::text why;
	const char* controls = "lathe actions 1\naction move stick move\nbind move keys \"A\" \"D\" \"W\" \"S\"\n";

	shell_bench_start ( bench );
	workshop::journal_create ( bench.doc );
	shell_bench_open ( bench );

	if ( !report.expect ( play::play_controls ( made.play, controls, stock::text ( controls ).size ( ), why ), why.get ( ) ) )
		return;

	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::VIEWPORT, nullptr );
	report.expect ( !made.captured, "the game view takes no keys while the scene is only being edited" );

	shell_click ( made, gui::node_kind::BUTTON, "Play" );
	shell_click ( made, gui::node_kind::VIEWPORT, nullptr );

	const gui::node* view = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	report.expect ( made.play.playing && made.captured && view && view->focused, "a click on the game view while playing gives it the keys, and it shows so" );

	made.held.keys [ static_cast < int32_t > ( os::key::D ) ] = true;
	workshop::shell_play_ticks ( made, 1 );
	report.expect ( shell_move_x ( made ) > 0.99f, "a held key reaches the game through its action file" );

	workshop::shell_capture ( made, false );
	workshop::shell_play_ticks ( made, 1 );
	report.expect ( !made.captured && shell_move_x ( made ) == 0.0f, "giving the keys back lets go of everything held" );

	shell_click ( made, gui::node_kind::VIEWPORT, nullptr );
	report.expect ( made.captured && !workshop::shell_looks ( made ), "a game that no mouse turns leaves the pointer free" );

	lathe::cursor told;

	told.mode = lathe::CURSOR_HELD;
	stock::bytes_copy ( world::resource_add ( *made.play.in, made.play.in->types.cursor ), &told, sizeof ( lathe::cursor ) );
	report.expect ( workshop::shell_looks ( made ), "one that asks for the mouse gets it with the keys" );
	workshop::shell_capture ( made, false );
	report.expect ( !workshop::shell_looks ( made ), "and Escape gives the mouse back with the keys" );
	shell_click ( made, gui::node_kind::BUTTON, "Stop" );
	report.expect ( !made.play.playing && !made.captured, "stopping gives the keys back too" );

}

void tests::shell_frame_point ( workshop::shell& made, float x, float y, bool down ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.down = down;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );

}

void tests::shell_rewinds_on_the_timeline ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	world::schedule authoring_plan;
	code::module_host authoring;
	stock::text why;

	shell_bench_start ( bench );
	code::module_host_start ( authoring, bench.game, authoring_plan );
	code::module_register ( authoring, module_entry, why );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );
	shell_bench_open ( bench );
	made.modules.push ( module_entry );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::SLIDER, nullptr ) == nullptr, "there is no timeline before playing" );

	shell_click ( made, gui::node_kind::BUTTON, "Play" );
	workshop::shell_play_ticks ( made, 60 );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::SLIDER, nullptr );

	if ( !report.expect ( found && found->amount == 1.0f && found->width == SHELL_TIMELINE_WIDTH, "while playing, the bar has a timeline at its end" ) ) {

		code::module_host_stop ( authoring );

		return;

	}

	gui::node line = *found;
	float middle = line.y + line.height * 0.5f;

	shell_frame_point ( made, line.x + 1.0f, middle, false );
	shell_frame_point ( made, line.x + 1.0f, middle, true );
	report.expect ( made.play.ticks == 0 && made.play.paused && shell_x ( *made.play.in, one ) == 0.0, "pressing its start takes the game back to tick 0 and pauses" );

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::SLIDER, nullptr ), "a slider", line ) )
		return;

	shell_frame_point ( made, line.x + line.width * 0.5f, middle, true );
	report.expect ( made.play.ticks == 30 && made.status == "at tick 30", made.status.get ( ) );

	shell_frame_point ( made, line.x + line.width + 40.0f, middle, true );
	shell_frame_point ( made, line.x + line.width + 40.0f, middle, false );
	report.expect ( made.play.ticks == 60 && made.play.past.last == 60, "dragging past its end comes back to the newest tick, with nothing lost" );
	shell_click ( made, gui::node_kind::BUTTON, "Stop" );
	code::module_host_stop ( authoring );

}

void tests::shell_pointer ( workshop::shell& made, float x, float y, bool down, bool panning, float wheel ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.down = down;
	pointer.panning = panning;
	pointer.wheel = wheel;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );

}

void tests::shell_scroll_to ( workshop::shell& made, float x, float y, float bottom ) {

	if ( y <= bottom )
		return;

	shell_pointer ( made, x, bottom, false, false, -stock::floor ( ( y - bottom ) / SCROLLER_STEP ) );
	shell_frame_at ( made, nullptr, false );

}

double tests::shell_y ( const world::world& in, uint64_t id ) {

	world::entity one = world::scenes_find ( in, id );
	const uint8_t* cell = one.valid ( ) && world::world_has ( in, one, in.types.position ) ? world::world_read ( in, one, in.types.position ) : nullptr;
	double y = -1.0;

	if ( cell )
		stock::bytes_copy ( &y, cell + 8, 8 );

	return y;

}

void tests::shell_shortcuts_and_the_console ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	shell_bench_open ( bench );
	made.selected = one;
	report.expect ( workshop::shell_shortcut ( made, "Delete" ) && !world::scenes_find ( bench.game, one ).valid ( ) && made.selected == 0, "Delete destroys the selected entity, through entity_destroy" );
	report.expect ( workshop::shell_shortcut ( made, "Ctrl+Z" ) && world::scenes_find ( bench.game, one ).valid ( ), "Ctrl+Z undoes it" );
	report.expect ( workshop::shell_shortcut ( made, "Ctrl+Shift+N" ) && made.selected != 0 && made.selected != one, "Ctrl+Shift+N creates an entity and selects it" );
	report.expect ( !workshop::shell_shortcut ( made, "Ctrl+Q" ) && made.log.count ( ) == 3, "a chord no action has does nothing" );
	report.expect ( made.log [ 0 ].starts ( "entity_destroy id=@" ) && made.log [ 0 ].find ( ": " ) > 0 && made.log [ 1 ].starts ( "edit_undo: " ) && made.log [ 2 ].starts ( "entity_create: " ), "every action goes into the log as the command that ran, with its message" );

	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::TAB, "Console" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::CONSOLE ) ) && shell_node ( made, gui::node_kind::TEXT, "edit_undo: " ) && !shell_node ( made, gui::node_kind::TILE, nullptr ), "the Console tab lists the log in place of the content below the scene" );

	gui::node command;

	if ( !shell_take ( report, shell_hinted ( made, "Run an action; Tab completes" ), "Run an action; Tab completes", command ) )
		return;

	shell_frame_at ( made, &command, false );
	shell_frame_at ( made, &command, true );
	shell_frame_at ( made, &command, false );
	made.ui.keys.typed = stock::text ( "entity_cr" );
	shell_frame_at ( made, &command, false );
	shell_frame_at ( made, &command, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "entity_create   Create entity   [parent]" ) != nullptr, "typing in the console's command line lists the matching actions with their arguments" );

	made.ui.keys.tab = true;
	shell_frame_at ( made, &command, false );
	report.expect ( made.ui.editing == "entity_create ", "Tab completes the first match" );

	int32_t steps = bench.doc.steps.count ( );

	made.ui.keys.enter = true;
	shell_frame_at ( made, &command, false );
	report.expect ( bench.doc.steps.count ( ) == steps + 1 && made.log.back ( ) == "entity_create: created", "and Enter runs it like any other door" );

	shell_click ( made, gui::node_kind::BUTTON, "Play" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.play.playing && workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::GAME ) ), "Play shows the game" );
	shell_click ( made, gui::node_kind::BUTTON, "Stop" );

}

void tests::shell_pointer_held ( workshop::shell& made, float x, float y, bool down, bool control ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.down = down;
	pointer.control = control;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );

}

void tests::shell_code_tab_edits_code ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-code", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text source = stock::path_join ( root, "rules.cpp" );

	build_write ( root, "rules.cpp", "line 1\nline 2\nline 3\nline 4\nline 5\nline 6\nline 7\nline 8\nline 9\nline 10\nline 11\nline 12" );
	shell_bench_start ( bench );
	shell_bench_open ( bench );
	workshop::shell_show ( made, workshop::dock_view::CODE );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No build problems" ) != nullptr, "with nothing wrong the Code tab says so" );

	made.errors.problems.add ( code::problem_level::ERROR, source.get ( ), 6, 3, "something is wrong" );
	made.errors.problems.add ( code::problem_level::WARNING, source.get ( ), 11, 1, "something is odd" );
	made.errors.picked = 0;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TAB, "Code (1)" ) != nullptr, "the tab counts the errors" );
	report.expect ( shell_node ( made, gui::node_kind::SELECTABLE, "rules.cpp:6:3  error: something is wrong" ) != nullptr && shell_node ( made, gui::node_kind::SELECTABLE, "rules.cpp:11:1  warning: something is odd" ) != nullptr, "every problem is listed with its file, line and column" );

	shell_click ( made, gui::node_kind::SELECTABLE, "rules.cpp:6:3" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	bool opened = made.code.docs.count ( ) == 1 && made.code.active == 0;

	report.expect ( opened && made.code.docs [ 0 ].caret.line == 5 && shell_node ( made, gui::node_kind::SELECTABLE, "rules.cpp" ) != nullptr && made.log.back ( ).starts ( "code_edit" ), "clicking a problem opens its file in the editor at its line, through code_edit" );

	if ( !opened ) {

		os::folder_remove_tree ( root );

		return;

	}

	workshop::text_document& doc = made.code.docs [ 0 ];
	const gui::node* area = gui::nodes_find ( made.ui, made.code.editor );

	report.expect ( area != nullptr && area->width > 200.0f && area->height > 100.0f, "the editor takes the room of the view" );

	if ( area ) {

		gui::node target = *area;

		target.width = 40.0f;
		target.height = 10.0f;
		shell_frame_at ( made, &target, false );
		shell_frame_at ( made, &target, true );
		shell_frame_at ( made, &target, false );

	}

	report.expect ( made.ui.focus == made.code.editor && doc.caret.line == 0, "a click in the editor gives it the keyboard and moves the caret there" );

	doc.caret = workshop::text_spot { 0, 6 };
	doc.anchor = doc.caret;
	made.ui.keys.typed = stock::text ( "x" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( doc.lines [ 0 ] == "line 1x" && shell_node ( made, gui::node_kind::SELECTABLE, "rules.cpp \xE2\x80\xA2" ) != nullptr, "typing edits the file and its tab shows it is not saved" );

	made.ui.keys.chords.push ( stock::text ( "Ctrl+S" ) );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	stock::list < uint8_t > saved;

	os::file_load ( source, saved );
	report.expect ( stock::text ( reinterpret_cast < const char* > ( saved.data ( ) ), saved.count ( ) ).starts ( "line 1x\nline 2" ) && !workshop::writing_dirty ( doc ) && made.status.starts ( "saved rules.cpp" ), "Ctrl+S saves the file" );

	doc.caret = workshop::text_spot { 11, 7 };
	doc.anchor = doc.caret;
	made.ui.keys.chords.push ( stock::text ( "Enter" ) );
	shell_frame_at ( made, nullptr, false );
	made.ui.keys.typed = stock::text ( "li" );
	shell_frame_at ( made, nullptr, false );
	int32_t offered = -1;

	for ( int32_t i = 0; i < made.code.suggested.count ( ); i++ )
		if ( made.code.suggested [ i ].name == "line" )
			offered = i;

	report.expect ( doc.lines.count ( ) == 13 && made.code.suggesting && offered >= 0, "typing a name offers the names that start with it, the file's own words among them" );

	for ( int32_t i = 0; i < offered; i++ )
		made.ui.keys.chords.push ( stock::text ( "Down" ) );

	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code.suggesting && made.code.pick == offered, "Down walks the offered names" );
	made.ui.keys.chords.push ( stock::text ( "Tab" ) );
	shell_frame_at ( made, nullptr, false );
	report.expect ( doc.lines [ 12 ] == "line" && !made.code.suggesting && doc.caret.column == 4, "Tab puts in the offered name" );

	made.ui.keys.chords.push ( stock::text ( "Ctrl+Z" ) );
	shell_frame_at ( made, nullptr, false );
	report.expect ( doc.lines [ 12 ] == "li", "and Ctrl+Z takes it back to what was typed" );

	made.ui.keys.chords.push ( stock::text ( "Escape" ) );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.ui.focus == 0, "Escape gives the keyboard back to the editor's shortcuts" );

	shell_click ( made, gui::node_kind::BUTTON, "Close file" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code.docs.count ( ) == 1 && made.leaving.what == SHELL_LEAVE_FILE && shell_node ( made, gui::node_kind::TEXT, "Save changes?" ) && shell_node ( made, gui::node_kind::BUTTON, "Don't save" ), "closing a file with changes asks whether to save them first" );
	shell_click ( made, gui::node_kind::BUTTON, "Cancel" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code.docs.count ( ) == 1 && made.leaving.what == SHELL_LEAVE_NONE && workshop::writing_dirty ( made.code.docs [ 0 ] ) && !shell_node ( made, gui::node_kind::TEXT, "Save changes?" ), "Cancel keeps it open with its changes" );
	shell_click ( made, gui::node_kind::BUTTON, "Close file" );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Don't save" );
	shell_frame_at ( made, nullptr, false );
	os::file_load ( source, saved );
	report.expect ( made.code.docs.empty ( ) && made.code.active == -1 && !stock::text ( reinterpret_cast < const char* > ( saved.data ( ) ), saved.count ( ) ).ends ( "li" ), "Don't save closes it and leaves the file as it was saved" );
	os::folder_remove_tree ( root );

}

void tests::shell_asks_to_save_before_leaving ( check& report ) {

	stock::list < uint8_t > saved;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-leaving", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	shell_bench bench;
	workshop::shell& made = bench.made;

	build_write ( root, "one.cpp", "int one ( ) {\n}" );
	build_write ( root, "two.h", "int two ( );" );
	shell_bench_start ( bench );
	shell_bench_open ( bench );

	workshop::text_document one;
	workshop::text_document two;

	workshop::writing_load ( one, stock::path_join ( root, "one.cpp" ), why );
	workshop::writing_load ( two, stock::path_join ( root, "two.h" ), why );
	made.code.docs.push ( one );
	made.code.docs.push ( two );
	made.code.active = 0;
	report.expect ( workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) ) && made.leaving.what == SHELL_LEAVE_NONE, "with nothing changed Lathe closes without asking" );

	made.code.docs [ 0 ].caret = workshop::text_spot { 1, 1 };
	made.code.docs [ 0 ].anchor = made.code.docs [ 0 ].caret;
	workshop::writing_insert ( made.code.docs [ 0 ], stock::text ( "\treturn 1;\n" ), false );
	report.expect ( !workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) ) && made.leaving.what == SHELL_LEAVE_WINDOW && !made.window_closing, "with a changed file closing Lathe asks first" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "one.cpp" ) && !shell_node ( made, gui::node_kind::TEXT, "two.h" ), "listing only the files that changed" );

	made.ui.keys.escape = true;
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.leaving.what == SHELL_LEAVE_NONE && !made.window_closing, "Escape cancels" );

	workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Save" );
	os::file_load ( stock::path_join ( root, "one.cpp" ), saved );
	report.expect ( made.window_closing && !workshop::writing_dirty ( made.code.docs [ 0 ] ) && stock::text ( reinterpret_cast < const char* > ( saved.data ( ) ), saved.count ( ) ).find ( "return 1;" ) >= 0, "Save writes the files and lets Lathe close" );

	made.window_closing = false;
	workshop::writing_insert ( made.code.docs [ 1 ], stock::text ( "x" ), false );
	report.expect ( !workshop::shell_ask_leave ( made, SHELL_LEAVE_PROJECT, -1, stock::text ( "other.lathe" ) ) && made.hub_choice.empty ( ), "opening another project with changes asks first too" );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Don't save" );
	os::file_load ( stock::path_join ( root, "two.h" ), saved );
	report.expect ( made.hub_choice == "other.lathe" && made.code.docs.empty ( ) && stock::text ( reinterpret_cast < const char* > ( saved.data ( ) ), saved.count ( ) ) == "int two ( );", "Don't save drops the changes and goes on to the other project" );
	os::folder_remove_tree ( root );

}

void tests::shell_docks_views_by_dragging_tabs ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::TAB, "Game" );
	int32_t scene_group = docking_group_of ( made.layout, workshop::dock_view::SCENE );
	workshop::dock_place scene_place;

	for ( const workshop::dock_place& one : made.places )
		if ( one.group == scene_group )
			scene_place = one;

	if ( !report.expect ( found && made.places.count ( ) == 4 && scene_place.box.width > 200.0f, "each group of views has a place on the screen" ) )
		return;

	gui::node game = *found;
	workshop::dock_box box = scene_place.box;
	float tab_x = game.x + game.width * 0.5f;
	float tab_y = game.y + game.height * 0.5f;
	float edge_x = box.x + box.width - 12.0f;
	float edge_y = box.y + box.height * 0.5f;

	shell_frame_point ( made, tab_x, tab_y, true );
	shell_frame_point ( made, tab_x + 3.0f, tab_y, true );
	report.expect ( made.dragging.view == static_cast < int32_t > ( workshop::dock_view::GAME ) && !made.dragging.moving, "pressing a tab takes hold of its view, not moving it yet" );

	shell_frame_point ( made, edge_x, edge_y, true );
	shell_frame_point ( made, edge_x, edge_y, true );

	const gui::node* drop = nullptr;

	for ( const gui::node& one : made.ui.nodes )
		if ( one.placed && one.fill == gui::tone::ACCENT_SOFT )
			drop = &one;

	report.expect ( made.dragging.moving && drop && drop->x == box.x + box.width - stock::round ( box.width * 0.5f ) && drop->width == stock::round ( box.width * 0.5f ) && shell_node ( made, gui::node_kind::TEXT, "Game" ), "dragging it near a group's right edge marks the right half, with the view's name at the pointer" );

	shell_frame_point ( made, edge_x, edge_y, false );
	shell_frame_point ( made, edge_x, edge_y, false );

	int32_t game_group = docking_group_of ( made.layout, workshop::dock_view::GAME );
	int32_t split = game_group == DOCK_NONE ? DOCK_NONE : made.layout.parts [ game_group ].parent;

	report.expect ( game_group != scene_group && split != DOCK_NONE && made.layout.parts [ split ].first == scene_group && made.layout.parts [ split ].across && made.places.count ( ) == 5, "letting go docks it on that side, in a group of its own" );
	report.expect ( made.log.back ( ).starts ( "view_move view=\"game\" to=\"scene\" side=\"right\": moved Game to the right of Scene" ) && made.dragging.view == DOCK_NONE, "through view_move, which the console shows" );

	workshop::dock_place game_place;

	for ( const workshop::dock_place& one : made.places )
		if ( one.group == game_group )
			game_place = one;

	report.expect ( game_place.box.width == DOCK_NEW_SIZE && shell_node ( made, gui::node_kind::VIEWPORT, nullptr ), "the new group starts at its set width, beside the scene view" );

	float grip_x = game_place.box.x - made.look.space_small * 0.5f;
	float grip_y = game_place.box.y + game_place.box.height * 0.5f;

	shell_frame_point ( made, grip_x, grip_y, false );
	shell_frame_point ( made, grip_x, grip_y, true );
	shell_frame_point ( made, grip_x - 100.0f, grip_y, true );
	shell_frame_point ( made, grip_x - 100.0f, grip_y, false );
	report.expect ( made.layout.parts [ split ].size == DOCK_NEW_SIZE + 100.0f, "dragging the grip between them sizes the group by as much" );

	shell_frame_point ( made, grip_x - 100.0f, grip_y, false );
	game_place = workshop::dock_place ( );

	for ( const workshop::dock_place& one : made.places )
		if ( one.group == game_group )
			game_place = one;

	report.expect ( game_place.box.width == DOCK_NEW_SIZE + 100.0f, "and the view takes the new width" );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( made.layout.parts [ split ].size == DOCK_NEW_SIZE && docking_group_of ( made.layout, workshop::dock_view::GAME ) != docking_group_of ( made.layout, workshop::dock_view::SCENE ), "undo takes the whole drag back in one step" );
	workshop::shell_act ( made, "edit_undo" );
	report.expect ( docking_group_of ( made.layout, workshop::dock_view::GAME ) == docking_group_of ( made.layout, workshop::dock_view::SCENE ), "and then the move, tab and all" );
	workshop::shell_act ( made, "edit_redo" );
	workshop::shell_act ( made, "edit_redo" );
	report.expect ( made.layout.parts [ split ].size == DOCK_NEW_SIZE + 100.0f, "redo brings both back" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	shell_click ( made, gui::node_kind::TAB, "Console" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::CONSOLE ) ) && made.dragging.view == DOCK_NONE && made.layout.parts [ scene_group ].views.count ( ) == 3, "a click on a tab without moving shows it and docks nothing" );

	workshop::shell_act ( made, "view_close view=inspector" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !shell_node ( made, gui::node_kind::TAB, "Inspector" ) && made.places.count ( ) == 4, "closing a view takes its group off the screen" );

	workshop::shell_act ( made, "workspace_use name=2D" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TAB, "Inspector" ) && made.places.count ( ) == 4 && docking_group_of ( made.layout, workshop::dock_view::GAME ) == docking_group_of ( made.layout, workshop::dock_view::SCENE ), "and the 2D workspace puts every view back" );

}

const gui::node* tests::shell_menu_item ( const workshop::shell& made, const char* words ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::MENU_ITEM && one.words == words )
			return &one;

	return nullptr;

}

void tests::shell_menus_open_groups_beside_them ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::SELECTABLE, "Entity" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* physics = shell_menu_item ( made, "Physics" );

	if ( !report.expect ( physics && physics->leads && !shell_menu_item ( made, "Rope" ) && !shell_menu_item ( made, "Add rope" ), "a group is one row with an arrow, and what is in it stays shut" ) )
		return;

	gui::node group = *physics;
	float middle = group.y + group.height * 0.5f;

	shell_frame_point ( made, group.x + 20.0f, middle, false );
	shell_frame_point ( made, group.x + 20.0f, middle, false );
	shell_frame_point ( made, group.x + 20.0f, middle, false );

	const gui::node* joint = shell_menu_item ( made, "Joint" );
	const gui::node* rope = shell_menu_item ( made, "Add rope" );

	if ( !report.expect ( made.menu_path == "Physics" && joint && rope && joint->leads && !rope->leads, "pointing at it opens it, without a click" ) )
		return;

	report.expect ( rope->x >= group.x + group.width && rope->y + rope->height <= made.ui.height, "beside the menu and inside the window" );

	gui::node cable = *rope;

	shell_frame_point ( made, group.x + 60.0f, middle + group.height, false );
	report.expect ( made.menu_path == "Physics", "moving toward it across the next row leaves it open" );
	shell_frame_point ( made, joint->x + 20.0f, joint->y + joint->height * 0.5f, false );
	shell_frame_point ( made, shell_menu_item ( made, "Joint" )->x + 20.0f, shell_menu_item ( made, "Joint" )->y + 10.0f, false );
	shell_frame_point ( made, shell_menu_item ( made, "Joint" )->x + 20.0f, shell_menu_item ( made, "Joint" )->y + 10.0f, false );
	report.expect ( made.menu_path == "Physics/Joint" && shell_menu_item ( made, "Hinge" ), "a group inside a group opens the same way" );
	shell_frame_point ( made, group.x + 10.0f, middle + group.height, false );
	shell_frame_point ( made, group.x + 10.0f, middle + group.height, false );
	report.expect ( made.menu_path != "Physics" && !shell_menu_item ( made, "Add rope" ), "resting on another row shuts them" );
	shell_frame_point ( made, group.x + 20.0f, middle, false );
	shell_frame_point ( made, group.x + 20.0f, middle, false );
	shell_frame_point ( made, group.x + 20.0f, middle, false );

	int32_t before = bench.doc.at;

	shell_frame_at ( made, &cable, false );
	shell_frame_at ( made, &cable, false );
	shell_frame_at ( made, &cable, true );
	shell_frame_at ( made, &cable, false );
	report.expect ( made.menu == SHELL_MENU_NONE && bench.doc.at == before + 1, "a click on an entry in it runs its action and closes them all" );

}

void tests::shell_menus_run_actions ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	shell_bench_open ( bench );

	stock::list < stock::text > names;

	workshop::shell_menu_names ( made, names );

	stock::writer listed;

	for ( const stock::text& name : names )
		listed.add ( name ).letter ( ' ' );

	report.same ( listed.take ( ), "File Edit Entity Component Play Game Git Profile Window ", "the menus come from the actions' menu places, in a set order" );

	stock::list < workshop::menu_entry > entries;

	workshop::shell_menu_entries ( made, stock::text ( "Window" ), entries );

	int32_t shows = 0;

	int32_t resets = -1;
	int32_t first = -1;
	int32_t open = 0;
	int32_t themes = 0;

	for ( int32_t i = 0; i < entries.count ( ); i++ ) {

		bool view = entries [ i ].line.starts ( "view_show view=" );

		first = view && first < 0 ? i : first;
		resets = entries [ i ].line == "layout_reset" ? i : resets;
		shows += view ? 1 : 0;
		open += view && entries [ i ].keys == "Open" ? 1 : 0;
		themes += entries [ i ].group == "Theme" ? 1 : 0;

	}

	report.expect ( themes > 1, "an action whose one open argument is a choice is a group with an entry for each choice" );
	report.expect ( shows == DOCK_VIEWS && first >= 0 && entries [ first ].words == workshop::viewing_rows [ 0 ].title, "the Window menu lists every view by its name" );
	report.expect ( resets > first && open > 0 && open < DOCK_VIEWS, "above Reset layout, with the open ones marked" );

	for ( const stock::text& name : names ) {

		stock::list < stock::text > levels;
		stock::list < stock::text > rows;
		stock::text child;

		workshop::shell_menu_entries ( made, name, entries );
		levels.push ( stock::text ( ) );

		for ( const workshop::menu_entry& one : entries )
			if ( levels.find ( one.group ) < 0 )
				levels.push ( one.group );

		for ( const stock::text& level : levels ) {

			stock::list < gui::glyph > shapes;
			stock::writer bare;
			int32_t blanks = 0;
			int32_t repeats = 0;
			int32_t count = 0;

			rows.clear ( );

			for ( const workshop::menu_entry& one : entries ) {

				if ( !workshop::shell_menu_below ( one, level, child ) || ( !child.empty ( ) && rows.find ( child ) >= 0 ) )
					continue;

				if ( !child.empty ( ) )
					rows.push ( child );

				gui::glyph shape = child.empty ( ) ? one.shape : workshop::menu_marks_find ( child.get ( ) );
				const stock::text& words = child.empty ( ) ? one.words : child;

				bare.add ( shape == gui::glyph::BLANK ? words.get ( ) : "" ).add ( shape == gui::glyph::BLANK ? ", " : "" );
				blanks += shape == gui::glyph::BLANK ? 1 : 0;
				repeats += shape != gui::glyph::BLANK && shapes.find ( shape ) >= 0 ? 1 : 0;
				shapes.push ( shape );
				count++;

			}

			report.expect ( blanks == 0 || blanks == count, stock::writer ( ).add ( name ).letter ( '/' ).add ( level ).add ( " has icons, but none beside " ).add ( bare.get ( ) ).take ( ).get ( ) );
			report.expect ( repeats * 3 <= count, stock::writer ( ).add ( name ).letter ( '/' ).add ( level ).add ( " repeats " ).number ( repeats ).add ( " icons in " ).number ( count ).add ( " rows" ).take ( ).get ( ) );

			report.expect ( count <= SHELL_MENU_MOST, stock::writer ( ).add ( name ).letter ( '/' ).add ( level ).add ( " has " ).number ( count ).add ( " rows, more than a menu should" ).take ( ).get ( ) );

		}

	}

	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::SELECTABLE, "Edit" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* undo = shell_menu_item ( made, "Undo" );

	if ( !report.expect ( made.menu == 1 && undo && undo->hint == "Ctrl+Z" && undo->selected, "pressing a menu's title opens it, each entry with its shortcut" ) )
		return;

	gui::node over = *undo;

	shell_frame_point ( made, 0.0f, 0.0f, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.menu == SHELL_MENU_NONE && !shell_menu_item ( made, "Undo" ), "a press anywhere else closes it" );

	shell_click ( made, gui::node_kind::SELECTABLE, "Entity" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* destroy = shell_menu_item ( made, "Destroy entity" );

	report.expect ( destroy && !destroy->selected, "an entry that needs a selection is dim without one" );

	gui::node edit;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::SELECTABLE, "Edit" ), "Edit", edit ) )
		return;

	shell_frame_point ( made, edit.x + 4.0f, edit.y + 4.0f, false );
	shell_frame_point ( made, edit.x + 4.0f, edit.y + 4.0f, false );
	report.expect ( made.menu == 1 && shell_menu_item ( made, "Undo" ), "with a menu open, moving over another title opens that one" );

	shell_frame_point ( made, edit.x + 4.0f, edit.y + 4.0f, true );
	shell_frame_point ( made, edit.x + 4.0f, edit.y + 4.0f, false );
	report.expect ( made.menu == SHELL_MENU_NONE, "and pressing the open menu's title closes it" );

	made.selected = one;
	shell_click ( made, gui::node_kind::SELECTABLE, "Entity" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_menu_item ( made, "Destroy entity" );

	if ( !report.expect ( found && found->selected && found->hint == "Delete", "with a selection it can run" ) )
		return;

	gui::node row;

	if ( !shell_take ( report, shell_hinted ( made, "Search" ), "Search", row ) )
		return;
	const gui::node* covered = nullptr;

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::MENU_ITEM && one.y < row.y + row.height && one.y + one.height > row.y && one.x < row.x + row.width )
			covered = &one;

	if ( !report.expect ( covered != nullptr, "the menu lies over the hierarchy's search field" ) )
		return;

	gui::node target = *covered;
	float over_y = stock::max ( target.y, row.y ) + 2.0f;

	shell_frame_point ( made, target.x + 6.0f, over_y, false );
	shell_frame_point ( made, target.x + 6.0f, over_y, false );
	const gui::node* beneath = shell_hinted ( made, "Search" );

	report.expect ( beneath && !beneath->hovered && gui::nodes_find ( made.ui, target.id ) && gui::nodes_find ( made.ui, target.id )->hovered, "and the field under it does not see the pointer" );

	shell_click ( made, gui::node_kind::MENU_ITEM, "Destroy entity" );
	report.expect ( !world::scenes_find ( bench.game, one ).valid ( ) && made.menu == SHELL_MENU_NONE && made.log.back ( ).starts ( "entity_destroy id=@" ) && made.selected == 0, "picking an entry runs its action on the selection and closes the menu" );

	shell_click ( made, gui::node_kind::SELECTABLE, "Play" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "Rewind..." );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.play.playing && made.ui.focus == 0 && made.menu == 4, "a dim entry does nothing" );

	shell_frame_point ( made, 0.0f, 0.0f, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::SELECTABLE, "Game" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "Code" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "Edit code..." );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::CONSOLE ) ) && made.ui.focus != 0 && made.ui.editing == "code_edit ", "an entry that needs more is written into the console's command line to finish" );

	made.ui.keys.escape = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::SELECTABLE, "Edit" );
	made.ui.keys.escape = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.menu == SHELL_MENU_NONE, "Escape closes a menu" );

}

void tests::shell_ship_view_reports ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::project game;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	workshop::shell_show ( made, workshop::dock_view::SHIP );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No project is open" ) && !shell_hinted ( made, "build/ship/" ), "without a project the Ship view says what it needs" );

	game.name = stock::text ( "Bench" );
	game.file = stock::text ( "C:/games/bench/project/bench.lathe" );
	game.scene = stock::text ( "bench.scene" );
	game.module = stock::text ( "../module" );
	at.game = &game;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Windows x64" ) && shell_node ( made, gui::node_kind::TEXT, "1280 x 720" ) && shell_node ( made, gui::node_kind::TEXT, "none" ) && shell_node ( made, gui::node_kind::TEXT, "Not shipped yet" ), "with one it shows the game, the target, the window, the parts and that nothing was shipped yet" );

	const gui::node* folder = shell_hinted ( made, "build/ship/" );

	report.expect ( folder && folder->hint == "build/ship/Bench", "the folder field shows where it ships when left empty" );

	made.shipped.made = true;
	made.shipped.fine = false;
	made.shipped.problem = stock::text ( "the game code did not build" );
	made.shipped.problems.add ( code::problem_level::ERROR, "C:/games/bench/module/rules.cpp", 7, 2, "expected ';'" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Failed" ) && shell_node ( made, gui::node_kind::TEXT, "the game code did not build" ) && shell_node ( made, gui::node_kind::TEXT, "rules.cpp:7:2  expected ';'" ), "a failed ship shows why, with the build's problems" );

	made.shipped = workshop::ship_report ( );
	made.shipped.made = true;
	made.shipped.fine = true;
	made.shipped.folder = stock::text ( "C:/out/Bench" );
	made.shipped.files.push ( stock::text ( "C:/out/Bench/Bench.exe" ) );
	made.shipped.sizes.push ( 626688 );
	made.shipped.files.push ( stock::text ( "C:/out/Bench/game.dll" ) );
	made.shipped.sizes.push ( 49152 );
	made.shipped.total = 626688 + 49152;
	made.shipped.seconds = 4.25;
	made.shipped.hash = 0x1234ull;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	const gui::node* to = shell_node ( made, gui::node_kind::TEXT, "C:/out/Bench" );

	report.expect ( shell_node ( made, gui::node_kind::TEXT, "in 4.2 s" ) && shell_node ( made, gui::node_kind::TEXT, "60 ticks played" ) && shell_node ( made, gui::node_kind::TEXT, "0000000000001234" ), "a good ship says how long it took and how its check run went" );
	report.expect ( to && to->cut_start, "a long folder is cut at its start" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "612 KB" ) && shell_node ( made, gui::node_kind::TEXT, "48 KB" ) && shell_node ( made, gui::node_kind::TEXT, "660 KB" ), "and every file is listed with its size and the total" );

}

const gui::node* tests::shell_hinted ( const workshop::shell& made, const char* hint ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::FIELD && one.hint.starts ( hint ) )
			return &one;

	return nullptr;

}

const gui::node* tests::shell_field ( const workshop::shell& made, const char* words ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::FIELD && one.words == words )
			return &one;

	return nullptr;

}

bool tests::shell_same_place ( const world::placed_transform& a, const world::placed_transform& b ) {

	return stock::abs ( a.position.x - b.position.x ) < 1.0e-4 && stock::abs ( a.position.y - b.position.y ) < 1.0e-4 && stock::abs ( a.position.z - b.position.z ) < 1.0e-4 && stock::abs ( a.scale.x - b.scale.x ) < 1.0e-5f && stock::abs ( a.scale.y - b.scale.y ) < 1.0e-5f && stock::abs ( a.scale.z - b.scale.z ) < 1.0e-5f && stock::abs ( stock::dot ( stock::normalize ( a.rotation ), stock::normalize ( b.rotation ) ) ) > 0.99999f;

}

int32_t tests::shell_rows_shown ( const workshop::shell& made ) {

	int32_t rows = 0;

	for ( const gui::node& one : made.ui.nodes )
		rows += one.kind == gui::node_kind::SELECTABLE && one.parent != NODES_NONE && made.ui.nodes [ one.parent ].kind == gui::node_kind::BOX && ( one.words.starts ( "Coin" ) || one.words.starts ( "Wall" ) || one.words.starts ( "Tower" ) || one.words.starts ( "Entity " ) ) ? 1 : 0;

	return rows;

}

int32_t tests::shell_audit_notes ( workshop::shell& made, float width, float height, stock::writer& said ) {

	gui::pointer_state away;
	stock::list < gui::audit_note > notes;

	workshop::shell_frame ( made, width, height, away );
	workshop::shell_frame ( made, width, height, away );
	gui::audit_run ( made.ui, notes );

	for ( const gui::audit_note& note : notes ) {

		gui::audit_write ( made.ui, note, said );
		said.letter ( ';' ).letter ( ' ' );

	}

	return notes.count ( );

}

void tests::shell_audits_clean ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "spot.where", "1.5 2.5 3.5" );
	workshop::journal_add ( bench.doc, one, "shape_2d" );
	shell_bench_open ( bench );
	made.selected = one;

	for ( int32_t i = 0; i < 12; i++ )
		workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_set id=@" ).natural ( one ) .add ( " field=health.amount values=\"" ).number ( i ).add ( "\"" ).get ( ) ).get ( ) );

	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 700.0f } };

	for ( int32_t s = 0; s < 2; s++ ) {

		stock::writer said;
		int32_t notes = 0;

		workshop::dock_workspace_2d ( made.layout );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		workshop::shell_show ( made, workshop::dock_view::CONSOLE );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		workshop::shell_show ( made, workshop::dock_view::GAME );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		workshop::shell_show ( made, workshop::dock_view::SHIP );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		workshop::dock_workspace_code ( made.layout );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		made.menu = 7;
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		made.menu = SHELL_MENU_NONE;
		made.finder.open = true;
		made.finder.start = stock::text ( "e" );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		made.finder.open = false;
		made.finder.shown = false;
		made.ui.focus = 0;
		report.expect ( notes == 0, notes == 0 ? ( s == 0 ? "at 1920 by 1080 the editor has no cut text, overlaps, spills or parts off screen" : "nor at 1100 by 700" ) : said.get ( ) );

	}

}

void tests::shell_frame_timed ( workshop::shell& made, float x, float y, bool down, double time ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.down = down;
	pointer.inside = true;
	pointer.time = time;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );

}

void tests::shell_bar_tips_and_workspaces ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	shell_frame_timed ( made, 0.0f, 0.0f, false, 0.0 );
	shell_frame_timed ( made, 0.0f, 0.0f, false, 0.0 );

	const gui::node* found = shell_node ( made, gui::node_kind::CHOICE, "2D" );

	if ( !report.expect ( found != nullptr, "the bar shows the workspace in use as a choice" ) )
		return;

	gui::node pick = *found;
	gui::node play;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::BUTTON, "Play" ), "Play", play ) )
		return;

	shell_frame_timed ( made, play.x + 4.0f, play.y + 4.0f, false, 1.0 );
	shell_frame_timed ( made, play.x + 4.0f, play.y + 4.0f, false, 2.0 );

	bool tip = false;

	for ( const gui::node& one : made.ui.nodes )
		tip = tip || ( one.kind == gui::node_kind::TEXT && one.words.starts ( "Copies the scene into a play" ) && one.words.find ( "(Ctrl+P)" ) > 0 );

	report.expect ( tip, "resting on a button shows its action's description and shortcut" );

	shell_frame_timed ( made, pick.x + 4.0f, pick.y + 4.0f, false, 3.0 );
	shell_frame_timed ( made, pick.x + 4.0f, pick.y + 4.0f, true, 3.1 );
	shell_frame_timed ( made, pick.x + 4.0f, pick.y + 4.0f, false, 3.2 );

	const gui::node* code = shell_menu_item ( made, "Code" );

	if ( !report.expect ( code != nullptr && shell_menu_item ( made, "2D" ), "pressing it lists the workspaces" ) )
		return;

	report.expect ( code->y + code->height <= 720.0f && code->y > pick.y && code->x + code->width <= 1280.0f, "below it, inside the window" );

	gui::node target = *code;

	shell_frame_timed ( made, target.x + 4.0f, target.y + 4.0f, false, 3.3 );
	shell_frame_timed ( made, target.x + 4.0f, target.y + 4.0f, true, 3.4 );
	shell_frame_timed ( made, target.x + 4.0f, target.y + 4.0f, false, 3.5 );
	shell_frame_timed ( made, 0.0f, 0.0f, false, 3.6 );
	shell_frame_timed ( made, 0.0f, 0.0f, false, 3.7 );
	report.expect ( made.layout.name == "Code" && made.log.back ( ).starts ( "workspace_use name=\"Code\"" ) && shell_node ( made, gui::node_kind::CHOICE, "Code" ), "and picking one uses it through workspace_use" );

}

void tests::shell_tests ( suite& into ) {

	into.add ( "shell_lists_and_inspects_the_scene", shell_lists_and_inspects_the_scene );
	into.add ( "shell_text_shows_the_text_cursor", shell_text_shows_the_text_cursor );
	into.add ( "shell_buttons_run_actions", shell_buttons_run_actions );
	into.add ( "shell_plays_a_copy_of_the_scene", shell_plays_a_copy_of_the_scene );
	into.add ( "shell_plays_with_the_keyboard", shell_plays_with_the_keyboard );
	into.add ( "shell_rewinds_on_the_timeline", shell_rewinds_on_the_timeline );
	into.add ( "shell_shortcuts_and_the_console", shell_shortcuts_and_the_console );
	into.add ( "shell_code_tab_edits_code", shell_code_tab_edits_code );
	into.add ( "shell_asks_to_save_before_leaving", shell_asks_to_save_before_leaving );
	into.add ( "shell_docks_views_by_dragging_tabs", shell_docks_views_by_dragging_tabs );
	into.add ( "shell_menus_open_groups_beside_them", shell_menus_open_groups_beside_them );
	into.add ( "shell_menus_run_actions", shell_menus_run_actions );
	into.add ( "shell_ship_view_reports", shell_ship_view_reports );
	into.add ( "shell_audits_clean", shell_audits_clean );
	into.add ( "shell_bar_tips_and_workspaces", shell_bar_tips_and_workspaces );

}
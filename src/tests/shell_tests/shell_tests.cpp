#include "tests/shell_tests/shell_tests.h"
#include "tests/modules_tests/modules_tests.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "tests/build_tests/build_tests.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "play/drawing/drawing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "gui/audit/audit.h"
#include "gui/widgets/tree/tree.h"
#include "workshop/naming/naming.h"
#include "workshop/views/start/start.h"
#include "workshop/hub/hub.h"
#include "os/time/clock/clock.h"
#include "os/files/files/files.h"

const gui::node* tests::shell_node ( const workshop::shell& made, gui::node_kind kind, const char* words ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == kind && ( !words || one.words.find ( words ) >= 0 ) )
			return &one;

	return nullptr;

}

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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t root = workshop::journal_create ( bench.doc );
	uint64_t child = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, root, "health.amount", "3.5" );
	workshop::journal_move ( bench.doc, child, root, 0 );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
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
	report.expect ( !shell_node ( made, gui::node_kind::SELECTABLE, child_name.get ( ) ) && shell_node ( made, gui::node_kind::SELECTABLE, root_name.get ( ) )->fold == TREE_CLOSED && made.selected == 0, "clicking the fold arrow hides the children without selecting" );

	shell_frame_point ( made, fold_x, fold_y, false );
	shell_frame_point ( made, fold_x, fold_y, true );
	shell_frame_point ( made, fold_x, fold_y, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::SELECTABLE, child_name.get ( ) ) != nullptr, "and clicking it again shows them" );
	report.expect ( workshop::naming_label ( "shape_2d" ) == "Shape 2D" && workshop::naming_label ( "world_transform" ) == "World Transform" && workshop::naming_label ( "value" ) == "Value" && workshop::naming_label ( "" ).empty ( ), "names are shown in title case, with 2d as 2D" );
	report.expect ( workshop::naming_label ( "glean::player" ) == "Glean::Player" && workshop::naming_label ( "game::fast_mover" ) == "Game::Fast Mover", "a module's component is in title case after its namespace too" );

}

void tests::shell_buttons_run_actions ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.actor = stock::text ( "editor" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, false );
	shell_frame_at ( made, nullptr, false );

	gui::node create = *shell_node ( made, gui::node_kind::BUTTON, "Create" );

	shell_frame_at ( made, &create, false );
	shell_frame_at ( made, &create, true );
	shell_frame_at ( made, &create, false );
	report.expect ( bench.doc.steps.count ( ) == 1 && made.selected != 0 && made.status == "created", "Create runs entity_create, selects the new entity and says so" );

	shell_frame_at ( made, &create, true );
	shell_frame_at ( made, &create, false );
	report.expect ( bench.doc.steps.count ( ) == 2 && workshop::journal_entity ( bench.doc, made.selected ).valid ( ), "a second Create makes a child of the selected entity" );

	gui::node undo = *shell_node ( made, gui::node_kind::BUTTON, "Undo" );

	shell_frame_at ( made, &undo, true );
	shell_frame_at ( made, &undo, false );
	report.expect ( bench.doc.at == 1 && made.status == "undone" && made.selected == 0, "Undo runs edit_undo, and a selection that no longer exists is dropped" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "1 step" ) != nullptr && shell_node ( made, gui::node_kind::TEXT, "Not saved" ) != nullptr, "the status bar counts the steps and says the scene is not saved" );

	made.code_building = true;
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Building game code" ) != nullptr, "and shows a build of the game's code while it runs in the background" );
	made.code_building = false;
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Building game code" ) == nullptr, "until it is done" );

}

void tests::shell_inspector_edits_values ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "3.5" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );

	const gui::node* field = nullptr;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.kind == gui::node_kind::FIELD && node.words == "3.5" )
			field = &node;

	if ( !report.expect ( field != nullptr, "the inspector shows the value in a field" ) )
		return;

	gui::node target = *field;

	shell_frame_at ( made, &target, false );
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );

	for ( int32_t i = 0; i < 3; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &target, false );

	}

	made.ui.keys.typed = stock::text ( "7.25" );
	shell_frame_at ( made, &target, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &target, false );
	report.expect ( journal_text ( bench ).find ( "health.amount 7.25" ) >= 0 && bench.doc.steps.count ( ) == 3 && bench.doc.steps.back ( ).title == "Set field", "typing a value and pressing enter sets the field as one step" );

	workshop::shell_act ( made, "edit_undo" );
	shell_frame_at ( made, nullptr, false );

	bool back = false;

	for ( const gui::node& node : made.ui.nodes )
		back = back || ( node.kind == gui::node_kind::FIELD && node.words == "3.5" );

	report.expect ( back, "and undo shows the old value again" );

	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );
	made.ui.keys.typed = stock::text ( "x" );
	shell_frame_at ( made, &target, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &target, false );
	report.expect ( bench.doc.steps.count ( ) == 3 && bench.doc.at == 2 && made.status == "tokens need space between them" && journal_text ( bench ).find ( "health.amount 3.5" ) >= 0, "a value the field cannot take is refused, the value stays, and the reason is shown" );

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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	world::schedule authoring_plan;
	code::module_host authoring;
	stock::text why;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	code::module_host_start ( authoring, bench.game, authoring_plan );
	report.expect ( code::module_register ( authoring, module_entry, why ), "the module's types register in the authored world" );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );

	int32_t steps = bench.doc.steps.count ( );
	stock::text before = journal_text ( bench );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.modules.push ( module_entry );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );

	gui::node play = *shell_node ( made, gui::node_kind::BUTTON, "Play" );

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

	gui::node pause = *shell_node ( made, gui::node_kind::BUTTON, "Pause" );

	shell_frame_at ( made, &pause, true );
	shell_frame_at ( made, &pause, false );
	report.expect ( made.play.paused && shell_node ( made, gui::node_kind::BUTTON, "Step" ), "pausing offers a single step" );

	gui::node stop = *shell_node ( made, gui::node_kind::BUTTON, "Stop" );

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

void tests::shell_inspector_adds_and_removes ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "2" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Remove" );
	report.expect ( !world::world_has ( bench.game, world::scenes_find ( bench.game, one ), bench.types.base.health ) && bench.doc.steps.back ( ).title == "Remove component", "Remove takes a component away as one step" );

	shell_frame_at ( made, nullptr, false );

	const gui::node* add = nullptr;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.kind == gui::node_kind::FIELD )
			add = &node;

	if ( !report.expect ( add != nullptr && add->hint == "Add component", "the inspector offers a field to add a component" ) )
		return;

	gui::node target = *add;

	shell_frame_at ( made, &target, false );
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );
	made.ui.keys.typed = stock::text ( "label" );
	shell_frame_at ( made, &target, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &target, false );
	report.expect ( world::world_has ( bench.game, world::scenes_find ( bench.game, one ), bench.types.label ) && bench.doc.steps.back ( ).title == "Add component", "typing a component's name and pressing Enter adds it" );

	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Destroy entity" );
	report.expect ( !world::scenes_find ( bench.game, one ).valid ( ) && made.selected == 0, "Destroy entity removes it and drops the selection" );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( world::scenes_find ( bench.game, one ).valid ( ), "and undo brings it back" );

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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text why;
	const char* controls = "lathe actions 1\naction move stick move\nbind move keys \"A\" \"D\" \"W\" \"S\"\n";

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::journal_create ( bench.doc );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	world::schedule authoring_plan;
	code::module_host authoring;
	stock::text why;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	code::module_host_start ( authoring, bench.game, authoring_plan );
	code::module_register ( authoring, module_entry, why );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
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

	line = *shell_node ( made, gui::node_kind::SLIDER, nullptr );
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

double tests::shell_y ( const world::world& in, uint64_t id ) {

	world::entity one = world::scenes_find ( in, id );
	const uint8_t* cell = one.valid ( ) && world::world_has ( in, one, in.types.position ) ? world::world_read ( in, one, in.types.position ) : nullptr;
	double y = -1.0;

	if ( cell )
		stock::bytes_copy ( &y, cell + 8, 8 );

	return y;

}

void tests::shell_scene_view_selects_and_moves ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t two = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "2 1 0" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );
	const gui::node* tab = shell_node ( made, gui::node_kind::TAB, "Scene" );

	if ( !report.expect ( found && tab && tab->selected && workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::SCENE ) ), "the middle shows the scene view, with Scene and Game tabs" ) )
		return;

	gui::node view = *found;
	float middle_x = view.x + view.width * 0.5f;
	float middle_y = view.y + view.height * 0.5f;
	float ox = 0.0f;
	float oy = 0.0f;
	float origin_x = 0.0f;
	float origin_y = 0.0f;

	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 2.0, 1.0, ox, oy );
	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 0.0, 0.0, origin_x, origin_y );
	report.expect ( made.camera.framed && made.camera.x > 0.99 && made.camera.x < 1.01 && made.camera.y > 0.49 && made.camera.y < 0.51 && ox < view.x + view.width && origin_x > view.x, "the view first frames the whole scene" );

	float unit = static_cast < float > ( made.camera.scale );
	int32_t steps = bench.doc.steps.count ( );

	shell_pointer ( made, ox, oy, false, false, 0.0f );
	shell_pointer ( made, ox, oy, true, false, 0.0f );
	report.expect ( made.selected == one && made.status.starts ( "Selected Entity" ), "a click on an entity selects it" );

	shell_pointer ( made, ox + unit * 0.5f, oy, true, false, 0.0f );
	shell_pointer ( made, ox + unit, oy + unit, true, false, 0.0f );
	shell_pointer ( made, ox + unit, oy + unit, false, false, 0.0f );
	report.expect ( shell_x ( bench.game, one ) > 2.999 && shell_x ( bench.game, one ) < 3.001 && shell_y ( bench.game, one ) > -0.001 && shell_y ( bench.game, one ) < 0.001 && bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).title == "Move entity", "dragging moves it with the pointer, the whole drag one step" );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( shell_x ( bench.game, one ) == 2.0 && shell_y ( bench.game, one ) == 1.0, "and undo puts it back" );

	shell_pointer ( made, origin_x, origin_y, false, false, 0.0f );
	shell_pointer ( made, origin_x, origin_y, true, false, 0.0f );
	shell_pointer ( made, origin_x, origin_y, false, false, 0.0f );
	report.expect ( made.selected == two && bench.doc.steps.count ( ) == steps + 1, "an entity with no position sits at the origin and is picked there; a click is not a move" );

	shell_pointer ( made, view.x + 10.0f, view.y + view.height - 10.0f, true, false, 0.0f );
	shell_pointer ( made, view.x + 10.0f, view.y + view.height - 10.0f, false, false, 0.0f );
	report.expect ( made.selected == 0, "a click on nothing clears the selection" );

	workshop::scene_camera before = made.camera;

	shell_pointer ( made, middle_x, middle_y, false, false, 1.0f );
	report.expect ( made.camera.scale > before.scale * 1.199 && made.camera.scale < before.scale * 1.201 && made.camera.x > before.x - 0.001 && made.camera.x < before.x + 0.001, "the wheel zooms about the pointer" );

	before = made.camera;
	shell_pointer ( made, middle_x, middle_y, false, true, 0.0f );
	shell_pointer ( made, middle_x + static_cast < float > ( before.scale ), middle_y, false, true, 0.0f );
	shell_pointer ( made, middle_x + static_cast < float > ( before.scale ), middle_y, false, false, 0.0f );
	report.expect ( made.camera.x > before.x - 1.001 && made.camera.x < before.x - 0.999 && made.camera.y == before.y, "dragging with the other button pans" );

}

void tests::shell_shortcuts_and_the_console ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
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

	gui::node command = *shell_hinted ( made, "Run an action; Tab completes" );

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

void tests::shell_scene_view_picks_what_it_draws ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t floor = workshop::journal_create ( bench.doc );
	uint64_t wall = workshop::journal_create ( bench.doc );
	uint64_t coin = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, floor, "position.value", "0 0 -1" );
	workshop::journal_set ( bench.doc, floor, "scale.value", "20 12 1" );
	workshop::journal_set ( bench.doc, floor, "shape_2d.kind", "0" );
	workshop::journal_set ( bench.doc, wall, "position.value", "0 5 0" );
	workshop::journal_set ( bench.doc, wall, "scale.value", "20 0.5 1" );
	workshop::journal_set ( bench.doc, wall, "shape_2d.kind", "0" );
	workshop::journal_set ( bench.doc, coin, "position.value", "3 0 0" );
	workshop::journal_set ( bench.doc, coin, "scale.value", "0.5 0.5 1" );
	workshop::journal_set ( bench.doc, coin, "shape_2d.kind", "1" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is shown" ) )
		return;

	gui::node view = *found;
	int32_t steps = bench.doc.steps.count ( );

	auto click = [ & ] ( double wx, double wy ) {

		float sx = 0.0f;
		float sy = 0.0f;

		workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, wx, wy, sx, sy );
		shell_pointer ( made, sx, sy, false, false, 0.0f );
		shell_pointer ( made, sx, sy, true, false, 0.0f );
		shell_pointer ( made, sx, sy, false, false, 0.0f );

	};

	click ( 8.0, 5.0 );
	report.expect ( made.selected == wall, "a click near the end of a long wall picks the wall, not only near its middle" );

	click ( 3.0, 0.0 );
	report.expect ( made.selected == coin, "where shapes overlap, the one drawn on top is picked" );

	click ( -7.0, -3.0 );
	report.expect ( made.selected == floor, "a click anywhere on a large shape picks it" );

	stock::list < play::drawing_item > order;

	made.selected = floor;
	workshop::views_scene_order ( made, bench.game, order );
	report.expect ( order.count ( ) == 3 && order [ 0 ].key == floor && order [ 2 ].key != floor, "the selected floor is still drawn first, so it does not cover what stands on it" );

	click ( 3.0, 0.0 );
	report.expect ( made.selected == coin && bench.doc.steps.count ( ) == steps, "and a click on the coin over it still picks the coin, moving nothing" );

}

void tests::shell_scene_view_grid_ends_far_out ( check& report ) {

	stock::list < double > lines;
	double far = 1.0e20;
	double nothing = 0.0;

	workshop::views_scene_grid_lines ( -2.5, 2.5, 1.0, 100, lines );
	report.expect ( lines.count ( ) == 6 && lines [ 0 ] == -3.0 && lines [ 5 ] == 2.0, "the grid has a line at each step across the view, from the one at or before its edge" );

	workshop::views_scene_grid_lines ( -1000.0, 1000.0, 1.0, 40, lines );
	report.same ( lines.count ( ), 40, "and no more lines than the view has room for" );

	workshop::views_scene_grid_lines ( far, far + 50.0, 1.0, 100, lines );
	report.expect ( lines.count ( ) >= 1 && lines.count ( ) <= 100, "far from the origin, where a step no longer changes the number, it ends instead of hanging the editor" );

	workshop::views_scene_grid_lines ( nothing / nothing, 1.0, 1.0, 100, lines );
	report.expect ( lines.empty ( ), "a view that is not a number draws no grid" );

	workshop::views_scene_grid_lines ( 1.0 / nothing, 1.0 / nothing, 1.0, 100, lines );
	report.expect ( lines.empty ( ), "nor does one at infinity" );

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

void tests::shell_scene_view_turns_and_sizes ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, one, "scale.value", "2 2 1" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is there" ) )
		return;

	gui::node view = *found;
	world::entity it = world::scenes_find ( bench.game, one );
	float corners [ 8 ];
	float turn_x = 0.0f;
	float turn_y = 0.0f;
	float cx = 0.0f;
	float cy = 0.0f;
	float unit = static_cast < float > ( made.camera.scale );
	int32_t steps = bench.doc.steps.count ( );

	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 0.0, 0.0, cx, cy );
	workshop::views_scene_handles ( made, bench.game, it, view.x, view.y, view.width, view.height, corners, turn_x, turn_y );
	report.expect ( turn_x == cx && turn_y < cy - unit && corners [ 4 ] > cx && corners [ 5 ] < cy, "the selected entity has a turn handle above it and handles on its corners" );

	shell_pointer_held ( made, turn_x, turn_y, false, false );
	shell_pointer_held ( made, turn_x, turn_y, true, false );
	shell_pointer_held ( made, cx + 100.0f, cy, true, false );
	shell_pointer_held ( made, cx + 100.0f, cy, false, false );

	float angle = 0.0f;

	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( &angle, world::world_read ( bench.game, it, bench.game.types.rotation_2d ), 4 );
	report.expect ( angle < -1.5707f && angle > -1.5709f && bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).title == "Turn entity", "dragging the turn handle to the right turns it a quarter clockwise, as one step" );

	workshop::shell_act ( made, "edit_undo" );
	shell_pointer_held ( made, turn_x, turn_y, false, true );
	shell_pointer_held ( made, turn_x, turn_y, true, true );
	shell_pointer_held ( made, cx + 76.0f, cy - 64.0f, true, true );
	shell_pointer_held ( made, cx + 76.0f, cy - 64.0f, false, true );
	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( &angle, world::world_read ( bench.game, it, bench.game.types.rotation_2d ), 4 );
	report.expect ( angle < -0.7853f && angle > -0.7855f, "with Ctrl held the turn snaps to 15 degrees" );

	workshop::shell_act ( made, "edit_undo" );
	shell_frame_at ( made, nullptr, false );
	it = world::scenes_find ( bench.game, one );
	workshop::views_scene_handles ( made, bench.game, it, view.x, view.y, view.width, view.height, corners, turn_x, turn_y );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], false, false );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], true, false );
	shell_pointer_held ( made, cx + 2.0f * unit, cy - 1.5f * unit, true, false );
	shell_pointer_held ( made, cx + 2.0f * unit, cy - 1.5f * unit, false, false );

	float size [ 3 ] = { };

	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( size, world::world_read ( bench.game, it, bench.game.types.scale ), 12 );
	report.expect ( size [ 0 ] > 3.99f && size [ 0 ] < 4.01f && size [ 1 ] > 2.99f && size [ 1 ] < 3.01f && size [ 2 ] == 1.0f && bench.doc.steps.back ( ).title == "Size entity", "dragging a corner sizes it about its middle" );

	workshop::shell_act ( made, "edit_undo" );
	shell_frame_at ( made, nullptr, false );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], false, true );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], true, true );
	shell_pointer_held ( made, cx + 2.1f * unit, cy - 1.4f * unit, true, true );
	shell_pointer_held ( made, cx + 2.1f * unit, cy - 1.4f * unit, false, true );
	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( size, world::world_read ( bench.game, it, bench.game.types.scale ), 12 );
	report.expect ( size [ 0 ] == 4.25f && size [ 1 ] == 2.75f, "and with Ctrl held to quarter units" );

	double step = workshop::views_scene_step ( made.camera.scale );

	shell_pointer_held ( made, cx, cy, false, true );
	shell_pointer_held ( made, cx, cy, true, true );
	shell_pointer_held ( made, cx + static_cast < float > ( step * 0.6 ) * unit, cy - static_cast < float > ( step * 0.3 ) * unit, true, true );
	shell_pointer_held ( made, cx + static_cast < float > ( step * 0.6 ) * unit, cy - static_cast < float > ( step * 0.3 ) * unit, false, true );
	report.expect ( shell_x ( bench.game, one ) == step && shell_y ( bench.game, one ) == 0.0, "moving with Ctrl held snaps to the grid's step" );

}

void tests::shell_code_tab_edits_code ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-code", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text source = stock::path_join ( root, "rules.cpp" );

	build_write ( root, "rules.cpp", "line 1\nline 2\nline 3\nline 4\nline 5\nline 6\nline 7\nline 8\nline 9\nline 10\nline 11\nline 12" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	workshop::shell_show ( made, workshop::dock_view::CODE );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No build problems" ) != nullptr, "with nothing wrong the Code tab says so" );

	made.problems.add ( code::problem_level::ERROR, source.get ( ), 6, 3, "something is wrong" );
	made.problems.add ( code::problem_level::WARNING, source.get ( ), 11, 1, "something is odd" );
	made.problem_picked = 0;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TAB, "Code (1)" ) != nullptr, "the tab counts the errors" );
	report.expect ( shell_node ( made, gui::node_kind::SELECTABLE, "rules.cpp:6:3  error: something is wrong" ) != nullptr && shell_node ( made, gui::node_kind::SELECTABLE, "rules.cpp:11:1  warning: something is odd" ) != nullptr, "every problem is listed with its file, line and column" );

	shell_click ( made, gui::node_kind::SELECTABLE, "rules.cpp:6:3" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	bool opened = made.code_docs.count ( ) == 1 && made.code_active == 0;

	report.expect ( opened && made.code_docs [ 0 ].caret.line == 5 && shell_node ( made, gui::node_kind::SELECTABLE, "rules.cpp" ) != nullptr && made.log.back ( ).starts ( "code_edit" ), "clicking a problem opens its file in the editor at its line, through code_edit" );

	if ( !opened ) {

		os::folder_remove_tree ( root );

		return;

	}

	workshop::text_document& doc = made.code_docs [ 0 ];
	const gui::node* area = gui::nodes_find ( made.ui, made.code_editor );

	report.expect ( area != nullptr && area->width > 200.0f && area->height > 100.0f, "the editor takes the room of the view" );

	if ( area ) {

		gui::node target = *area;

		target.width = 40.0f;
		target.height = 10.0f;
		shell_frame_at ( made, &target, false );
		shell_frame_at ( made, &target, true );
		shell_frame_at ( made, &target, false );

	}

	report.expect ( made.ui.focus == made.code_editor && doc.caret.line == 0, "a click in the editor gives it the keyboard and moves the caret there" );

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

	for ( int32_t i = 0; i < made.code_suggested.count ( ); i++ )
		if ( made.code_suggested [ i ].name == "line" )
			offered = i;

	report.expect ( doc.lines.count ( ) == 13 && made.code_suggesting && offered >= 0, "typing a name offers the names that start with it, the file's own words among them" );

	for ( int32_t i = 0; i < offered; i++ )
		made.ui.keys.chords.push ( stock::text ( "Down" ) );

	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code_suggesting && made.code_pick == offered, "Down walks the offered names" );
	made.ui.keys.chords.push ( stock::text ( "Tab" ) );
	shell_frame_at ( made, nullptr, false );
	report.expect ( doc.lines [ 12 ] == "line" && !made.code_suggesting && doc.caret.column == 4, "Tab puts in the offered name" );

	made.ui.keys.chords.push ( stock::text ( "Ctrl+Z" ) );
	shell_frame_at ( made, nullptr, false );
	report.expect ( doc.lines [ 12 ] == "li", "and Ctrl+Z takes it back to what was typed" );

	made.ui.keys.chords.push ( stock::text ( "Escape" ) );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.ui.focus == 0, "Escape gives the keyboard back to the editor's shortcuts" );

	shell_click ( made, gui::node_kind::BUTTON, "Close file" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code_docs.count ( ) == 1 && made.leaving == SHELL_LEAVE_FILE && shell_node ( made, gui::node_kind::TEXT, "Save changes?" ) && shell_node ( made, gui::node_kind::BUTTON, "Don't save" ), "closing a file with changes asks whether to save them first" );
	shell_click ( made, gui::node_kind::BUTTON, "Cancel" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code_docs.count ( ) == 1 && made.leaving == SHELL_LEAVE_NONE && workshop::writing_dirty ( made.code_docs [ 0 ] ) && !shell_node ( made, gui::node_kind::TEXT, "Save changes?" ), "Cancel keeps it open with its changes" );
	shell_click ( made, gui::node_kind::BUTTON, "Close file" );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Don't save" );
	shell_frame_at ( made, nullptr, false );
	os::file_load ( source, saved );
	report.expect ( made.code_docs.empty ( ) && made.code_active == -1 && !stock::text ( reinterpret_cast < const char* > ( saved.data ( ) ), saved.count ( ) ).ends ( "li" ), "Don't save closes it and leaves the file as it was saved" );
	os::folder_remove_tree ( root );

}

void tests::shell_asks_to_save_before_leaving ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > saved;
	fonts::face font;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-leaving", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	journal_bench bench;

	build_write ( root, "one.cpp", "int one ( ) {\n}" );
	build_write ( root, "two.h", "int two ( );" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	workshop::text_document one;
	workshop::text_document two;

	workshop::writing_load ( one, stock::path_join ( root, "one.cpp" ), why );
	workshop::writing_load ( two, stock::path_join ( root, "two.h" ), why );
	made.code_docs.push ( one );
	made.code_docs.push ( two );
	made.code_active = 0;
	report.expect ( workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) ) && made.leaving == SHELL_LEAVE_NONE, "with nothing changed Lathe closes without asking" );

	made.code_docs [ 0 ].caret = workshop::text_spot { 1, 1 };
	made.code_docs [ 0 ].anchor = made.code_docs [ 0 ].caret;
	workshop::writing_insert ( made.code_docs [ 0 ], stock::text ( "\treturn 1;\n" ), false );
	report.expect ( !workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) ) && made.leaving == SHELL_LEAVE_WINDOW && !made.window_closing, "with a changed file closing Lathe asks first" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "one.cpp" ) && !shell_node ( made, gui::node_kind::TEXT, "two.h" ), "listing only the files that changed" );

	made.ui.keys.escape = true;
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.leaving == SHELL_LEAVE_NONE && !made.window_closing, "Escape cancels" );

	workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Save" );
	os::file_load ( stock::path_join ( root, "one.cpp" ), saved );
	report.expect ( made.window_closing && !workshop::writing_dirty ( made.code_docs [ 0 ] ) && stock::text ( reinterpret_cast < const char* > ( saved.data ( ) ), saved.count ( ) ).find ( "return 1;" ) >= 0, "Save writes the files and lets Lathe close" );

	made.window_closing = false;
	workshop::writing_insert ( made.code_docs [ 1 ], stock::text ( "x" ), false );
	report.expect ( !workshop::shell_ask_leave ( made, SHELL_LEAVE_PROJECT, -1, stock::text ( "other.project" ) ) && made.hub_choice.empty ( ), "opening another project with changes asks first too" );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Don't save" );
	os::file_load ( stock::path_join ( root, "two.h" ), saved );
	report.expect ( made.hub_choice == "other.project" && made.code_docs.empty ( ) && stock::text ( reinterpret_cast < const char* > ( saved.data ( ) ), saved.count ( ) ) == "int two ( );", "Don't save drops the changes and goes on to the other project" );
	os::folder_remove_tree ( root );

}

void tests::shell_start_page_opens_and_makes_projects ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-start", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	workshop::hub_entry one;

	one.name = stock::text ( "One" );
	one.path = stock::text ( "C:/games/one/project/one.project" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	made.hub = true;
	made.hub_entries.push ( one );
	made.hub_folder = root;
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Open a project" ) && shell_node ( made, gui::node_kind::BUTTON, "Create" ) && !shell_node ( made, gui::node_kind::BUTTON, "Play" ), "with nothing open the editor shows its start page" );

	shell_click ( made, gui::node_kind::TEXT, "One" );
	report.expect ( made.hub_choice == one.path, "a click on a project picks it to open" );

	made.hub_choice = stock::text ( );

	gui::node name = *shell_hinted ( made, "Name" );

	shell_frame_at ( made, &name, false );
	shell_frame_at ( made, &name, true );
	shell_frame_at ( made, &name, false );
	made.ui.keys.typed = stock::text ( "Spark" );
	shell_frame_at ( made, &name, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &name, false );
	shell_click ( made, gui::node_kind::BUTTON, "Create" );

	stock::text expected = stock::path_join ( root, "Spark/project/Spark.project" );

	report.expect ( made.hub_name == "Spark" && made.hub_choice == expected && os::file_exists ( expected ), "naming a new project and pressing Create makes it from the starter and picks it" );

	made.hub_choice = stock::text ( );
	shell_click ( made, gui::node_kind::BUTTON, "Create" );
	report.expect ( made.hub_choice.empty ( ) && made.status.find ( "is already there" ) >= 0, "a name already taken is refused" );
	os::folder_remove_tree ( root );

}

void tests::shell_start_page_makes_a_project_on_enter ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-start-enter", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	made.hub = true;
	made.hub_folder = root;
	shell_frame_at ( made, nullptr, false );

	gui::node name = *shell_hinted ( made, "Name" );

	shell_frame_at ( made, &name, false );
	shell_frame_at ( made, &name, true );
	shell_frame_at ( made, &name, false );
	made.ui.keys.typed = stock::text ( "Glow" );
	shell_frame_at ( made, &name, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &name, false );

	stock::text expected = stock::path_join ( root, "Glow/project/Glow.project" );

	report.expect ( made.hub_name == "Glow" && made.hub_choice == expected && os::file_exists ( expected ), "typing a new project's name and pressing Enter makes it, as Create does" );

	made.hub_choice = stock::text ( );
	shell_frame_at ( made, &name, false );
	shell_frame_at ( made, &name, true );
	shell_frame_at ( made, &name, false );
	made.ui.keys.escape = true;
	shell_frame_at ( made, &name, false );
	report.expect ( made.hub_choice.empty ( ) && made.ui.focus == 0, "Escape only lets go of the field" );
	os::folder_remove_tree ( root );

}

void tests::shell_start_page_groups_searches_and_pins ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-start-recent", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text recent = stock::path_join ( root, "recent.lines" );
	stock::text kite = stock::path_join ( root, "kite/project/kite.project" );
	stock::text glean = stock::path_join ( root, "glean/project/glean.project" );
	int64_t now = os::calendar_now ( );

	os::folder_create ( stock::path_join ( root, "kite" ) );
	os::folder_create ( stock::path_join ( root, "kite/project" ) );
	os::folder_create ( stock::path_join ( root, "glean" ) );
	os::folder_create ( stock::path_join ( root, "glean/project" ) );
	build_write ( stock::path_join ( root, "kite/project" ), "kite.project", "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\n" );
	build_write ( stock::path_join ( root, "glean/project" ), "glean.project", "lathe project 1\nname \"Glean\"\nscene \"glean.scene\"\nmodule \"../module\"\n" );
	workshop::hub_remember_at ( recent, glean, now - 40 * HUB_DAY );
	workshop::hub_remember_at ( recent, kite, now );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	at.recent = recent;
	made.hub = true;
	made.hub_recent = recent;
	made.hub_offset = os::calendar_offset ( );
	made.hub_folder = root;
	workshop::hub_find ( recent, made.hub_entries );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Today" ) && shell_node ( made, gui::node_kind::TEXT, "Older" ) && !shell_node ( made, gui::node_kind::TEXT, "Pinned" ), "recent projects are grouped by when they were opened" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Kite" ) && shell_node ( made, gui::node_kind::TEXT, "Glean" ) && !shell_node ( made, gui::node_kind::BUTTON, "Pin" ), "each by its name, with no buttons until the pointer is over it" );

	made.hub_search = stock::text ( "kit" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Kite" ) && !shell_node ( made, gui::node_kind::TEXT, "Glean" ), "searching leaves only the matches" );

	made.hub_search = stock::text ( "nothing like it" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No recent project matches" ) != nullptr, "and says so when none match" );

	made.hub_search = stock::text ( "kit" );
	workshop::views_start_enter ( made );
	report.expect ( made.hub_choice == kite, "Enter opens the first match" );

	made.hub_choice = stock::text ( );
	made.hub_search = stock::path_join ( root, "glean" );
	workshop::views_start_enter ( made );
	report.expect ( made.hub_choice == glean, "or a project's folder typed in full" );

	made.hub_choice = stock::text ( );
	made.hub_search = stock::path_join ( root, "nowhere" );
	workshop::views_start_enter ( made );
	report.expect ( made.hub_choice.empty ( ) && made.status_wrong, "a path with no project is refused" );

	made.hub_search = stock::text ( );
	made.status_wrong = false;
	shell_frame_at ( made, nullptr, false );

	gui::node row = *shell_node ( made, gui::node_kind::TEXT, "Kite" );

	shell_frame_at ( made, &row, false );
	shell_frame_at ( made, &row, false );
	report.expect ( shell_node ( made, gui::node_kind::BUTTON, "Pin" ) && shell_node ( made, gui::node_kind::BUTTON, "Remove from list" ), "the pointer over a project shows its pin and remove buttons" );

	shell_click ( made, gui::node_kind::BUTTON, "Pin" );

	stock::list < workshop::hub_recent > kept;

	workshop::hub_read_recent ( recent, kept );
	report.expect ( kept.count ( ) == 2 && kept [ 0 ].path == kite && kept [ 0 ].pinned && made.hub_choice.empty ( ), "pinning keeps it in the recent file without opening it" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Pinned" ) && shell_node ( made, gui::node_kind::BUTTON, "Unpin" ), "it moves under Pinned, with its pin showing" );

	row = *shell_node ( made, gui::node_kind::TEXT, "Glean" );
	shell_frame_at ( made, &row, false );
	shell_frame_at ( made, &row, false );
	shell_click ( made, gui::node_kind::BUTTON, "Remove from list" );
	workshop::hub_read_recent ( recent, kept );
	report.expect ( kept.count ( ) == 1 && kept [ 0 ].path == kite && made.hub_entries.count ( ) == 1 && os::file_exists ( glean ), "removing takes it off the list and leaves its files" );

	workshop::project open;
	stock::text why;

	workshop::project_open ( kite, open, why );
	made.doc = &bench.doc;
	at.game = &open;
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::TEXT, "Back to Kite" );
	report.expect ( !made.hub, "with a project still open the start page goes back to it" );
	at.game = nullptr;
	os::folder_remove_tree ( root );

}

void tests::shell_file_menu_opens_projects ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::list < workshop::menu_entry > entries;
	fonts::face font;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-file-menu", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text recent = stock::path_join ( root, "recent.lines" );
	stock::text kite = stock::path_join ( root, "kite/project/kite.project" );
	stock::text glean = stock::path_join ( root, "glean/project/glean.project" );
	workshop::project open;

	os::folder_create ( stock::path_join ( root, "kite" ) );
	os::folder_create ( stock::path_join ( root, "kite/project" ) );
	os::folder_create ( stock::path_join ( root, "glean" ) );
	os::folder_create ( stock::path_join ( root, "glean/project" ) );
	build_write ( stock::path_join ( root, "kite/project" ), "kite.project", "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\n" );
	build_write ( stock::path_join ( root, "glean/project" ), "glean.project", "lathe project 1\nname \"Glean\"\nscene \"glean.scene\"\nmodule \"../module\"\n" );
	workshop::hub_remember_at ( recent, glean, 1000 );
	workshop::hub_remember_at ( recent, kite, 2000 );
	workshop::actions_builtin ( registry );

	workshop::action_context bare;

	bare.registry = &registry;
	report.expect ( !workshop::actions_command ( registry, bare, "project_open_pick" ).fine && !workshop::actions_command ( registry, bare, "start_page" ).fine, "opening projects needs the editor's window" );
	report.expect ( !workshop::actions_command ( registry, bare, "project_recent" ).fine, "and the recent list needs a recent file" );

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );
	workshop::project_open ( kite, open, why );
	at.game = &open;
	at.recent = recent;
	made.hub_recent = recent;
	workshop::hub_find ( recent, made.hub_entries );

	stock::list < stock::text > names;

	workshop::shell_menu_names ( made, names );
	report.expect ( !names.empty ( ) && names [ 0 ] == "File", "File is the first menu" );

	workshop::shell_menu_entries ( made, stock::text ( "File" ), entries );

	bool pick = false;
	bool start = false;
	int32_t recents = 0;
	stock::text line;

	for ( const workshop::menu_entry& one : entries ) {

		pick = pick || ( one.words == "Open project" && one.keys == "Ctrl+Shift+O" && one.ready );
		start = start || one.words == "Start page";

		if ( one.line.starts ( "project_open path=" ) ) {

			recents++;
			line = one.line;

		}

	}

	report.expect ( pick && start, "it opens a project from disk and shows the start page" );
	report.expect ( recents == 1 && line.find ( "glean.project" ) >= 0, "and lists recent projects other than the open one" );

	workshop::shell_act ( made, line.get ( ) );
	report.expect ( made.hub_choice == glean, "picking one asks the editor to switch to it" );

	made.hub_choice = stock::text ( );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "project_open path=" ).add ( workshop::actions_quoted ( kite ) ).get ( ) ).get ( ) );
	report.expect ( made.hub_choice.empty ( ) && made.status.find ( "already open" ) >= 0, "the open project is not opened again" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "project_open path=" ).add ( workshop::actions_quoted ( stock::path_join ( root, "glean" ) ) ).get ( ) ).get ( ) );
	report.expect ( made.hub_choice == glean, "a folder that holds a project opens it" );

	made.hub_choice = stock::text ( );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "project_open path=" ).add ( workshop::actions_quoted ( recent ) ).get ( ) ).get ( ) );
	report.expect ( made.hub_choice.empty ( ) && made.status_wrong, "a file that is not a project is refused" );

	workshop::shell_act ( made, "project_open_pick" );
	workshop::shell_act ( made, "start_page" );
	report.expect ( made.project_asked && made.start_wanted, "the dialog and the start page are asked of the editor" );

	workshop::action_result listed = workshop::actions_command ( registry, at, "project_recent" );

	report.expect ( listed.fine && listed.value.find ( "Kite" ) >= 0 && listed.value.find ( "Glean" ) >= 0 && listed.value.find ( "Kite" ) < listed.value.find ( "Glean" ), "the recent list can be read, newest first" );
	at.game = nullptr;
	os::folder_remove_tree ( root );

}

void tests::shell_docks_views_by_dragging_tabs ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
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
	report.expect ( made.log.back ( ).starts ( "view_move view=game to=scene side=right: moved Game to the right of Scene" ) && made.dragging.view == DOCK_NONE, "through view_move, which the console shows" );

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

void tests::shell_menus_run_actions ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	stock::list < stock::text > names;

	workshop::shell_menu_names ( made, names );
	report.expect ( names.count ( ) == 9 && names [ 0 ] == "File" && names [ 1 ] == "Edit" && names [ 2 ] == "Entity" && names [ 4 ] == "Play" && names [ 6 ] == "Git" && names [ 7 ] == "Profile" && names [ 8 ] == "Window", "the menus come from the actions' menu places, in a set order" );

	stock::list < workshop::menu_entry > entries;

	workshop::shell_menu_entries ( made, stock::text ( "Window" ), entries );

	int32_t shows = 0;

	for ( const workshop::menu_entry& entry : entries )
		shows += entry.line.starts ( "view_show view=" ) ? 1 : 0;

	report.expect ( shows == DOCK_VIEWS && entries [ 0 ].words == "Show view: Hierarchy" && entries [ 0 ].ready, "an action whose one open argument is a choice is an entry for each choice" );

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

	gui::node edit = *shell_node ( made, gui::node_kind::SELECTABLE, "Edit" );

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

	gui::node row = *shell_hinted ( made, "Search" );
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
	report.expect ( !shell_hinted ( made, "Search" )->hovered && gui::nodes_find ( made.ui, target.id ) && gui::nodes_find ( made.ui, target.id )->hovered, "and the field under it does not see the pointer" );

	shell_click ( made, gui::node_kind::MENU_ITEM, "Destroy entity" );
	report.expect ( !world::scenes_find ( bench.game, one ).valid ( ) && made.menu == SHELL_MENU_NONE && made.log.back ( ).starts ( "entity_destroy id=@" ) && made.selected == 0, "picking an entry runs its action on the selection and closes the menu" );

	shell_click ( made, gui::node_kind::SELECTABLE, "Play" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "Hold action..." );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.play.playing && made.ui.focus == 0 && made.menu == 4, "a dim entry does nothing" );

	shell_frame_point ( made, 0.0f, 0.0f, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::SELECTABLE, "Game" );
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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	workshop::project game;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	workshop::shell_show ( made, workshop::dock_view::SHIP );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No project is open" ) && !shell_hinted ( made, "build/ship/" ), "without a project the Ship view says what it needs" );

	game.name = stock::text ( "Bench" );
	game.file = stock::text ( "C:/games/bench/project/bench.project" );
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

	report.expect ( shell_node ( made, gui::node_kind::TEXT, "in 4.2 s" ) && shell_node ( made, gui::node_kind::TEXT, "60 ticks played" ) && shell_node ( made, gui::node_kind::TEXT, "0000000000001234" ) && to && to->cut_start && shell_node ( made, gui::node_kind::TEXT, "612 KB" ) && shell_node ( made, gui::node_kind::TEXT, "48 KB" ) && shell_node ( made, gui::node_kind::TEXT, "660 KB" ), "a good ship lists every file with its size and the total" );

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

void tests::shell_inspector_checks_and_scrubs ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "3.5" );
	workshop::journal_set ( bench.doc, one, "spot.where", "1.5 2.5 3.5" );
	workshop::journal_add ( bench.doc, one, "shape_2d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* box = nullptr;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.kind == gui::node_kind::CHECK )
			box = &node;

	if ( !report.expect ( box && !box->selected && shell_field ( made, "1.5" ) && shell_field ( made, "2.5" ) && shell_field ( made, "3.5" ) && shell_node ( made, gui::node_kind::TEXT, "z" ), "a true or false field is a box to check, and a vector a number field for each part" ) )
		return;

	int32_t numbers = 0;

	for ( const gui::node& node : made.ui.nodes )
		numbers += node.kind == gui::node_kind::FIELD ? 1 : 0;

	report.expect ( shell_node ( made, gui::node_kind::SWATCH, nullptr ) != nullptr && numbers == 13, stock::text ( stock::writer ( ).add ( "a color shows a swatch beside its red, green, blue and alpha, each a number: fields " ).number ( numbers ).get ( ) ).get ( ) );

	int32_t steps = bench.doc.steps.count ( );

	shell_click ( made, gui::node_kind::CHECK, nullptr );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( journal_text ( bench ).find ( "health.alive true" ) >= 0 && bench.doc.steps.count ( ) == steps + 1, "checking the box sets the field as one step" );

	gui::node x = *shell_field ( made, "1.5" );
	float from_x = x.x + x.width * 0.5f;
	float from_y = x.y + x.height * 0.5f;

	shell_frame_point ( made, from_x, from_y, false );
	shell_frame_point ( made, from_x, from_y, false );
	report.expect ( made.cursor == SHELL_CURSOR_ACROSS, "over a number the pointer shows it can be dragged" );

	shell_frame_point ( made, from_x, from_y, true );
	shell_frame_point ( made, from_x + 10.0f, from_y, true );
	report.expect ( journal_text ( bench ).find ( "spot.where 1.6" ) >= 0 && made.scrubbing, "dragging a number changes it as the pointer moves, a hundredth a pixel" );

	shell_frame_point ( made, from_x + 50.0f, from_y, true );
	shell_frame_point ( made, from_x + 50.0f, from_y, false );
	shell_frame_point ( made, from_x + 50.0f, from_y, false );
	report.expect ( journal_text ( bench ).find ( "spot.where 2.0 2.5 3.5" ) >= 0 && bench.doc.steps.count ( ) == steps + 2 && bench.doc.steps.back ( ).title == "Set field" && !made.scrubbing && made.log.back ( ).starts ( "field_set id=@" ), "and the whole drag is one step, logged once" );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( journal_text ( bench ).find ( "spot.where 1.5 2.5 3.5" ) >= 0, "which undo takes back at once" );

	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node y = *shell_field ( made, "2.5" );

	shell_frame_at ( made, &y, false );
	shell_frame_at ( made, &y, true );
	shell_frame_at ( made, &y, false );
	report.expect ( made.ui.focus != 0 && made.ui.editing == "2.5", "a click without moving edits the number as text" );

	for ( int32_t i = 0; i < 3; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &y, false );

	}

	made.ui.keys.typed = stock::text ( "-4" );
	shell_frame_at ( made, &y, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &y, false );
	report.expect ( journal_text ( bench ).find ( "spot.where 1.5 -4.0 3.5" ) >= 0, journal_text ( bench ).get ( ) );

	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node z = *shell_field ( made, "3.5" );

	shell_frame_at ( made, &z, false );
	shell_frame_at ( made, &z, true );
	shell_frame_at ( made, &z, false );

	for ( int32_t i = 0; i < 3; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &z, false );

	}

	made.ui.keys.typed = stock::text ( "*=2" );
	shell_frame_at ( made, &z, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &z, false );
	report.expect ( journal_text ( bench ).find ( "health.amount 7.0" ) >= 0 && journal_text ( bench ).find ( "spot.where 1.5 -4.0 3.5" ) >= 0, "typing *=2 doubles the number, and any sum works in a number field" );

}

void tests::shell_inspector_ends_a_drag_whose_field_goes_away ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "spot.where", "1.5 2.5 3.5" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_field ( made, "1.5" );

	if ( !report.expect ( found != nullptr, "the inspector shows the vector's parts" ) )
		return;

	gui::node x = *found;
	float from_x = x.x + x.width * 0.5f;
	float from_y = x.y + x.height * 0.5f;
	int32_t steps = bench.doc.steps.count ( );

	shell_frame_point ( made, from_x, from_y, false );
	shell_frame_point ( made, from_x, from_y, true );
	shell_frame_point ( made, from_x + 20.0f, from_y, true );
	report.expect ( made.scrubbing && bench.doc.open, "dragging a number holds one step open" );

	workshop::shell_act ( made, "entity_create" );
	shell_frame_point ( made, from_x + 30.0f, from_y, true );
	shell_frame_point ( made, from_x + 30.0f, from_y, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.scrubbing && !bench.doc.open && bench.doc.steps.count ( ) == steps + 1, "a shortcut that takes the field away mid-drag, here one that makes and selects an entity, still closes the step when the button comes up" );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( made.status == "undone" && journal_text ( bench ).find ( "spot.where 1.5 2.5 3.5" ) >= 0 && !workshop::journal_entity ( bench.doc, made.selected ).valid ( ), "so undo works again and takes back the drag and what joined it" );

}

void tests::shell_inspector_adds_components_by_their_shown_names ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;

	auto add = [ & ] ( const char* words ) {

		shell_frame_point ( made, 0.0f, 0.0f, false );

		const gui::node* found = shell_hinted ( made, "Add component" );

		if ( !found )
			return;

		gui::node field = *found;

		shell_frame_at ( made, &field, false );
		shell_frame_at ( made, &field, true );
		shell_frame_at ( made, &field, false );
		made.ui.keys.typed = stock::text ( words );
		shell_frame_at ( made, &field, false );
		made.ui.keys.enter = true;
		shell_frame_at ( made, &field, false );

	};

	add ( "Shape 2D" );
	report.expect ( world::world_has ( bench.game, world::scenes_find ( bench.game, one ), bench.game.types.shape_2d ), "a component can be added by the name its header shows, Shape 2D for shape_2d" );

	add ( "health" );
	report.expect ( world::world_has ( bench.game, world::scenes_find ( bench.game, one ), bench.types.base.health ), "and still by its own name" );

	add ( "LABEL" );
	report.expect ( world::world_has ( bench.game, world::scenes_find ( bench.game, one ), bench.types.label ), "whatever its case" );

	int32_t steps = bench.doc.steps.count ( );

	add ( "Nothing Like It" );
	report.expect ( bench.doc.steps.count ( ) == steps && made.status_wrong, "a name no component has is refused and said so" );

}

void tests::shell_inspector_takes_text_without_quotes ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "name.value", "\"Player\"" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;

	auto retype = [ & ] ( const char* shown, int32_t erase, const char* words ) {

		shell_frame_point ( made, 0.0f, 0.0f, false );

		const gui::node* found = shell_field ( made, shown );

		if ( !found )
			return false;

		gui::node field = *found;

		shell_frame_at ( made, &field, false );
		shell_frame_at ( made, &field, true );
		shell_frame_at ( made, &field, false );

		for ( int32_t i = 0; i < erase; i++ ) {

			made.ui.keys.backspace = true;
			shell_frame_at ( made, &field, false );

		}

		made.ui.keys.typed = stock::text ( words );
		shell_frame_at ( made, &field, false );
		made.ui.keys.enter = true;
		shell_frame_at ( made, &field, false );

		return true;

	};

	report.expect ( retype ( "\"Player\"", 8, "Hero" ) && journal_text ( bench ).find ( "name.value \"Hero\"" ) >= 0, "a text field takes a name typed without quotes" );
	report.expect ( retype ( "\"Hero\"", 6, "\"Two words\"" ) && journal_text ( bench ).find ( "name.value \"Two words\"" ) >= 0, "and still one typed with them" );
	report.expect ( retype ( "\"Two words\"", 11, "say \"hi\"" ) && journal_text ( bench ).find ( "name.value \"say \\\"hi\\\"\"" ) >= 0, journal_text ( bench ).get ( ) );

}

bool tests::shell_same_place ( const world::placed_transform& a, const world::placed_transform& b ) {

	return stock::abs ( a.position.x - b.position.x ) < 1.0e-4 && stock::abs ( a.position.y - b.position.y ) < 1.0e-4 && stock::abs ( a.position.z - b.position.z ) < 1.0e-4 && stock::abs ( a.scale.x - b.scale.x ) < 1.0e-5f && stock::abs ( a.scale.y - b.scale.y ) < 1.0e-5f && stock::abs ( a.scale.z - b.scale.z ) < 1.0e-5f && stock::abs ( stock::dot ( stock::normalize ( a.rotation ), stock::normalize ( b.rotation ) ) ) > 0.99999f;

}

void tests::shell_moving_under_a_parent_keeps_the_place ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	uint64_t parent = workshop::journal_create ( bench.doc );
	uint64_t child = workshop::journal_create ( bench.doc );
	uint64_t flat = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, parent, "position.value", "10 0 0" );
	workshop::journal_set ( bench.doc, parent, "scale.value", "2 4 1" );
	workshop::journal_set ( bench.doc, parent, "rotation_2d.angle", "1.5707964" );
	workshop::journal_set ( bench.doc, child, "position.value", "-7.5 3 0" );
	workshop::journal_set ( bench.doc, child, "scale.value", "0.5 0.5 1" );
	workshop::journal_set ( bench.doc, child, "shape_2d.kind", "1" );
	workshop::journal_set ( bench.doc, flat, "position.value", "1 2 0" );

	auto place = [ & ] ( uint64_t id ) {

		return play::drawing_place ( bench.game, world::scenes_find ( bench.game, id ) );

	};

	auto under = [ & ] ( uint64_t id, uint64_t holder, const char* extra ) {

		return workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_move id=@" ).natural ( id ).add ( " parent=@" ).natural ( holder ).add ( extra ).get ( ) ).get ( ) ).fine;

	};

	world::placed_transform before = place ( child );
	stock::text text_before = journal_text ( bench );
	int32_t steps = bench.doc.steps.count ( );

	report.expect ( under ( child, parent, "" ) && shell_same_place ( place ( child ), before ), "moving an entity under a turned and sized parent keeps it where it stood, as big and as turned" );
	report.expect ( bench.doc.steps.count ( ) == steps + 1, "as one step" );

	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( journal_text ( bench ) == text_before.get ( ), "which undo takes back whole" );

	under ( child, parent, "" );
	report.expect ( workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_move id=@" ).natural ( child ).get ( ) ).get ( ) ).fine && shell_same_place ( place ( child ), before ), "and moving it back to the top keeps it there too" );

	world::placed_transform flat_before = place ( flat );

	report.expect ( under ( flat, parent, " keep=false" ) && journal_text ( bench ).find ( stock::text ( stock::writer ( ).letter ( '@' ).natural ( flat ).add ( " position.value 1.0 2.0 0.0" ).get ( ) ).get ( ) ) >= 0 && !shell_same_place ( place ( flat ), flat_before ), "keep=false keeps its own values instead, so it follows the parent" );

}

void tests::shell_inspector_keeps_typed_numbers_exact ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "spot.where", "1.5 2.5 3.5" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_field ( made, "2.5" );

	if ( !report.expect ( found != nullptr, "the inspector shows the vector's parts" ) )
		return;

	gui::node y = *found;

	shell_frame_at ( made, &y, false );
	shell_frame_at ( made, &y, true );
	shell_frame_at ( made, &y, false );

	for ( int32_t i = 0; i < 3; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &y, false );

	}

	made.ui.keys.typed = stock::text ( "0.0625" );
	shell_frame_at ( made, &y, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &y, false );
	report.expect ( journal_text ( bench ).find ( "spot.where 1.5 0.0625 3.5" ) >= 0, "a typed number is set exactly as typed, not cut to thousandths" );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	found = shell_field ( made, "0.0625" );

	if ( !report.expect ( found != nullptr, "and shows as typed" ) )
		return;

	y = *found;
	shell_frame_at ( made, &y, false );
	shell_frame_at ( made, &y, true );
	shell_frame_at ( made, &y, false );

	for ( int32_t i = 0; i < 6; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &y, false );

	}

	made.ui.keys.typed = stock::text ( "0.0001" );
	shell_frame_at ( made, &y, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &y, false );
	report.expect ( journal_text ( bench ).find ( "spot.where 1.5 0.0001 3.5" ) >= 0, journal_text ( bench ).get ( ) );

}

int32_t tests::shell_rows_shown ( const workshop::shell& made ) {

	int32_t rows = 0;

	for ( const gui::node& one : made.ui.nodes )
		rows += one.kind == gui::node_kind::SELECTABLE && one.parent != NODES_NONE && made.ui.nodes [ one.parent ].kind == gui::node_kind::BOX && ( one.words.starts ( "Coin" ) || one.words.starts ( "Wall" ) || one.words.starts ( "Tower" ) || one.words.starts ( "Entity " ) ) ? 1 : 0;

	return rows;

}

void tests::shell_hierarchy_reorders_children_at_row_edges ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t holder = workshop::journal_create ( bench.doc );
	uint64_t first = workshop::journal_create ( bench.doc );
	uint64_t second = workshop::journal_create ( bench.doc );
	uint64_t third = workshop::journal_create ( bench.doc );

	workshop::journal_move ( bench.doc, first, holder, 0 );
	workshop::journal_move ( bench.doc, second, holder, 1 );
	workshop::journal_move ( bench.doc, third, holder, 2 );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	auto box_of = [ & ] ( uint64_t id ) {

		workshop::dock_box found;

		for ( const workshop::row_place& place : made.rows )
			if ( place.id == id )
				found = place.box;

		return found;

	};

	workshop::dock_box from = box_of ( third );
	workshop::dock_box onto = box_of ( first );

	shell_frame_point ( made, from.x + 30.0f, from.y + from.height * 0.5f, false );
	shell_frame_point ( made, from.x + 30.0f, from.y + from.height * 0.5f, true );
	shell_frame_point ( made, onto.x + 30.0f, onto.y + 2.0f, true );
	shell_frame_point ( made, onto.x + 32.0f, onto.y + 2.0f, true );
	report.expect ( made.row_dragging.moving && workshop::views_hierarchy_edge ( made, made.rows [ 0 ], made.rows [ 0 ].box.y ) == 0, "a row is being dragged, and a top-level row has no edges to drop between" );
	shell_frame_point ( made, onto.x + 32.0f, onto.y + 2.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const world::world& in = *bench.doc.in;

	auto listed = [ & ] ( ) {

		stock::writer keys;
		const world::entity* children = nullptr;
		int32_t count = world::hierarchy_children ( in, workshop::journal_entity ( bench.doc, holder ), children );

		for ( int32_t i = 0; i < count; i++ )
			keys.add ( i > 0 ? " " : "" ).natural ( world::scene_key ( in, children [ i ] ) );

		return stock::text ( keys.get ( ), keys.size ( ) );

	};

	stock::text wanted ( stock::writer ( ).natural ( third ).letter ( ' ' ).natural ( first ).letter ( ' ' ).natural ( second ).get ( ) );
	stock::text before ( stock::writer ( ).natural ( first ).letter ( ' ' ).natural ( second ).letter ( ' ' ).natural ( third ).get ( ) );

	report.expect ( listed ( ) == wanted.get ( ) && made.log.back ( ).starts ( "entity_reorder id=@" ), "dropping on a child's top edge puts the dragged one before it, through entity_reorder" );
	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( listed ( ) == before.get ( ), "and undo puts it back, one step" );

	stock::writer below;

	below.add ( "entity_reorder id=@" ).natural ( first ).add ( " beside=@" ).natural ( third ).add ( " after=true" );
	report.expect ( workshop::actions_command ( registry, at, below.get ( ) ).fine && listed ( ) == stock::text ( stock::writer ( ).natural ( second ).letter ( ' ' ).natural ( third ).letter ( ' ' ).natural ( first ).get ( ) ).get ( ), "after=true puts it after the sibling" );
	report.expect ( !workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_reorder id=@" ).natural ( first ).add ( " beside=@" ).natural ( holder ).get ( ) ).get ( ) ).fine, "a top entity has no siblings to be put among" );

}

void tests::shell_hierarchy_searches_renames_and_drags ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t coin = workshop::journal_create ( bench.doc );
	uint64_t wall = workshop::journal_create ( bench.doc );

	workshop::journal_create ( bench.doc );
	report.expect ( workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( coin ).add ( " name=\"Coin 1\"" ).get ( ) ).get ( ) ).fine && workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( wall ).add ( " name=Wall" ).get ( ) ).get ( ) ).fine, "entity_rename names an entity" );
	report.expect ( journal_text ( bench ).find ( "name.value \"Coin 1\"" ) >= 0 && !workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( wall ).add ( " name=\"\"" ).get ( ) ).get ( ) ).fine, "as its name component, and an empty name is refused" );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_rows_shown ( made ) == 3 && shell_hinted ( made, "Search" ), "the hierarchy lists the entities below a search field" );

	made.hierarchy_search = stock::text ( "COIN" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_rows_shown ( made ) == 1 && shell_node ( made, gui::node_kind::SELECTABLE, "Coin 1" ), "searching keeps the entities whose names hold the words, whatever their case" );

	made.hierarchy_search = stock::text ( "tree" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_rows_shown ( made ) == 0 && shell_node ( made, gui::node_kind::TEXT, "Nothing matches" ), "and says so when none do" );

	made.hierarchy_search = stock::text ( );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node row = *shell_node ( made, gui::node_kind::SELECTABLE, "Wall" );
	gui::pointer_state twice;

	twice.x = row.x + 10.0f;
	twice.y = row.y + 6.0f;
	twice.inside = true;
	twice.down = true;
	twice.twice = true;
	shell_frame_point ( made, twice.x, twice.y, false );
	workshop::shell_frame ( made, 1280.0f, 720.0f, twice );
	shell_frame_point ( made, twice.x, twice.y, false );
	shell_frame_point ( made, twice.x, twice.y, false );
	report.expect ( made.renaming == wall && made.ui.focus != 0 && made.ui.editing == "Wall", "a double click on a row edits its name in place" );

	for ( int32_t i = 0; i < 4; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_point ( made, twice.x, twice.y, false );

	}

	int32_t steps = bench.doc.steps.count ( );

	made.ui.keys.typed = stock::text ( "Tower" );
	shell_frame_point ( made, twice.x, twice.y, false );
	made.ui.keys.enter = true;
	shell_frame_point ( made, twice.x, twice.y, false );
	shell_frame_point ( made, twice.x, twice.y, false );
	report.expect ( made.renaming == 0 && journal_text ( bench ).find ( "name.value \"Tower\"" ) >= 0 && bench.doc.steps.count ( ) == steps + 1 && made.log.back ( ).starts ( "entity_rename id=@" ) && shell_node ( made, gui::node_kind::SELECTABLE, "Tower" ), "Enter renames it through entity_rename, one step" );

	gui::node from = *shell_node ( made, gui::node_kind::SELECTABLE, "Coin 1" );
	gui::node onto = *shell_node ( made, gui::node_kind::SELECTABLE, "Tower" );

	shell_frame_point ( made, from.x + 10.0f, from.y + 6.0f, false );
	shell_frame_point ( made, from.x + 10.0f, from.y + 6.0f, true );
	shell_frame_point ( made, onto.x + 10.0f, onto.y + 6.0f, true );
	shell_frame_point ( made, onto.x + 12.0f, onto.y + 6.0f, true );

	bool marked = false;

	for ( const gui::node& one : made.ui.nodes )
		marked = marked || ( one.placed && one.fill == gui::tone::ACCENT_SOFT );

	shell_frame_point ( made, onto.x + 12.0f, onto.y + 6.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	world::entity moved = world::scenes_find ( bench.game, coin );

	report.expect ( marked && made.log.back ( ).starts ( "entity_move id=@" ) && world::scene_key ( bench.game, world::hierarchy_parent ( bench.game, moved ) ) == wall, "dragging a row onto another moves it under that one, through entity_move" );

	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node child = *shell_node ( made, gui::node_kind::SELECTABLE, "Coin 1" );
	workshop::dock_box panel = made.rows_box;
	float empty_y = panel.y + panel.height - 20.0f;

	shell_frame_point ( made, child.x + 10.0f, child.y + 6.0f, false );
	shell_frame_point ( made, child.x + 10.0f, child.y + 6.0f, true );
	shell_frame_point ( made, child.x + 10.0f, empty_y, true );
	shell_frame_point ( made, child.x + 10.0f, empty_y, false );
	report.expect ( !world::hierarchy_parent ( bench.game, world::scenes_find ( bench.game, coin ) ).valid ( ), "and dropping it below the rows takes it back to the top" );

	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node tower = *shell_node ( made, gui::node_kind::SELECTABLE, "Tower" );
	gui::pointer_state right;

	right.x = tower.x + 10.0f;
	right.y = tower.y + 6.0f;
	right.inside = true;
	right.right = true;
	shell_frame_point ( made, right.x, right.y, false );
	workshop::shell_frame ( made, 1280.0f, 720.0f, right );
	right.right = false;
	workshop::shell_frame ( made, 1280.0f, 720.0f, right );
	report.expect ( made.context.open && made.context.id == wall && made.selected == wall && shell_menu_item ( made, "Create child" ) && !shell_menu_item ( made, "Move to top" )->selected, "a right click on a row opens its menu, with Move to top dim for a top entity" );

	shell_click ( made, gui::node_kind::MENU_ITEM, "Create child" );

	int32_t children = 0;
	world::entity parent = world::scenes_find ( bench.game, wall );

	for ( int32_t i = 0; i < bench.game.entities.slots.count ( ); i++ ) {

		world::entity one = world::entities_at ( bench.game.entities, static_cast < uint32_t > ( i ) );

		children += one.valid ( ) && world::hierarchy_parent ( bench.game, one ) == parent ? 1 : 0;

	}

	report.expect ( !made.context.open && children == 1 && made.log.back ( ).starts ( "entity_create parent=@" ), "and Create child makes an entity under it" );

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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "spot.where", "1.5 2.5 3.5" );
	workshop::journal_add ( bench.doc, one, "shape_2d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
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
		workshop::shell_show ( made, workshop::dock_view::SHIP );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		workshop::dock_workspace_code ( made.layout );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		made.menu = 7;
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		made.menu = SHELL_MENU_NONE;
		made.finding = true;
		made.finder_start = stock::text ( "e" );
		notes += shell_audit_notes ( made, sizes [ s ] [ 0 ], sizes [ s ] [ 1 ], said );
		made.finding = false;
		made.finder_shown = false;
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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_timed ( made, 0.0f, 0.0f, false, 0.0 );
	shell_frame_timed ( made, 0.0f, 0.0f, false, 0.0 );

	const gui::node* found = shell_node ( made, gui::node_kind::CHOICE, "2D" );

	if ( !report.expect ( found != nullptr, "the bar shows the workspace in use as a choice" ) )
		return;

	gui::node pick = *found;
	gui::node play = *shell_node ( made, gui::node_kind::BUTTON, "Play" );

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
	into.add ( "shell_inspector_edits_values", shell_inspector_edits_values );
	into.add ( "shell_plays_a_copy_of_the_scene", shell_plays_a_copy_of_the_scene );
	into.add ( "shell_inspector_adds_and_removes", shell_inspector_adds_and_removes );
	into.add ( "shell_plays_with_the_keyboard", shell_plays_with_the_keyboard );
	into.add ( "shell_rewinds_on_the_timeline", shell_rewinds_on_the_timeline );
	into.add ( "shell_scene_view_selects_and_moves", shell_scene_view_selects_and_moves );
	into.add ( "shell_shortcuts_and_the_console", shell_shortcuts_and_the_console );
	into.add ( "shell_scene_view_turns_and_sizes", shell_scene_view_turns_and_sizes );
	into.add ( "shell_scene_view_picks_what_it_draws", shell_scene_view_picks_what_it_draws );
	into.add ( "shell_scene_view_grid_ends_far_out", shell_scene_view_grid_ends_far_out );
	into.add ( "shell_code_tab_edits_code", shell_code_tab_edits_code );
	into.add ( "shell_start_page_opens_and_makes_projects", shell_start_page_opens_and_makes_projects );
	into.add ( "shell_start_page_makes_a_project_on_enter", shell_start_page_makes_a_project_on_enter );
	into.add ( "shell_start_page_groups_searches_and_pins", shell_start_page_groups_searches_and_pins );
	into.add ( "shell_file_menu_opens_projects", shell_file_menu_opens_projects );
	into.add ( "shell_asks_to_save_before_leaving", shell_asks_to_save_before_leaving );
	into.add ( "shell_docks_views_by_dragging_tabs", shell_docks_views_by_dragging_tabs );
	into.add ( "shell_menus_run_actions", shell_menus_run_actions );
	into.add ( "shell_ship_view_reports", shell_ship_view_reports );
	into.add ( "shell_inspector_checks_and_scrubs", shell_inspector_checks_and_scrubs );
	into.add ( "shell_inspector_keeps_typed_numbers_exact", shell_inspector_keeps_typed_numbers_exact );
	into.add ( "shell_inspector_adds_components_by_their_shown_names", shell_inspector_adds_components_by_their_shown_names );
	into.add ( "shell_inspector_takes_text_without_quotes", shell_inspector_takes_text_without_quotes );
	into.add ( "shell_moving_under_a_parent_keeps_the_place", shell_moving_under_a_parent_keeps_the_place );
	into.add ( "shell_inspector_ends_a_drag_whose_field_goes_away", shell_inspector_ends_a_drag_whose_field_goes_away );
	into.add ( "shell_hierarchy_searches_renames_and_drags", shell_hierarchy_searches_renames_and_drags );
	into.add ( "shell_hierarchy_reorders_children_at_row_edges", shell_hierarchy_reorders_children_at_row_edges );
	into.add ( "shell_audits_clean", shell_audits_clean );
	into.add ( "shell_bar_tips_and_workspaces", shell_bar_tips_and_workspaces );

}
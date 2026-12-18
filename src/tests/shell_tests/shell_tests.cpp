#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/strings/writer/writer.h"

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
		rows += one.kind == gui::node_kind::SELECTABLE ? 1 : 0;

	stock::writer root_name;
	stock::writer child_name;

	root_name.add ( "Entity " ).natural ( root % 100000ull );
	child_name.add ( "Entity " ).natural ( child % 100000ull );

	const gui::node* top = shell_node ( made, gui::node_kind::SELECTABLE, root_name.get ( ) );
	const gui::node* under = shell_node ( made, gui::node_kind::SELECTABLE, child_name.get ( ) );

	report.expect ( rows == 2 && top && under, "the hierarchy lists every entity of the scene" );
	report.expect ( top && under && under->x > top->x && under->y > top->y, "a child sits under its parent, indented" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Nothing selected" ) != nullptr, "with nothing selected the inspector says so" );

	shell_frame_at ( made, top, true );
	shell_frame_at ( made, top, false );
	report.expect ( made.selected == root, "clicking a row selects its entity" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "health" ) && shell_node ( made, gui::node_kind::FIELD, "3.5" ) && shell_node ( made, gui::node_kind::TEXT, "amount" ), "the inspector shows its components with their fields and values" );

	bool inside = true;

	for ( const gui::node& one : made.ui.nodes )
		inside = inside && one.x >= 0.0f && one.y >= 0.0f && one.x + one.width <= 1280.0f && one.y + one.height <= 720.0f;

	report.expect ( inside, "everything fits inside the window" );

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

	const gui::node* create = shell_node ( made, gui::node_kind::BUTTON, "Create" );

	shell_frame_at ( made, create, false );
	shell_frame_at ( made, create, true );
	shell_frame_at ( made, create, false );
	report.expect ( bench.doc.steps.count ( ) == 1 && made.selected != 0 && made.status == "created", "Create runs entity_create, selects the new entity and says so" );

	shell_frame_at ( made, create, true );
	shell_frame_at ( made, create, false );
	report.expect ( bench.doc.steps.count ( ) == 2 && workshop::journal_entity ( bench.doc, made.selected ).valid ( ), "a second Create makes a child of the selected entity" );

	const gui::node* undo = shell_node ( made, gui::node_kind::BUTTON, "Undo" );

	shell_frame_at ( made, undo, true );
	shell_frame_at ( made, undo, false );
	report.expect ( bench.doc.at == 1 && made.status == "undone" && made.selected == 0, "Undo runs edit_undo, and a selection that no longer exists is dropped" );

	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "1 step" ) != nullptr && shell_node ( made, gui::node_kind::TEXT, "not saved" ) != nullptr, "the status bar counts the steps and says the scene is not saved" );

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

void tests::shell_tests ( suite& into ) {

	into.add ( "shell_lists_and_inspects_the_scene", shell_lists_and_inspects_the_scene );
	into.add ( "shell_buttons_run_actions", shell_buttons_run_actions );
	into.add ( "shell_inspector_edits_values", shell_inspector_edits_values );

}
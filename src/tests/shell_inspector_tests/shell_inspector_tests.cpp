#include "tests/shell_inspector_tests/shell_inspector_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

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

	report.expect ( shell_node ( made, gui::node_kind::SWATCH, nullptr ) != nullptr && numbers == 12, stock::text ( stock::writer ( ).add ( "a color shows a swatch beside its red, green, blue and alpha, each a number: fields " ).number ( numbers ).get ( ) ).get ( ) );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Box" ) != nullptr, "and a shape's kind is picked by its name" );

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

	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::CHOICE, "Box" );
	report.expect ( made.ui.popup_options.count ( ) == 2 && shell_menu_item ( made, "Box" ) && shell_menu_item ( made, "Circle" ), "pressing a shape's kind lists box and circle" );

	shell_click ( made, gui::node_kind::MENU_ITEM, "Circle" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( journal_text ( bench ).find ( "shape_2d.kind 1" ) >= 0 && shell_node ( made, gui::node_kind::CHOICE, "Circle" ), "and picking circle sets it" );

}

void tests::shell_inspector_keeps_ranges_and_shows_tips ( check& report ) {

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

	workshop::journal_set ( bench.doc, one, "sound_3d.pitch", "7.97" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* number = shell_field ( made, "7.97" );
	const gui::node* label = shell_node ( made, gui::node_kind::TEXT, "Pitch" );

	if ( !report.expect ( number && label, "a sound's pitch has a name and a number" ) )
		return;

	gui::node pitch = *number;
	gui::node name = *label;
	float x = pitch.x + pitch.width * 0.5f;
	float y = pitch.y + pitch.height * 0.5f;

	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x + 40.0f, y, true );
	report.expect ( journal_text ( bench ).find ( "sound_3d.pitch 8.0" ) >= 0, "dragging a pitch past the highest the mixer plays stops at 8" );

	shell_frame_point ( made, x + 40.0f, y, false );
	shell_frame_point ( made, x + 40.0f, y, false );
	pitch = *shell_field ( made, "8.0" );
	shell_frame_at ( made, &pitch, false );
	shell_frame_at ( made, &pitch, true );
	shell_frame_at ( made, &pitch, false );

	for ( int32_t i = 0; i < 3; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &pitch, false );

	}

	made.ui.keys.typed = stock::text ( "-4" );
	shell_frame_at ( made, &pitch, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &pitch, false );
	report.expect ( journal_text ( bench ).find ( "sound_3d.pitch 0.05\n" ) >= 0, "and typing one below the lowest gives exactly 0.05" );

	shell_frame_timed ( made, name.x + 4.0f, name.y + 4.0f, false, 10.0 );
	shell_frame_timed ( made, name.x + 4.0f, name.y + 4.0f, false, 11.0 );

	bool tip = false;

	for ( const gui::node& shown : made.ui.nodes )
		tip = tip || ( shown.kind == gui::node_kind::TEXT && shown.words == "Playback speed; 2 is an octave up" );

	report.expect ( tip, "resting on a field's name says what the field does" );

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

void tests::shell_inspector_tests ( suite& into ) {

	into.add ( "shell_inspector_edits_values", shell_inspector_edits_values );
	into.add ( "shell_inspector_adds_and_removes", shell_inspector_adds_and_removes );
	into.add ( "shell_inspector_checks_and_scrubs", shell_inspector_checks_and_scrubs );
	into.add ( "shell_inspector_keeps_typed_numbers_exact", shell_inspector_keeps_typed_numbers_exact );
	into.add ( "shell_inspector_adds_components_by_their_shown_names", shell_inspector_adds_components_by_their_shown_names );
	into.add ( "shell_inspector_takes_text_without_quotes", shell_inspector_takes_text_without_quotes );
	into.add ( "shell_inspector_keeps_ranges_and_shows_tips", shell_inspector_keeps_ranges_and_shows_tips );
	into.add ( "shell_inspector_ends_a_drag_whose_field_goes_away", shell_inspector_ends_a_drag_whose_field_goes_away );

}
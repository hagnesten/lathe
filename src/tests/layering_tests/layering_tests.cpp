#include "tests/layering_tests/layering_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/docking_tests/docking_tests.h"
#include "workshop/docking/docking.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/types/types.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "stock/strings/writer/writer.h"

void tests::layering_hides_and_locks_by_tag ( check& report ) {

	world::world game;
	workshop::hiding_state state;
	world::type_record scenery;
	int32_t tag = TYPES_NONE;
	stock::text why;
	stock::list < int32_t > tags;

	world::world_start ( game );
	scenery.name = stock::text ( "game::scenery" );
	scenery.role = world::type_role::TAG;
	world::types_add ( game.types, scenery, tag, why );
	report.expect ( workshop::layering_lookup ( game, stock::text ( "scenery" ) ) == tag && workshop::layering_lookup ( game, stock::text ( "game::scenery" ) ) == tag && workshop::layering_label ( stock::text ( "game::scenery" ) ) == "Scenery", "a layer is found and shown by its name without the namespace" );

	world::entity parent = world::world_create ( game );
	world::entity child = world::world_create ( game );
	world::entity other = world::world_create ( game );

	world::hierarchy_set_parent ( game, child, parent, 0 );
	world::world_add ( game, parent, tag );
	workshop::layering_tags ( game, tags );
	report.expect ( tags.count ( ) == 1 && tags [ 0 ] == tag, "only tags are layers" );

	state.hidden_layers.push ( stock::text ( "game::scenery" ) );
	report.expect ( workshop::hiding_hidden ( state, game, parent ) && workshop::hiding_hidden ( state, game, child ) && !workshop::hiding_hidden ( state, game, other ), "a hidden layer hides its entities and their children, and nothing else" );
	report.expect ( !workshop::hiding_shown ( &state, game, child ) && !workshop::hiding_pickable ( state, game, child ), "and the scene views neither draw nor pick them" );

	state.hidden_layers.clear ( );
	state.locked_layers.push ( stock::text ( "game::scenery" ) );
	report.expect ( workshop::hiding_shown ( &state, game, child ) && !workshop::hiding_pickable ( state, game, child ) && workshop::hiding_pickable ( state, game, other ), "a locked layer is drawn but not picked" );

	state.locked_layers.clear ( );
	state.hidden_layers.push ( stock::text ( "no_such_tag" ) );
	report.expect ( !workshop::hiding_hidden ( state, game, parent ), "a layer whose tag is gone hides nothing" );

}

void tests::layering_actions_toggle_select_and_are_kept ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "layering", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t two = workshop::journal_create ( bench.doc );

	workshop::journal_create ( bench.doc );
	workshop::journal_add ( bench.doc, one, "player" );
	workshop::journal_add ( bench.doc, two, "player" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	workshop::shell_act ( made, "layer_hide layer=player" );
	report.expect ( made.hiding.hidden_layers.count ( ) == 1, "layer_hide hides a tag's entities" );
	workshop::shell_act ( made, "layer_hide layer=player" );
	report.expect ( made.hiding.hidden_layers.empty ( ), "and again shows them" );
	workshop::shell_act ( made, "layer_lock layer=player locked=true" );
	report.expect ( made.hiding.locked_layers.count ( ) == 1, "layer_lock locks them" );
	report.expect ( !workshop::actions_command ( registry, at, "layer_hide layer=no_such_tag" ).fine && !workshop::actions_command ( registry, at, "layer_hide layer=position" ).fine, "a name that is not a tag is refused, a component with fields too" );

	workshop::shell_act ( made, "layer_select layer=player" );
	report.expect ( made.chosen.count ( ) == 2 && made.chosen.find ( one ) >= 0 && made.chosen.find ( two ) >= 0, "layer_select selects every entity with the tag" );

	workshop::shell_act ( made, "layer_hide layer=player hidden=true" );

	workshop::hiding_state read;

	workshop::hiding_read ( root, read );
	report.expect ( read.hidden_layers.count ( ) == 1 && read.hidden_layers [ 0 ] == "player" && read.locked_layers.count ( ) == 1, "hidden and locked layers are kept in view.lines" );

	workshop::shell_shortcut ( made, "Shift+H" );
	workshop::hiding_read ( root, read );
	report.expect ( made.hiding.hidden_layers.empty ( ) && read.hidden_layers.empty ( ) && read.locked_layers.count ( ) == 1, "Shift+H shows hidden layers too, and locks stay" );

	os::folder_remove_tree ( root );

}

void tests::layering_view_lists_tags_with_eye_and_lock ( check& report ) {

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

	workshop::journal_add ( bench.doc, one, "player" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	workshop::shell_act ( made, "view_show view=layers" );
	report.expect ( docking_group_of ( made.layout, workshop::dock_view::LAYERS ) != DOCK_NONE && docking_group_of ( made.layout, workshop::dock_view::LAYERS ) == docking_group_of ( made.layout, workshop::dock_view::HIERARCHY ), "the Layers view opens beside the hierarchy" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* eye = nullptr;
	bool named = false;
	bool counted = false;

	for ( const gui::node& node : made.ui.nodes ) {

		if ( node.shape == gui::glyph::EYE && !eye )
			eye = &node;

		named = named || node.words == "Player";
		counted = counted || node.words == "1 entity";

	}

	report.expect ( named && counted, "each tag is a row with its name and how many entities have it" );

	if ( !report.expect ( eye != nullptr, "with an eye" ) )
		return;

	gui::node shown = *eye;

	shell_frame_at ( made, &shown, false );
	shell_frame_at ( made, &shown, true );
	shell_frame_at ( made, &shown, false );
	report.expect ( made.hiding.hidden_layers.count ( ) == 1, "clicking the eye hides the layer" );

}

void tests::layering_tests ( suite& into ) {

	into.add ( "layering_hides_and_locks_by_tag", layering_hides_and_locks_by_tag );
	into.add ( "layering_actions_toggle_select_and_are_kept", layering_actions_toggle_select_and_are_kept );
	into.add ( "layering_view_lists_tags_with_eye_and_lock", layering_view_lists_tags_with_eye_and_lock );

}
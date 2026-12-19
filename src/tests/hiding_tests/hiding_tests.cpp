#include "tests/hiding_tests/hiding_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/views/scene/scene.h"
#include "workshop/project/project.h"
#include "play/drawing/drawing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "stock/strings/writer/writer.h"

void tests::hiding_follows_parents_and_filters ( check& report ) {

	world::world game;
	workshop::hiding_state state;

	world::world_start ( game );

	world::entity parent = world::world_create ( game );
	world::entity child = world::world_create ( game );
	world::entity other = world::world_create ( game );

	world::hierarchy_set_parent ( game, child, parent, 0 );
	world::world_add ( game, other, game.types.mesh_3d );
	state.hidden.push ( world::scene_key ( game, parent ) );

	report.expect ( workshop::hiding_hidden ( state, game, parent ) && workshop::hiding_hidden ( state, game, child ) && !workshop::hiding_hidden ( state, game, other ), "hiding an entity hides its children, and nothing else" );
	report.expect ( !workshop::hiding_pickable ( state, game, child ) && workshop::hiding_pickable ( state, game, other ), "hidden entities cannot be picked" );

	state.hidden.clear ( );
	state.locked.push ( world::scene_key ( game, parent ) );
	report.expect ( !workshop::hiding_hidden ( state, game, child ) && !workshop::hiding_pickable ( state, game, child ), "a locked parent keeps its children drawn but not picked" );

	state.locked.clear ( );
	state.pick_only.push ( stock::text ( "mesh_3d" ) );
	report.expect ( workshop::hiding_pickable ( state, game, other ) && !workshop::hiding_pickable ( state, game, parent ), "a pick filter lets only entities with a named component be picked" );
	report.expect ( workshop::hiding_shown ( &state, game, parent ), "the drawing filter only cares about hiding" );

}

void tests::hiding_actions_toggle_and_are_kept ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "hiding", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t two = workshop::journal_create ( bench.doc );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	stock::text both ( stock::writer ( ).add ( "selection_set ids=\"@" ).natural ( one ).add ( " @" ).natural ( two ).add ( "\"" ).get ( ) );

	workshop::shell_act ( made, both.get ( ) );
	report.expect ( workshop::shell_shortcut ( made, "H" ) && made.hiding.hidden.count ( ) == 2, "H hides the selected entities" );
	report.expect ( workshop::shell_shortcut ( made, "H" ) && made.hiding.hidden.empty ( ), "and H again shows them" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "entity_hide ids=@" ).natural ( one ).add ( " hidden=true" ).get ( ) ).get ( ) );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "entity_lock ids=@" ).natural ( two ).get ( ) ).get ( ) );
	workshop::shell_act ( made, "pick_filter components=\"mesh_3d shape_2d\"" );
	report.expect ( made.hiding.hidden.count ( ) == 1 && made.hiding.locked.count ( ) == 1 && made.hiding.pick_only.count ( ) == 2, "hide and lock name entities by id, and the pick filter takes component names" );
	report.expect ( !workshop::actions_command ( registry, at, "pick_filter components=no_such_thing" ).fine && made.hiding.pick_only.count ( ) == 2, "an unknown component is refused" );

	workshop::hiding_state read;

	workshop::hiding_read ( root, read );
	report.expect ( read.hidden.count ( ) == 1 && read.hidden [ 0 ] == one && read.locked.count ( ) == 1 && read.locked [ 0 ] == two && read.pick_only.count ( ) == 2, "everything is kept in view.lines in the project's folder" );

	workshop::shell_shortcut ( made, "Shift+H" );
	workshop::hiding_read ( root, read );
	report.expect ( made.hiding.hidden.empty ( ) && read.hidden.empty ( ) && read.locked.count ( ) == 1, "Shift+H shows everything again, and locks stay" );

	os::folder_remove_tree ( root );

}

void tests::hiding_scene_views_skip_hidden_and_locked ( check& report ) {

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

	uint64_t box = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, box, "shape_2d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	const float area [ 4 ] = { 0.0f, 0.0f, 800.0f, 600.0f };
	float sx = 0.0f;
	float sy = 0.0f;

	workshop::views_scene_to_screen ( made.camera, area [ 0 ], area [ 1 ], area [ 2 ], area [ 3 ], 0.0, 0.0, sx, sy );
	report.same ( static_cast < int64_t > ( workshop::views_scene_pick ( made, bench.game, area [ 0 ], area [ 1 ], area [ 2 ], area [ 3 ], sx, sy ) ), static_cast < int64_t > ( box ), "a box is picked where it stands" );

	made.hiding.hidden.push ( box );

	stock::list < play::drawing_item > drawn;

	workshop::views_scene_order ( made, bench.game, drawn );
	report.expect ( drawn.empty ( ) && workshop::views_scene_pick ( made, bench.game, area [ 0 ], area [ 1 ], area [ 2 ], area [ 3 ], sx, sy ) == 0, "hidden, it is neither drawn nor picked in the 2D scene view" );

	made.hiding.hidden.clear ( );
	made.hiding.locked.push ( box );
	workshop::views_scene_order ( made, bench.game, drawn );
	report.expect ( drawn.count ( ) == 1 && workshop::views_scene_pick ( made, bench.game, area [ 0 ], area [ 1 ], area [ 2 ], area [ 3 ], sx, sy ) == 0, "locked, it is drawn but clicks pass through it" );

	world::world solids;
	workshop::hiding_state state;
	stock::list < graphics::mesh_item > items;
	stock::vector3d origin;

	world::world_start ( solids );

	world::entity first = world::world_create ( solids );
	world::entity second = world::world_create ( solids );

	world::world_add ( solids, first, solids.types.mesh_3d );
	world::world_add ( solids, second, solids.types.mesh_3d );
	play::drawing_meshes_gather ( solids, origin, items );

	int32_t all = items.count ( );

	state.hidden.push ( world::scene_key ( solids, first ) );
	solids.shown = workshop::hiding_shown;
	solids.shown_given = &state;
	items.clear ( );
	play::drawing_meshes_gather ( solids, origin, items );
	solids.shown = nullptr;
	report.expect ( all == 2 && items.count ( ) == 1, "the 3D scene view's solids skip what is hidden, through the world's drawing filter" );

}

void tests::hiding_hierarchy_shows_eye_and_lock ( check& report ) {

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

	workshop::journal_create ( bench.doc );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.hiding.hidden.push ( one );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	int32_t closed = 0;
	int32_t open = 0;

	for ( const gui::node& node : made.ui.nodes ) {

		if ( node.shape == gui::glyph::HIDDEN )
			closed++;

		if ( node.shape == gui::glyph::EYE )
			open++;

	}

	report.expect ( closed == 1 && open == 0, "a hidden entity's row shows a closed eye even when the pointer is elsewhere, and other rows show none" );

	const gui::node* eye = nullptr;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.shape == gui::glyph::HIDDEN )
			eye = &node;

	if ( !report.expect ( eye != nullptr, "the eye can be found" ) )
		return;

	gui::node shown = *eye;

	shell_frame_at ( made, &shown, false );
	shell_frame_at ( made, &shown, true );
	shell_frame_at ( made, &shown, false );
	report.expect ( made.hiding.hidden.empty ( ), "clicking the closed eye shows the entity again" );

}

void tests::hiding_tests ( suite& into ) {

	into.add ( "hiding_follows_parents_and_filters", hiding_follows_parents_and_filters );
	into.add ( "hiding_actions_toggle_and_are_kept", hiding_actions_toggle_and_are_kept );
	into.add ( "hiding_scene_views_skip_hidden_and_locked", hiding_scene_views_skip_hidden_and_locked );
	into.add ( "hiding_hierarchy_shows_eye_and_lock", hiding_hierarchy_shows_eye_and_lock );

}
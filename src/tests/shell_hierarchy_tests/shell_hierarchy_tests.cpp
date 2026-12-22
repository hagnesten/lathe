#include "tests/shell_hierarchy_tests/shell_hierarchy_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "play/drawing/drawing.h"
#include "world/links/hierarchy/hierarchy.h"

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
	report.expect ( made.hierarchy.dragging.moving && workshop::views_hierarchy_edge ( made, made.rows [ 0 ], made.rows [ 0 ].box.y ) == 0, "a row is being dragged, and a top-level row has no edges to drop between" );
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

	made.hierarchy.search = stock::text ( "COIN" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_rows_shown ( made ) == 1 && shell_node ( made, gui::node_kind::SELECTABLE, "Coin 1" ), "searching keeps the entities whose names hold the words, whatever their case" );

	made.hierarchy.search = stock::text ( "tree" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_rows_shown ( made ) == 0 && shell_node ( made, gui::node_kind::TEXT, "Nothing matches" ), "and says so when none do" );

	made.hierarchy.search = stock::text ( );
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
	report.expect ( made.hierarchy.renaming == wall && made.ui.focus != 0 && made.ui.editing == "Wall", "a double click on a row edits its name in place" );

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
	report.expect ( made.hierarchy.renaming == 0 && journal_text ( bench ).find ( "name.value \"Tower\"" ) >= 0 && bench.doc.steps.count ( ) == steps + 1 && made.log.back ( ).starts ( "entity_rename id=@" ) && shell_node ( made, gui::node_kind::SELECTABLE, "Tower" ), "Enter renames it through entity_rename, one step" );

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

void tests::shell_hierarchy_tests ( suite& into ) {

	into.add ( "shell_moving_under_a_parent_keeps_the_place", shell_moving_under_a_parent_keeps_the_place );
	into.add ( "shell_hierarchy_searches_renames_and_drags", shell_hierarchy_searches_renames_and_drags );
	into.add ( "shell_hierarchy_reorders_children_at_row_edges", shell_hierarchy_reorders_children_at_row_edges );

}
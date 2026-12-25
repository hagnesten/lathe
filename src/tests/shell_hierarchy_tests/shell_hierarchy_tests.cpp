#include "tests/shell_hierarchy_tests/shell_hierarchy_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "gui/paint/paint.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/columning/columning.h"
#include "program/preferring/preferring.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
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

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;

	shell_bench_start ( bench );

	uint64_t holder = workshop::journal_create ( bench.doc );
	uint64_t first = workshop::journal_create ( bench.doc );
	uint64_t second = workshop::journal_create ( bench.doc );
	uint64_t third = workshop::journal_create ( bench.doc );

	workshop::journal_move ( bench.doc, first, holder, 0 );
	workshop::journal_move ( bench.doc, second, holder, 1 );
	workshop::journal_move ( bench.doc, third, holder, 2 );
	shell_bench_open ( bench );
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
	report.expect ( made.hierarchy.dragging.moving && workshop::views_hierarchy_edge ( made, made.rows [ 0 ], made.rows [ 0 ].box.y ) == -1, "a row is being dragged, and a top-level row has edges to drop between too" );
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
	report.expect ( workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_reorder id=@" ).natural ( first ).add ( " beside=@" ).natural ( holder ).get ( ) ).get ( ) ).fine && !world::hierarchy_parent ( in, workshop::journal_entity ( bench.doc, first ) ).valid ( ) && world::scene_before ( in, workshop::journal_entity ( bench.doc, first ), workshop::journal_entity ( bench.doc, holder ) ), "a child put beside a top entity comes to the top, before it" );
	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( world::hierarchy_parent ( in, workshop::journal_entity ( bench.doc, first ) ) == workshop::journal_entity ( bench.doc, holder ), "and undo takes it back under its parent" );
}

void tests::shell_hierarchy_keeps_top_entities_in_order ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	stock::list < uint64_t > ids;

	for ( int32_t i = 0; i < 12; i++ )
		ids.push ( workshop::journal_create ( bench.doc ) );

	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	auto rows = [ & ] ( ) {

		stock::list < uint64_t > out;

		for ( const workshop::row_place& place : made.rows )
			out.push ( place.id );

		return out;

	};

	auto same = [ & ] ( const stock::list < uint64_t >& a, const stock::list < uint64_t >& b ) {

		bool equal = a.count ( ) == b.count ( );

		for ( int32_t i = 0; equal && i < a.count ( ); i++ )
			equal = a [ i ] == b [ i ];

		return equal;

	};

	report.expect ( same ( rows ( ), ids ), "new entities come last, in the order they were made" );

	bool filled = true;
	int32_t across = 0;

	for ( const gui::node& node : made.ui.nodes ) {

		if ( !node.across )
			continue;

		const gui::node& row = made.ui.nodes [ node.parent ];

		filled = filled && node.width < row.width && node.x + gui::paint_across ( made.ui, node ) == row.x + row.width;
		across++;

	}

	report.expect ( across == 12 && filled, "a row is lit to its right edge, below its eye and lock" );

	workshop::dock_box from = made.rows [ 11 ].box;
	workshop::dock_box onto = made.rows [ 1 ].box;

	shell_frame_point ( made, from.x + 30.0f, from.y + from.height * 0.5f, false );
	shell_frame_point ( made, from.x + 30.0f, from.y + from.height * 0.5f, true );
	shell_frame_point ( made, onto.x + 30.0f, onto.y + 2.0f, true );
	shell_frame_point ( made, onto.x + 32.0f, onto.y + 2.0f, true );
	shell_frame_point ( made, onto.x + 32.0f, onto.y + 2.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	stock::list < uint64_t > moved;

	moved.push ( ids [ 0 ] );
	moved.push ( ids [ 11 ] );

	for ( int32_t i = 1; i < 11; i++ )
		moved.push ( ids [ i ] );

	report.expect ( same ( rows ( ), moved ), "one dropped on the edge of a top row goes there" );

	stock::text saved = journal_text ( bench );

	report.expect ( saved.find ( stock::writer ( ).letter ( '@' ).natural ( ids [ 11 ] ).add ( " entity 2\n" ).get ( ) ) >= 0, "the scene keeps each one's place" );
	workshop::journal_undo ( bench.doc );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( same ( rows ( ), ids ), "one undo puts all of them back" );

	world::world old;
	stock::list < world::entity > tops;
	stock::text why;
	const char* before = "lathe scene 1\n@9 entity\n@4 entity\n@7 entity\n";

	world::world_start ( old );
	report.expect ( world::scene_read_scene ( old, before, stock::text ( before ).size ( ), 1, why ), why.get ( ) );
	world::scene_tops ( old, 1, tops );
	report.expect ( tops.count ( ) == 3 && world::scene_key ( old, tops [ 0 ] ) == 4 && world::scene_key ( old, tops [ 2 ] ) == 9, "a scene without places keeps the order of its ids" );

}
void tests::shell_hierarchy_searches_renames_and_drags ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;

	shell_bench_start ( bench );

	uint64_t coin = workshop::journal_create ( bench.doc );
	uint64_t wall = workshop::journal_create ( bench.doc );

	workshop::journal_create ( bench.doc );
	report.expect ( workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( coin ).add ( " name=\"Coin 1\"" ).get ( ) ).get ( ) ).fine && workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( wall ).add ( " name=Wall" ).get ( ) ).get ( ) ).fine, "entity_rename names an entity" );
	report.expect ( journal_text ( bench ).find ( "name.value \"Coin 1\"" ) >= 0 && !workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( wall ).add ( " name=\"\"" ).get ( ) ).get ( ) ).fine, "as its name component, and an empty name is refused" );

	shell_bench_open ( bench );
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

	gui::node row;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::SELECTABLE, "Wall" ), "Wall", row ) )
		return;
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

	gui::node from;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::SELECTABLE, "Coin 1" ), "Coin 1", from ) )
		return;
	gui::node onto;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::SELECTABLE, "Tower" ), "Tower", onto ) )
		return;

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

	gui::node child;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::SELECTABLE, "Coin 1" ), "Coin 1", child ) )
		return;
	workshop::dock_box panel = made.rows_box;
	float empty_y = panel.y + panel.height - 20.0f;

	shell_frame_point ( made, child.x + 10.0f, child.y + 6.0f, false );
	shell_frame_point ( made, child.x + 10.0f, child.y + 6.0f, true );
	shell_frame_point ( made, child.x + 10.0f, empty_y, true );
	shell_frame_point ( made, child.x + 10.0f, empty_y, false );
	report.expect ( !world::hierarchy_parent ( bench.game, world::scenes_find ( bench.game, coin ) ).valid ( ), "and dropping it below the rows takes it back to the top" );

	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node tower;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::SELECTABLE, "Tower" ), "Tower", tower ) )
		return;
	gui::pointer_state right;

	right.x = tower.x + 10.0f;
	right.y = tower.y + 6.0f;
	right.inside = true;
	right.right = true;
	shell_frame_point ( made, right.x, right.y, false );
	workshop::shell_frame ( made, 1280.0f, 720.0f, right );
	right.right = false;
	workshop::shell_frame ( made, 1280.0f, 720.0f, right );

	const gui::node* top = shell_menu_item ( made, "Move to top" );

	report.expect ( made.context.open && made.context.id == wall && made.selected == wall && shell_menu_item ( made, "Create child" ) && top && !top->selected, "a right click on a row opens its menu, with Move to top dim for a top entity" );

	shell_click ( made, gui::node_kind::MENU_ITEM, "Create child" );

	int32_t children = 0;
	world::entity parent = world::scenes_find ( bench.game, wall );

	for ( int32_t i = 0; i < bench.game.entities.slots.count ( ); i++ ) {

		world::entity one = world::entities_at ( bench.game.entities, static_cast < uint32_t > ( i ) );

		children += one.valid ( ) && world::hierarchy_parent ( bench.game, one ) == parent ? 1 : 0;

	}

	report.expect ( !made.context.open && children == 1 && made.log.back ( ).starts ( "entity_create parent=@" ), "and Create child makes an entity under it" );

}

void tests::shell_hierarchy_shows_picked_columns ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t holder = workshop::journal_create ( bench.doc );
	uint64_t child = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, holder, "name.value", "Tower" );
	workshop::journal_set ( bench.doc, holder, "position.value", "7 0 0" );
	workshop::journal_set ( bench.doc, holder, "scale.value", "2 2 2" );
	workshop::journal_set ( bench.doc, child, "name.value", "Bell" );
	workshop::actions_command ( bench.registry, bench.at, stock::text ( stock::writer ( ).add ( "entity_move id=@" ).natural ( child ).add ( " parent=@" ).natural ( holder ).get ( ) ).get ( ) );
	shell_bench_open ( bench );
	made.selected = holder;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !shell_node ( made, gui::node_kind::TEXT, "Children" ), "the hierarchy starts with names alone" );

	report.expect ( workshop::actions_command ( bench.registry, bench.at, "hierarchy_columns columns=\"children\"" ).fine && made.hierarchy.columns.count ( ) == 1, "a column can be picked" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node head;
	gui::node cell;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Children" ), "the heading", head ) || !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "1" ), "the count", cell ) )
		return;

	report.expect ( stock::abs ( head.x - cell.x ) < 1.0f && cell.y > head.y, "its values stand right under its heading" );

	const world::world& in = *bench.doc.in;
	world::entity tower = world::scenes_find ( in, holder );
	stock::list < stock::text > offered;

	workshop::columning_offer ( in, tower, made.hierarchy.columns, offered );
	report.expect ( offered [ 0 ] == "children" && offered.find ( stock::text ( "position.value" ) ) > 0 && offered.find ( stock::text ( "scale.value" ) ) > 0, "the list offers what is shown first, then the fields of the selected entity" );
	report.expect ( workshop::columning_cell ( in, tower, stock::text ( "position.value" ) ).starts ( "7" ), "a field shows its value" );
	report.expect ( workshop::columning_cell ( in, tower, stock::text ( "camera.near" ) ).empty ( ), "and nothing for an entity without it" );
	report.expect ( workshop::columning_toggled ( made.hierarchy.columns, stock::text ( "components" ) ) == "children components" && workshop::columning_toggled ( made.hierarchy.columns, stock::text ( "children" ) ).empty ( ), "picking a column again takes it away" );

	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "hierarchy_columns columns=\"position.nothing\"" ).fine, "a field that does not exist is refused" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "hierarchy_columns columns=\"children components position.value name.value scale.value\"" ).fine && made.hierarchy.columns.count ( ) == 1, "and so are more than four" );

	stock::text root;

	if ( report.expect ( os::folder_temp_make ( "lathe-columns", root ) == os::file_error::NONE, "a temporary folder is made" ) ) {

		stock::text file = stock::path_join ( root, PREFERRING_FILE );
		program::preference_values read;

		program::preferring_keep ( file, program::preferring_of ( made ) );
		program::preferring_read ( file, read );
		report.expect ( read.columns == "children", "the columns are kept with the other settings" );
		os::folder_remove_tree ( root );

	}

	report.expect ( workshop::actions_command ( bench.registry, bench.at, "hierarchy_columns" ).fine && made.hierarchy.columns.empty ( ), "and none given shows names alone again" );

}

void tests::shell_hierarchy_tests ( suite& into ) {

	into.add ( "shell_moving_under_a_parent_keeps_the_place", shell_moving_under_a_parent_keeps_the_place );
	into.add ( "shell_hierarchy_keeps_top_entities_in_order", shell_hierarchy_keeps_top_entities_in_order );
	into.add ( "shell_hierarchy_searches_renames_and_drags", shell_hierarchy_searches_renames_and_drags );
	into.add ( "shell_hierarchy_reorders_children_at_row_edges", shell_hierarchy_reorders_children_at_row_edges );
	into.add ( "shell_hierarchy_shows_picked_columns", shell_hierarchy_shows_picked_columns );

}
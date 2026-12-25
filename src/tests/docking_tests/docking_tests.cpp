#include "tests/docking_tests/docking_tests.h"
#include "workshop/viewing/viewing.h"
#include "stock/strings/writer/writer.h"

int32_t tests::docking_group_of ( const workshop::dock_layout& layout, workshop::dock_view view ) {

	int32_t group = DOCK_NONE;
	int32_t index = 0;

	if ( !workshop::dock_where ( layout, static_cast < int32_t > ( view ), group, index ) )
		return DOCK_NONE;

	return group;

}

void tests::docking_moves_views_between_groups ( check& report ) {

	const workshop::dock_view below [ ] = { workshop::dock_view::CONTENT, workshop::dock_view::CONSOLE, workshop::dock_view::LOG, workshop::dock_view::ANIMATION, workshop::dock_view::ERRORS, workshop::dock_view::OUTPUT };
	const workshop::dock_view closed [ ] = { workshop::dock_view::SHORTCUTS, workshop::dock_view::SETTINGS, workshop::dock_view::HISTORY, workshop::dock_view::REFERENCES, workshop::dock_view::CHANGES, workshop::dock_view::TABLE, workshop::dock_view::PROFILER, workshop::dock_view::LAYERS, workshop::dock_view::STATES, workshop::dock_view::MACHINE, workshop::dock_view::PRESETS, workshop::dock_view::TUTORIAL, workshop::dock_view::TURNED, workshop::dock_view::INTERFACE, workshop::dock_view::MIXER, workshop::dock_view::NETWORK, workshop::dock_view::SHARING, workshop::dock_view::ASSISTANT, workshop::dock_view::TONE, workshop::dock_view::WAVE, workshop::dock_view::RIG, workshop::dock_view::ROVE, workshop::dock_view::MATERIAL, workshop::dock_view::GRAPH, workshop::dock_view::PHYSICS, workshop::dock_view::VIEWER, workshop::dock_view::ORDER, workshop::dock_view::INPUT, workshop::dock_view::CELS, workshop::dock_view::CUTS, workshop::dock_view::STEPS, workshop::dock_view::AHEAD, workshop::dock_view::TREE, workshop::dock_view::LANGUAGES };
	workshop::dock_layout layout;
	stock::text why;

	workshop::dock_workspace_2d ( layout );

	int32_t middle = docking_group_of ( layout, workshop::dock_view::SCENE );
	int32_t bottom = docking_group_of ( layout, workshop::dock_view::CONSOLE );
	int32_t side = docking_group_of ( layout, workshop::dock_view::HIERARCHY );

	report.expect ( middle != DOCK_NONE && middle == docking_group_of ( layout, workshop::dock_view::SHIP ) && layout.parts [ middle ].views.count ( ) == 4, "the 2D workspace has four tabs in the middle" );
	report.expect ( middle != DOCK_NONE && bottom != DOCK_NONE && layout.parts [ middle ].parent == layout.parts [ bottom ].parent, "over a group below" );

	for ( workshop::dock_view view : below )
		report.expect ( docking_group_of ( layout, view ) == bottom, workshop::dock_view_title ( static_cast < int32_t > ( view ) ) );

	for ( workshop::dock_view view : closed )
		report.expect ( docking_group_of ( layout, view ) == DOCK_NONE, workshop::dock_view_title ( static_cast < int32_t > ( view ) ) );

	report.same ( workshop::dock_open_count ( layout ), DOCK_VIEWS - static_cast < int32_t > ( sizeof ( closed ) / sizeof ( closed [ 0 ] ) ), "and every other view is open" );
	report.expect ( workshop::dock_shown ( layout, middle ) == static_cast < int32_t > ( workshop::dock_view::SCENE ) && workshop::dock_shown ( layout, bottom ) == static_cast < int32_t > ( workshop::dock_view::CONTENT ), "showing the scene and the content first" );

	report.expect ( workshop::dock_move ( layout, static_cast < int32_t > ( workshop::dock_view::CONSOLE ), side, workshop::dock_side::MIDDLE, why ), why.get ( ) );
	report.expect ( docking_group_of ( layout, workshop::dock_view::CONSOLE ) == side && workshop::dock_shown ( layout, side ) == static_cast < int32_t > ( workshop::dock_view::CONSOLE ), "a view dropped in the middle of a group becomes its last tab and is shown" );
	report.expect ( layout.parts [ bottom ].views.count ( ) == 5 && workshop::dock_shown ( layout, bottom ) == static_cast < int32_t > ( workshop::dock_view::CONTENT ), "and leaves its old group" );

	workshop::dock_show ( layout, static_cast < int32_t > ( workshop::dock_view::HIERARCHY ) );
	report.expect ( workshop::dock_is_shown ( layout, static_cast < int32_t > ( workshop::dock_view::HIERARCHY ) ) && !workshop::dock_is_shown ( layout, static_cast < int32_t > ( workshop::dock_view::CONSOLE ) ), "showing a view picks its tab" );

	report.expect ( !workshop::dock_move ( layout, DOCK_VIEWS, side, workshop::dock_side::MIDDLE, why ) && !workshop::dock_move ( layout, 0, 99, workshop::dock_side::MIDDLE, why ) && !workshop::dock_move ( layout, 0, layout.root, workshop::dock_side::MIDDLE, why ), "a view or group that does not exist, or a split, is refused" );

}

void tests::docking_splits_and_collapses ( check& report ) {

	workshop::dock_layout layout;
	stock::text why;

	workshop::dock_workspace_2d ( layout );

	int32_t middle = docking_group_of ( layout, workshop::dock_view::SCENE );
	int32_t game = static_cast < int32_t > ( workshop::dock_view::GAME );

	report.expect ( workshop::dock_move ( layout, game, middle, workshop::dock_side::RIGHT, why ), why.get ( ) );

	int32_t moved = docking_group_of ( layout, workshop::dock_view::GAME );
	int32_t split = layout.parts [ moved ].parent;

	report.expect ( moved != middle && split != DOCK_NONE && layout.parts [ split ].split && layout.parts [ split ].across, "dropping on a group's right side splits it across" );
	report.expect ( split != DOCK_NONE && layout.parts [ split ].first == middle && layout.parts [ split ].second == moved, "the view on the right" );
	report.expect ( split != DOCK_NONE && layout.parts [ split ].keep_second && layout.parts [ split ].size == DOCK_NEW_SIZE, "at a set width" );
	report.expect ( layout.parts [ middle ].parent == split && workshop::dock_open_count ( layout ) == DOCK_VIEWS - 34, "with the old group on the left and nothing lost" );

	int32_t inspector = static_cast < int32_t > ( workshop::dock_view::INSPECTOR );
	int32_t right = docking_group_of ( layout, workshop::dock_view::INSPECTOR );

	report.expect ( workshop::dock_move ( layout, inspector, moved, workshop::dock_side::TOP, why ), why.get ( ) );

	int32_t top = docking_group_of ( layout, workshop::dock_view::INSPECTOR );

	report.expect ( !layout.parts [ right ].used || layout.parts [ right ].split || right == top, "a group left empty goes away" );
	report.expect ( !layout.parts [ layout.parts [ top ].parent ].across && layout.parts [ layout.parts [ top ].parent ].first == top && !layout.parts [ layout.parts [ top ].parent ].keep_second, "and the top side stacks the view above" );

	report.expect ( workshop::dock_move ( layout, inspector, middle, workshop::dock_side::MIDDLE, why ) && workshop::dock_move ( layout, game, middle, workshop::dock_side::MIDDLE, why ), why.get ( ) );

	int32_t stack = layout.parts [ middle ].parent;

	report.expect ( layout.parts [ layout.root ].split && layout.parts [ layout.root ].first == docking_group_of ( layout, workshop::dock_view::HIERARCHY ) && layout.parts [ layout.root ].second == stack && layout.parts [ stack ].first == middle && layout.parts [ stack ].second == docking_group_of ( layout, workshop::dock_view::CONTENT ), "moving them back folds the splits away again" );

	stock::list < int32_t > used;

	for ( int32_t at = 0; at < layout.parts.count ( ); at++ )
		if ( layout.parts [ at ].used )
			used.push ( at );

	report.expect ( used.count ( ) == 5, "leaving two splits and three groups" );

	int32_t hierarchy = static_cast < int32_t > ( workshop::dock_view::HIERARCHY );
	int32_t side = docking_group_of ( layout, workshop::dock_view::HIERARCHY );

	report.expect ( !workshop::dock_move ( layout, hierarchy, side, workshop::dock_side::LEFT, why ) && why.find ( "beside itself" ) >= 0, "a view alone cannot be docked beside itself" );
	report.expect ( workshop::dock_move ( layout, game, middle, workshop::dock_side::BOTTOM, why ) && layout.parts [ docking_group_of ( layout, workshop::dock_view::GAME ) ].parent != DOCK_NONE, "but a tab can be split off its own group" );

	int32_t stacked = layout.parts [ docking_group_of ( layout, workshop::dock_view::GAME ) ].parent;

	workshop::dock_resize ( layout, stacked, 10.0f );
	report.expect ( layout.parts [ stacked ].size == DOCK_LEAST, "a split is never made smaller than the least size" );
	workshop::dock_resize ( layout, stacked, 250.4f );
	report.expect ( layout.parts [ stacked ].size == 250.0f, "and its size is kept in whole pixels" );

}

void tests::docking_closes_and_shows_views ( check& report ) {

	workshop::dock_layout layout;
	stock::text why;
	int32_t inspector = static_cast < int32_t > ( workshop::dock_view::INSPECTOR );
	int32_t console = static_cast < int32_t > ( workshop::dock_view::CONSOLE );

	workshop::dock_workspace_2d ( layout );
	report.expect ( workshop::dock_close ( layout, inspector, why ) && docking_group_of ( layout, workshop::dock_view::INSPECTOR ) == DOCK_NONE && workshop::dock_open_count ( layout ) == DOCK_VIEWS - 35, "closing a view takes it out of the layout" );
	report.expect ( layout.parts [ layout.parts [ layout.root ].second ].first == docking_group_of ( layout, workshop::dock_view::SCENE ), "and its empty group with it" );
	report.expect ( workshop::dock_close ( layout, inspector, why ), "closing a closed view does nothing" );

	workshop::dock_show ( layout, inspector );
	report.expect ( docking_group_of ( layout, workshop::dock_view::INSPECTOR ) == docking_group_of ( layout, workshop::dock_view::SCENE ) && workshop::dock_is_shown ( layout, inspector ), "showing a closed view opens it as a tab beside the scene" );

	for ( int32_t view = 0; view < DOCK_VIEWS; view++ )
		if ( view != console )
			workshop::dock_close ( layout, view, why );

	report.expect ( workshop::dock_open_count ( layout ) == 1 && !workshop::dock_close ( layout, console, why ), "the last open view stays open" );

	workshop::dock_show ( layout, static_cast < int32_t > ( workshop::dock_view::SCENE ) );
	report.expect ( workshop::dock_open_count ( layout ) == 2 && workshop::dock_is_shown ( layout, static_cast < int32_t > ( workshop::dock_view::SCENE ) ), "with the scene closed, a view opens beside whatever is left" );

}

void tests::docking_views_are_all_in_the_table ( check& report ) {

	for ( int32_t view = 0; view < DOCK_VIEWS; view++ ) {

		const workshop::view_row& row = workshop::viewing_rows [ view ];

		report.expect ( static_cast < int32_t > ( row.view ) == view && row.draw && row.title [ 0 ], row.key );
		report.same ( workshop::dock_view_find ( row.key ), view, "a view is found by its own key" );

	}

	report.expect ( !workshop::viewing_row ( DOCK_NONE ) && !workshop::viewing_row ( DOCK_VIEWS ), "and no other number is a view" );

}

void tests::docking_writes_and_reads_workspaces ( check& report ) {

	workshop::dock_layout layout;
	workshop::dock_layout back;
	stock::lines_writer out;
	stock::text why;

	workshop::dock_workspace_code ( layout );
	workshop::dock_write ( layout, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	report.expect ( written == "lathe workspace 1\nname \"Code\"\nsplit across first 240\ngroup 0 hierarchy\nsplit across second 360\nsplit stacked second 300\ngroup 0 code scene game\ngroup 0 errors output console log ship content\ngroup 0 inspector changes\n", written.get ( ) );
	report.expect ( workshop::dock_read ( written.get ( ), written.size ( ), back, why ), why.get ( ) );
	report.expect ( workshop::dock_same ( layout, back ), "a workspace reads back the same" );

	workshop::dock_layout two;

	workshop::dock_workspace_2d ( two );
	report.expect ( !workshop::dock_same ( layout, two ) && workshop::dock_workspace_builtin ( "2D", back ) && workshop::dock_same ( back, two ) && !workshop::dock_workspace_builtin ( "Attic", back ) && workshop::dock_workspace_names ( " and " ) == "2D, 3D, Animate, Interface, Code and Profile", workshop::dock_workspace_names ( " and " ).get ( ) );

	const workshop::dock_view shown [ DOCK_WORKSPACES ] = { workshop::dock_view::SCENE, workshop::dock_view::SCENE, workshop::dock_view::ANIMATION, workshop::dock_view::INTERFACE, workshop::dock_view::CODE, workshop::dock_view::PROFILER };

	for ( int32_t i = 0; i < DOCK_WORKSPACES; i++ ) {

		const workshop::dock_workspace& one = workshop::dock_workspaces [ i ];
		stock::lines_writer again;

		one.build ( layout );
		workshop::dock_write ( layout, again );
		report.expect ( layout.name == one.name && workshop::dock_is_shown ( layout, static_cast < int32_t > ( shown [ i ] ) ) && workshop::dock_is_shown ( layout, static_cast < int32_t > ( workshop::dock_view::INSPECTOR ) ), one.name );
		report.expect ( workshop::dock_read ( again.out.get ( ), again.out.size ( ), back, why ) && workshop::dock_same ( layout, back ), why.get ( ) );

	}

}

void tests::docking_refuses_broken_workspaces ( check& report ) {

	const char* broken [ 9 ] = {

		"lathe workspace 2\nname \"A\"\ngroup 0 scene\n",
		"lathe workspace 1\ngroup 0 scene\n",
		"lathe workspace 1\nname \"A\"\n",
		"lathe workspace 1\nname \"A\"\ngroup 0 scene scene\n",
		"lathe workspace 1\nname \"A\"\ngroup 0 attic\n",
		"lathe workspace 1\nname \"A\"\ngroup 3 scene\n",
		"lathe workspace 1\nname \"A\"\nsplit across first 280\ngroup 0 scene\n",
		"lathe workspace 1\nname \"A\"\nsplit sideways first 280\ngroup 0 scene\ngroup 0 game\n",
		"lathe workspace 1\nname \"A\"\ngroup 0 scene\ngroup 0 game\n"

	};
	int32_t refused = 0;

	for ( int32_t i = 0; i < 9; i++ ) {

		workshop::dock_layout layout;
		stock::text why;

		if ( !workshop::dock_read ( broken [ i ], stock::text ( broken [ i ] ).size ( ), layout, why ) && !why.empty ( ) )
			refused++;
		else
			report.expect ( false, broken [ i ] );

	}

	report.expect ( refused == 9, "a wrong version, a missing name or group, a view twice, an unknown view, a shown tab out of range, a split missing a side, a bad split and lines left over are each refused with a reason" );

	stock::writer deep;

	deep.add ( "lathe workspace 1\nname \"Deep\"\n" );

	for ( int32_t i = 0; i < 40; i++ )
		deep.add ( "split across first 200\n" );

	workshop::dock_layout layout;
	stock::text why;

	report.expect ( !workshop::dock_read ( deep.get ( ), deep.size ( ), layout, why ) && why.find ( "too deep" ) >= 0, "splits nested past the limit are refused before they run out of stack" );

}

void tests::docking_finds_where_a_tab_drops ( check& report ) {

	workshop::dock_box box;

	box.x = 100.0f;
	box.y = 50.0f;
	box.width = 400.0f;
	box.height = 328.0f;

	report.expect ( workshop::dock_side_at ( box, 28.0f, 300.0f, 60.0f ) == workshop::dock_side::MIDDLE && workshop::dock_side_at ( box, 28.0f, 110.0f, 60.0f ) == workshop::dock_side::MIDDLE, "over a group's tabs a view joins them" );
	report.expect ( workshop::dock_side_at ( box, 28.0f, 300.0f, 230.0f ) == workshop::dock_side::MIDDLE, "and in its middle too" );
	report.expect ( workshop::dock_side_at ( box, 28.0f, 120.0f, 230.0f ) == workshop::dock_side::LEFT && workshop::dock_side_at ( box, 28.0f, 480.0f, 230.0f ) == workshop::dock_side::RIGHT, "near the left or right edge it splits that way" );
	report.expect ( workshop::dock_side_at ( box, 28.0f, 300.0f, 90.0f ) == workshop::dock_side::TOP && workshop::dock_side_at ( box, 28.0f, 300.0f, 370.0f ) == workshop::dock_side::BOTTOM, "near the top or bottom it stacks" );
	report.expect ( workshop::dock_side_at ( box, 28.0f, 105.0f, 85.0f ) == workshop::dock_side::LEFT, "in a corner the nearer edge wins" );

	workshop::dock_box left = workshop::dock_drop_box ( box, workshop::dock_side::LEFT );
	workshop::dock_box right = workshop::dock_drop_box ( box, workshop::dock_side::RIGHT );
	workshop::dock_box bottom = workshop::dock_drop_box ( box, workshop::dock_side::BOTTOM );
	workshop::dock_box middle = workshop::dock_drop_box ( box, workshop::dock_side::MIDDLE );

	report.expect ( left.x == 100.0f && left.width == 200.0f && left.height == 328.0f && right.x == 300.0f && right.width == 200.0f, "the drop shows the half the view will take" );
	report.expect ( bottom.y == 214.0f && bottom.height == 164.0f && middle.width == 400.0f && middle.height == 328.0f, "or the whole group when it joins the tabs" );
	report.expect ( workshop::dock_box_hit ( box, 100.0f, 50.0f ) && !workshop::dock_box_hit ( box, 500.0f, 100.0f ) && !workshop::dock_box_hit ( box, 99.0f, 100.0f ), "a box holds its left and top edges, not its right" );

}

void tests::docking_keeps_views_in_their_own_windows ( check& report ) {

	workshop::dock_layout layout;
	workshop::dock_layout back;
	stock::lines_writer out;
	stock::text why;
	int32_t game = static_cast < int32_t > ( workshop::dock_view::GAME );
	int32_t inspector = static_cast < int32_t > ( workshop::dock_view::INSPECTOR );
	int32_t open = 0;

	workshop::dock_workspace_2d ( layout );
	open = workshop::dock_open_count ( layout );
	report.expect ( workshop::dock_detach ( layout, game, { 1930.4f, 40.0f, 900.0f, 100.0f }, why ), why.get ( ) );
	report.expect ( layout.windows.count ( ) == 1 && workshop::dock_window_of ( layout, docking_group_of ( layout, workshop::dock_view::GAME ) ) == 0 && workshop::dock_window_of ( layout, docking_group_of ( layout, workshop::dock_view::SCENE ) ) == DOCK_NONE, "a detached view stands in a window of its own" );
	report.expect ( workshop::dock_open_count ( layout ) == open && layout.windows [ 0 ].place.x == 1930.0f && layout.windows [ 0 ].place.height == DOCK_WINDOW_LEAST, "nothing is lost, and the window is never too small to use" );

	report.expect ( workshop::dock_move ( layout, inspector, layout.windows [ 0 ].root, workshop::dock_side::RIGHT, why ), why.get ( ) );
	report.expect ( layout.parts [ layout.windows [ 0 ].root ].split && workshop::dock_window_of ( layout, docking_group_of ( layout, workshop::dock_view::INSPECTOR ) ) == 0, "a window splits as the main one does" );

	workshop::dock_write ( layout, out );
	report.expect ( workshop::dock_read ( out.out.get ( ), out.out.size ( ), back, why ), why.get ( ) );
	report.expect ( workshop::dock_same ( layout, back ) && back.windows.count ( ) == 1, "a workspace keeps its windows" );
	back.windows [ 0 ].place.x += 10.0f;
	report.expect ( !workshop::dock_same ( layout, back ), "and notices one that moved" );

	uint32_t key = layout.windows [ 0 ].key;

	report.expect ( workshop::dock_detach ( layout, inspector, { 0.0f, 0.0f, 400.0f, 600.0f }, why ) && layout.windows.count ( ) == 2 && layout.windows [ 0 ].key == key && layout.windows [ 1 ].key != key, "a view leaves one window for another, and each window keeps its own number" );
	report.expect ( workshop::dock_detach ( layout, inspector, { 50.0f, 60.0f, 400.0f, 600.0f }, why ) && layout.windows.count ( ) == 2 && layout.windows [ 1 ].place.x == 50.0f, "a view alone in its window only moves it" );
	report.expect ( workshop::dock_attach ( layout, 1, why ) && workshop::dock_attach ( layout, 0, why ) && layout.windows.empty ( ) && workshop::dock_open_count ( layout ) == open, "docking a window puts its views back in the main one" );
	report.expect ( !workshop::dock_attach ( layout, 0, why ), "a window that is not there cannot be docked" );

	workshop::dock_detach ( layout, game, { 0.0f, 0.0f, 400.0f, 600.0f }, why );

	for ( int32_t view = 0; view < DOCK_VIEWS; view++ )
		if ( view != game )
			workshop::dock_close ( layout, view, why );

	report.expect ( layout.windows.empty ( ) && workshop::dock_window_of ( layout, docking_group_of ( layout, workshop::dock_view::GAME ) ) == DOCK_NONE && layout.root == docking_group_of ( layout, workshop::dock_view::GAME ), "when the main window loses its last view it takes those of the next one" );
	report.expect ( !workshop::dock_detach ( layout, game, { 0.0f, 0.0f, 400.0f, 600.0f }, why ) && why.find ( "keeps its last view" ) >= 0, "and its last view cannot leave" );

	const char* broken [ 3 ] = {

		"lathe workspace 1\nname \"A\"\ngroup 0 scene\nwindow 0 0 400\ngroup 0 game\n",
		"lathe workspace 1\nname \"A\"\ngroup 0 scene\nwindow 0 0 400 300\n",
		"lathe workspace 1\nname \"A\"\ngroup 0 scene\nwindow 0 0 400 300\ngroup 0 scene\n"

	};

	for ( const char* one : broken )
		report.expect ( !workshop::dock_read ( one, stock::length ( one ), back, why ) && !why.empty ( ), one );

}

void tests::docking_tests ( suite& into ) {

	into.add ( "docking_keeps_views_in_their_own_windows", docking_keeps_views_in_their_own_windows );
	into.add ( "docking_moves_views_between_groups", docking_moves_views_between_groups );
	into.add ( "docking_splits_and_collapses", docking_splits_and_collapses );
	into.add ( "docking_closes_and_shows_views", docking_closes_and_shows_views );
	into.add ( "docking_views_are_all_in_the_table", docking_views_are_all_in_the_table );
	into.add ( "docking_writes_and_reads_workspaces", docking_writes_and_reads_workspaces );
	into.add ( "docking_refuses_broken_workspaces", docking_refuses_broken_workspaces );
	into.add ( "docking_finds_where_a_tab_drops", docking_finds_where_a_tab_drops );

}
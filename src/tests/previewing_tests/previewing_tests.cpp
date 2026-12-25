#include "tests/previewing_tests/previewing_tests.h"
#include "tests/interface_tests/interface_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/build_tests/build_tests.h"
#include "os/files/folders/folders.h"
#include "workshop/playing/playing.h"
#include "workshop/previewing/previewing.h"
#include "workshop/views/interface/interface.h"
#include "gui/widgets/tree/tree.h"
#include "fonts/builtin/pixel/pixel.h"

bool tests::previewing_start ( previewing_bench& bench, check& report ) {

	stock::text why;

	journal_bench_start ( bench.scene );
	workshop::actions_builtin ( bench.registry );
	fonts::pixel_font_open ( bench.bytes, bench.font );
	code::module_host_start ( bench.host, bench.scene.game, bench.plan );

	if ( !report.expect ( code::module_register ( bench.host, interface_menu_entry, why ) && world::schedule_build ( bench.plan ), why.get ( ) ) )
		return false;

	bench.game.width = 1280;
	bench.game.height = 720;
	bench.at.doc = &bench.scene.doc;
	bench.at.game = &bench.game;
	workshop::shell_start ( bench.made, &bench.scene.doc, bench.registry, bench.at, &bench.font, true );
	bench.made.authoring_plan = &bench.plan;
	bench.made.authoring_host = &bench.host;
	workshop::shell_show ( bench.made, workshop::dock_view::INTERFACE );

	for ( int32_t i = 0; i < 3; i++ )
		previewing_frame ( bench, 2.0f, 2.0f, false );

	return report.expect ( bench.made.previewing.stage.traces.count ( ) == 4, "the view builds the menu: its panel, label and two buttons" );

}

void tests::previewing_frame ( previewing_bench& bench, float x, float y, bool down ) {

	shell_frame_point ( bench.made, x, y, down );

	const gui::node* view = shell_node ( bench.made, gui::node_kind::VIEWPORT, nullptr );

	if ( !view )
		return;

	graphics::canvas_begin ( bench.paint, 1280, 720 );
	workshop::views_interface_draw ( &bench.made, bench.paint, view->x, view->y, view->width, view->height );

}

void tests::previewing_click ( previewing_bench& bench, float x, float y ) {

	previewing_frame ( bench, x, y, false );
	previewing_frame ( bench, x, y, false );
	previewing_frame ( bench, x, y, true );
	previewing_frame ( bench, x, y, false );

}

const gui::node* tests::previewing_row ( const previewing_bench& bench, const char* words ) {

	for ( const gui::node& one : bench.made.ui.nodes )
		if ( one.kind == gui::node_kind::SELECTABLE && one.want_height == TREE_ROW && one.left_inset && one.words == words )
			return &one;

	return nullptr;

}

void tests::previewing_center ( const previewing_bench& bench, const char* path, float* out ) {

	const workshop::previewing_state& kept = bench.made.previewing;
	const gui::node& one = kept.stage.ui.nodes [ kept.stage.traces [ workshop::previewing_find ( kept.stage, stock::text ( path ) ) ].node ];

	out [ 0 ] = kept.fit [ 0 ] + ( one.x + one.width * 0.5f ) * kept.scale;
	out [ 1 ] = kept.fit [ 1 ] + ( one.y + one.height * 0.5f ) * kept.scale;

}

void tests::previewing_fits_every_screen_size ( check& report ) {

	workshop::previewing_state kept;
	workshop::project game;

	game.width = 1280;
	game.height = 720;
	workshop::previewing_place ( kept, &game, 10.0f, 20.0f, 640.0f, 500.0f );
	report.expect ( kept.scale == 0.5f && kept.fit [ 0 ] == 10.0f && kept.fit [ 1 ] == 90.0f && kept.fit [ 2 ] == 640.0f && kept.fit [ 3 ] == 360.0f, "the project's 1280 by 720 fills the width at half size, centered" );

	for ( int32_t i = 0; i < PREVIEWING_SIZES; i++ )
		if ( stock::equal ( workshop::previewing_sizes [ i ].name, "1080x2340" ) )
			kept.size = i;

	workshop::previewing_place ( kept, &game, 0.0f, 0.0f, 800.0f, 585.0f );
	report.expect ( kept.scale == 0.25f && kept.fit [ 0 ] == 265.0f && kept.fit [ 1 ] == 0.0f && kept.fit [ 2 ] == 270.0f && kept.fit [ 3 ] == 585.0f && kept.width == 1080, "a phone held upright fills the height at a quarter size, centered" );

}

void tests::previewing_picks_widgets_by_click_and_list ( check& report ) {

	previewing_bench bench;
	float at [ 2 ] = { };

	if ( !previewing_start ( bench, report ) )
		return;

	workshop::previewing_state& kept = bench.made.previewing;

	previewing_center ( bench, "menu/Quit", at );
	previewing_click ( bench, at [ 0 ], at [ 1 ] );
	report.expect ( kept.picked == "menu/Quit", kept.picked.get ( ) );
	report.expect ( bench.made.play.stage.pressed.empty ( ) && !bench.made.captured, "a pick neither presses the game's button nor gives the game the keyboard" );
	report.expect ( previewing_row ( bench, "Quit" ) && previewing_row ( bench, "Quit" )->selected, "the list marks the picked widget" );

	const gui::node* row = previewing_row ( bench, "Resume" );

	if ( !report.expect ( row != nullptr, "the list shows a button by its words" ) )
		return;

	previewing_click ( bench, row->x + row->width - 20.0f, row->y + row->height * 0.5f );
	report.expect ( kept.picked == "menu/Resume", "a click in the list picks too" );

	previewing_click ( bench, kept.fit [ 0 ] + kept.fit [ 2 ] - 3.0f, kept.fit [ 1 ] + kept.fit [ 3 ] - 3.0f );
	report.expect ( kept.picked.empty ( ), "a click where there is no widget picks nothing" );

}

void tests::previewing_uses_widgets_when_not_picking ( check& report ) {

	previewing_bench bench;
	float at [ 2 ] = { };

	if ( !previewing_start ( bench, report ) )
		return;

	shell_click ( bench.made, gui::node_kind::SELECTABLE, "Pick" );
	report.expect ( !bench.made.previewing.picking && bench.made.log.back ( ).starts ( "interface_show what=\"pick\" shown=\"off\"" ), "the Pick switch runs interface_show" );

	previewing_center ( bench, "menu/Resume", at );
	previewing_click ( bench, at [ 0 ], at [ 1 ] );

	const stock::list < stock::text >& pressed = bench.made.play.stage.pressed;

	report.expect ( pressed.count ( ) == 1 && pressed [ 0 ] == "resume", "a click presses the game's button, and the running game gets its action" );
	report.expect ( bench.made.previewing.picked.empty ( ), "and picks nothing" );

}

void tests::previewing_folds_the_list ( check& report ) {

	previewing_bench bench;

	if ( !previewing_start ( bench, report ) )
		return;

	const gui::node* row = previewing_row ( bench, "menu" );

	if ( !report.expect ( row && row->fold == TREE_OPEN && previewing_row ( bench, "Quit" ), "the menu starts open" ) )
		return;

	float x = row->x + row->padding + TREE_FOLD * 0.5f;
	float y = row->y + row->height * 0.5f;

	previewing_click ( bench, x, y );
	previewing_frame ( bench, 2.0f, 2.0f, false );
	report.expect ( previewing_row ( bench, "menu" ) && previewing_row ( bench, "menu" )->fold == TREE_CLOSED && !previewing_row ( bench, "Quit" ), "its arrow hides what it holds" );

	previewing_click ( bench, x, y );
	previewing_frame ( bench, 2.0f, 2.0f, false );
	report.expect ( previewing_row ( bench, "Quit" ) != nullptr, "and shows it again" );

}

void tests::previewing_actions_list_pick_and_check ( check& report ) {

	previewing_bench bench;

	if ( !previewing_start ( bench, report ) )
		return;

	workshop::action_result listed = workshop::actions_command ( bench.registry, bench.at, "interface_tree" );
	workshop::action_result picked = workshop::actions_command ( bench.registry, bench.at, "interface_pick path=menu/Resume" );
	workshop::action_result missing = workshop::actions_command ( bench.registry, bench.at, "interface_pick path=menu/Start" );
	workshop::action_result checked = workshop::actions_command ( bench.registry, bench.at, "interface_audit" );

	report.expect ( listed.fine && listed.message.starts ( "4 widgets on a screen of 1280 by 720\npanel \"menu\" at " ) && listed.message.find ( "\n  label \"menu/tick\" at " ) > 0 && listed.message.find ( " says \"Tick 0\"" ) > 0, listed.message.get ( ) );
	report.expect ( picked.fine && picked.message.starts ( "button \"menu/Resume\" at " ) && bench.made.previewing.picked == "menu/Resume", picked.message.get ( ) );
	report.expect ( !missing.fine && missing.message.find ( "interface_tree lists them" ) > 0 && bench.made.previewing.picked == "menu/Resume", "a path that is not there is refused and the pick stays" );
	report.expect ( checked.fine && checked.message == "0 problems at 1280 by 720", checked.message.get ( ) );

	report.expect ( workshop::actions_command ( bench.registry, bench.at, "interface_screen size=1080x2340" ).fine, "a phone's size is offered" );
	previewing_frame ( bench, 2.0f, 2.0f, false );
	listed = workshop::actions_command ( bench.registry, bench.at, "interface_tree" );
	report.expect ( listed.message.starts ( "4 widgets on a screen of 1080 by 2340" ), listed.message.get ( ) );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "interface_screen size=5x5" ).fine, "a size not offered is refused" );

	float before = bench.made.previewing.stage.scaled.text;
	workshop::action_result larger = workshop::actions_command ( bench.registry, bench.at, "game_text_size times=1.5" );

	previewing_frame ( bench, 2.0f, 2.0f, false );
	previewing_frame ( bench, 2.0f, 2.0f, false );
	report.expect ( larger.fine && larger.message == "the game's text is 150 percent of its size", larger.message.get ( ) );
	report.expect ( before > 0.0f && stock::abs ( bench.made.previewing.stage.scaled.text - before * 1.5f ) <= 1.0f, "the preview shows the words half as large again" );
	report.expect ( shell_node ( bench.made, gui::node_kind::CHOICE, "150%" ) != nullptr, "and the narrow bar says so in short" );

}

void tests::previewing_facts_share_columns ( check& report ) {

	previewing_bench bench;

	if ( !previewing_start ( bench, report ) )
		return;

	workshop::actions_command ( bench.registry, bench.at, "interface_pick path=menu/Resume" );
	previewing_frame ( bench, 2.0f, 2.0f, false );
	previewing_frame ( bench, 2.0f, 2.0f, false );

	const stock::list < gui::node >& nodes = bench.made.ui.nodes;
	const char* names [ INTERFACE_VIEW_FACTS ] = { "Widget", "Path", "Class", "Place", "Size", "Spacing", "Fill", "Text", "State" };
	const gui::node* panel = nullptr;
	const gui::node* last = nullptr;
	int32_t found = 0;
	bool even = true;

	for ( const char* name : names ) {

		const gui::node* label = shell_node ( bench.made, gui::node_kind::TEXT, name );

		if ( !label )
			continue;

		const gui::node& row = nodes [ label->parent ];
		const gui::node& value = nodes [ label->next ];

		panel = &nodes [ nodes [ row.parent ].parent ];
		even = even && row.height == INTERFACE_VIEW_ROW && row.x == panel->x + panel->padding && row.y == panel->y + panel->padding + INTERFACE_VIEW_ROW * static_cast < float > ( found );
		even = even && value.x == label->x + INTERFACE_VIEW_NAME + bench.made.look.space_small;
		last = &row;
		found++;

	}

	if ( !report.expect ( found == INTERFACE_VIEW_FACTS, "every fact has a row" ) )
		return;

	report.expect ( even, "fact rows are one height and their values start in one column" );
	report.expect ( workshop::views_interface_facts_height ( bench.made ) - ( last->y + last->height - panel->y ) == panel->padding, "the panel's inset is the same below the last row as above the first" );

}

void tests::previewing_keeps_the_games_language ( check& report ) {

	previewing_bench bench;
	stock::text root;

	if ( !previewing_start ( bench, report ) || !report.expect ( os::folder_temp_make ( "lathe-previewing", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	gui::stage& game = bench.made.play.stage;
	gui::stage& shown = bench.made.previewing.stage;

	build_write ( root, "strings/en.strings", "lathe strings 1\nlanguage en \"English\"\nstring go \"Go\"\n" );
	build_write ( root, "strings/fr.strings", "lathe strings 1\nlanguage fr \"French\"\nstring go \"Allez\"\n" );
	bench.game.folder = root;
	bench.game.strings = stock::text ( "strings" );
	bench.game.language = stock::text ( "en" );
	workshop::playing_dress ( game, &bench.game );
	report.expect ( stock::equal ( gui::stage_language ( game, "fr" ), "fr" ), "the game speaks French before the view has read a text" );
	previewing_frame ( bench, 2.0f, 2.0f, false );
	report.expect ( stock::equal ( gui::stage_language ( shown, nullptr ), "fr" ), "the view speaks French from its first frame" );
	report.expect ( stock::equal ( gui::stage_language ( game, nullptr ), "fr" ), "and leaves the game's language alone" );
	os::folder_remove_tree ( root );

}

void tests::previewing_tests ( suite& into ) {

	into.add ( "previewing_fits_every_screen_size", previewing_fits_every_screen_size );
	into.add ( "previewing_picks_widgets_by_click_and_list", previewing_picks_widgets_by_click_and_list );
	into.add ( "previewing_uses_widgets_when_not_picking", previewing_uses_widgets_when_not_picking );
	into.add ( "previewing_folds_the_list", previewing_folds_the_list );
	into.add ( "previewing_actions_list_pick_and_check", previewing_actions_list_pick_and_check );
	into.add ( "previewing_facts_share_columns", previewing_facts_share_columns );
	into.add ( "previewing_keeps_the_games_language", previewing_keeps_the_games_language );

}
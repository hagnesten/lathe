#include "workshop/views/ship/ship.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/querying/querying.h"
#include "workshop/shipping/shipping.h"
#include "workshop/listing/listing.h"
#include "workshop/views/content/content.h"
#include "workshop/views/weighing/weighing.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_ship ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "ship", gui::tone::PANEL, made.look.space_small, made.look.space );
	const project* game = made.at ? made.at->game : nullptr;

	gui::grow ( ui, box, 1.0f );

	if ( !game ) {

		gui::label ( ui, "No project is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	bool ship = false;
	bool server = false;

	gui::scroller ( ui, "lines", made.look.space_small );

	if ( views_ship_fold ( made, ship_group::GAME, "Game", "What the project starts with", game->name ) ) {

		views_ship_line ( made, "Target", SHIPPING_TARGET, gui::tone::TEXT, false, 1 );
		views_ship_line ( made, "Window", stock::text ( stock::writer ( ).number ( game->width ).add ( " x " ).number ( game->height ).add ( game->windowed ? ", in a window" : ", full screen" ).get ( ) ).get ( ), gui::tone::TEXT, false, 2 );
		views_ship_line ( made, "Scene", project_path ( *game, game->scene ).get ( ), gui::tone::TEXT, true, 3 );
		views_ship_line ( made, "Code", project_path ( *game, game->module ).get ( ), gui::tone::TEXT, true, 4 );
		views_ship_line ( made, "Actions", game->actions.empty ( ) ? "none" : project_path ( *game, game->actions ).get ( ), gui::tone::TEXT, !game->actions.empty ( ), 5 );

	}

	if ( views_ship_fold ( made, ship_group::SHIP, "Ship", "Where it goes and what ships apart", stock::text ( ) ) ) {

		views_ship_field ( made, "Folder", made.ship_folder, stock::writer ( ).add ( "build/ship/" ).add ( game->name ).take ( ).get ( ), "Where the game goes", ship_browse::FOLDER );
		views_ship_field ( made, "Patch for", made.ship_since, "nothing, a whole new ship", "The folder of an earlier ship: the new one gets its packs and a patch with what changed", ship_browse::SINCE );
		views_ship_parts ( made );
		views_ship_row ( made, "ship it", 0 );
		gui::size ( ui, gui::label ( ui, "", gui::tone::TEXT_DIM ), SHIP_NAME_WIDTH, 0.0f );
		ship = gui::button ( ui, "Ship" );
		server = gui::button ( ui, "Ship Server" );
		gui::end ( ui );

	}

	views_ship_report ( made );
	views_weighing ( made );
	gui::end ( ui );
	gui::end ( ui );

	if ( !ship && !server )
		return;

	action_line line ( "game_ship" );

	if ( server )
		line.truth ( "server", true );

	if ( !made.ship_folder.empty ( ) )
		line.text ( "out", made.ship_folder );

	if ( !made.ship_since.empty ( ) )
		line.text ( "since", made.ship_since );

	shell_act ( made, line );

}

bool workshop::views_ship_fold ( shell& made, ship_group which, const char* title, const char* told, const stock::text& total ) {

	uint32_t bit = 1u << static_cast < int32_t > ( which );

	if ( gui::fold ( made.ui, "ship group", title, told, total.get ( ), ( made.weighed.folded & bit ) == 0, static_cast < int32_t > ( which ) ) )
		made.weighed.folded ^= bit;

	return ( made.weighed.folded & bit ) == 0;

}

int32_t workshop::views_ship_row ( shell& made, const char* key, int32_t index ) {

	int32_t row = gui::row ( made.ui, key, made.look.space, 0.0f, index );

	gui::align ( made.ui, row, gui::node_align::CENTER );
	made.ui.nodes [ row ].inset = made.look.space;

	return row;

}

void workshop::views_ship_field ( shell& made, const char* name, stock::text& value, const char* hint, const char* note, ship_browse browse ) {

	gui::context& ui = made.ui;
	stock::text typed;

	views_ship_row ( made, name, 0 );
	gui::size ( ui, gui::label ( ui, name, gui::tone::TEXT_DIM ), SHIP_NAME_WIDTH, 0.0f );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "value", value.get ( ), typed ) ) )
		value = typed;

	gui::field_hint ( ui, field, hint );
	gui::tip ( ui, field, note );
	gui::grow ( ui, field, 1.0f );

	int32_t pick = ui.nodes.count ( );

	if ( gui::button ( ui, "Browse..." ) )
		made.ship_browse_asked = browse;

	gui::tip ( ui, pick, "Pick it with the system's folder dialog" );
	gui::end ( ui );

}

void workshop::views_ship_parts ( shell& made ) {

	stock::text wanted;
	stock::list < content::game_part > parts = made.at->game->parts;

	for ( int32_t i = 0; i < parts.count ( ); i++ )
		views_ship_part ( made, parts [ i ], i, wanted );

	views_ship_part ( made, content::game_part ( ), parts.count ( ), wanted );

	if ( !parts.empty ( ) )
		views_ship_host ( made, wanted );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_ship_host ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;
	const stock::text& host = made.at->game->host;

	views_ship_row ( made, "parts host", 0 );
	gui::size ( ui, gui::label ( ui, "Parts from", gui::tone::TEXT_DIM ), SHIP_NAME_WIDTH, 0.0f );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "host", host.get ( ), typed ) ) && !( typed == host ) )
		wanted = action_line ( "project_set" ).text ( "field", "host" ).text ( "value", typed ).take ( );

	gui::field_hint ( ui, field, "Nowhere: parts come with the game or are copied beside it" );
	gui::tip ( ui, field, "The web address of the folder you put the packs of parts in; a game fetches a part from there when its code asks for it" );
	gui::grow ( ui, field, 1.0f );
	gui::end ( ui );

}

void workshop::views_ship_part ( shell& made, const content::game_part& part, int32_t index, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;
	bool fresh = part.name.empty ( );

	views_ship_row ( made, "part", index );
	gui::size ( ui, gui::label ( ui, index == 0 ? "Parts" : "", gui::tone::TEXT_DIM ), SHIP_NAME_WIDTH, 0.0f );

	int32_t folder = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "part folder", part.folder.get ( ), typed ) ) && !typed.empty ( ) && !( typed == part.folder ) )
		wanted = fresh ? action_line ( "part_set" ).text ( "folder", typed ).take ( ) : action_line ( "part_set" ).text ( "folder", typed ).text ( "was", part.name ).take ( );

	gui::field_hint ( ui, folder, "Add a folder that ships in a pack of its own" );
	gui::tip ( ui, folder, fresh ? "Players can get this folder's pack later, or play without it" : stock::writer ( ).add ( "Ships as " PARTS_FOLDER "/" ).add ( part.name ).add ( BILLET_ENDING ).get ( ) );
	gui::grow ( ui, folder, 1.0f );

	if ( gui::button ( ui, "Browse..." ) ) {

		made.ship_browse_asked = ship_browse::PART;
		made.ship_part = part.name;

	}

	int32_t away = ui.nodes.count ( );

	if ( !fresh && shell_icon_tool ( made, "Ship these files with the rest of the game again", "part_drop", gui::glyph::CLOSE, gui::tone::NONE ) )
		wanted = action_line ( "part_drop" ).text ( "name", part.name ).take ( );

	if ( !fresh ) {

		ui.nodes [ away ].want_width = made.look.control_height;
		ui.nodes [ away ].want_height = made.look.control_height;

	}

	gui::end ( ui );

}

void workshop::views_ship_line ( shell& made, const char* name, const char* value, gui::tone ink, bool path, int32_t index ) {

	gui::context& ui = made.ui;

	views_ship_row ( made, name, index );
	gui::size ( ui, gui::label ( ui, name, gui::tone::TEXT_DIM, index ), SHIP_NAME_WIDTH, 0.0f );

	stock::text whole = path ? stock::path_normalize ( stock::text ( value ) ) : stock::text ( value );
	stock::text said = path && made.at && made.at->game ? querying_relative ( browsing_root ( *made.at->game ), whole ) : whole;
	int32_t shown = gui::label ( ui, said.get ( ), ink, index );

	gui::grow ( ui, shown, 1.0f );

	if ( path ) {

		gui::keep_end ( ui, shown );
		ui.nodes [ shown ].tip = whole;

	}

	gui::end ( ui );

}

void workshop::views_ship_report ( shell& made ) {

	gui::context& ui = made.ui;
	const ship_report& last = made.shipped;

	if ( !last.made ) {

		views_ship_row ( made, "not shipped", 0 );
		gui::icon ( ui, "none", gui::glyph::INFO, SHIP_ICON, gui::tone::TEXT_DIM );
		gui::grow ( ui, gui::label ( ui, "Not shipped yet in this session", gui::tone::TEXT_DIM ), 1.0f );
		gui::end ( ui );

		return;

	}

	stock::writer said;

	said.add ( "in " ).duration ( last.seconds );

	if ( !views_ship_fold ( made, ship_group::LAST, "Last ship", last.fine ? "It ran and gave the same world" : "It did not work", last.fine ? stock::writer ( ).bytes ( last.total ).take ( ) : stock::text ( ) ) )
		return;

	if ( last.fine ) {

		stock::writer check;
		stock::writer hash;

		check.number ( BUNDLE_CHECK_TICKS ).add ( " ticks played" );
		hash.hex ( last.hash, 16 );
		views_ship_line ( made, "Shipped", said.get ( ), gui::tone::TEXT, false, 10 );
		views_ship_line ( made, "Checked", check.get ( ), gui::tone::TEXT, false, 11 );
		views_ship_line ( made, "Hash", hash.get ( ), gui::tone::TEXT, false, 12 );
		views_ship_line ( made, "To", last.folder.get ( ), gui::tone::TEXT, true, 13 );

		if ( !last.lighter.empty ( ) ) {

			views_ship_row ( made, "lighter engine", 0 );
			gui::icon ( ui, "warning", gui::glyph::WARNING, SHIP_ICON, gui::tone::WARNING );
			gui::grow ( ui, gui::paragraph ( ui, last.lighter.get ( ) ), 1.0f );
			gui::end ( ui );

		}

	} else {

		views_ship_line ( made, "Failed", last.problem.get ( ), gui::tone::DANGER, false, 10 );

		for ( int32_t i = 0; i < last.problems.items.count ( ) && i < SHIP_PROBLEMS_SHOWN; i++ ) {

			stock::writer problem;
			const code::problem& one = last.problems.items [ i ];

			problem.add ( stock::path_name ( one.file ) ).letter ( ':' ).number ( one.line ).letter ( ':' ).number ( one.column ).add ( "  " ).add ( one.message );
			views_ship_row ( made, "ship problem", i );
			gui::icon ( ui, "wrong", gui::glyph::ERROR, SHIP_ICON, gui::tone::DANGER );
			gui::grow ( ui, gui::label ( ui, problem.get ( ), gui::tone::TEXT_DIM ), 1.0f );
			gui::end ( ui );

		}

	}

	for ( int32_t i = 0; i < last.files.count ( ); i++ ) {

		stock::text name = stock::path_name ( last.files [ i ] );

		views_ship_row ( made, "ship file", i );
		gui::icon ( ui, "kind", views_content_glyph ( listing_kind_of ( name, false ) ), SHIP_ICON, gui::tone::TEXT_DIM );
		gui::grow ( ui, gui::label_name ( ui, name.get ( ) ), 1.0f );
		gui::label ( ui, stock::writer ( ).bytes ( last.sizes [ i ] ).take ( ).get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

	}

	if ( last.files.empty ( ) )
		return;

	views_ship_row ( made, "ship total", 0 );
	gui::icon ( ui, "all", gui::glyph::FOLDER, SHIP_ICON, gui::tone::TEXT_DIM );
	gui::grow ( ui, gui::label ( ui, "Total" ), 1.0f );
	gui::label ( ui, stock::writer ( ).bytes ( last.total ).take ( ).get ( ) );
	gui::end ( ui );

}
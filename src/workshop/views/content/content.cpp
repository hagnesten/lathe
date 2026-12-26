#include "workshop/views/content/content.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/views/filing/filing.h"
#include "workshop/querying/querying.h"
#include "workshop/sheets/sheets.h"
#include "workshop/singles/singles.h"
#include "workshop/labeling/labeling.h"
#include "workshop/looking/looking.h"
#include "models/lands/measures/measures.h"
#include "models/swatches/swatches.h"
#include "models/trees/recipes/recipes.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "graphics/glimpses/glimpses.h"
#include "image/atlas/atlas.h"
#include "gui/widgets/tile/tile.h"
#include "gui/widgets/tree/tree.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/layout/layout.h"
#include "gui/paint/paint.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_content ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "content", gui::tone::PANEL );

	gui::grow ( ui, box, 1.0f );

	if ( !made.at || !made.at->game ) {

		int32_t empty = gui::column ( ui, "empty", 0.0f, made.look.space );

		ui.nodes [ empty ].inset = made.look.space_small;
		gui::label ( ui, "No project is open", gui::tone::TEXT_DIM );
		gui::end ( ui );
		gui::end ( ui );

		return;

	}

	stock::text root = browsing_root ( *made.at->game );
	content_query query;

	views_content_refresh ( made, root );

	stock::text filter = views_content_bar ( made, root, query );
	bool everywhere = !querying_empty ( query ) && !query.here;

	views_content_refresh_marks ( made, root, everywhere );
	views_filing_name ( made );

	if ( views_filing_over ( made, box ) )
		made.content.over_at = ui.frame;

	int32_t split = gui::row ( ui, "split" );

	gui::grow ( ui, split, 1.0f );

	stock::text from_tree = views_content_folders ( made );
	int32_t divider = gui::column ( ui, "divider" );

	ui.nodes [ divider ].fill = gui::tone::BORDER;
	ui.nodes [ divider ].want_width = 1.0f;
	gui::end ( ui );

	int32_t shown = 0;
	stock::text opened = views_content_tiles ( made, root, query, filter, everywhere, shown );

	gui::end ( ui );
	views_content_details ( made, !querying_empty ( query ), shown );
	gui::end ( ui );

	if ( opened.empty ( ) )
		opened = from_tree;

	if ( opened.empty ( ) )
		return;

	stock::text line = views_content_opening ( made, listing_kind_of ( opened, false ) == listing_kind::SOUND ? querying_relative ( root, opened ) : opened );

	if ( line.empty ( ) )
		shell_act ( made, action_line ( "content_show" ).text ( "folder", opened ) );
	else
		shell_act ( made, line.get ( ) );

}

void workshop::views_content_refresh ( shell& made, const stock::text& root ) {

	const gui::context& ui = made.ui;

	if ( made.content.folder.empty ( ) || !stock::path_holds ( root, made.content.folder ) )
		made.content.folder = root;

	if ( !( made.content.listed == made.content.folder ) || ui.frame - made.content.read_at >= CONTENT_REFRESH ) {

		stock::text why;

		if ( !listing_read ( made.content.folder, made.content.entries, why ) )
			made.content.entries.clear ( );

		made.content.listed = made.content.folder;
		made.content.read_at = ui.frame;

	}

	if ( !( made.content.opened_to == made.content.folder ) ) {

		browsing_open_to ( root, made.content.folder, made.content.opened );
		made.content.opened_to = made.content.folder;
		made.content.tree_at = SHELL_NEVER;

	}

	if ( !( made.content.tree_root == root ) || ui.frame - made.content.tree_at >= CONTENT_REFRESH ) {

		browsing_tree ( root, made.content.opened, made.content.tree );
		made.content.tree_root = root;
		made.content.tree_at = ui.frame;

	}

}

stock::text workshop::views_content_bar ( shell& made, const stock::text& root, content_query& query ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "bar", made.look.space );

	ui.nodes [ bar ].inset = made.look.space;
	gui::size ( ui, bar, 0.0f, CONTENT_BAR );
	gui::align ( ui, bar, gui::node_align::CENTER );
	views_content_crumbs ( made, root );

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ bar ].id );
	bool tight = before && before->width < CONTENT_IMPORT_WIDE;

	if ( tight ? shell_icon_tool ( made, "Import", "content_import_pick", gui::glyph::ADD, gui::tone::TEXT ) : shell_tool ( made, "Import", "content_import_pick", gui::glyph::ADD, gui::tone::TEXT ) )
		shell_act ( made, "content_import_pick" );

	int32_t search = ui.nodes.count ( );
	stock::text typed;

	if ( gui::field_kept ( gui::text_field ( ui, "content search", made.content.search.get ( ), typed ) ) )
		made.content.search = typed;

	gui::field_hint ( ui, search, "Search" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );

	ui.nodes [ search ].want_width = tight ? CONTENT_SEARCH_TIGHT : before && before->width < CONTENT_DETAILS_WIDE ? CONTENT_SEARCH_NARROW : CONTENT_SEARCH_WIDTH;

	stock::text filter = ui.nodes [ search ].focused ? ui.editing : made.content.search;

	querying_parse ( filter, query );

	if ( !querying_empty ( query ) && query.wrong.empty ( ) && shell_icon_tool ( made, "Save search", "content_search_save", gui::glyph::PIN, gui::tone::NONE ) )
		shell_act ( made, action_line ( "content_search_save" ).text ( "name", filter ).text ( "query", filter ).truth ( "replace", true ) );

	gui::end ( ui );
	views_content_parcel ( made, root );

	return filter;

}

void workshop::views_content_refresh_marks ( shell& made, const stock::text& root, bool everywhere ) {

	const gui::context& ui = made.ui;
	stock::text last = made.log.empty ( ) ? stock::text ( ) : made.log.back ( );

	if ( ui.frame - made.content.labels_at >= CONTENT_REFRESH || !( last == made.content.log_last ) ) {

		labeling_read ( made.at->game->folder, made.content.labels );
		searching_read ( made.at->game->folder, made.content.saved );
		made.content.labels_at = ui.frame;
		made.content.log_last = last;

	}

	if ( everywhere && ( !( made.content.everything_root == root ) || ui.frame - made.content.everything_at >= CONTENT_REFRESH ) ) {

		querying_walk ( root, made.content.everything );
		made.content.everything_root = root;
		made.content.everything_at = ui.frame;

	}

}

bool workshop::views_content_drawn ( const listing_entry& one ) {

	return one.kind == listing_kind::PICTURE || one.kind == listing_kind::FILM || ( one.kind != listing_kind::FOLDER && graphics::glimpses_takes ( one.path ) );

}

float workshop::views_content_side ( int32_t size ) {

	const float sides [ BROWSING_TILES ] = { 44.0f, 72.0f, 112.0f };

	return sides [ stock::clamp ( size, 0, BROWSING_TILES - 1 ) ];

}

void workshop::views_content_sizes ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > options;
	int32_t picked = -1;
	int32_t at = ui.nodes.count ( );

	for ( int32_t i = 0; i < BROWSING_TILES; i++ )
		options.push ( stock::text ( browsing_tile_title ( i ) ) );

	if ( gui::choice ( ui, "tile size", browsing_tile_title ( made.content.tile_size ), options, picked ) && picked >= 0 && picked < BROWSING_TILES )
		shell_act ( made, action_line ( "content_tiles" ).text ( "size", browsing_tile_name ( picked ) ) );

	ui.nodes [ at ].want_width = CONTENT_SIZES_WIDTH;
	ui.nodes [ at ].want_height = CONTENT_DETAILS - 4.0f;
	ui.nodes [ at ].tip = stock::text ( "Tile size" );

}

stock::text workshop::views_content_tiles ( shell& made, const stock::text& root, const content_query& query, const stock::text& filter, bool everywhere, int32_t& shown ) {

	gui::context& ui = made.ui;
	const stock::list < listing_entry >& entries = everywhere ? made.content.everything : made.content.entries;
	int32_t files = gui::scroller ( ui, "tiles", 0.0f, made.look.space );
	stock::text opened;
	bool asked = ui.pointer.right && !ui.was_right && views_filing_over ( made, files );
	bool on_file = false;
	float side = views_content_side ( made.content.tile_size );

	shown = 0;
	gui::grid ( ui, "grid", stock::max ( CONTENT_TILE_LEAST, side + CONTENT_TILE_AROUND ), side + CONTENT_TILE_BELOW, made.look.space_small );

	for ( int32_t i = 0; i < entries.count ( ) && query.wrong.empty ( ); i++ ) {

		const listing_entry& one = entries [ i ];
		stock::text relative = querying_relative ( root, one.path );

		if ( !querying_empty ( query ) && !querying_matches ( query, one, everywhere ? relative : one.name, labeling_of ( made.content.labels, relative ), made.content.notes.find ( stock::path_normalize ( one.path ) ) ) )
			continue;

		if ( query.unused && !made.content.unused.has ( stock::path_normalize ( one.path ) ) )
			continue;

		int32_t place = ui.nodes.count ( );
		int32_t done = gui::tile ( ui, one.path.get ( ), one.name.get ( ), views_content_glyph ( one.kind ), made.content.picked == one.path, i, views_content_drawn ( one ) ? one.path.get ( ) : nullptr, side );

		if ( everywhere )
			ui.nodes [ place ].tip = relative;

		int32_t mark = gui::tile_icon ( ui, place );

		if ( mark >= 0 )
			views_content_tint ( ui, mark, one.path, one.kind );

		shown++;

		if ( done == TILE_PICKED )
			views_content_pick ( made, one.path, one.kind );

		if ( asked && !on_file && views_filing_over ( made, place ) ) {

			views_content_pick ( made, one.path, one.kind );
			views_filing_ask ( made, one.path, one.kind == listing_kind::FOLDER );
			on_file = true;

		}

		if ( ui.pointer.down && !ui.was_down && ui.nodes [ place ].hovered && one.kind != listing_kind::FOLDER ) {

			made.carrying = file_carry ( );
			made.carrying.path = one.path;
			made.carrying.from_x = ui.pointer.x;
			made.carrying.from_y = ui.pointer.y;

		}

		if ( done == TILE_OPENED && ( one.kind == listing_kind::FOLDER || !views_content_open_line ( one.path ).empty ( ) ) )
			opened = one.path;

	}

	gui::end ( ui );

	if ( !query.wrong.empty ( ) )
		gui::label ( ui, stock::text ( stock::writer ( ).add ( query.wrong [ 0 ] ).add ( " is not something to search by; use kind:picture, label:name, note:name, is:unused or in:here" ).get ( ) ).get ( ), gui::tone::TEXT_DIM );
	else if ( shown == 0 )
		gui::paragraph ( ui, filter.empty ( ) ? "This folder is empty" : "Nothing matches", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::grow ( ui, files, 1.0f );

	if ( asked && !on_file )
		views_filing_ask ( made, made.content.folder, true );

	return opened;

}

void workshop::views_content_pick ( shell& made, const stock::text& path, listing_kind kind ) {

	made.content.picked = path;
	made.tuning.path = kind == listing_kind::FOLDER ? stock::text ( ) : stock::path_normalize ( path );
	made.tuning.over = made.selected;
	made.tuning.read_for = stock::text ( );

}

stock::text workshop::views_content_opener ( const shell& made, const stock::text& path ) {

	bool typed = made.at && made.at->game && made.doc && made.doc->in;

	if ( typed && singles_type ( made.doc->in->types, querying_relative ( browsing_root ( *made.at->game ), path ) ) != TYPES_NONE )
		return action_line ( "object_show" ).text ( "path", path ).take ( );

	return views_content_open_line ( path );

}

stock::text workshop::views_content_opening ( const shell& made, const stock::text& path ) {

	stock::text line = views_content_opener ( made, path );

	return line.starts ( "content_look" ) && sheets_moves ( path ) ? stock::text ( action_line ( "entity_create_sheet" ).text ( "path", path ).take ( ) ) : line;

}

stock::text workshop::views_content_open_line ( const stock::text& path ) {

	listing_kind kind = listing_kind_of ( path, false );

	if ( path.ends ( ".scene" ) )
		return action_line ( "scene_open" ).text ( "path", path ).take ( );

	if ( kind == listing_kind::CODE )
		return action_line ( "code_edit" ).text ( "file", path ).take ( );

	if ( kind == listing_kind::REPLAY )
		return action_line ( "play_watch" ).text ( "path", path ).take ( );

	if ( kind == listing_kind::TABLE )
		return action_line ( "table_open" ).text ( "path", path ).take ( );

	if ( models::trees_is ( path ) )
		return action_line ( "tree_open" ).text ( "path", path ).take ( );

	if ( kind == listing_kind::MODEL )
		return action_line ( "entity_create_model" ).text ( "path", path ).take ( );

	if ( models::wires_is ( path ) )
		return action_line ( "graph_open" ).text ( "path", path ).take ( );

	if ( kind == listing_kind::MATERIAL )
		return action_line ( "material_open" ).text ( "path", path ).take ( );

	if ( path.ends ( ".ase" ) || path.ends ( ".aseprite" ) || path.ends ( ".gif" ) || image::atlas_ending ( stock::text ( path ) ) )
		return action_line ( "entity_create_sheet" ).text ( "path", path ).take ( );

	if ( path.ends ( TONE_EXTENSION ) )
		return action_line ( "tone_show" ).text ( "path", path ).take ( );

	if ( kind == listing_kind::SOUND && cutting_takes ( path ) )
		return action_line ( "sound_show" ).text ( "path", path ).take ( );

	if ( kind == listing_kind::SOUND && !path.ends ( SCORE_EXTENSION ) )
		return action_line ( "sound_try" ).text ( "path", path ).take ( );

	if ( path.ends ( ".psd" ) || path.ends ( ".psb" ) )
		return action_line ( "entity_create_layers" ).text ( "path", path ).take ( );

	if ( path.ends ( ".tmx" ) || path.ends ( ".tmj" ) || path.ends ( ".ldtk" ) )
		return action_line ( "entity_create_map" ).text ( "path", path ).take ( );

	if ( models::measures_kind ( path ) != models::measure_kind::NONE )
		return action_line ( "heights_add" ).text ( "picture", path ).truth ( "shown", true ).take ( );

	if ( kind == listing_kind::PROJECT )
		return action_line ( "project_open" ).text ( "path", path ).take ( );

	if ( looking_takes ( path ) )
		return action_line ( "content_look" ).text ( "path", path ).take ( );

	const char* editors [ ] [ 2 ] = { { ".machine", "machine_edit" }, { ".rig", "rig_edit" }, { ".rove", "rove_edit" }, { ".turned", "turned_open" }, { ".cels", "cels_show" }, { ".mind", "mind_edit" }, { ".deeds", "deeds_edit" }, { ".page", "page_edit" } };

	for ( const char* const* one : editors )
		if ( path.ends ( one [ 0 ] ) )
			return action_line ( one [ 1 ] ).text ( "path", path ).take ( );

	const char* written [ ] = { ".txt", ".md", ".mtl", ".cube", ".tsx", ".tsj", ".tx", ".tj", ".ldtkl", ".ragdoll", ".stances", ".xml", ".strings", ".style", ".lines", ".actions", ".game", ".ies", ".tiles", ".grains", ".cells" };

	for ( const char* one : written )
		if ( path.ends ( one ) )
			return action_line ( "code_edit" ).text ( "file", path ).take ( );

	return stock::text ( );

}

void workshop::views_content_crumbs ( shell& made, const stock::text& root ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > folders;
	stock::text at = made.content.folder;
	int32_t row = gui::row ( ui, "crumbs", 0.0f );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::grow ( ui, row, 1.0f );

	while ( stock::path_holds ( root, at ) ) {

		folders.push ( at );

		if ( at == root )
			break;

		at = stock::path_parent ( at );

	}

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ row ].id );
	int32_t first = views_content_crumbs_shown ( made, folders, before && before->width > 0.0f ? before->width : 1.0e9f ) - 1;

	if ( first < folders.count ( ) - 1 ) {

		int32_t more = ui.nodes.count ( );

		if ( gui::selectable ( ui, CONTENT_CRUMBS_MORE, false, folders.count ( ) ) )
			made.content.folder = folders [ first + 1 ];

		ui.nodes [ more ].ink = gui::tone::TEXT_DIM;
		ui.nodes [ more ].padding = made.look.space_small;
		ui.nodes [ more ].tip = stock::path_name ( folders [ first + 1 ] );
		gui::icon ( ui, "step", gui::glyph::RIGHT, PAINT_ARROW, gui::tone::TEXT_DIM, folders.count ( ) );

	}

	for ( int32_t i = first; i >= 0; i-- ) {

		stock::text name = stock::path_name ( folders [ i ] );

		if ( i == 0 ) {

			int32_t here = gui::label_name ( ui, name.get ( ), gui::tone::TEXT, i );

			ui.nodes [ here ].inset = made.look.space_small;
			ui.nodes [ here ].want_height = made.look.control_height;
			ui.nodes [ here ].shrink = 1.0f;
			gui::keep_start ( ui, here );

			break;

		}

		int32_t step = ui.nodes.count ( );

		if ( gui::selectable ( ui, name.get ( ), false, i ) )
			made.content.folder = folders [ i ];

		ui.nodes [ step ].ink = gui::tone::TEXT_DIM;
		ui.nodes [ step ].padding = made.look.space_small;
		gui::icon ( ui, "step", gui::glyph::RIGHT, PAINT_ARROW, gui::tone::TEXT_DIM, i );

	}

	gui::end ( ui );

}

int32_t workshop::views_content_crumbs_shown ( const shell& made, const stock::list < stock::text >& folders, float room ) {

	float around = made.look.space_small * 2.0f;
	float used = 0.0f;
	float tall = 0.0f;
	float more = 0.0f;
	int32_t shown = 0;

	gui::layout_text ( made.ui, CONTENT_CRUMBS_MORE, made.look.text, more, tall );
	more += around + PAINT_ARROW;

	for ( const stock::text& one : folders ) {

		float width = 0.0f;

		gui::layout_text ( made.ui, stock::path_name ( one ).get ( ), made.look.text, width, tall );
		used += width + around + ( shown > 0 ? PAINT_ARROW : 0.0f );

		if ( shown > 0 && used + ( shown + 1 < folders.count ( ) ? more : 0.0f ) > room )
			break;

		shown++;

	}

	return shown;

}

stock::text workshop::views_content_folders ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::scroller ( ui, "folders", 0.0f, made.look.space_small );
	bool started = ui.pointer.down && !ui.was_down;
	bool asked = ui.pointer.right && !ui.was_right && views_filing_over ( made, side );
	stock::text opened;

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ ui.nodes [ side ].parent ].id );

	ui.nodes [ side ].grow = 0.0f;
	ui.nodes [ side ].want_width = before && before->width < CONTENT_DETAILS_WIDE ? CONTENT_TREE_NARROW : CONTENT_TREE_WIDTH;

	for ( int32_t i = 0; i < made.content.saved.count ( ); i++ ) {

		const saved_search& one = made.content.saved [ i ];
		int32_t at = ui.nodes.count ( );
		int32_t done = gui::tree_row ( ui, one.name.get ( ), gui::glyph::SEARCH, 0, TREE_LEAF, made.content.search == one.query, CONTENT_SAVED_KEYS + i );

		ui.nodes [ at ].tip = one.query;

		if ( done == TREE_PICKED )
			shell_act ( made, action_line ( "content_search" ).text ( "name", one.name ) );

	}

	if ( !made.content.saved.empty ( ) ) {

		int32_t line = gui::column ( ui, "saved line" );

		ui.nodes [ line ].fill = gui::tone::BORDER;
		ui.nodes [ line ].want_height = 1.0f;
		gui::end ( ui );

	}

	for ( int32_t i = 0; i < made.content.tree.count ( ); i++ ) {

		const folder_row& one = made.content.tree [ i ];
		int32_t fold = !one.folder || !one.inner ? TREE_LEAF : one.open ? TREE_OPEN : TREE_CLOSED;
		bool picked = one.folder ? made.content.folder == one.path && made.content.picked.empty ( ) && made.content.search.empty ( ) : made.content.picked == one.path;
		int32_t at = ui.nodes.count ( );
		int32_t done = gui::tree_row ( ui, one.name.get ( ), one.folder ? gui::glyph::FOLDER : views_content_glyph ( one.kind ), one.depth, fold, picked, i );
		bool twice = started && ui.pointer.twice && at < ui.nodes.count ( ) && ui.nodes [ at ].hovered;

		views_content_tint ( ui, at, one.path, one.folder ? listing_kind::FOLDER : one.kind );

		if ( asked && views_filing_over ( made, at ) )
			views_filing_ask ( made, one.path, one.folder );

		if ( done == TREE_PICKED && one.folder ) {

			made.content.folder = one.path;
			made.content.picked = stock::text ( );

			if ( one.inner && !one.open && made.content.opened.find ( one.path ) < 0 ) {

				made.content.opened.push ( one.path );
				made.content.tree_at = SHELL_NEVER;

			}

		} else if ( done == TREE_PICKED ) {

			made.content.folder = stock::path_parent ( one.path );
			made.content.opened_to = made.content.folder;
			views_content_pick ( made, one.path, one.kind );

		}

		if ( twice && !one.folder && !views_content_open_line ( one.path ).empty ( ) )
			opened = one.path;

		if ( done == TREE_FOLDED && one.folder ) {

			int32_t place = made.content.opened.find ( one.path );

			if ( place >= 0 )
				made.content.opened.remove ( place );
			else
				made.content.opened.push ( one.path );

			made.content.tree_at = SHELL_NEVER;

		}

	}

	gui::end ( ui );

	return opened;

}

void workshop::views_content_parcel ( shell& made, const stock::text& root ) {

	gui::context& ui = made.ui;
	const parcel_clash held = made.parcel;
	stock::text name = stock::path_name ( held.path );
	stock::list < stock::text > files;
	stock::writer said;

	if ( held.path.empty ( ) )
		return;

	if ( held.count > 0 )
		said.number ( held.count ).add ( held.count == 1 ? " file in " : " files in " ).add ( name ).add ( held.count == 1 ? " differs from the game's own: " : " differ from the game's own, first " ).add ( held.first );
	else
		said.add ( name ).add ( " also holds " ).number ( held.code ).add ( held.code == 1 ? " code file, which was left out" : " code files, which were left out" );

	int32_t row = gui::row ( ui, "parcel", made.look.space );

	ui.nodes [ row ].inset = made.look.space;
	ui.nodes [ row ].fill = gui::tone::RAISED;
	gui::size ( ui, row, 0.0f, CONTENT_BAR );
	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t words = gui::label ( ui, said.get ( ) );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].want_width = 1.0f;
	ui.nodes [ words ].cut_end = true;
	ui.nodes [ words ].tip = held.path;
	files.push ( held.path );

	bool keep = held.count > 0 && gui::button ( ui, "Keep Mine" );
	int32_t place = ui.nodes.count ( );
	bool take = gui::button ( ui, held.count > 0 ? "Take Theirs" : "Bring Code" );

	ui.nodes [ place ].tip = stock::text ( held.count > 0 ? "The game's own copies go to .lathe/replaced" : "The editor builds and runs the game's code, so bring it only from someone you trust" );

	bool close = shell_icon_tool ( made, "Dismiss", "", gui::glyph::CLOSE, gui::tone::NONE );

	gui::end ( ui );

	if ( keep || take )
		content::intake_ask ( made.intake, root, files, held.folder.empty ( ) ? made.content.folder : held.folder, take && held.count > 0 ? content::import_clash::TAKE : content::import_clash::KEEP, take && held.count == 0 );

	if ( keep || take || close )
		made.parcel = parcel_clash ( );

}

void workshop::views_content_details ( shell& made, bool searching, int32_t found ) {

	gui::context& ui = made.ui;
	const listing_entry* picked = nullptr;

	for ( const listing_entry& one : made.content.entries )
		if ( one.path == made.content.picked )
			picked = &one;

	for ( int32_t i = 0; !picked && i < made.content.everything.count ( ); i++ )
		if ( made.content.everything [ i ].path == made.content.picked )
			picked = &made.content.everything [ i ];

	int32_t row = gui::row ( ui, "details", made.look.space );

	ui.nodes [ row ].inset = made.look.space + made.look.space_small;
	ui.nodes [ row ].fill = gui::tone::RAISED;
	gui::size ( ui, row, 0.0f, CONTENT_DETAILS );
	gui::align ( ui, row, gui::node_align::CENTER );

	if ( !picked ) {

		int32_t count = searching ? found : made.content.entries.count ( );
		int32_t said = gui::label ( ui, stock::text ( stock::writer ( ).number ( count ).add ( searching ? " found" : count == 1 ? " item" : " items" ).get ( ) ).get ( ), gui::tone::TEXT_DIM );

		gui::grow ( ui, said, 1.0f );
		views_content_sizes ( made );
		gui::end ( ui );

		return;

	}

	gui::label_name ( ui, picked->name.get ( ) );
	gui::label ( ui, listing_kind_name ( picked->kind ), gui::tone::TEXT_DIM );

	if ( picked->kind != listing_kind::FOLDER )
		gui::label ( ui, stock::text ( stock::writer ( ).bytes ( picked->size ).get ( ) ).get ( ), gui::tone::TEXT_DIM );

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ row ].id );
	bool narrow = before && before->width < CONTENT_DETAILS_WIDE;

	if ( !narrow ) {

		stock::text whole = made.at && made.at->game ? querying_relative ( browsing_root ( *made.at->game ), picked->path ) : picked->path;
		int32_t path = gui::label ( ui, whole.get ( ), gui::tone::TEXT_DIM );

		gui::grow ( ui, path, 1.0f );
		gui::keep_end ( ui, path );
		ui.nodes [ path ].tip = picked->path;

	}

	if ( made.at && made.at->game && shell_icon_tool ( made, "Export", "content_export", gui::glyph::SAVE, gui::tone::NONE ) )
		made.export_asked = true;

	if ( made.at && made.at->game && picked->kind == listing_kind::PICTURE && models::swatches_name ( picked->path ).role != models::swatch_role::NONE && shell_icon_tool ( made, "Make material from this and its other pictures", "material_gather", views_content_glyph ( listing_kind::MATERIAL ), gui::tone::NONE ) )
		shell_act ( made, action_line ( "material_gather" ).text ( "path", picked->path ) );

	if ( picked->kind != listing_kind::FOLDER && made.at && made.at->game ) {

		stock::text relative = querying_relative ( browsing_root ( *made.at->game ), picked->path );
		const stock::list < stock::text >* labels = labeling_of ( made.content.labels, relative );
		stock::text shown = labels ? labeling_join ( *labels ) : stock::text ( );
		stock::text typed;

		if ( !narrow )
			gui::label ( ui, "Labels", gui::tone::TEXT_DIM );

		int32_t field = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "labels", shown.get ( ), typed ) ) && !( typed == shown ) )
			shell_act ( made, action_line ( "content_label" ).text ( "path", relative ).text ( "labels", typed ) );

		gui::field_hint ( ui, field, "Add labels" );
		ui.nodes [ field ].want_width = narrow ? 0.0f : CONTENT_LABELS_WIDTH;
		ui.nodes [ field ].grow = narrow ? 1.0f : 0.0f;
		ui.nodes [ field ].want_height = CONTENT_DETAILS - 4.0f;

	} else if ( narrow ) {

		gui::grow ( ui, gui::row ( ui, "rest" ), 1.0f );
		gui::end ( ui );

	}

	views_content_sizes ( made );
	gui::end ( ui );

}

bool workshop::views_content_mark ( const stock::text& path, listing_kind kind, gui::glyph& shape, float* color ) {

	const float folder [ 3 ] = { 0.84f, 0.69f, 0.36f };
	const float source [ 3 ] = { 0.36f, 0.58f, 0.96f };
	const float cpp [ 3 ] = { 0.0f, 0.349f, 0.612f };
	const float header [ 3 ] = { 0.66f, 0.47f, 0.92f };
	const float shader [ 3 ] = { 0.33f, 0.76f, 0.55f };
	const float scene [ 3 ] = { 0.95f, 0.6f, 0.27f };
	const float picture [ 3 ] = { 0.25f, 0.72f, 0.77f };
	const float sound [ 3 ] = { 0.91f, 0.47f, 0.62f };
	const float solid [ 3 ] = { 0.93f, 0.52f, 0.33f };
	const float level [ 3 ] = { 0.55f, 0.74f, 0.33f };
	const float* tint = nullptr;

	shape = views_content_glyph ( kind );

	if ( kind == listing_kind::FOLDER ) {

		tint = folder;

	} else if ( kind == listing_kind::MODEL || kind == listing_kind::MATERIAL ) {

		tint = solid;

	} else if ( kind == listing_kind::MAP || kind == listing_kind::TABLE ) {

		tint = level;

	} else if ( kind == listing_kind::CODE && ( path.ends ( ".h" ) || path.ends ( ".hpp" ) ) ) {

		shape = gui::glyph::HEADER;
		tint = header;

	} else if ( kind == listing_kind::CODE && path.ends ( ".shade" ) ) {

		shape = gui::glyph::SHADER;
		tint = shader;

	} else if ( kind == listing_kind::CODE ) {

		shape = gui::glyph::SOURCE;
		tint = cpp;

	} else if ( kind == listing_kind::SCENE || kind == listing_kind::PATTERN ) {

		tint = scene;

	} else if ( kind == listing_kind::PICTURE || kind == listing_kind::FILM ) {

		tint = picture;

	} else if ( kind == listing_kind::SOUND ) {

		tint = sound;

	} else if ( kind == listing_kind::PROJECT || kind == listing_kind::GAME ) {

		tint = source;

	} else if ( kind == listing_kind::OTHER && ( path.ends ( ".md" ) || path.ends ( ".txt" ) || path.ends ( ".lines" ) || image::atlas_ending ( path ) ) ) {

		shape = gui::glyph::TEXT_FILE;

	}

	if ( !tint )
		return false;

	color [ 0 ] = tint [ 0 ];
	color [ 1 ] = tint [ 1 ];
	color [ 2 ] = tint [ 2 ];
	color [ 3 ] = 1.0f;

	return true;

}

void workshop::views_content_tint ( gui::context& ui, int32_t at, const stock::text& path, listing_kind kind ) {

	gui::glyph shape = gui::glyph::FILE;
	float color [ 4 ] = { };
	bool tinted = views_content_mark ( path, kind, shape, color );

	if ( at < 0 || at >= ui.nodes.count ( ) )
		return;

	gui::node& one = ui.nodes [ at ];

	one.shape = shape;
	one.tinted = tinted;

	for ( int32_t i = 0; i < 4; i++ )
		one.color [ i ] = color [ i ];

}

gui::glyph workshop::views_content_glyph ( listing_kind kind ) {

	gui::glyph shapes [ LISTING_KINDS ] = { gui::glyph::FOLDER, gui::glyph::GAME, gui::glyph::SCENE, gui::glyph::CODE, gui::glyph::PICTURE, gui::glyph::SOUND, gui::glyph::LIST, gui::glyph::REPLAY, gui::glyph::LIST, gui::glyph::GAME, gui::glyph::SCENE, gui::glyph::FILE, gui::glyph::BOX, gui::glyph::PLANE, gui::glyph::SPHERE, gui::glyph::LIST, gui::glyph::PICTURE };
	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < LISTING_KINDS ? shapes [ at ] : gui::glyph::FILE;

}
#include "workshop/views/filing/filing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/querying/querying.h"
#include "workshop/scening/scening.h"
#include "workshop/singles/singles.h"
#include "workshop/sketching/sketching.h"
#include "workshop/views/content/content.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/menu/menu.h"
#include "gui/layout/layout.h"
#include "world/lines/lines.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"

void workshop::views_filing_ask ( shell& made, const stock::text& path, bool folder ) {

	file_menu& menu = made.content.files;

	menu = file_menu ( );
	menu.path = path;
	menu.folder = folder;
	menu.open = true;
	menu.x = made.ui.pointer.x;
	menu.y = made.ui.pointer.y;

}

bool workshop::views_filing_over ( const shell& made, int32_t at ) {

	const gui::context& ui = made.ui;
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	return before && !gui::nodes_over_block ( ui ) && ui.pointer.x >= before->x && ui.pointer.x < before->x + before->width && ui.pointer.y >= before->y && ui.pointer.y < before->y + before->height;

}

void workshop::views_filing_menu ( shell& made ) {

	const filing_row rows [ FILING_ROWS ] = {
		{ filing_act::OPEN, "Open", "", gui::glyph::BLANK },
		{ filing_act::BESIDE, "Open beside this scene", "", gui::glyph::SCENE },
		{ filing_act::PLACE, "Place inside this scene", "", gui::glyph::BRING },
		{ filing_act::NEW_CODE, "New code", "", gui::glyph::CODE, true },
		{ filing_act::NEW_OBJECT, "New data object", "", gui::glyph::INSPECTOR },
		{ filing_act::NEW_FILE, "New file", "", gui::glyph::FILE },
		{ filing_act::NEW_FOLDER, "New folder", "", gui::glyph::FOLDER },
		{ filing_act::RENAME, "Rename", "F2", gui::glyph::RENAME, true },
		{ filing_act::DUPLICATE, "Duplicate", "Ctrl+D", gui::glyph::BLANK },
		{ filing_act::AGAIN, "Import again", "", gui::glyph::BLANK },
		{ filing_act::REMOVE, "Delete", "Delete", gui::glyph::BLANK },
		{ filing_act::RESTORE, "Restore deleted file", "", gui::glyph::BLANK },
		{ filing_act::SHOW, "Show its folder", "", gui::glyph::BLANK, true },
		{ filing_act::LINK, "Copy link", "", gui::glyph::LINK }
	};
	gui::context& ui = made.ui;
	file_menu& menu = made.content.files;

	if ( !menu.open )
		return;

	bool pressed = ( ui.pointer.down && !ui.was_down ) || ( ui.pointer.right && !ui.was_right );

	if ( !made.at || !made.at->game || ui.keys.escape || ( menu.shown && pressed && !gui::nodes_over_block ( ui ) ) ) {

		menu = file_menu ( );

		return;

	}

	float height = static_cast < float > ( FILING_ROWS ) * made.look.control_height + made.look.space_small * 8.0f + 3.0f;
	gui::block room = gui::nodes_area ( ui, menu.x, menu.y );
	float x = stock::max ( room.x + made.look.space_small, stock::min ( menu.x, room.x + room.width - FILING_WIDTH - made.look.space ) );
	float y = stock::max ( room.y + made.look.space_small, stock::min ( menu.y, room.y + room.height - height - made.look.space_small ) );
	int32_t picked = -1;
	int32_t box = gui::overlay ( ui, "file menu", x, y, 0.0f, 0.0f, gui::tone::RAISED );

	menu.shown = true;
	ui.nodes [ box ].padding = made.look.space_small;
	gui::blocking ( ui, box );
	gui::size ( ui, gui::column ( ui, "least" ), FILING_WIDTH, 0.0f );
	gui::end ( ui );

	for ( int32_t i = 0; i < FILING_ROWS; i++ ) {

		if ( rows [ i ].first ) {

			int32_t line = gui::column ( ui, rows [ i ].words );

			gui::size ( ui, line, 0.0f, 1.0f );
			ui.nodes [ line ].fill = gui::tone::BORDER;
			gui::end ( ui );

		}

		int32_t at = ui.nodes.count ( );

		if ( gui::menu_item ( ui, rows [ i ].words, rows [ i ].words, rows [ i ].keys, views_filing_ready ( made, rows [ i ].act ), i ) )
			picked = i;

		gui::with_icon ( ui, at, rows [ i ].shape );

	}

	gui::end ( ui );

	if ( picked < 0 )
		return;

	menu.open = false;
	menu.shown = false;
	views_filing_run ( made, rows [ picked ].act );

}

bool workshop::views_filing_ready ( const shell& made, filing_act act ) {

	const file_menu& menu = made.content.files;
	bool root = menu.path == browsing_root ( *made.at->game );

	if ( act == filing_act::NEW_FILE || act == filing_act::NEW_FOLDER || act == filing_act::SHOW )
		return true;

	if ( act == filing_act::BESIDE )
		return !menu.folder && menu.path.ends ( ".scene" ) && made.doc && !made.play.playing && scening_find ( *made.doc, stock::path_normalize ( menu.path ) ) == SCENE_NONE;

	if ( act == filing_act::PLACE )
		return !menu.folder && menu.path.ends ( ".scene" ) && made.doc && !made.play.playing && scening_find ( *made.doc, stock::path_normalize ( menu.path ) ) != journal_into ( *made.doc );

	if ( act == filing_act::NEW_CODE )
		return !made.at->game->module.empty ( );

	if ( act == filing_act::NEW_OBJECT )
		return !views_filing_object ( made ).empty ( );

	if ( act == filing_act::OPEN )
		return menu.folder || !views_content_opener ( made, menu.path ).empty ( );

	if ( act == filing_act::DUPLICATE || act == filing_act::AGAIN || act == filing_act::LINK )
		return !menu.folder;

	return !made.play.playing && ( act == filing_act::RESTORE || !root );

}

stock::text workshop::views_filing_object ( const shell& made ) {

	const file_menu& menu = made.content.files;
	stock::text inside;

	if ( !made.doc || !made.doc->in )
		return stock::text ( );

	const world::type_registry& types = made.doc->in->types;
	int32_t type = singles_home ( types, querying_relative ( browsing_root ( *made.at->game ), menu.folder ? menu.path : stock::path_parent ( menu.path ) ), inside );

	return type == TYPES_NONE ? stock::text ( ) : action_line ( "object_create" ).text ( "type", types.types [ type ].name ).text ( "name", inside ).take ( );

}

void workshop::views_filing_run ( shell& made, filing_act act ) {

	file_menu& menu = made.content.files;
	const stock::text path = menu.path;
	const stock::text into = menu.folder ? path : stock::path_parent ( path );

	if ( act == filing_act::RENAME || act == filing_act::NEW_CODE || act == filing_act::NEW_FILE || act == filing_act::NEW_FOLDER ) {

		menu.typing = static_cast < int32_t > ( act );
		menu.typed_for = act == filing_act::RENAME ? path : into;
		menu.focus = true;

		return;

	}

	if ( act == filing_act::OPEN && !menu.folder )
		shell_act ( made, views_content_opening ( made, path ).get ( ) );
	else if ( act == filing_act::BESIDE )
		shell_act ( made, action_line ( "scene_beside_open" ).text ( "path", path ) );
	else if ( act == filing_act::PLACE )
		shell_act ( made, action_line ( "entity_place" ).text ( "path", path ) );
	else if ( act == filing_act::OPEN || act == filing_act::SHOW )
		shell_act ( made, action_line ( "content_show" ).text ( "folder", act == filing_act::OPEN ? path : into ) );
	else if ( act == filing_act::LINK )
		shell_act ( made, action_line ( "link_copy" ).text ( "path", path ) );
	else if ( act == filing_act::DUPLICATE )
		shell_act ( made, action_line ( "content_duplicate" ).text ( "path", path ) );
	else if ( act == filing_act::AGAIN )
		shell_act ( made, action_line ( "content_again" ).text ( "files", path ) );
	else if ( act == filing_act::REMOVE )
		shell_act ( made, action_line ( "content_delete" ).text ( "path", path ) );
	else if ( act == filing_act::RESTORE )
		shell_act ( made, "content_restore" );
	else if ( act == filing_act::NEW_OBJECT )
		shell_act ( made, views_filing_object ( made ).get ( ) );

	made.content.read_at = SHELL_NEVER;
	made.content.tree_at = SHELL_NEVER;
	made.content.everything_at = SHELL_NEVER;

}

bool workshop::views_filing_shortcut ( shell& made, const char* chord ) {

	filing_act act = stock::equal ( chord, "F2" ) ? filing_act::RENAME : stock::equal ( chord, "Delete" ) ? filing_act::REMOVE : filing_act::DUPLICATE;

	if ( !made.at || !made.at->game || made.content.picked.empty ( ) || made.ui.frame - made.content.over_at > 1 )
		return false;

	if ( act == filing_act::DUPLICATE && !stock::equal ( chord, "Ctrl+D" ) )
		return false;

	made.content.files = file_menu ( );
	made.content.files.path = made.content.picked;
	made.content.files.folder = os::file_is_folder ( made.content.picked );

	if ( views_filing_ready ( made, act ) )
		views_filing_run ( made, act );

	return true;

}

const char* workshop::views_filing_label ( filing_act act ) {

	if ( act == filing_act::RENAME )
		return "New name";

	if ( act == filing_act::NEW_CODE )
		return "New code";

	return act == filing_act::NEW_FOLDER ? "New folder" : "New file";

}

void workshop::views_filing_name ( shell& made ) {

	gui::context& ui = made.ui;
	file_menu& menu = made.content.files;

	if ( menu.typed_for.empty ( ) )
		return;

	filing_act act = static_cast < filing_act > ( menu.typing );
	stock::text shown = act == filing_act::RENAME ? stock::path_name ( menu.typed_for ) : stock::text ( );
	stock::text typed;
	int32_t row = gui::row ( ui, "file name", made.look.space );

	ui.nodes [ row ].inset = made.look.space;
	ui.nodes [ row ].fill = gui::tone::RAISED;
	gui::size ( ui, row, 0.0f, FILING_BAR );
	gui::align ( ui, row, gui::node_align::CENTER );
	gui::label ( ui, views_filing_label ( act ) );

	if ( act == filing_act::NEW_CODE ) {

		stock::list < stock::text > kinds;
		int32_t picked = menu.sketch;
		int32_t box = ui.nodes.count ( );

		sketching_titles ( kinds );

		if ( gui::choice ( ui, "code kind", kinds [ menu.sketch ].get ( ), kinds, picked ) && picked >= 0 ) {

			menu.sketch = picked;
			menu.focus = true;

		}

		ui.nodes [ box ].want_width = FILING_KIND_WIDTH;
		gui::tip ( ui, box, sketching_rows [ menu.sketch ].about );

	}

	int32_t place = ui.nodes.count ( );
	bool kept = gui::field_kept ( gui::text_field ( ui, "file name typed", shown.get ( ), typed ) );

	gui::field_hint ( ui, place, act == filing_act::NEW_FOLDER ? "Name" : act == filing_act::NEW_CODE ? "Name in code, such as guard" : "Name with its ending, such as rules.cpp" );
	gui::grow ( ui, place, 1.0f );

	if ( menu.focus ) {

		ui.focus = ui.nodes [ place ].id;
		ui.editing = shown;
		ui.caret = shown.size ( );
		menu.focus = false;

	}

	stock::text held = ui.focus == ui.nodes [ place ].id ? ui.editing : typed;
	bool done = gui::button ( ui, act == filing_act::RENAME ? "Rename" : "Create" );
	bool away = gui::button ( ui, "Cancel" ) || ui.keys.escape;

	gui::end ( ui );

	if ( away )
		menu = file_menu ( );
	else if ( done || ( kept && ui.keys.enter ) )
		views_filing_done ( made, kept ? typed : held );

}

void workshop::views_filing_done ( shell& made, const stock::text& typed ) {

	const file_menu menu = made.content.files;
	filing_act act = static_cast < filing_act > ( menu.typing );

	if ( typed.empty ( ) )
		return;

	stock::text why;

	if ( act == filing_act::NEW_CODE && !sketching_name_fits ( typed, why ) ) {

		made.status = why;
		made.content.files.focus = true;

		return;

	}

	made.content.files = file_menu ( );

	if ( act == filing_act::NEW_CODE ) {

		stock::text module = stock::path_normalize ( project_path ( *made.at->game, made.at->game->module ) );
		stock::text into = stock::path_normalize ( menu.typed_for );
		action_line line ( "code_new" );

		line.text ( "kind", stock::text ( sketching_rows [ menu.sketch ].key ) ).text ( "name", typed );

		if ( stock::path_holds ( module, into ) )
			line.text ( "folder", into );

		action_result done = shell_act ( made, line.take ( ).get ( ) );

		if ( done.fine )
			shell_act ( made, action_line ( "code_edit" ).text ( "file", done.value ) );

	} else if ( act == filing_act::RENAME )
		shell_act ( made, action_line ( "content_rename" ).text ( "path", menu.typed_for ).text ( "name", typed ) );
	else
		shell_act ( made, action_line ( act == filing_act::NEW_FOLDER ? "content_folder" : "content_new" ).text ( "path", stock::path_join ( menu.typed_for, typed ) ) );

	made.content.read_at = SHELL_NEVER;
	made.content.tree_at = SHELL_NEVER;
	made.content.everything_at = SHELL_NEVER;

}
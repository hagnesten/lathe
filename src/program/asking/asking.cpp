#include "program/asking/asking.h"
#include "code/build/driver/driver.h"
#include "graphics/offscreen/offscreen.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/window/dialogs/dialogs.h"
#include "os/files/files/files.h"
#include "gpu/pipelines/pipelines.h"
#include "world/assets/assets.h"
#include "world/lines/lines.h"
#include "workshop/calling/calling.h"
#include "workshop/browsing/browsing.h"
#include "workshop/exchanging/exchanging.h"
#include "workshop/keying/keying.h"
#include "workshop/parcels/parcels.h"
#include "content/parcels/parcels.h"
#include "workshop/querying/querying.h"
#include "workshop/views/motion/motion.h"
#include "os/window/cursors/cursors.h"
#include "os/window/clipboard/clipboard.h"
#include "workshop/introducing/introducing.h"
#include "workshop/makers/makers.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void program::editing_export_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text root = workshop::browsing_root ( state.opened );
	stock::text folder = stock::path_join ( root, PARCELS_FOLDER );

	made.export_asked = false;

	if ( os::dialog_supported ( ) && ( !shown || !os::dialog_pick_folder ( shown, "Pick the folder to export to", os::file_is_folder ( folder ) ? folder : root, folder ) ) )
		return;

	workshop::shell_act ( made, stock::writer ( ).add ( "content_export files=" ).add ( workshop::actions_quoted ( workshop::querying_relative ( root, made.content.picked ) ) ).add ( " to=" ).add ( workshop::actions_quoted ( content::parcels_name ( folder, made.content.picked ) ) ).get ( ) );

}

void program::editing_ship_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	bool since = made.ship_browse_asked == workshop::ship_browse::SINCE;
	bool part = made.ship_browse_asked == workshop::ship_browse::PART;
	stock::text root = part && state.at.game ? stock::path_normalize ( workshop::browsing_root ( *state.at.game ) ) : stock::text ( );
	stock::text& field = since ? made.ship_since : made.ship_folder;
	stock::text start = part ? root : field.empty ( ) ? state.opened.folder : code::build_absolute ( field );
	stock::text picked;

	made.ship_browse_asked = workshop::ship_browse::NONE;

	if ( !os::dialog_supported ( ) ) {

		workshop::shell_say ( made, "type the path in the field; there is no folder dialog here" );

		return;

	}

	const char* title = part ? "Pick the folder of the part" : since ? "Pick the folder of an earlier ship" : "Pick the folder to ship to";

	if ( !shown || !os::dialog_pick_folder ( shown, title, start, picked ) )
		return;

	if ( !part ) {

		field = picked;

		return;

	}

	stock::text inside;

	if ( !stock::path_within ( stock::path_normalize ( picked ), root, inside ) )
		workshop::shell_say ( made, "pick a folder inside the game's folder" );
	else
		workshop::shell_act ( made, stock::writer ( ).add ( "part_set folder=" ).add ( workshop::actions_quoted ( inside ) ).add ( made.ship_part.empty ( ) ? "" : " was=" ).add ( made.ship_part ).get ( ) );

}

void program::editing_body_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	world::entity one = workshop::views_motion_figure ( made );
	stock::text relative;

	made.animation.body_browse = false;

	if ( one.valid ( ) && editing_pick_inside ( state, made, shown, "Pick a model to borrow clips from", "Models", content::kinds_patterns_of ( content::asset_kind::MODEL ).get ( ), relative ) )
		workshop::shell_act ( made, workshop::action_line ( "body_borrow" ).entity ( "id", world::scene_key ( *made.doc->in, one ) ).text ( "path", relative ) );

}

void program::editing_outfit_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text slot = made.animation.outfit_browse;
	stock::text relative;

	made.animation.outfit_browse = stock::text ( );

	if ( editing_pick_inside ( state, made, shown, "Pick a model to wear", "Models", content::kinds_patterns_of ( content::asset_kind::MODEL ).get ( ), relative ) )
		workshop::shell_act ( made, workshop::action_line ( "outfit_piece" ).entity ( "id", made.selected ).text ( "slot", slot ).text ( "model", relative ) );

}

void program::editing_mixer_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text line = made.mixing.browse;
	stock::text relative;

	made.mixing.browse = stock::text ( );

	if ( editing_pick_inside ( state, made, shown, "Pick a sound", "Sounds", EDITING_SOUNDS, relative ) )
		workshop::shell_act ( made, stock::writer ( ).add ( line ).add ( workshop::actions_quoted ( relative ) ).get ( ) );

}

void program::editing_rule_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text line = made.tuning.browse;
	stock::text home = stock::path_normalize ( stock::path_parent ( made.tuning.path ) );
	stock::text picked;
	stock::text relative;

	made.tuning.browse = stock::text ( );

	if ( !state.at.game )
		return;

	if ( !os::dialog_supported ( ) ) {

		workshop::shell_say ( made, "type the folder in the field; there is no folder dialog here" );

		return;

	}

	if ( !shown || !os::dialog_pick_folder ( shown, "Pick the folder these files go to", home, picked ) )
		return;

	if ( stock::path_within ( stock::path_normalize ( picked ), home, relative ) )
		workshop::shell_act ( made, stock::writer ( ).add ( line ).add ( " with=" ).add ( workshop::actions_quoted ( relative ) ).get ( ) );
	else
		workshop::shell_say ( made, "pick a folder inside the one the rule is in" );

}

void program::editing_turned_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text field = made.turning.browse;
	stock::text relative;

	made.turning.browse = stock::text ( );

	bool sheet = field == "sheet";
	bool model = field == "model";
	const char* title = sheet ? "Pick a turned sheet" : model ? "Pick a model" : "Pick a palette picture";
	const char* kinds = sheet ? "Turned sheets" : model ? "Models" : "Pictures";
	stock::text pattern = sheet ? stock::text ( "*.turned" ) : content::kinds_patterns_of ( model ? content::asset_kind::MODEL : content::asset_kind::PICTURE );

	if ( !editing_pick_inside ( state, made, shown, title, kinds, pattern.get ( ), relative ) )
		return;

	if ( sheet )
		made.turning.path = relative;
	else if ( model )
		made.turning.model = relative;
	else
		made.turning.palette = relative;

}

void program::editing_material_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text field = made.surfacing.browse;
	stock::text relative;
	stock::writer line;
	bool material = field == "path" || field == "from" || ( field.starts ( "layer" ) && field != "layers" );
	bool shading = field == "shading" || field == "moving";
	bool code = field == "code" || shading;
	const char* title = material ? "Pick a material" : code ? "Pick the code" : "Pick a picture";
	const char* kinds = material ? "Materials" : shading ? "Shader code" : code ? "Shader code and graphs" : "Pictures and films";
	stock::text pattern = material ? stock::text ( "*.material" ) : shading ? stock::text ( "*.shade" ) : code ? stock::text ( "*.shade;*.wires" ) : content::kinds_patterns_of ( content::asset_kind::PICTURE, content::asset_kind::FILM );

	made.surfacing.browse = stock::text ( );

	if ( !editing_pick_inside ( state, made, shown, title, kinds, pattern.get ( ), relative ) )
		return;

	if ( field == "path" )
		line.add ( "material_open path=" ).add ( workshop::actions_quoted ( relative ) );
	else if ( field == "from" )
		line.add ( "material_from path=" ).add ( workshop::actions_quoted ( made.surfacing.path ) ).add ( " from=" ).add ( workshop::actions_quoted ( relative ) );
	else if ( code && !shading )
		line.add ( "material_code path=" ).add ( workshop::actions_quoted ( made.surfacing.path ) ).add ( " value=" ).add ( workshop::actions_quoted ( relative ) );
	else
		line.add ( models::material_field_find ( field.get ( ) ) >= 0 ? "material_set path=" : "material_knob path=" ).add ( workshop::actions_quoted ( made.surfacing.path ) ).add ( models::material_field_find ( field.get ( ) ) >= 0 ? " field=" : " name=" ).add ( field ).add ( " value=" ).add ( workshop::actions_quoted ( relative ) );

	workshop::shell_act ( made, line.get ( ) );

}

void program::editing_tiles_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	uint32_t tile = made.sheet_cut.browse;
	stock::text relative;

	made.sheet_cut.browse = 0;

	if ( editing_pick_inside ( state, made, shown, "Pick a pattern", "Patterns", "*.pattern", relative ) )
		workshop::shell_act ( made, workshop::action_line ( "tiles_place" ).entity ( "id", made.selected ).number ( "tile", tile ).text ( "pattern", relative ) );

}

void program::editing_tree_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text field = made.planting.browse;
	stock::text relative;
	bool tree = field == "path";

	made.planting.browse = stock::text ( );

	if ( !editing_pick_inside ( state, made, shown, tree ? "Pick a tree" : "Pick a picture", tree ? "Trees" : "Pictures", tree ? "*.tree" : content::kinds_patterns_of ( content::asset_kind::PICTURE ).get ( ), relative ) )
		return;

	if ( tree )
		workshop::shell_act ( made, workshop::action_line ( "tree_open" ).text ( "path", relative ) );
	else
		workshop::shell_act ( made, workshop::action_line ( "tree_set" ).text ( "path", made.planting.path ).text ( "field", field ).text ( "value", stock::path_join ( workshop::browsing_root ( *state.at.game ), relative ) ) );

}

void program::editing_graph_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text part = made.graphing.browse;
	stock::text relative;
	stock::writer line;
	const models::wire_node* node = models::wires_find ( made.graphing.graph, made.graphing.picked );
	bool code = part == "file" && node && node->kind == "function";
	bool graph = !( part == "picture" ) && !code;

	made.graphing.browse = stock::text ( );

	if ( !editing_pick_inside ( state, made, shown, graph ? "Pick a material graph" : code ? "Pick shader code" : "Pick a picture", graph ? "Material graphs" : code ? "Shader code" : "Pictures and films", graph ? "*.wires" : code ? "*.shade" : content::kinds_patterns_of ( content::asset_kind::PICTURE, content::asset_kind::FILM ).get ( ), relative ) )
		return;

	if ( part == "path" )
		line.add ( "graph_open path=" );
	else
		line.add ( "graph_set path=" ).add ( workshop::actions_quoted ( made.graphing.path ) ).add ( " node=" ).natural ( made.graphing.picked ).add ( " part=" ).add ( part ).add ( " value=" );

	workshop::shell_act ( made, line.add ( workshop::actions_quoted ( relative ) ).get ( ) );

}

void program::editing_maker_browse ( workshop::shell& made, os::window* shown, const stock::text& kind ) {

	stock::list < stock::text > picked;

	if ( !os::dialog_supported ( ) )
		workshop::shell_say ( made, "type the path in the field; there is no file dialog here" );
	else if ( shown && os::dialog_pick ( shown, "Pick the program", stock::text ( ), "Programs", MAKERS_PROGRAMS, false, picked ) )
		workshop::shell_act ( made, workshop::action_line ( "program_set" ).text ( "kind", kind ).text ( "path", stock::path_normalize ( picked [ 0 ] ) ) );

}

void program::editing_keys_browse ( workshop::shell& made, os::window* shown, bool import ) {

	stock::list < stock::text > picked;
	stock::text folder;

	if ( !shown || !os::dialog_supported ( ) ) {

		made.console_wants = stock::text ( import ? "shortcut_import path=" : "shortcut_export path=" );
		workshop::shell_show ( made, workshop::dock_view::CONSOLE );

		return;

	}

	if ( import ) {

		if ( os::dialog_pick ( shown, "Import shortcuts", folder, "Shortcuts", "*.lines", false, picked ) && !picked.empty ( ) )
			workshop::shell_act ( made, workshop::action_line ( "shortcut_import" ).text ( "path", picked [ 0 ] ) );

		return;

	}

	if ( os::dialog_pick_folder ( shown, "Pick the folder to export the shortcuts to", folder, folder ) )
		workshop::shell_act ( made, workshop::action_line ( "shortcut_export" ).text ( "path", folder ) );

}

void program::editing_texts_browse ( workshop::shell& made, os::window* shown, const stock::text& wanted ) {

	stock::list < stock::text > picked;
	stock::text folder;
	bool import = wanted == "import";

	if ( !shown || !os::dialog_supported ( ) ) {

		made.console_wants = stock::text ( import ? "strings_import path=" : "strings_export path=" );
		workshop::shell_show ( made, workshop::dock_view::CONSOLE );

		return;

	}

	if ( import ) {

		if ( os::dialog_pick ( shown, "Import texts", folder, "Translations", "*.po;*.xliff;*.xlf;*.csv", false, picked ) && !picked.empty ( ) )
			workshop::shell_act ( made, workshop::action_line ( "strings_import" ).text ( "path", picked [ 0 ] ) );

		return;

	}

	int32_t dot = wanted.find ( "." );

	if ( dot >= 0 && os::dialog_pick_folder ( shown, "Pick the folder to export the texts to", folder, folder ) )
		workshop::shell_act ( made, workshop::action_line ( "strings_export" ).text ( "path", stock::path_join ( folder, wanted ) ).text ( "language", wanted.part ( 0, dot ) ) );

}

void program::editing_settings_browse ( doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text field = made.settings_browse;
	stock::list < stock::text > picked;
	stock::text chosen;
	stock::text relative;

	made.settings_browse = stock::text ( );

	if ( field.starts ( MAKERS_BROWSE ) ) {

		editing_maker_browse ( made, shown, field.part ( stock::length ( MAKERS_BROWSE ), field.size ( ) - stock::length ( MAKERS_BROWSE ) ) );

		return;

	}

	if ( field.starts ( KEYING_BROWSE ) ) {

		editing_keys_browse ( made, shown, field == KEYING_BROWSE "import" );

		return;

	}

	if ( field.starts ( EXCHANGING_BROWSE ) ) {

		editing_texts_browse ( made, shown, field.part ( stock::length ( EXCHANGING_BROWSE ), field.size ( ) - stock::length ( EXCHANGING_BROWSE ) ) );

		return;

	}

	if ( !state.at.game )
		return;

	if ( !os::dialog_supported ( ) ) {

		workshop::shell_say ( made, "type the path in the field; there is no file dialog here" );

		return;

	}

	if ( field.starts ( INTRODUCING_BROWSE ) ) {

		stock::text place = field.part ( stock::length ( INTRODUCING_BROWSE ), field.size ( ) - stock::length ( INTRODUCING_BROWSE ) );

		if ( editing_pick_inside ( state, made, shown, "Pick a film", "Films", content::kinds_patterns_of ( content::asset_kind::FILM ).get ( ), relative ) )
			workshop::shell_act ( made, workshop::action_line ( "intro_set" ).text ( "path", relative ).text ( "at", place ) );

		return;

	}

	if ( field == "cache" || field == "vault" ) {

		if ( shown && os::dialog_pick_folder ( shown, field == "cache" ? "Pick the folder the team shares" : "Pick the folder large files are kept in", stock::text ( ), chosen ) )
			workshop::shell_act ( made, workshop::action_line ( "project_set" ).text ( "field", field ).text ( "value", stock::path_normalize ( chosen ) ) );

		return;

	}

	bool scene = field == "scene";
	bool actions = field == "actions";
	bool mixer = field == "mixer";
	const char* title = scene ? "Pick the scene" : actions ? "Pick the action file" : mixer ? "Pick the mixer file" : "Pick a file in the code's folder";
	const char* kinds = scene ? "Scenes" : actions ? "Action files" : mixer ? "Mixer files" : "C++ files";
	const char* pattern = scene ? "*.scene" : actions ? "*.actions" : mixer ? "*.mixer" : "*.cpp;*.h";

	if ( !shown || !os::dialog_pick ( shown, title, state.opened.folder, kinds, pattern, false, picked ) )
		return;

	chosen = stock::path_normalize ( field == "module" ? stock::path_parent ( picked [ 0 ] ) : picked [ 0 ] );

	stock::text home = stock::path_normalize ( state.opened.folder );
	stock::text above = stock::path_parent ( home );

	if ( stock::path_within ( chosen, home, relative ) )
		chosen = relative;
	else if ( stock::path_within ( chosen, above, relative ) )
		chosen = stock::text ( stock::writer ( ).add ( "../" ).add ( relative ).get ( ) );
	else if ( chosen == above )
		chosen = stock::text ( ".." );

	workshop::shell_act ( made, workshop::action_line ( "project_set" ).text ( "field", field ).text ( "value", chosen ) );

}

void program::editing_profile_browse ( doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::list < stock::text > picked;
	stock::text folder = state.at.game ? state.opened.folder : stock::text ( );

	if ( !shown || !os::dialog_supported ( ) ) {

		made.console_wants = stock::text ( "profiler_open file=" );
		workshop::shell_show ( made, workshop::dock_view::CONSOLE );

		return;

	}

	if ( os::dialog_pick ( shown, "Open a profile capture", folder, "Profile captures", "*.profile", false, picked ) && !picked.empty ( ) )
		workshop::shell_act ( made, workshop::action_line ( "profiler_open" ).text ( "file", picked [ 0 ] ) );

}
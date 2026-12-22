#include "workshop/arranging/arranging.h"
#include "ship/manifest/manifest.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

void workshop::arranging_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > one;
	stock::list < action_argument > move;
	stock::list < action_argument > named;
	action_argument side = actions_argument ( "side", argument_kind::CHOICE, "Where it goes: middle joins the group's tabs, the others split the group that way", false, "middle" );

	for ( int32_t at = 0; at < 5; at++ )
		side.choices.push ( stock::text ( dock_side_key ( static_cast < dock_side > ( at ) ) ) );

	one.push ( arranging_view_argument ( "view", "The view" ) );
	move.push ( arranging_view_argument ( "view", "The view to move" ) );
	move.push ( arranging_view_argument ( "to", "A view in the group to dock it into" ) );
	move.push ( side );
	named.push ( actions_argument ( "name", argument_kind::TEXT, "The workspace's name: 2D and Code are built in", true, nullptr ) );

	action_definition made;

	made.journaled = false;
	made.needs = ACTION_NEEDS_WINDOW;
	made.name = stock::text ( "view_show" );
	made.title = stock::text ( "Show view" );
	made.description = stock::text ( "Shows a view, picking its tab, or opens it as a tab beside the scene view when it is closed." );
	made.menu = stock::text ( "Window/Show view" );
	made.keywords = stock::text ( "open tab window panel pick" );
	made.arguments = one;
	made.run = arranging_show;
	actions_register ( registry, made, why );

	made.name = stock::text ( "view_close" );
	made.title = stock::text ( "Close view" );
	made.description = stock::text ( "Closes a view; a group left empty goes away. The last open view stays open." );
	made.menu = stock::text ( "Window/Close view" );
	made.keywords = stock::text ( "hide remove tab panel" );
	made.run = arranging_close;
	actions_register ( registry, made, why );

	made.name = stock::text ( "view_move" );
	made.title = stock::text ( "Move view" );
	made.description = stock::text ( "Docks a view into the group that holds another: as one of its tabs, or beside it on the left, right, top or bottom, splitting the group." );
	made.menu = stock::text ( "Window/Move view" );
	made.keywords = stock::text ( "dock split tab drag arrange layout" );
	made.arguments = move;
	made.run = arranging_move;
	actions_register ( registry, made, why );

	made.name = stock::text ( "workspace_use" );
	made.title = stock::text ( "Use workspace" );
	made.description = stock::text ( "Arranges the views as a workspace: a built-in one, 2D or Code, or one saved with workspace_save." );
	made.menu = stock::text ( "Window/Use workspace" );
	made.keywords = stock::text ( "layout arrange switch preset" );
	made.arguments = named;
	made.run = arranging_use;
	actions_register ( registry, made, why );

	made.name = stock::text ( "workspace_save" );
	made.title = stock::text ( "Save workspace" );
	made.description = stock::text ( "Saves how the views are arranged now as a workspace of that name, for workspace_use." );
	made.menu = stock::text ( "Window/Save workspace" );
	made.keywords = stock::text ( "layout keep store preset" );
	made.run = arranging_save;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "zoom_in" );
	made.title = stock::text ( "Zoom in" );
	made.description = stock::text ( "Makes the whole interface larger, a step at a time up to twice its size. Ctrl and the wheel do the same." );
	made.menu = stock::text ( "Window/Zoom in" );
	made.keywords = stock::text ( "larger bigger scale size interface magnify" );
	made.shortcut = stock::text ( "Ctrl+=" );
	made.run = arranging_zoom_in;
	actions_register ( registry, made, why );

	made.name = stock::text ( "zoom_out" );
	made.title = stock::text ( "Zoom out" );
	made.description = stock::text ( "Makes the whole interface smaller, a step at a time down to half its size. Ctrl and the wheel do the same." );
	made.menu = stock::text ( "Window/Zoom out" );
	made.keywords = stock::text ( "smaller scale size interface shrink" );
	made.shortcut = stock::text ( "Ctrl+-" );
	made.run = arranging_zoom_out;
	actions_register ( registry, made, why );

	made.name = stock::text ( "zoom_reset" );
	made.title = stock::text ( "Actual size" );
	made.description = stock::text ( "Puts the interface back at its own size." );
	made.menu = stock::text ( "Window/Actual size" );
	made.keywords = stock::text ( "zoom reset scale size interface normal" );
	made.shortcut = stock::text ( "Ctrl+0" );
	made.run = arranging_zoom_reset;
	actions_register ( registry, made, why );

	made.name = stock::text ( "tool_move" );
	made.title = stock::text ( "Move tool" );
	made.description = stock::text ( "Shows the move handles on the selected entity in the 3D scene view: an arrow moves it along its axis, a square across two axes, the middle across the view." );
	made.menu = stock::text ( "Edit/Move tool" );
	made.keywords = stock::text ( "translate position handle gizmo arrows" );
	made.shortcut = stock::text ( "W" );
	made.run = arranging_tool_move;
	actions_register ( registry, made, why );

	made.name = stock::text ( "tool_turn" );
	made.title = stock::text ( "Turn tool" );
	made.description = stock::text ( "Shows the turn handles on the selected entity in the 3D scene view: dragging an axis's ring turns it about that axis." );
	made.menu = stock::text ( "Edit/Turn tool" );
	made.keywords = stock::text ( "rotate rotation handle gizmo rings" );
	made.shortcut = stock::text ( "E" );
	made.run = arranging_tool_turn;
	actions_register ( registry, made, why );

	made.name = stock::text ( "tool_size" );
	made.title = stock::text ( "Size tool" );
	made.description = stock::text ( "Shows the size handles on the selected entity in the 3D scene view: a knob sizes it along its own axis, the middle sizes it evenly." );
	made.menu = stock::text ( "Edit/Size tool" );
	made.keywords = stock::text ( "scale handle gizmo stretch grow" );
	made.shortcut = stock::text ( "R" );
	made.run = arranging_tool_size;
	actions_register ( registry, made, why );

	made.name = stock::text ( "view_frame" );
	made.title = stock::text ( "Frame selected" );
	made.description = stock::text ( "Moves the scene view to look at the selected entity, or at the whole scene when nothing is selected." );
	made.menu = stock::text ( "Edit/Frame selected" );
	made.keywords = stock::text ( "focus look center zoom fit view" );
	made.shortcut = stock::text ( "F" );
	made.run = arranging_frame;
	actions_register ( registry, made, why );

	made.shortcut = stock::text ( );
	made.name = stock::text ( "window_minimize" );
	made.title = stock::text ( "Minimize" );
	made.description = stock::text ( "Minimizes the editor's window to the taskbar." );
	made.menu = stock::text ( "Window/Minimize" );
	made.keywords = stock::text ( "hide taskbar window" );
	made.run = arranging_minimize;
	actions_register ( registry, made, why );

	made.name = stock::text ( "window_maximize" );
	made.title = stock::text ( "Maximize" );
	made.description = stock::text ( "Fills the screen with the editor's window, or gives it back its size when it already fills it." );
	made.menu = stock::text ( "Window/Maximize" );
	made.keywords = stock::text ( "restore full screen window size" );
	made.run = arranging_maximize;
	actions_register ( registry, made, why );

	made.name = stock::text ( "window_close" );
	made.title = stock::text ( "Exit" );
	made.description = stock::text ( "Closes the editor, saving the scene and the arrangement of the views as closing the window does." );
	made.menu = stock::text ( "Window/Exit" );
	made.keywords = stock::text ( "quit close leave window" );
	made.run = arranging_quit;
	actions_register ( registry, made, why );

	action_argument chosen = actions_argument ( "theme", argument_kind::CHOICE, "system follows Windows' light or dark setting", true, nullptr );

	chosen.choices.push ( stock::text ( "system" ) );
	chosen.choices.push ( stock::text ( "dark" ) );
	chosen.choices.push ( stock::text ( "light" ) );
	made.arguments.clear ( );
	made.arguments.push ( chosen );
	made.name = stock::text ( "theme_use" );
	made.title = stock::text ( "Theme" );
	made.description = stock::text ( "Colors the editor dark or light, or as Windows is set, which is the default." );
	made.menu = stock::text ( "Window/Theme" );
	made.keywords = stock::text ( "dark light mode colors appearance system" );
	made.run = arranging_theme;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "type", argument_kind::TEXT, "The component's type name", true, nullptr ) );
	made.name = stock::text ( "component_show" );
	made.title = stock::text ( "Show in inspector" );
	made.description = stock::text ( "Opens one component of the selected entity in the inspector and folds its others away." );
	made.menu = stock::text ( "Component/Show in inspector" );
	made.keywords = stock::text ( "fold collapse expand section inspector" );
	made.run = arranging_component;
	actions_register ( registry, made, why );

}

bool workshop::arranging_component ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "type" );
	world::entity one = at.doc && at.doc->in && !at.selection.empty ( ) ? journal_entity ( *at.doc, at.selection.back ( ) ) : world::entity ( );
	int32_t type = one.valid ( ) ? journal_type ( *at.doc, wanted ) : TYPES_NONE;

	if ( !at.folded || type == TYPES_NONE || !world::world_has ( *at.doc->in, one, type ) ) {

		out.message = !at.folded || !one.valid ( ) ? stock::text ( "select an entity first" ) : stock::writer ( ).add ( "the selected entity has no " ).add ( wanted ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < at.doc->in->types.types.count ( ); i++ ) {

		const stock::text& name = at.doc->in->types.types [ i ].name;
		int32_t folded = at.folded->find ( name );

		if ( i == type && folded >= 0 )
			at.folded->remove ( folded );
		else if ( i != type && folded < 0 && world::world_has ( *at.doc->in, one, i ) )
			at.folded->push ( name );

	}

	out.message = stock::writer ( ).add ( "showing " ).add ( wanted ).take ( );

	return true;

}

bool workshop::arranging_minimize ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_window ( at, ARRANGING_WINDOW_MINIMIZE, "minimized the window", out );

}

bool workshop::arranging_maximize ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_window ( at, ARRANGING_WINDOW_MAXIMIZE, "maximized or restored the window", out );

}

bool workshop::arranging_quit ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_window ( at, ARRANGING_WINDOW_CLOSE, "closing", out );

}

bool workshop::arranging_window ( action_context& at, int32_t wanted, const char* said, action_result& out ) {

	if ( !at.window_wanted ) {

		out.message = stock::text ( "there is no editor window here" );

		return false;

	}

	*at.window_wanted = wanted;
	out.message = stock::text ( said );

	return true;

}

bool workshop::arranging_theme ( action_context& at, const action_values& given, action_result& out ) {

	int32_t picked = arranging_theme_find ( given.get ( "theme" ) );

	if ( !at.theme || picked < 0 ) {

		out.message = stock::text ( at.theme ? "the theme is system, dark or light" : "there is no editor window here" );

		return false;

	}

	*at.theme = picked;
	out.message = stock::text ( stock::writer ( ).add ( "using the " ).add ( given.get ( "theme" ) ).add ( " theme" ).get ( ) );

	return true;

}

int32_t workshop::arranging_theme_find ( const char* name ) {

	const char* names [ 3 ] = { "system", "dark", "light" };

	for ( int32_t i = 0; name && i < 3; i++ )
		if ( stock::text ( name ) == names [ i ] )
			return i;

	return -1;

}

bool workshop::arranging_tool_move ( action_context& at, const action_values& given, action_result& out ) {

	if ( at.brush )
		at.brush->tool = BRUSHES_NONE;

	if ( at.weights )
		at.weights->held = false;

	return arranging_tool ( at, handle_tool::MOVE, out );

}

bool workshop::arranging_tool_turn ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_tool ( at, handle_tool::TURN, out );

}

bool workshop::arranging_tool_size ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_tool ( at, handle_tool::SIZE, out );

}

bool workshop::arranging_tool ( action_context& at, handle_tool tool, action_result& out ) {

	const char* names [ 3 ] = { "using the move tool", "using the turn tool", "using the size tool" };

	if ( !at.handles ) {

		out.message = stock::text ( "there is no scene view here" );

		return false;

	}

	at.handles->tool = tool;
	out.message = stock::text ( names [ static_cast < int32_t > ( tool ) ] );

	return true;

}

bool workshop::arranging_frame ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.handles ) {

		out.message = stock::text ( "there is no scene view here" );

		return false;

	}

	at.handles->frame = true;
	out.message = stock::text ( "framed the scene view" );

	return true;

}

bool workshop::arranging_zoom_in ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_zoom_step ( at, 1, out );

}

bool workshop::arranging_zoom_out ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_zoom_step ( at, -1, out );

}

bool workshop::arranging_zoom_reset ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_zoom_step ( at, 0, out );

}

bool workshop::arranging_zoom_step ( action_context& at, int32_t way, action_result& out ) {

	const float levels [ ARRANGING_ZOOMS ] = { 0.5f, 0.67f, 0.75f, 0.8f, 0.9f, 1.0f, 1.1f, 1.25f, 1.5f, 1.75f, 2.0f };

	if ( !at.zoom ) {

		out.message = stock::text ( "there is no interface to zoom here" );

		return false;

	}

	int32_t near = ARRANGING_ZOOM_SAME;

	for ( int32_t i = 0; i < ARRANGING_ZOOMS; i++ )
		if ( stock::abs ( levels [ i ] - *at.zoom ) < stock::abs ( levels [ near ] - *at.zoom ) )
			near = i;

	int32_t picked = way == 0 ? ARRANGING_ZOOM_SAME : stock::clamp ( near + way, 0, ARRANGING_ZOOMS - 1 );

	*at.zoom = levels [ picked ];
	out.message = stock::text ( stock::writer ( ).add ( "zoom " ).number ( stock::round_to_int64 ( static_cast < double > ( levels [ picked ] ) * 100.0 ) ).letter ( '%' ).get ( ) );

	return true;

}

workshop::action_argument workshop::arranging_view_argument ( const char* name, const char* tip ) {

	action_argument made = actions_argument ( name, argument_kind::CHOICE, tip, true, nullptr );

	for ( int32_t view = 0; view < DOCK_VIEWS; view++ )
		made.choices.push ( stock::text ( dock_view_key ( view ) ) );

	return made;

}

bool workshop::arranging_show ( action_context& at, const action_values& given, action_result& out ) {

	int32_t view = dock_view_find ( given.get ( "view" ) );

	dock_show ( *at.layout, view );
	out.message = stock::text ( stock::writer ( ).add ( "showing " ).add ( dock_view_title ( view ) ).get ( ) );

	return true;

}

bool workshop::arranging_close ( action_context& at, const action_values& given, action_result& out ) {

	int32_t view = dock_view_find ( given.get ( "view" ) );

	if ( !dock_close ( *at.layout, view, out.message ) )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( "closed " ).add ( dock_view_title ( view ) ).get ( ) );

	return true;

}

bool workshop::arranging_move ( action_context& at, const action_values& given, action_result& out ) {

	int32_t view = dock_view_find ( given.get ( "view" ) );
	int32_t to = dock_view_find ( given.get ( "to" ) );
	int32_t group = DOCK_NONE;
	int32_t index = 0;
	dock_side side = dock_side::MIDDLE;

	dock_side_find ( given.get ( "side" ), side );

	if ( !dock_where ( *at.layout, to, group, index ) ) {

		out.message = stock::text ( stock::writer ( ).add ( dock_view_title ( to ) ).add ( " is closed; show it first" ).get ( ) );

		return false;

	}

	if ( !dock_move ( *at.layout, view, group, side, out.message ) )
		return false;

	stock::writer said;

	said.add ( "moved " ).add ( dock_view_title ( view ) );

	if ( side == dock_side::MIDDLE )
		said.add ( " in with " ).add ( dock_view_title ( to ) );
	else
		said.add ( " to the " ).add ( dock_side_key ( side ) ).add ( " of " ).add ( dock_view_title ( to ) );

	out.message = stock::text ( said.get ( ) );

	return true;

}

bool workshop::arranging_use ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "name" );
	dock_layout made;
	stock::text path;

	if ( !dock_workspace_builtin ( name, made ) ) {

		if ( !arranging_file ( at, name, path, out.message ) || !arranging_load ( path, made, out.message ) )
			return false;

	}

	*at.layout = made;
	out.message = stock::text ( stock::writer ( ).add ( "using the " ).add ( made.name ).add ( " workspace" ).get ( ) );

	return true;

}

bool workshop::arranging_save ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "name" );
	dock_layout made;
	stock::text path;

	if ( dock_workspace_builtin ( name, made ) ) {

		out.message = stock::text ( stock::writer ( ).add ( name ).add ( " is built in; save under another name" ).get ( ) );

		return false;

	}

	if ( !arranging_file ( at, name, path, out.message ) )
		return false;

	if ( stock::equal_folded ( stock::path_name ( path ).get ( ), ARRANGING_LAST ) ) {

		out.message = stock::text ( stock::writer ( ).add ( name ).add ( " is where the window keeps its own arrangement; save under another name" ).get ( ) );

		return false;

	}

	dock_layout kept = *at.layout;

	kept.name = stock::text ( name );

	if ( !arranging_keep ( path, kept, out.message ) )
		return false;

	at.layout->name = kept.name;
	out.message = stock::text ( stock::writer ( ).add ( "saved the " ).add ( name ).add ( " workspace" ).get ( ) );
	out.value = path;

	return true;

}

bool workshop::arranging_file ( const action_context& at, const char* name, stock::text& path, stock::text& why ) {

	if ( !name || !ship::manifest_file_name ( stock::text ( name ) ) ) {

		why = stock::text ( "a workspace's name must be a plain file name" );

		return false;

	}

	if ( at.workspaces.empty ( ) ) {

		why = stock::text ( "there is no folder to keep workspaces in" );

		return false;

	}

	path = stock::path_join ( at.workspaces, stock::text ( stock::writer ( ).add ( name ).add ( ARRANGING_EXTENSION ).get ( ) ) );

	return true;

}

bool workshop::arranging_load ( const stock::text& path, dock_layout& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "there is no workspace " ).add ( stock::path_stem ( path ) ).get ( ) );

		return false;

	}

	stock::text problem;

	if ( !dock_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, problem ) ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( ": " ).add ( problem ).get ( ) );

		return false;

	}

	return true;

}

bool workshop::arranging_keep ( const stock::text& path, const dock_layout& layout, stock::text& why ) {

	stock::lines_writer lines;
	stock::text folder = stock::path_parent ( path );

	dock_write ( layout, lines );

	if ( !os::file_is_folder ( folder ) && os::folder_create ( folder ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot make " ).add ( folder ).get ( ) );

		return false;

	}

	if ( os::file_replace ( path, lines.out.get ( ), lines.out.size ( ) ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

		return false;

	}

	return true;

}

bool workshop::arranging_folder ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, ARRANGING_FOLDER );

	return true;

}

bool workshop::arranging_last_file ( stock::text& out ) {

	stock::text folder;

	if ( !arranging_folder ( folder ) )
		return false;

	out = stock::path_join ( folder, ARRANGING_LAST );

	return true;

}
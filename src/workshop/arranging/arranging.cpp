#include "workshop/arranging/arranging.h"
#include "workshop/measuring/measuring.h"
#include "ship/manifest/manifest.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

void workshop::arranging_register ( action_registry& registry ) {

	const stock::text views = actions_choices ( DOCK_VIEWS, dock_view_key );
	const stock::text sides = actions_choices ( static_cast < int32_t > ( dock_side::BOTTOM ) + 1, [ ] ( int32_t i ) { return dock_side_key ( static_cast < dock_side > ( i ) ); } );
	const stock::text outputs = actions_choices ( ARRANGING_OUTPUTS, arranging_output_name );
	const argument_row view = { .name = "view", .kind = argument_kind::CHOICE, .tip = "The view", .required = true, .choices = views.get ( ) };
	const stock::text workspace_tip = stock::writer ( ).add ( "The workspace's name: " ).add ( dock_workspace_names ( " and " ) ).add ( " are built in" ).take ( );
	const stock::text workspace_told = stock::writer ( ).add ( "Arranges the views as a workspace: a built-in one, " ).add ( dock_workspace_names ( " or " ) ).add ( ", or one saved with workspace_save." ).take ( );
	const argument_row workspace = { .name = "name", .tip = workspace_tip.get ( ), .required = true };
	const action_row rows [ ] = {
		{
			.name = "view_show",
			.title = "Show view",
			.description = "Shows a view, picking its tab, or opens it as a tab beside the scene view when it is closed.",
			.menu = "Window/Show view",
			.keywords = "open tab window panel pick",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_show,
			.arguments = { view }
		},
		{
			.name = "output_show",
			.title = "Show output",
			.description = "Shows the Output view with the list asked for: what the code's build said, what Lathe said, what imports did or what the checks found.",
			.keywords = "build log imports checks messages list",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_output,
			.arguments = { { .name = "from", .kind = argument_kind::CHOICE, .tip = "The list to show", .required = true, .choices = outputs.get ( ) } }
		},
		{
			.name = "view_close",
			.title = "Close view",
			.description = "Closes a view; a group left empty goes away. The last open view stays open.",
			.menu = "Window/Close view",
			.keywords = "hide remove tab panel",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_close,
			.arguments = { view }
		},
		{
			.name = "view_move",
			.title = "Move view",
			.description = "Docks a view into the group that holds another: as one of its tabs, or beside it on the left, right, top or bottom, splitting the group.",
			.menu = "Window/Layout/Move view",
			.keywords = "dock split tab drag arrange layout",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_move,
			.arguments = {
				{ .name = "view", .kind = argument_kind::CHOICE, .tip = "The view to move", .required = true, .choices = views.get ( ) },
				{ .name = "to", .kind = argument_kind::CHOICE, .tip = "A view in the group to dock it into", .required = true, .choices = views.get ( ) },
				{ .name = "side", .kind = argument_kind::CHOICE, .tip = "Where it goes: middle joins the group's tabs, the others split the group that way", .fallback = "middle", .choices = sides.get ( ) }
			}
		},
		{
			.name = "view_detach",
			.title = "Open view in its own window",
			.description = "Moves a view out of the editor into a window of its own, which can stand on another screen. Views dropped on that window dock into it. A view alone in its window moves it.",
			.menu = "Window/Layout/Open in own window",
			.keywords = "detach undock float tear off second monitor screen panel tab",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_detach,
			.arguments = {
				view,
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "The window's left edge on the desktop, in pixels", .fallback = "120" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Its top edge", .fallback = "120" },
				{ .name = "width", .kind = argument_kind::NUMBER, .tip = "Its width", .fallback = "720" },
				{ .name = "height", .kind = argument_kind::NUMBER, .tip = "Its height", .fallback = "560" }
			}
		},
		{
			.name = "view_attach",
			.title = "Dock window",
			.description = "Puts every view of the window that holds this one back into the editor's main window.",
			.menu = "Window/Layout/Dock window",
			.keywords = "attach redock return main window tab panel",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_attach,
			.arguments = { view }
		},
		{
			.name = "workspace_use",
			.title = "Use workspace",
			.shape = gui::glyph::LIST,
			.description = workspace_told.get ( ),
			.menu = "Window/Layout/Use workspace",
			.keywords = "layout arrange switch preset",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_use,
			.arguments = { workspace }
		},
		{
			.name = "workspace_save",
			.title = "Save workspace",
			.shape = gui::glyph::SAVE,
			.description = "Saves how the views are arranged now as a workspace of that name, for workspace_use.",
			.menu = "Window/Layout/Save workspace",
			.keywords = "layout keep store preset",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_save,
			.arguments = { workspace }
		}
	};
	constexpr action_row fixed_rows [ ] = {
		{
			.name = "layout_reset",
			.title = "Reset layout",
			.shape = gui::glyph::UNDO,
			.description = "Puts every panel back where it started, at its first size. A built-in workspace goes back to its own arrangement, any other to the first one. Undo brings the old layout back.",
			.menu = "Window/Reset layout",
			.keywords = "default restore windows panels views position size workspace",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_reset
		},
		{
			.name = "zoom_in",
			.title = "Zoom in",
			.shape = gui::glyph::ZOOM,
			.description = "Makes the whole interface larger, a step at a time up to twice its size. Ctrl and the wheel do the same.",
			.menu = "Window/Zoom/Zoom in",
			.shortcut = "Ctrl+=",
			.keywords = "larger bigger scale size interface magnify",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_zoom_in
		},
		{
			.name = "zoom_out",
			.title = "Zoom out",
			.shape = gui::glyph::ZOOM_OUT,
			.description = "Makes the whole interface smaller, a step at a time down to half its size. Ctrl and the wheel do the same.",
			.menu = "Window/Zoom/Zoom out",
			.shortcut = "Ctrl+-",
			.keywords = "smaller scale size interface shrink",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_zoom_out
		},
		{
			.name = "zoom_reset",
			.title = "Actual size",
			.shape = gui::glyph::SEARCH,
			.description = "Puts the interface back at its own size.",
			.menu = "Window/Zoom/Actual size",
			.shortcut = "Ctrl+0",
			.keywords = "zoom reset scale size interface normal",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_zoom_reset
		},
		{
			.name = "tool_move",
			.title = "Move tool",
			.shape = gui::glyph::MOVE,
			.description = "Shows the move handles on the selected entity in the 3D scene view: an arrow moves it along its axis, a square across two axes, the middle across the view.",
			.menu = "Edit/Tools/Move tool",
			.shortcut = "W",
			.keywords = "translate position handle gizmo arrows",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_tool_move
		},
		{
			.name = "tool_turn",
			.title = "Turn tool",
			.shape = gui::glyph::TURN,
			.description = "Shows the turn handles on the selected entity in the 3D scene view: dragging an axis's ring turns it about that axis.",
			.menu = "Edit/Tools/Turn tool",
			.shortcut = "E",
			.keywords = "rotate rotation handle gizmo rings",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_tool_turn
		},
		{
			.name = "tool_size",
			.title = "Size tool",
			.shape = gui::glyph::SIZE,
			.description = "Shows the size handles on the selected entity in the 3D scene view: a knob sizes it along its own axis, the middle sizes it evenly.",
			.menu = "Edit/Tools/Size tool",
			.shortcut = "R",
			.keywords = "scale handle gizmo stretch grow",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_tool_size
		},
		{
			.name = "tool_sides",
			.title = "Sides tool",
			.shape = gui::glyph::SIDES,
			.description = "Shows a knob on each side of the selected entity in the 3D scene view: dragging one moves that side and leaves the opposite one where it is.",
			.menu = "Edit/Tools/Sides tool",
			.shortcut = "T",
			.keywords = "box edit face stretch extend resize handle gizmo",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_tool_sides
		},
		{
			.name = "tool_axes",
			.title = "Own axes",
			.shape = gui::glyph::AXES,
			.description = "Lines the move and turn handles of the 3D scene view up with the world, or with the selected entity's own turn. Left out, axes changes to the other one. The size handles always follow the entity's own axes.",
			.menu = "Edit/Tools/Own axes",
			.shortcut = "X",
			.keywords = "local world space orientation handle gizmo",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_tool_axes,
			.arguments = { { .name = "axes", .kind = argument_kind::CHOICE, .tip = "The other one when left out", .choices = "world own" } }
		},
		{
			.name = "tool_snap",
			.title = "Snapping",
			.shape = gui::glyph::MAGNET,
			.description = "Sets the steps the handles of the 3D scene view snap to, and whether they snap without Ctrl held. When they always snap, Ctrl drags freely instead. What is left out stays as it is.",
			.keywords = "grid increment step angle handle gizmo",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_tool_snap,
			.arguments = {
				{ .name = "always", .kind = argument_kind::TRUTH, .tip = "true snaps without Ctrl held" },
				{ .name = "move", .kind = argument_kind::NUMBER, .tip = "Units a move snaps to", .least = ARRANGING_STEP_LEAST, .most = ARRANGING_STEP_MOST },
				{ .name = "turn", .kind = argument_kind::NUMBER, .tip = "Degrees a turn snaps to", .least = ARRANGING_STEP_LEAST, .most = 180.0 },
				{ .name = "size", .kind = argument_kind::NUMBER, .tip = "The step a size snaps to, where 1 is the size it was made at", .least = ARRANGING_STEP_LEAST, .most = ARRANGING_STEP_MOST }
			}
		},
		{
			.name = "scene_cuts",
			.title = "Stencils cut",
			.shape = gui::glyph::LAYERS,
			.description = "Shows 2D art in the scene view as its stencils cut it, or whole. Left out, shown changes to the other one.",
			.keywords = "mask clip stencil whole uncut 2d scene view",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_scene_cuts,
			.arguments = { { .name = "shown", .kind = argument_kind::CHOICE, .tip = "The other one when left out", .choices = "on off" } }
		},
		{
			.name = "view_frame",
			.title = "Frame selected",
			.shape = gui::glyph::ZOOM,
			.description = "Moves the scene view to look at the selected entity, or at the whole scene when nothing is selected.",
			.menu = "Edit/Frame selected",
			.shortcut = "F",
			.keywords = "focus look center zoom fit view",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_frame
		},
		{
			.name = "window_minimize",
			.title = "Minimize",
			.shape = gui::glyph::MINIMIZE,
			.description = "Minimizes the editor's window to the taskbar.",
			.menu = "Window/Minimize",
			.keywords = "hide taskbar window",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_minimize
		},
		{
			.name = "window_maximize",
			.title = "Maximize",
			.shape = gui::glyph::MAXIMIZE,
			.description = "Fills the screen with the editor's window, or gives it back its size when it already fills it.",
			.menu = "Window/Maximize",
			.keywords = "restore full screen window size",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_maximize
		},
		{
			.name = "graphics_restart",
			.title = "Restart graphics",
			.shape = gui::glyph::POWER,
			.description = "Lets go of the graphics card and opens it again, as Lathe does by itself when the driver stops. The scene, what is not saved and a running game stay as they are.",
			.menu = "Window/Restart graphics",
			.keywords = "device lost driver crash reset card vulkan gpu reopen",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_again
		},
		{
			.name = "window_close",
			.title = "Exit",
			.shape = gui::glyph::CLOSE_WINDOW,
			.description = "Closes the editor, saving the scene and the arrangement of the views as closing the window does.",
			.menu = "Window/Exit",
			.keywords = "quit close leave window",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_quit
		},
		{
			.name = "theme_use",
			.title = "Theme",
			.description = "Colors the editor dark or light, or as Windows is set, which is the default.",
			.menu = "Window/Theme",
			.keywords = "dark light mode colors appearance system",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_theme,
			.arguments = { { .name = "theme", .kind = argument_kind::CHOICE, .tip = "system follows Windows' light or dark setting", .required = true, .choices = "system dark light" } }
		},
		{
			.name = "component_show",
			.title = "Show in inspector",
			.description = "Opens one component of the selected entity in the inspector and folds its others away.",
			.menu = "Component/Show in inspector",
			.keywords = "fold collapse expand section inspector",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = arranging_component,
			.arguments = { { .name = "type", .tip = "The component's type name", .required = true } }
		}
	};

	actions_rows ( registry, rows );
	actions_rows ( registry, fixed_rows );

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

bool workshop::arranging_again ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_window ( at, ARRANGING_WINDOW_AGAIN, "opening the graphics card again", out );

}

bool workshop::arranging_window ( action_context& at, int32_t wanted, const char* said, action_result& out ) {

	*at.window_wanted = wanted;
	out.message = stock::text ( said );

	return true;

}

bool workshop::arranging_theme ( action_context& at, const action_values& given, action_result& out ) {

	int32_t picked = arranging_theme_find ( given.get ( "theme" ) );

	*at.theme = picked;
	out.message = stock::text ( stock::writer ( ).add ( "using the " ).add ( given.get ( "theme" ) ).add ( " theme" ).get ( ) );

	return true;

}

int32_t workshop::arranging_theme_find ( const char* name ) {

	for ( int32_t i = 0; name && i <= ARRANGING_THEME_LIGHT; i++ )
		if ( stock::text ( name ) == arranging_theme_name ( i ) )
			return i;

	return -1;

}

const char* workshop::arranging_theme_name ( int32_t theme ) {

	const char* names [ 3 ] = { "system", "dark", "light" };

	return theme >= ARRANGING_THEME_SYSTEM && theme <= ARRANGING_THEME_LIGHT ? names [ theme ] : names [ ARRANGING_THEME_SYSTEM ];

}

bool workshop::arranging_tool_move ( action_context& at, const action_values& given, action_result& out ) {

	if ( at.brush )
		at.brush->tool = BRUSHES_NONE;

	if ( at.weights )
		at.weights->held = false;

	if ( at.molds )
		at.molds->held = false;

	if ( at.webs )
		at.webs->held = false;

	if ( at.grains )
		at.grains->held = false;

	return arranging_tool ( at, handle_tool::MOVE, out );

}

bool workshop::arranging_tool_turn ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_tool ( at, handle_tool::TURN, out );

}

bool workshop::arranging_tool_size ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_tool ( at, handle_tool::SIZE, out );

}

bool workshop::arranging_tool_sides ( action_context& at, const action_values& given, action_result& out ) {

	return arranging_tool ( at, handle_tool::SIDES, out );

}

bool workshop::arranging_tool ( action_context& at, handle_tool tool, action_result& out ) {

	const char* names [ 4 ] = { "using the move tool", "using the turn tool", "using the size tool", "using the sides tool" };

	at.handles->tool = tool;

	if ( at.measure )
		at.measure->held = false;

	if ( at.cells )
		at.cells->held = false;

	out.message = stock::text ( names [ static_cast < int32_t > ( tool ) ] );

	return true;

}

bool workshop::arranging_tool_axes ( action_context& at, const action_values& given, action_result& out ) {

	stock::text axes = stock::text ( given.get ( "axes" ) );

	at.handles->own = axes.empty ( ) ? !at.handles->own : axes == "own";
	out.message = stock::text ( at.handles->own ? "the handles follow the entity's own axes" : "the handles follow the world's axes" );

	return true;

}

bool workshop::arranging_tool_snap ( action_context& at, const action_values& given, action_result& out ) {

	const char* names [ 3 ] = { "move", "turn", "size" };
	double* steps [ 3 ] = { &at.handles->move_step, &at.handles->turn_step, &at.handles->size_step };
	stock::text always = stock::text ( given.get ( "always" ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::text typed = stock::text ( given.get ( names [ i ] ) );

		if ( !typed.empty ( ) )
			stock::scan_real ( typed.get ( ), typed.size ( ), *steps [ i ] );

	}

	if ( !always.empty ( ) )
		at.handles->snap = always == "true";

	out.message = stock::writer ( ).add ( at.handles->snap ? "snapping always, moves by " : "snapping with Ctrl, moves by " ).real ( *steps [ 0 ] ).add ( ", turns by " ).real ( *steps [ 1 ] ).add ( " degrees and sizes by " ).real ( *steps [ 2 ] ).take ( );

	return true;

}

bool workshop::arranging_scene_cuts ( action_context& at, const action_values& given, action_result& out ) {

	const char* shown = given.get ( "shown" );

	at.handles->cuts = shown && shown [ 0 ] ? stock::equal ( shown, "on" ) : !at.handles->cuts;
	out.message = stock::text ( at.handles->cuts ? "the 2D scene view shows what stencils cut" : "the 2D scene view shows art whole" );

	return true;

}

bool workshop::arranging_frame ( action_context& at, const action_values& given, action_result& out ) {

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

	int32_t near = ARRANGING_ZOOM_SAME;

	for ( int32_t i = 0; i < ARRANGING_ZOOMS; i++ )
		if ( stock::abs ( levels [ i ] - *at.zoom ) < stock::abs ( levels [ near ] - *at.zoom ) )
			near = i;

	int32_t picked = way == 0 ? ARRANGING_ZOOM_SAME : stock::clamp ( near + way, 0, ARRANGING_ZOOMS - 1 );

	*at.zoom = levels [ picked ];
	out.message = stock::text ( stock::writer ( ).add ( "zoom " ).number ( stock::round_to_int64 ( static_cast < double > ( levels [ picked ] ) * 100.0 ) ).letter ( '%' ).get ( ) );

	return true;

}

bool workshop::arranging_show ( action_context& at, const action_values& given, action_result& out ) {

	int32_t view = dock_view_find ( given.get ( "view" ) );
	int32_t group = DOCK_NONE;
	int32_t index = 0;
	bool open = dock_where ( *at.layout, view, group, index );
	dock_layout before = *at.layout;

	dock_show ( *at.layout, view );

	if ( !open )
		retracing_note ( at.layout_past, at.doc, before, *at.layout );

	out.message = stock::text ( stock::writer ( ).add ( "showing " ).add ( dock_view_title ( view ) ).get ( ) );

	return true;

}

const char* workshop::arranging_output_name ( int32_t from ) {

	const char* names [ ARRANGING_OUTPUTS ] = { "build", "lathe", "imports", "checks" };

	return names [ from ];

}

bool workshop::arranging_output ( action_context& at, const action_values& given, action_result& out ) {

	stock::text from = stock::text ( given.get ( "from" ) );

	for ( int32_t i = 0; i < ARRANGING_OUTPUTS && at.output_source && at.output_seen; i++ )
		if ( from == arranging_output_name ( i ) && *at.output_source != i ) {

			*at.output_source = i;
			*at.output_seen = -1;

		}

	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::OUTPUT ) );
	out.message = stock::writer ( ).add ( "showing the output from " ).add ( from ).take ( );

	return true;

}

bool workshop::arranging_close ( action_context& at, const action_values& given, action_result& out ) {

	int32_t view = dock_view_find ( given.get ( "view" ) );
	dock_layout before = *at.layout;

	if ( !dock_close ( *at.layout, view, out.message ) )
		return false;

	retracing_note ( at.layout_past, at.doc, before, *at.layout );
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

	dock_layout before = *at.layout;

	if ( !dock_move ( *at.layout, view, group, side, out.message ) )
		return false;

	stock::writer said;

	retracing_note ( at.layout_past, at.doc, before, *at.layout );

	said.add ( "moved " ).add ( dock_view_title ( view ) );

	if ( side == dock_side::MIDDLE )
		said.add ( " in with " ).add ( dock_view_title ( to ) );
	else
		said.add ( " to the " ).add ( dock_side_key ( side ) ).add ( " of " ).add ( dock_view_title ( to ) );

	out.message = stock::text ( said.get ( ) );

	return true;

}

bool workshop::arranging_detach ( action_context& at, const action_values& given, action_result& out ) {

	int32_t view = dock_view_find ( given.get ( "view" ) );
	dock_layout before = *at.layout;
	dock_box place;

	place.x = arranging_number ( given.get ( "x" ) );
	place.y = arranging_number ( given.get ( "y" ) );
	place.width = arranging_number ( given.get ( "width" ) );
	place.height = arranging_number ( given.get ( "height" ) );

	if ( !dock_detach ( *at.layout, view, place, out.message ) )
		return false;

	retracing_note ( at.layout_past, at.doc, before, *at.layout );
	out.message = stock::writer ( ).add ( dock_view_title ( view ) ).add ( " is in a window of its own" ).take ( );

	return true;

}

bool workshop::arranging_attach ( action_context& at, const action_values& given, action_result& out ) {

	int32_t view = dock_view_find ( given.get ( "view" ) );
	int32_t group = DOCK_NONE;
	int32_t index = 0;
	bool open = dock_where ( *at.layout, view, group, index );
	int32_t window = open ? dock_window_of ( *at.layout, group ) : DOCK_NONE;
	dock_layout before = *at.layout;

	if ( window == DOCK_NONE ) {

		out.message = stock::writer ( ).add ( dock_view_title ( view ) ).add ( open ? " is in the main window already" : " is closed; show it first" ).take ( );

		return false;

	}

	if ( !dock_attach ( *at.layout, window, out.message ) )
		return false;

	retracing_note ( at.layout_past, at.doc, before, *at.layout );
	out.message = stock::text ( "docked the window's views in the main one" );

	return true;

}

float workshop::arranging_number ( const char* words ) {

	double value = 0.0;

	return stock::scan_real ( words, stock::length ( words ), value ).fine ? static_cast < float > ( value ) : 0.0f;

}

bool workshop::arranging_use ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "name" );
	dock_layout made;
	stock::text path;

	if ( !dock_workspace_builtin ( name, made ) ) {

		if ( !arranging_file ( at, name, path, out.message ) || !arranging_load ( path, made, out.message ) )
			return false;

	}

	retracing_note ( at.layout_past, at.doc, *at.layout, made );
	*at.layout = made;
	out.message = stock::text ( stock::writer ( ).add ( "using the " ).add ( made.name ).add ( " workspace" ).get ( ) );

	return true;

}

bool workshop::arranging_reset ( action_context& at, const action_values& given, action_result& out ) {

	dock_layout made;

	if ( !dock_workspace_builtin ( at.layout->name.get ( ), made ) )
		dock_workspace_2d ( made );

	retracing_note ( at.layout_past, at.doc, *at.layout, made );
	*at.layout = made;
	out.message = stock::text ( "the panels are back where they started" );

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
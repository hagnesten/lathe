#include "workshop/views/graph/graph.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/naming/naming.h"
#include "workshop/views/material/material.h"
#include "workshop/views/picker/picker.h"
#include "workshop/views/scene/scene.h"
#include "gui/input/input.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/viewport/viewport.h"
#include "os/files/files/files.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void workshop::views_graph ( shell& made ) {

	gui::context& ui = made.ui;
	graphing_sheet& sheet = made.graphing;
	bool open = made.at && made.at->game && !made.at->game->folder.empty ( );
	int32_t box = gui::panel ( ui, "graph", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !open ) {

		gui::paragraph ( ui, "Open a project to paint its materials with graphs", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	graphing_look ( sheet, made.at->game );
	views_graph_bar ( made, wanted );

	const stock::text& problem = sheet.problem.empty ( ) ? sheet.paint.problem : sheet.problem;

	if ( !problem.empty ( ) )
		gui::paragraph ( ui, problem.get ( ), gui::tone::DANGER );

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool stacked = room && room->width < GRAPH_STACK_BELOW;
	int32_t body = stacked ? gui::column ( ui, "graph body", made.look.space_small ) : gui::row ( ui, "graph body", made.look.space_small );

	gui::grow ( ui, body, 1.0f );

	int32_t at = gui::viewport ( ui, "graph canvas", views_graph_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	gui::grow ( ui, at, 1.0f );

	if ( before )
		views_graph_fit ( made, before->x, before->y, before->width, before->height );

	if ( !sheet.path.empty ( ) && sheet.problem.empty ( ) )
		views_graph_side ( made, stacked ? 0.0f : GRAPH_SIDE, stacked ? stock::round ( room->height * GRAPH_SIDE_SHARE ) : 0.0f, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( wanted.empty ( ) ) {

		if ( before )
			views_graph_hands ( made, before->x, before->y, before->width, before->height );

		return;

	}

	shell_act ( made, wanted.get ( ) );
	sheet.shown = stock::text ( );

}

void workshop::views_graph_fit ( shell& made, float x, float y, float width, float height ) {

	graphing_sheet& sheet = made.graphing;
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;

	sheet.box [ 0 ] = x;
	sheet.box [ 1 ] = y;
	sheet.box [ 2 ] = width;
	sheet.box [ 3 ] = height;

	if ( sheet.steered == sheet.path )
		return;

	for ( int32_t i = 0; i < sheet.graph.nodes.count ( ); i++ ) {

		graph_place at = views_graph_place ( made, sheet.graph.nodes [ i ] );

		left = i > 0 ? stock::min ( left, at.left ) : at.left;
		top = i > 0 ? stock::min ( top, at.top ) : at.top;
		right = i > 0 ? stock::max ( right, at.left + GRAPH_NODE_WIDTH ) : at.left + GRAPH_NODE_WIDTH;
		bottom = i > 0 ? stock::max ( bottom, at.top + at.height ) : at.top + at.height;

	}

	float across = ( width - GRAPH_MARGIN * 2.0f ) / stock::max ( right - left, 1.0f );
	float down = ( height - GRAPH_MARGIN * 2.0f ) / stock::max ( bottom - top, 1.0f );

	sheet.zoom = stock::clamp ( stock::min ( across, down ), GRAPH_ZOOM_LEAST, 1.0f );
	sheet.pan [ 0 ] = stock::round ( ( width - ( left + right ) * sheet.zoom ) * 0.5f ) - GRAPH_MARGIN;
	sheet.pan [ 1 ] = stock::round ( ( height - ( top + bottom ) * sheet.zoom ) * 0.5f ) - GRAPH_MARGIN;

}

void workshop::views_graph_bar ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	graphing_sheet& sheet = made.graphing;
	stock::text typed;

	views_graph_named ( made, "graph path", "Graph", "The .wires file shown here", 0 );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "path", sheet.path.get ( ), typed ) ) )
		sheet.path = typed;

	gui::field_hint ( ui, field, "A .wires file" );
	gui::grow ( ui, field, 1.0f );

	if ( views_material_tool ( made, "Browse", "graph_open", gui::glyph::FOLDER ) )
		sheet.browse = stock::text ( "path" );

	if ( views_material_tool ( made, "New graph", "graph_new", gui::glyph::ADD ) )
		wanted = stock::writer ( ).add ( "graph_new path=" ).add ( actions_quoted ( views_graph_free ( made ) ) ).take ( );

	if ( views_material_tool ( made, "Show every node", "", gui::glyph::ZOOM_OUT ) )
		sheet.steered = stock::text ( );

	const char* cost = "How many instructions the whole surface takes at each pixel, light and shadows included";

	if ( sheet.use == models::wire_use::FILTER )
		cost = "How many instructions the filter takes at each pixel";
	else if ( sheet.use == models::wire_use::LIVE )
		cost = "How many instructions the live picture takes at each of its pixels";

	if ( sheet.cost > 0 )
		gui::tip ( ui, gui::label ( ui, stock::writer ( ).number ( sheet.cost ).add ( " steps" ).take ( ).get ( ), gui::tone::TEXT_DIM ), cost );

	gui::end ( ui );

}

stock::text workshop::views_graph_free ( const shell& made ) {

	for ( int32_t i = 1; ; i++ ) {

		stock::writer tried;

		tried.add ( "materials/graph" );

		if ( i > 1 )
			tried.letter ( ' ' ).number ( i );

		stock::text path = tried.add ( WIRES_ENDING ).take ( );

		if ( !os::file_exists ( browsing_place ( *made.at->game, path ) ) )
			return path;

	}

}

void workshop::views_graph_side ( shell& made, float width, float height, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const models::wire_node* node = models::wires_find ( made.graphing.graph, made.graphing.picked );
	int32_t side = gui::scroller ( ui, "graph side", made.look.space_small );

	gui::size ( ui, side, width, height );
	gui::grow ( ui, side, 0.0f );

	if ( node )
		views_graph_picked ( made, *node, wanted );

	views_graph_list ( made, wanted );
	gui::end ( ui );

}

void workshop::views_graph_picked ( shell& made, const models::wire_node& node, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const models::wire_kind& kind = *models::kinds_find ( node.kind.get ( ) );
	const graphing_ports* ports = views_graph_ports ( made.graphing, node.id );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float nothing [ 4 ] = { };

	views_material_title ( made, kind.title );
	gui::paragraph ( ui, kind.tip, gui::tone::TEXT_DIM );

	if ( graphing_setting ( kind, stock::text ( "name" ) ) )
		views_graph_words ( made, node, "name", "Name", kind.setting == models::wire_setting::SOCKET ? "What it is called where the graph is used" : "With a name, each material can set its own", false, wanted );

	if ( graphing_setting ( kind, stock::text ( "picture" ) ) )
		views_graph_words ( made, node, "picture", "Picture", "The picture in the game's folder", true, wanted );

	if ( graphing_setting ( kind, stock::text ( "file" ) ) )
		views_graph_words ( made, node, "file", "File", kind.setting == models::wire_setting::FILE ? "The .wires graph this node stands for" : "The .shade file the function is in", true, wanted );

	if ( graphing_setting ( kind, stock::text ( "function" ) ) )
		views_graph_words ( made, node, "function", "Function", "The function's name; the first in the file without one", false, wanted );

	if ( graphing_setting ( kind, stock::text ( "formula" ) ) )
		views_graph_words ( made, node, "formula", "Formula", "Each name in it is an input, and sin, lerp, dot and the rest of the shader language work", false, wanted );

	if ( node.kind == "numbers" || node.kind == "input" )
		views_graph_count ( made, node, wanted );

	if ( graphing_setting ( kind, stock::text ( "value" ) ) && !( node.kind == "output" ) )
		views_graph_numbers ( made, node, stock::text ( "value" ), kind.setting == models::wire_setting::COLOR ? white : nothing, kind.setting == models::wire_setting::COLOR ? 4 : models::weaving_width ( node ), 0, wanted );

	for ( int32_t i = 0; ports && i < ports->inputs.count ( ); i++ )
		views_graph_input ( made, node, ports->inputs [ i ], i, wanted );

	if ( models::kinds_ends ( node.kind.get ( ) ) )
		return;

	gui::row ( ui, "graph node buttons", made.look.space_small );

	if ( shell_button ( made, "Remove node", "graph_remove" ) )
		wanted = views_graph_line ( made, "graph_remove", node.id );

	gui::end ( ui );

}

void workshop::views_graph_named ( shell& made, const char* key, const char* words, const char* tip, int32_t index ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	int32_t name = gui::label ( ui, words, gui::tone::TEXT );

	ui.nodes [ name ].want_width = GRAPH_NAME;
	ui.nodes [ name ].cut_end = true;
	gui::tip ( ui, name, tip );

}

void workshop::views_graph_slot ( shell& made ) {

	gui::size ( made.ui, gui::space ( made.ui, "no tool", 0.0f ), made.look.control_height, 0.0f );

}

void workshop::views_graph_count ( shell& made, const models::wire_node& node, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const models::wire_part* set = models::wires_part ( node, "value" );
	int32_t now = models::weaving_width ( node ) - 1;
	int32_t picked = -1;
	stock::list < stock::text > counts;

	for ( int32_t i = 1; i <= 4; i++ )
		counts.push ( stock::writer ( ).number ( i ).take ( ) );

	views_graph_named ( made, "count", "Count", "How many numbers it holds", 0 );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "graph count", counts [ now ].get ( ), counts, picked ) && picked >= 0 && picked != now ) {

		stock::writer line;

		line.add ( views_graph_line ( made, "graph_set", node.id ) ).add ( " part=value value=\"" );

		for ( int32_t i = 0; i <= picked; i++ )
			line.add ( i > 0 ? " " : "" ).real ( set ? set->numbers [ i ] : 0.0f );

		wanted = line.letter ( '"' ).take ( );

	}

	gui::grow ( ui, at, 1.0f );
	ui.nodes [ at ].want_width = 1.0f;
	views_graph_slot ( made );
	gui::end ( ui );

}

void workshop::views_graph_words ( shell& made, const models::wire_node& node, const char* part, const char* words, const char* tip, bool browse, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const models::wire_part* set = models::wires_part ( node, part );
	stock::text shown = set ? set->words : stock::text ( );
	stock::text typed;

	views_graph_named ( made, part, words, tip, 0 );

	int32_t at = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "words", shown.get ( ), typed ) ) && !( typed == shown ) )
		wanted = stock::writer ( ).add ( views_graph_line ( made, "graph_set", node.id ) ).add ( " part=" ).add ( part ).add ( " value=" ).add ( actions_quoted ( typed ) ).take ( );

	gui::field_hint ( ui, at, "None" );
	gui::grow ( ui, at, 1.0f );

	if ( !browse )
		views_graph_slot ( made );
	else if ( views_material_tool ( made, "Browse", "graph_set", gui::glyph::FOLDER ) )
		made.graphing.browse = stock::text ( part );

	gui::end ( ui );

}

void workshop::views_graph_numbers ( shell& made, const models::wire_node& node, const stock::text& part, const float* usual, int32_t count, int32_t index, stock::text& wanted ) {

	gui::context& ui = made.ui;
	graphing_sheet& sheet = made.graphing;
	const models::wire_part* set = models::wires_part ( node, part.get ( ) );
	stock::text line = stock::writer ( ).add ( views_graph_line ( made, "graph_set", node.id ) ).add ( " part=" ).add ( part ).take ( );
	bool color = node.kind == "color";
	bool done = false;
	float values [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ )
		values [ i ] = set && i < set->count ? set->numbers [ i ] : usual [ i ];

	if ( sheet.held == line )
		stock::bytes_copy ( values, sheet.held_values, 16 );

	views_graph_named ( made, "numbers", naming_label ( part.get ( ) ).get ( ), "Numbers", index );

	if ( color ) {

		int32_t swatch = gui::swatch ( ui, "swatch", values, CHECK_SIZE + 4.0f );

		if ( ui.pointer.down && !ui.was_down && ui.nodes [ swatch ].hovered ) {

			bool same = made.picking.open && made.picking.key == line;

			made.picking = color_picking ( );
			made.picking.open = !same;
			made.picking.key = line;

		}

	}

	for ( int32_t i = 0; i < count; i++ ) {

		double out = 0.0;
		int32_t at = ui.nodes.count ( );
		int32_t how = gui::number ( ui, "value", stock::writer ( ).real ( values [ i ] ).take ( ).get ( ), static_cast < double > ( values [ i ] ), GRAPH_VALUE_STEP, out, i );

		gui::grow ( ui, at, 1.0f );
		ui.nodes [ at ].want_width = 1.0f;

		if ( ui.nodes [ at ].hovered && !ui.nodes [ at ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( how != NUMBER_DRAGGING && how != NUMBER_DONE )
			continue;

		values [ i ] = static_cast < float > ( stock::round ( out * 1000.0 ) / 1000.0 );
		sheet.held = line;
		stock::bytes_copy ( sheet.held_values, values, 16 );
		done = how == NUMBER_DONE;

	}

	if ( !set || part == "value" )
		views_graph_slot ( made );
	else if ( views_material_tool ( made, "Clear", "graph_set", gui::glyph::UNDO ) )
		wanted = line;

	gui::end ( ui );

	if ( color && made.picking.open && made.picking.key == line ) {

		double rgba [ 4 ] = { values [ 0 ], values [ 1 ], values [ 2 ], values [ 3 ] };
		int32_t how = views_picker ( made, rgba );

		for ( int32_t i = 0; how != PICKER_NONE && i < 4; i++ )
			values [ i ] = static_cast < float > ( stock::clamp ( rgba [ i ], 0.0, 1.0 ) );

		if ( how != PICKER_NONE ) {

			sheet.held = line;
			stock::bytes_copy ( sheet.held_values, values, 16 );

		}

		done = done || how == PICKER_DONE;

	}

	if ( !done )
		return;

	stock::writer out;

	out.add ( line ).add ( " value=\"" );

	for ( int32_t i = 0; i < count; i++ )
		out.add ( i > 0 ? " " : "" ).real ( values [ i ] );

	wanted = out.letter ( '"' ).take ( );
	sheet.held = stock::text ( );

}

void workshop::views_graph_input ( shell& made, const models::wire_node& node, const models::wire_socket& input, int32_t index, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const models::wire_part* set = models::wires_part ( node, input.name.get ( ) );
	const models::wire_input* known = models::kinds_input ( *models::kinds_find ( node.kind.get ( ) ), input.name.get ( ) );
	float usual [ 4 ] = { };

	for ( float& one : usual )
		one = known ? known->usual : 0.0f;

	if ( !set && known && ( known->otherwise || models::kinds_ends ( node.kind.get ( ) ) ) ) {

		views_graph_named ( made, "graph free", naming_label ( input.name.get ( ) ).get ( ), "Drag a wire here from another node", index );
		gui::grow ( ui, gui::label ( ui, known->otherwise ? "The usual place" : "Unchanged", gui::tone::TEXT_DIM ), 1.0f );

		if ( !models::kinds_ends ( node.kind.get ( ) ) )
			views_graph_slot ( made );
		else if ( views_material_tool ( made, "Set numbers", "graph_set", gui::glyph::RENAME ) )
			wanted = stock::writer ( ).add ( views_graph_line ( made, "graph_set", node.id ) ).add ( " part=" ).add ( input.name ).add ( " value=\"" ).add ( input.width == 3 ? "1 1 1" : "1" ).letter ( '"' ).take ( );

		gui::end ( ui );

		return;

	}

	if ( !set || set->value == models::wire_value::NUMBERS ) {

		views_graph_numbers ( made, node, input.name, usual, set ? set->count : input.width == WIRE_ANY ? 1 : input.width, index + 1, wanted );

		return;

	}

	const models::wire_node* from = models::wires_find ( made.graphing.graph, set->from );
	stock::writer said;

	said.add ( "From " ).add ( from ? views_graph_title ( *from ) : stock::text ( "nowhere" ) );

	if ( !set->words.empty ( ) )
		said.add ( ", " ).add ( naming_label ( set->words.get ( ) ) );

	views_graph_named ( made, "graph linked", naming_label ( input.name.get ( ) ).get ( ), "A wire runs here", index );

	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].want_width = 1.0f;
	ui.nodes [ words ].cut_end = true;

	if ( views_material_tool ( made, "Take the wire out", "graph_set", gui::glyph::UNDO ) )
		wanted = stock::writer ( ).add ( views_graph_line ( made, "graph_set", node.id ) ).add ( " part=" ).add ( input.name ).take ( );

	gui::end ( ui );

}

void workshop::views_graph_list ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	graphing_sheet& sheet = made.graphing;
	stock::text typed;
	stock::text sought;

	views_material_title ( made, "Add a node" );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "graph search", sheet.sought.get ( ), typed ) ) )
		sheet.sought = typed;

	gui::field_hint ( ui, field, "Search" );
	sought = ui.nodes [ field ].focused ? ui.editing : sheet.sought;

	for ( int32_t g = 0; g < static_cast < int32_t > ( models::wire_group::COUNT ); g++ ) {

		bool titled = false;

		for ( const models::wire_kind& kind : models::wire_kinds ) {

			bool fits = sought.empty ( ) || stock::contains_folded ( kind.title, sought.get ( ) ) || stock::contains_folded ( kind.tip, sought.get ( ) );

			if ( static_cast < int32_t > ( kind.group ) != g || !fits || ( sheet.whole && ( models::kinds_ends ( kind.name ) || ( kind.use != models::wire_use::ANY && kind.use != sheet.use ) ) ) )
				continue;

			if ( !titled )
				gui::label ( ui, models::wire_group_names [ g ], gui::tone::TEXT_DIM, g );

			titled = true;

			int32_t at = ui.nodes.count ( );
			float px = 0.0f;
			float py = 0.0f;

			if ( gui::selectable ( ui, kind.title, false ) ) {

				views_graph_pointer ( made, sheet.box [ 0 ] + sheet.box [ 2 ] * 0.5f, sheet.box [ 1 ] + sheet.box [ 3 ] * 0.5f, px, py );
				wanted = stock::writer ( ).add ( "graph_add path=" ).add ( actions_quoted ( sheet.path ) ).add ( " kind=" ).add ( kind.name ).add ( " x=" ).real ( stock::round ( ( px - GRAPH_NODE_WIDTH * 0.5f ) / GRAPH_SNAP ) * GRAPH_SNAP ).add ( " y=" ).real ( stock::round ( ( py - GRAPH_HEAD ) / GRAPH_SNAP ) * GRAPH_SNAP ).take ( );

			}

			gui::tip ( ui, at, kind.tip );

		}

	}

}

stock::text workshop::views_graph_line ( const shell& made, const char* action, uint64_t node ) {

	return stock::writer ( ).add ( action ).add ( " path=" ).add ( actions_quoted ( made.graphing.path ) ).add ( " node=" ).natural ( node ).take ( );

}

stock::text workshop::views_graph_title ( const models::wire_node& node ) {

	const models::wire_part* name = models::wires_part ( node, node.kind == "part" ? "file" : node.kind == "formula" ? "formula" : node.kind == "function" ? "function" : "name" );
	const char* title = models::kinds_find ( node.kind.get ( ) )->title;

	return name && !name->words.empty ( ) ? stock::writer ( ).add ( title ).add ( ": " ).add ( name->words ).take ( ) : stock::text ( title );

}

const workshop::graphing_ports* workshop::views_graph_ports ( const graphing_sheet& sheet, uint64_t id ) {

	for ( const graphing_ports& one : sheet.ports )
		if ( one.id == id )
			return &one;

	return nullptr;

}

workshop::graph_place workshop::views_graph_place ( const shell& made, const models::wire_node& node ) {

	const graphing_sheet& sheet = made.graphing;
	const graphing_ports* ports = views_graph_ports ( sheet, node.id );
	graph_place out;

	out.left = node.place [ 0 ];
	out.top = node.place [ 1 ];
	out.height = GRAPH_HEAD + GRAPH_FOOT + GRAPH_ROW * static_cast < float > ( ports ? stock::max ( ports->inputs.count ( ), ports->outputs.count ( ) ) : 0 );

	if ( sheet.drag == GRAPHING_DRAG_MOVE && sheet.drag_node == node.id ) {

		out.left = stock::round ( ( out.left + ( made.ui.pointer.x - sheet.drag_x ) / sheet.zoom ) / GRAPH_SNAP ) * GRAPH_SNAP;
		out.top = stock::round ( ( out.top + ( made.ui.pointer.y - sheet.drag_y ) / sheet.zoom ) / GRAPH_SNAP ) * GRAPH_SNAP;

	}

	return out;

}

void workshop::views_graph_dot ( const graph_place& place, bool output, int32_t index, float& x, float& y ) {

	x = place.left + ( output ? GRAPH_NODE_WIDTH : 0.0f );
	y = place.top + GRAPH_HEAD + GRAPH_ROW * ( static_cast < float > ( index ) + 0.5f );

}

int32_t workshop::views_graph_socket ( const stock::list < models::wire_socket >& sockets, const stock::text& name ) {

	for ( int32_t i = 0; i < sockets.count ( ); i++ )
		if ( sockets [ i ].name == name )
			return i;

	return name.empty ( ) && !sockets.empty ( ) ? 0 : -1;

}

float workshop::views_graph_words_width ( const shell& made, const char* words ) {

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;

	if ( made.font )
		fonts::layout_text ( *made.font, words, stock::length ( words ), style, laid );

	return laid.width;

}

void workshop::views_graph_wire ( graphics::canvas& paint, float x0, float y0, float x1, float y1, float width, const float* color ) {

	float reach = stock::clamp ( stock::abs ( x1 - x0 ) * 0.5f, GRAPH_ROW, GRAPH_NODE_WIDTH );
	float from_x = x0;
	float from_y = y0;

	for ( int32_t i = 1; i <= GRAPH_CURVE; i++ ) {

		float t = static_cast < float > ( i ) / static_cast < float > ( GRAPH_CURVE );
		float u = 1.0f - t;
		float to_x = u * u * u * x0 + 3.0f * u * u * t * ( x0 + reach ) + 3.0f * u * t * t * ( x1 - reach ) + t * t * t * x1;
		float to_y = u * u * ( u + 3.0f * t ) * y0 + t * t * ( t + 3.0f * u ) * y1;

		graphics::canvas_line ( paint, from_x, from_y, to_x, to_y, width, color );
		from_x = to_x;
		from_y = to_y;

	}

}

void workshop::views_graph_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const graphing_sheet& sheet = made.graphing;
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );

	views_graph_fit ( made, x, y, width, height );

	const float placed [ 6 ] = { sheet.zoom, 0.0f, 0.0f, sheet.zoom, stock::round ( x + GRAPH_MARGIN + sheet.pan [ 0 ] ), stock::round ( y + GRAPH_MARGIN + sheet.pan [ 1 ] ) };

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( sheet.graph.nodes.empty ( ) ) {

		views_scene_words ( made, paint, sheet.path.empty ( ) ? "Open a graph or make a new one" : "This graph has no nodes", x + made.look.space_large, y + made.look.space_large, dim );

		return;

	}

	graphics::canvas_clip_push ( paint, x, y, width, height );
	graphics::canvas_transform_push ( paint, placed );

	for ( const models::wire_node& node : sheet.graph.nodes ) {

		const graphing_ports* ports = views_graph_ports ( sheet, node.id );
		graph_place to = views_graph_place ( made, node );

		for ( const models::wire_part& part : node.parts ) {

			const models::wire_node* source = part.value == models::wire_value::LINK ? models::wires_find ( sheet.graph, part.from ) : nullptr;
			const graphing_ports* sources = source ? views_graph_ports ( sheet, source->id ) : nullptr;
			int32_t output = sources ? views_graph_socket ( sources->outputs, part.words ) : -1;
			int32_t input = ports ? views_graph_socket ( ports->inputs, part.name ) : -1;
			bool moved = sheet.drag == GRAPHING_DRAG_LINK && sheet.drag_to == node.id && sheet.drag_input == part.name;
			bool bright = node.id == sheet.picked || part.from == sheet.picked;
			float ends [ 4 ] = { };

			if ( output < 0 || input < 0 || moved )
				continue;

			views_graph_dot ( views_graph_place ( made, *source ), true, output, ends [ 0 ], ends [ 1 ] );
			views_graph_dot ( to, false, input, ends [ 2 ], ends [ 3 ] );
			views_graph_wire ( paint, ends [ 0 ], ends [ 1 ], ends [ 2 ], ends [ 3 ], bright ? 2.0f : 1.5f, bright ? accent : dim );

		}

	}

	for ( const models::wire_node& node : sheet.graph.nodes )
		views_graph_draw_node ( made, paint, node );

	const models::wire_node* source = sheet.drag == GRAPHING_DRAG_LINK ? models::wires_find ( sheet.graph, sheet.drag_node ) : nullptr;
	const graphing_ports* sources = source ? views_graph_ports ( sheet, source->id ) : nullptr;
	int32_t output = sources ? views_graph_socket ( sources->outputs, sheet.drag_output ) : -1;

	if ( output >= 0 ) {

		float ends [ 4 ] = { };

		views_graph_dot ( views_graph_place ( made, *source ), true, output, ends [ 0 ], ends [ 1 ] );
		views_graph_pointer ( made, made.ui.pointer.x, made.ui.pointer.y, ends [ 2 ], ends [ 3 ] );
		views_graph_wire ( paint, ends [ 0 ], ends [ 1 ], ends [ 2 ], ends [ 3 ], 2.0f, accent );

	}

	graphics::canvas_transform_pop ( paint );
	graphics::canvas_clip_pop ( paint );

}

void workshop::views_graph_draw_node ( const shell& made, graphics::canvas& paint, const models::wire_node& node ) {

	const graphing_sheet& sheet = made.graphing;
	const graphing_ports* ports = views_graph_ports ( sheet, node.id );
	const models::wire_part* value = models::wires_part ( node, "value" );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float* wrong = gui::style_color ( made.look, gui::tone::DANGER );
	graph_place at = views_graph_place ( made, node );
	bool picked = node.id == sheet.picked;
	bool failed = !sheet.paint.woven_problem.empty ( ) && sheet.paint.woven_at == node.id;
	bool swatch = node.kind == "color" && value;

	graphics::canvas_rounded ( paint, at.left, at.top, GRAPH_NODE_WIDTH, at.height, 4.0f, gui::style_color ( made.look, gui::tone::PANEL ) );
	graphics::canvas_rounded ( paint, at.left, at.top, GRAPH_NODE_WIDTH, GRAPH_HEAD, 4.0f, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, at.left, at.top, GRAPH_NODE_WIDTH, at.height, 4.0f, picked || failed ? 2.0f : 1.0f, failed ? wrong : picked ? accent : border );
	graphics::canvas_clip_push ( paint, at.left, at.top, GRAPH_NODE_WIDTH - made.look.space - ( swatch ? GRAPH_SWATCH + made.look.space_small : 0.0f ), at.height );
	views_scene_words ( made, paint, views_graph_title ( node ).get ( ), at.left + made.look.space, views_words_top ( made, at.top, GRAPH_HEAD ), text );
	graphics::canvas_clip_pop ( paint );

	if ( swatch )
		graphics::canvas_rounded ( paint, at.left + GRAPH_NODE_WIDTH - made.look.space - GRAPH_SWATCH, at.top + ( GRAPH_HEAD - GRAPH_SWATCH ) * 0.5f, GRAPH_SWATCH, GRAPH_SWATCH, 2.0f, value->numbers );

	for ( int32_t side = 0; ports && side < 2; side++ ) {

		const stock::list < models::wire_socket >& sockets = side == 0 ? ports->inputs : ports->outputs;

		for ( int32_t i = 0; i < sockets.count ( ); i++ ) {

			stock::text words = naming_label ( sockets [ i ].name.get ( ) );
			float dot_x = 0.0f;
			float dot_y = 0.0f;
			bool linked = side == 1;

			if ( side == 0 ) {

				const models::wire_part* part = models::wires_part ( node, sockets [ i ].name.get ( ) );

				linked = part && part->value == models::wire_value::LINK;

			}

			views_graph_dot ( at, side == 1, i, dot_x, dot_y );
			graphics::canvas_circle ( paint, dot_x, dot_y, GRAPH_DOT, linked ? text : border );
			views_scene_words ( made, paint, words.get ( ), side == 0 ? dot_x + made.look.space : stock::round ( dot_x - made.look.space - views_graph_words_width ( made, words.get ( ) ) ), views_words_top ( made, dot_y, 0.0f ), dim );

		}

	}

}

void workshop::views_graph_pointer ( const shell& made, float x, float y, float& out_x, float& out_y ) {

	const graphing_sheet& sheet = made.graphing;

	out_x = ( x - stock::round ( sheet.box [ 0 ] + GRAPH_MARGIN + sheet.pan [ 0 ] ) ) / sheet.zoom;
	out_y = ( y - stock::round ( sheet.box [ 1 ] + GRAPH_MARGIN + sheet.pan [ 1 ] ) ) / sheet.zoom;

}

uint64_t workshop::views_graph_node_at ( const shell& made, float px, float py ) {

	const graphing_sheet& sheet = made.graphing;

	for ( int32_t i = sheet.graph.nodes.count ( ) - 1; i >= 0; i-- ) {

		graph_place at = views_graph_place ( made, sheet.graph.nodes [ i ] );

		if ( px >= at.left - GRAPH_REACH && px < at.left + GRAPH_NODE_WIDTH + GRAPH_REACH && py >= at.top && py < at.top + at.height )
			return sheet.graph.nodes [ i ].id;

	}

	return 0;

}

void workshop::views_graph_press ( shell& made, float px, float py ) {

	graphing_sheet& sheet = made.graphing;
	uint64_t id = views_graph_node_at ( made, px, py );
	const models::wire_node* node = models::wires_find ( sheet.graph, id );
	const graphing_ports* ports = views_graph_ports ( sheet, id );

	sheet.drag_x = made.ui.pointer.x;
	sheet.drag_y = made.ui.pointer.y;
	sheet.drag_node = id;
	sheet.drag_to = 0;

	if ( !node ) {

		sheet.picked = 0;
		sheet.drag = GRAPHING_DRAG_PAN;

		return;

	}

	graph_place at = views_graph_place ( made, *node );
	int32_t row = static_cast < int32_t > ( stock::floor ( ( py - at.top - GRAPH_HEAD ) / GRAPH_ROW ) );
	bool left = stock::abs ( px - at.left ) < GRAPH_REACH && row >= 0 && ports && row < ports->inputs.count ( );
	bool right = stock::abs ( px - at.left - GRAPH_NODE_WIDTH ) < GRAPH_REACH && row >= 0 && ports && row < ports->outputs.count ( );
	const models::wire_part* part = left ? models::wires_part ( *node, ports->inputs [ row ].name.get ( ) ) : nullptr;

	sheet.picked = id;
	sheet.drag = GRAPHING_DRAG_MOVE;

	if ( right ) {

		sheet.drag = GRAPHING_DRAG_LINK;
		sheet.drag_output = ports->outputs [ row ].name;

	} else if ( part && part->value == models::wire_value::LINK ) {

		sheet.drag = GRAPHING_DRAG_LINK;
		sheet.drag_node = part->from;
		sheet.drag_output = part->words;
		sheet.drag_to = id;
		sheet.drag_input = part->name;

	}

}

void workshop::views_graph_release ( shell& made, float px, float py ) {

	graphing_sheet& sheet = made.graphing;
	const models::wire_node* moved = models::wires_find ( sheet.graph, sheet.drag_node );
	int32_t was = sheet.drag;
	stock::text wanted;

	if ( was == GRAPHING_DRAG_MOVE && moved && ( stock::abs ( made.ui.pointer.x - sheet.drag_x ) >= GRAPH_DRAG_START || stock::abs ( made.ui.pointer.y - sheet.drag_y ) >= GRAPH_DRAG_START ) ) {

		graph_place at = views_graph_place ( made, *moved );

		wanted = stock::writer ( ).add ( views_graph_line ( made, "graph_move", moved->id ) ).add ( " x=" ).real ( at.left ).add ( " y=" ).real ( at.top ).take ( );

	}

	sheet.drag = GRAPHING_DRAG_NONE;

	if ( was == GRAPHING_DRAG_LINK ) {

		uint64_t id = views_graph_node_at ( made, px, py );
		const models::wire_node* target = models::wires_find ( sheet.graph, id );
		const graphing_ports* ports = views_graph_ports ( sheet, id );
		int32_t row = target ? static_cast < int32_t > ( stock::floor ( ( py - target->place [ 1 ] - GRAPH_HEAD ) / GRAPH_ROW ) ) : -1;
		bool hit = ports && id != sheet.drag_node && row >= 0 && row < ports->inputs.count ( );
		bool same = hit && id == sheet.drag_to && ports->inputs [ row ].name == sheet.drag_input;

		if ( hit && !same )
			wanted = stock::writer ( ).add ( "graph_link path=" ).add ( actions_quoted ( sheet.path ) ).add ( " from=" ).natural ( sheet.drag_node ).add ( " output=" ).add ( actions_quoted ( sheet.drag_output ) ).add ( " to=" ).natural ( id ).add ( " input=" ).add ( ports->inputs [ row ].name ).take ( );
		else if ( !hit && sheet.drag_to )
			wanted = stock::writer ( ).add ( views_graph_line ( made, "graph_set", sheet.drag_to ) ).add ( " part=" ).add ( sheet.drag_input ).take ( );

	}

	sheet.drag_to = 0;

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_graph_hands ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	graphing_sheet& sheet = made.graphing;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	float px = 0.0f;
	float py = 0.0f;

	views_graph_pointer ( made, ui.pointer.x, ui.pointer.y, px, py );

	if ( over && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		sheet.zoom = stock::clamp ( sheet.zoom * stock::pow ( GRAPH_ZOOM_STEP, ui.pointer.wheel ), GRAPH_ZOOM_LEAST, GRAPH_ZOOM_MOST );

		if ( stock::abs ( sheet.zoom - 1.0f ) < 0.04f )
			sheet.zoom = 1.0f;

		sheet.pan [ 0 ] = ui.pointer.x - x - GRAPH_MARGIN - px * sheet.zoom;
		sheet.pan [ 1 ] = ui.pointer.y - y - GRAPH_MARGIN - py * sheet.zoom;
		ui.wheel_used = true;
		sheet.steered = sheet.path;

	}

	if ( sheet.drag == GRAPHING_DRAG_NONE ) {

		if ( over && ui.pointer.down && !ui.was_down ) {

			sheet.steered = sheet.path;
			views_graph_press ( made, px, py );

		}

		return;

	}

	if ( !ui.pointer.down ) {

		views_graph_release ( made, px, py );

		return;

	}

	if ( sheet.drag != GRAPHING_DRAG_PAN )
		return;

	sheet.pan [ 0 ] += ui.pointer.x - sheet.drag_x;
	sheet.pan [ 1 ] += ui.pointer.y - sheet.drag_y;
	sheet.drag_x = ui.pointer.x;
	sheet.drag_y = ui.pointer.y;

}
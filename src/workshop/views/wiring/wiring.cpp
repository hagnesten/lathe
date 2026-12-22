#include "workshop/views/wiring/wiring.h"
#include "workshop/views/grips/grips.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/wiring/wiring.h"
#include "animation/skeletal/shelf/shelf.h"
#include "play/characters/characters.h"
#include "play/wiring/wiring.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/input/input.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_wiring ( shell& made ) {

	gui::context& ui = made.ui;

	views_wiring_follow ( made );

	const animation::wiring* shown = views_wiring_load ( made );
	int32_t box = gui::panel ( ui, "rig", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	views_wiring_bar ( made, shown, wanted );

	int32_t body = gui::row ( ui, "rig body", made.look.space_small );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ body ].id );
	float side = room ? stock::clamp ( stock::round ( room->width * MACHINE_SIDE_SHARE ), MACHINE_SIDE_LEAST, MACHINE_SIDE ) : MACHINE_SIDE;

	gui::grow ( ui, body, 1.0f );

	int32_t at = gui::viewport ( ui, "rig graph", views_wiring_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	gui::grow ( ui, at, 1.0f );

	if ( shown )
		views_wiring_side ( made, *shown, side, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );
	else if ( before )
		views_wiring_input ( made, before->x, before->y, before->width, before->height );

}

void workshop::views_wiring_follow ( shell& made ) {

	wiring_sheet& sheet = made.wiring;
	const world::world* in = shell_world ( made );

	if ( made.selected == sheet.followed )
		return;

	sheet.followed = made.selected;

	if ( !in || !made.selected )
		return;

	world::entity one = world::scenes_find ( *in, made.selected );
	lathe::rig_3d kept;

	if ( !one.valid ( ) || !world::cells_read ( *in, one, in->types.rig_3d, kept ) )
		return;

	stock::text path = stock::text ( world::cells_text ( *in, kept.rig ) );

	if ( path.empty ( ) || path == sheet.path )
		return;

	sheet = wiring_sheet ( );
	sheet.path = path;
	sheet.followed = made.selected;

}

const animation::shelf_model* workshop::views_wiring_model ( const shell& made ) {

	const world::world* in = shell_world ( made );
	world::entity one = in && made.selected ? world::scenes_find ( *in, made.selected ) : world::entity ( );
	const animation::shelf_wiring* kept = one.valid ( ) ? play::wiring_of ( *in, one ) : nullptr;

	return kept && kept->path == made.wiring.path ? kept->model : nullptr;

}

const animation::wiring* workshop::views_wiring_load ( const shell& made ) {

	const animation::shelf_wiring* kept = made.wiring.path.empty ( ) ? nullptr : animation::shelf_wiring_find ( nullptr, made.wiring.path.get ( ) );

	return kept && !kept->failed ? &kept->made : nullptr;

}

stock::text workshop::views_wiring_line ( const shell& made, const char* action ) {

	return stock::writer ( ).add ( action ).add ( " path=" ).add ( actions_quoted ( made.wiring.path ) ).take ( );

}

stock::text workshop::views_wiring_node_line ( const shell& made, const animation::wiring_node& node ) {

	return stock::writer ( ).add ( views_wiring_line ( made, "rig_node_set" ) ).add ( " node=" ).add ( actions_quoted ( node.name ) ).take ( );

}

stock::text workshop::views_wiring_shown ( const animation::wiring& in, const animation::wiring_input& input ) {

	stock::writer out;

	if ( input.from != animation::wiring_from::FIXED )
		return animation::wiring_reference ( in, input );

	if ( input.spread )
		return out.real ( input.value [ 0 ] ).take ( );

	int32_t count = input.value [ 3 ] != 0.0f ? 4 : 3;

	for ( int32_t v = 0; v < count; v++ )
		out.add ( v > 0 ? " " : "" ).real ( input.value [ v ] );

	return out.take ( );

}

stock::text workshop::views_wiring_link ( const animation::wiring& in, const rig_spot& from, const animation::wiring_node& into, int32_t slot ) {

	animation::wiring_input made;
	const animation::wiring_slot& wanted = animation::wiring_shape_of ( into.kind ).slots [ slot ];

	made.from = from.from;
	made.index = from.index;

	if ( from.from == animation::wiring_from::NODE && in.nodes [ from.index ].kind == animation::wiring_kind::JOINT && !wanted.spread && wanted.value [ 3 ] == 1.0f )
		made.part = animation::wiring_part::TURN;

	return animation::wiring_reference ( in, made );

}

void workshop::views_wiring_bar ( shell& made, const animation::wiring* shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const wiring_sheet& sheet = made.wiring;
	int32_t bar = gui::row ( ui, "rig bar", made.look.space_small );
	stock::list < stock::text > kinds;
	int32_t picked = -1;

	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::label ( ui, sheet.path.empty ( ) ? "No rig" : sheet.path.get ( ), gui::tone::TEXT_DIM );

	if ( !shown ) {

		gui::end ( ui );

		return;

	}

	for ( const animation::wiring_shape& shape : animation::wiring_shapes )
		kinds.push ( stock::text ( shape.name ) );

	if ( gui::choice ( ui, "rig node kind", "Add node", kinds, picked ) && picked >= 0 && picked < kinds.count ( ) ) {

		int32_t count = shown->nodes.count ( );

		wanted = stock::writer ( ).add ( views_wiring_line ( made, "rig_node_add" ) ).add ( " kind=" ).add ( kinds [ picked ] ).add ( " x=" ).real ( static_cast < float > ( count % WIRING_ROW ) * WIRING_ACROSS - sheet.pan [ 0 ] ).add ( " y=" ).real ( static_cast < float > ( count / WIRING_ROW ) * WIRING_DOWN - sheet.pan [ 1 ] ).take ( );

	}

	if ( views_space_tool_button ( made, "Add control", "rig_control_add", gui::glyph::ADD, false ) ) {

		stock::text name = views_machine_free_name ( "control ", shown->controls.count ( ) + 1, [ & ] ( const char* tried ) {

			return animation::wiring_control_find ( *shown, tried ) >= 0 || animation::wiring_node_find ( *shown, tried ) >= 0;

		} );

		wanted = stock::writer ( ).add ( views_wiring_line ( made, "rig_control_add" ) ).add ( " name=" ).add ( actions_quoted ( name ) ).take ( );

	}

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ bar ].id );

	gui::space ( ui, "rig gap", 1.0f );

	if ( room && room->width >= RIG_HINT_ROOM )
		gui::label ( ui, "Drag from a dot on the right of a box to one on the left of another to connect them", gui::tone::TEXT_DIM );

	gui::end ( ui );

}

bool workshop::views_wiring_field ( shell& made, const char* label, const char* shown, int32_t index, stock::text& typed ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, label, made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, label, gui::tone::TEXT_DIM, index ), RIG_LABEL_WIDTH, 0.0f );

	bool kept = gui::field_kept ( gui::text_field ( ui, "rig value", shown, typed, index ) ) && !( typed == shown );

	gui::end ( ui );

	return kept;

}

void workshop::views_wiring_side ( shell& made, const animation::wiring& shown, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t side = gui::scroller ( ui, "rig side", made.look.space_small, made.look.space_small );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );
	views_wiring_controls ( made, shown, wanted );

	if ( made.wiring.node >= 0 && made.wiring.node < shown.nodes.count ( ) )
		views_wiring_node ( made, shown, wanted );

	views_grips_side ( made, shown, wanted );
	gui::end ( ui );

}

void workshop::views_wiring_controls ( shell& made, const animation::wiring& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	wiring_sheet& sheet = made.wiring;
	stock::text typed;

	if ( sheet.control < 0 || sheet.control >= shown.controls.count ( ) ) {

		if ( sheet.node < 0 || sheet.node >= shown.nodes.count ( ) )
			gui::label ( ui, shown.nodes.empty ( ) && shown.controls.empty ( ) ? "Add a node to begin" : "Nothing selected", gui::tone::TEXT_DIM );

		return;

	}

	const animation::wiring_control& one = shown.controls [ sheet.control ];
	stock::text line = stock::writer ( ).add ( views_wiring_line ( made, "rig_control_set" ) ).add ( " control=" ).add ( actions_quoted ( one.name ) ).take ( );
	const char* labels [ 3 ] = { "Starts at", "Least", "Most" };
	const char* names [ 3 ] = { " value=", " least=", " most=" };
	const float values [ 3 ] = { one.value, one.least, one.most };

	gui::label ( ui, "Control" );

	if ( views_wiring_field ( made, "Name", one.name.get ( ), 0, typed ) && !typed.empty ( ) )
		wanted = stock::writer ( ).add ( line ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

	for ( int32_t v = 0; v < 3; v++ )
		if ( views_wiring_field ( made, labels [ v ], stock::writer ( ).real ( values [ v ] ).get ( ), v + 1, typed ) && !typed.empty ( ) )
			wanted = stock::writer ( ).add ( line ).add ( names [ v ] ).add ( actions_quoted ( typed ) ).take ( );

	gui::row ( ui, "rig control buttons", made.look.space_small );

	if ( gui::button ( ui, "Remove", RIG_NODE_REMOVE ) ) {

		wanted = stock::writer ( ).add ( views_wiring_line ( made, "rig_control_remove" ) ).add ( " control=" ).add ( actions_quoted ( one.name ) ).take ( );
		sheet.control = -1;

	}

	gui::end ( ui );

}

void workshop::views_wiring_joint ( shell& made, const char* label, const char* argument, const stock::text& now, const stock::text& line, int32_t index, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const animation::shelf_model* model = views_wiring_model ( made );
	stock::list < stock::text > names;
	stock::text typed;

	if ( !model ) {

		if ( views_wiring_field ( made, label, now.get ( ), index, typed ) && !typed.empty ( ) )
			wanted = stock::writer ( ).add ( line ).add ( argument ).add ( actions_quoted ( typed ) ).take ( );

		return;

	}

	int32_t picked = animation::skeletons_find ( model->bones, now.get ( ) );

	for ( const animation::skeleton_joint& joint : model->bones.joints )
		names.push ( joint.name );

	int32_t row = gui::row ( ui, label, made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, label, gui::tone::TEXT_DIM, index ), RIG_LABEL_WIDTH, 0.0f );

	if ( gui::choice ( ui, label, now.empty ( ) ? "Pick a joint" : now.get ( ), names, picked ) && picked >= 0 && picked < names.count ( ) )
		wanted = stock::writer ( ).add ( line ).add ( argument ).add ( actions_quoted ( names [ picked ] ) ).take ( );

	gui::end ( ui );

}

void workshop::views_wiring_node ( shell& made, const animation::wiring& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	wiring_sheet& sheet = made.wiring;
	const animation::wiring_node& one = shown.nodes [ sheet.node ];
	const animation::wiring_shape& shape = animation::wiring_shape_of ( one.kind );
	stock::text line = views_wiring_node_line ( made, one );
	stock::text typed;

	gui::tip ( ui, gui::label ( ui, stock::writer ( ).add ( "Node, " ).add ( shape.name ).get ( ) ), shape.tip );

	if ( views_wiring_field ( made, "Name", one.name.get ( ), 0, typed ) && !typed.empty ( ) )
		wanted = stock::writer ( ).add ( line ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( shape.joint )
		views_wiring_joint ( made, "Joint", " joint=", one.joint, line, RIG_SOURCE_INDEX, wanted );

	if ( shape.source )
		views_wiring_joint ( made, "Along with", " source=", one.source, line, RIG_SOURCE_INDEX + 1, wanted );

	for ( int32_t s = 0; s < animation::wiring_slots ( one.kind ); s++ )
		if ( views_wiring_field ( made, shape.slots [ s ].name, views_wiring_shown ( shown, one.inputs [ s ] ).get ( ), s + 1, typed ) )
			wanted = stock::writer ( ).add ( line ).add ( " input=" ).add ( shape.slots [ s ].name ).add ( " value=" ).add ( typed.empty ( ) ? stock::text ( "none" ) : actions_quoted ( typed ) ).take ( );

	gui::row ( ui, "rig node buttons", made.look.space_small );

	if ( gui::button ( ui, "Remove", RIG_NODE_REMOVE ) ) {

		wanted = stock::writer ( ).add ( views_wiring_line ( made, "rig_node_remove" ) ).add ( " node=" ).add ( actions_quoted ( one.name ) ).take ( );
		sheet.node = -1;

	}

	gui::end ( ui );

}

float workshop::views_wiring_height ( const animation::wiring_node& node ) {

	int32_t lines = animation::wiring_slots ( node.kind ) + ( animation::wiring_shape_of ( node.kind ).joint ? 1 : 0 );

	return RIG_BOX_TITLE + static_cast < float > ( lines ) * RIG_BOX_LINE + ( lines > 0 ? RIG_BOX_END : 0.0f );

}

void workshop::views_wiring_box ( const shell& made, const animation::wiring& shown, animation::wiring_from from, int32_t index, float x, float y, float* out ) {

	const wiring_sheet& sheet = made.wiring;
	float left = x + RIG_MARGIN + sheet.pan [ 0 ];
	float top = y + RIG_MARGIN + sheet.pan [ 1 ];

	out [ 2 ] = RIG_BOX_WIDTH;
	out [ 3 ] = RIG_BOX_TITLE;

	if ( from == animation::wiring_from::CONTROL ) {

		out [ 0 ] = stock::round ( left );
		out [ 1 ] = stock::round ( top + static_cast < float > ( index ) * RIG_CONTROL_STEP );

		return;

	}

	const animation::wiring_node& node = shown.nodes [ index ];
	float across = node.place [ 0 ];
	float down = node.place [ 1 ];

	if ( sheet.drag == RIG_DRAG_MOVE && sheet.drag_index == index ) {

		across = stock::round ( ( across + made.ui.pointer.x - sheet.drag_x ) / RIG_SNAP ) * RIG_SNAP;
		down = stock::round ( ( down + made.ui.pointer.y - sheet.drag_y ) / RIG_SNAP ) * RIG_SNAP;

	}

	out [ 0 ] = stock::round ( left + ( shown.controls.empty ( ) ? 0.0f : RIG_COLUMN ) + across );
	out [ 1 ] = stock::round ( top + down );
	out [ 3 ] = views_wiring_height ( node );

}

void workshop::views_wiring_pin ( const shell& made, const animation::wiring& shown, const rig_spot& at, float x, float y, float* out ) {

	float box [ 4 ] = { };

	views_wiring_box ( made, shown, at.from, at.index, x, y, box );
	out [ 0 ] = at.output ? box [ 0 ] + box [ 2 ] : box [ 0 ];
	out [ 1 ] = box [ 1 ] + RIG_BOX_TITLE * 0.5f;

	if ( !at.output )
		out [ 1 ] = box [ 1 ] + RIG_BOX_TITLE + ( static_cast < float > ( at.slot + ( animation::wiring_shape_of ( shown.nodes [ at.index ].kind ).joint ? 1 : 0 ) ) + 0.5f ) * RIG_BOX_LINE;

}

void workshop::views_wiring_wire ( graphics::canvas& paint, const float* from, const float* to, float width, const float* color ) {

	float bend = stock::max ( RIG_BEND, stock::abs ( to [ 0 ] - from [ 0 ] ) * 0.4f );
	float last_x = from [ 0 ];
	float last_y = from [ 1 ];

	for ( int32_t i = 1; i <= RIG_BEND_STEPS; i++ ) {

		float t = static_cast < float > ( i ) / static_cast < float > ( RIG_BEND_STEPS );
		float u = 1.0f - t;
		float next_x = u * u * u * from [ 0 ] + 3.0f * u * u * t * ( from [ 0 ] + bend ) + 3.0f * u * t * t * ( to [ 0 ] - bend ) + t * t * t * to [ 0 ];
		float next_y = ( u * u * u + 3.0f * u * u * t ) * from [ 1 ] + ( 3.0f * u * t * t + t * t * t ) * to [ 1 ];

		graphics::canvas_line ( paint, last_x, last_y, next_x, next_y, width, color );
		last_x = next_x;
		last_y = next_y;

	}

}

void workshop::views_wiring_draw_node ( shell& made, graphics::canvas& paint, const animation::wiring& shown, int32_t index, float x, float y ) {

	const animation::wiring_node& node = shown.nodes [ index ];
	const animation::wiring_shape& shape = animation::wiring_shape_of ( node.kind );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );
	bool picked = index == made.wiring.node;
	float inset = made.look.space;
	float box [ 4 ] = { };

	views_wiring_box ( made, shown, animation::wiring_from::NODE, index, x, y, box );
	graphics::canvas_rounded ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 4.0f, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 4.0f, picked ? 2.0f : 1.0f, picked ? accent : border );
	graphics::canvas_clip_push ( paint, box [ 0 ], box [ 1 ], box [ 2 ] - inset, box [ 3 ] );
	views_scene_words ( made, paint, node.name.get ( ), box [ 0 ] + inset, stock::round ( box [ 1 ] + ( RIG_BOX_TITLE - made.look.text ) * 0.5f ) - 2.0f, text );

	float down = box [ 1 ] + RIG_BOX_TITLE + stock::round ( ( RIG_BOX_LINE - made.look.text ) * 0.5f ) - 2.0f;

	if ( shape.joint ) {

		stock::writer said;

		said.add ( node.joint.empty ( ) ? "no joint yet" : node.joint.get ( ) );

		if ( shape.source )
			said.add ( " with " ).add ( node.source.empty ( ) ? "no joint yet" : node.source.get ( ) );

		views_scene_words ( made, paint, said.get ( ), box [ 0 ] + inset, down, dim );
		down += RIG_BOX_LINE;

	}

	for ( int32_t s = 0; s < animation::wiring_slots ( node.kind ); s++ ) {

		stock::writer said;

		said.add ( shape.slots [ s ].name );

		if ( node.inputs [ s ].from == animation::wiring_from::FIXED )
			said.add ( "  " ).add ( views_wiring_shown ( shown, node.inputs [ s ] ) );

		views_scene_words ( made, paint, said.get ( ), box [ 0 ] + inset, down, dim );
		down += RIG_BOX_LINE;

	}

	graphics::canvas_clip_pop ( paint );

	for ( int32_t s = node.kind < animation::wiring_kind::MOVE ? -1 : 0; s < animation::wiring_slots ( node.kind ); s++ ) {

		float pin [ 2 ] = { };

		views_wiring_pin ( made, shown, { animation::wiring_from::NODE, index, s, s < 0 }, x, y, pin );
		graphics::canvas_rounded ( paint, pin [ 0 ] - RIG_PIN, pin [ 1 ] - RIG_PIN, RIG_PIN * 2.0f, RIG_PIN * 2.0f, RIG_PIN, s < 0 || node.inputs [ s ].from != animation::wiring_from::FIXED ? accent : dim );

	}

}

void workshop::views_wiring_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const wiring_sheet& sheet = made.wiring;
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	const animation::shelf_wiring* kept = sheet.path.empty ( ) ? nullptr : animation::shelf_wiring_find ( nullptr, sheet.path.get ( ) );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !kept || kept->failed ) {

		const char* said = kept ? kept->problem.get ( ) : "Select a character with a rig_3d, or make a rig with Component, 3D rig";

		views_scene_words ( made, paint, said, x + made.look.space_large, y + made.look.space_large, kept ? gui::style_color ( made.look, gui::tone::DANGER ) : dim );

		return;

	}

	const animation::wiring& shown = kept->made;

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t n = 0; n < shown.nodes.count ( ); n++ ) {

		for ( int32_t s = 0; s < animation::wiring_slots ( shown.nodes [ n ].kind ); s++ ) {

			const animation::wiring_input& input = shown.nodes [ n ].inputs [ s ];
			bool near = n == sheet.node || ( input.from == animation::wiring_from::NODE ? input.index == sheet.node : input.index == sheet.control );
			float from [ 2 ] = { };
			float to [ 2 ] = { };

			if ( input.from == animation::wiring_from::FIXED )
				continue;

			views_wiring_pin ( made, shown, { input.from, input.index, -1, true }, x, y, from );
			views_wiring_pin ( made, shown, { animation::wiring_from::NODE, n, s, false }, x, y, to );
			views_wiring_wire ( paint, from, to, near ? 2.0f : 1.5f, near ? accent : dim );

		}

	}

	if ( sheet.drag == RIG_DRAG_WIRE ) {

		const float to [ 2 ] = { made.ui.pointer.x, made.ui.pointer.y };
		float from [ 2 ] = { };

		views_wiring_pin ( made, shown, { static_cast < animation::wiring_from > ( sheet.drag_from ), sheet.drag_index, -1, true }, x, y, from );
		views_wiring_wire ( paint, from, to, 1.5f, accent );

	}

	for ( int32_t c = 0; c < shown.controls.count ( ); c++ ) {

		const animation::wiring_control& one = shown.controls [ c ];
		bool picked = c == sheet.control;
		float box [ 4 ] = { };
		stock::writer said;

		views_wiring_box ( made, shown, animation::wiring_from::CONTROL, c, x, y, box );
		said.add ( one.name ).add ( "  " ).real ( one.value );
		graphics::canvas_rounded ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 4.0f, gui::style_color ( made.look, gui::tone::RAISED ) );
		graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 4.0f, picked ? 2.0f : 1.0f, picked ? accent : gui::style_color ( made.look, gui::tone::BORDER ) );
		graphics::canvas_clip_push ( paint, box [ 0 ], box [ 1 ], box [ 2 ] - made.look.space, box [ 3 ] );
		views_scene_words ( made, paint, said.get ( ), box [ 0 ] + made.look.space, stock::round ( box [ 1 ] + ( RIG_BOX_TITLE - made.look.text ) * 0.5f ) - 2.0f, text );
		graphics::canvas_clip_pop ( paint );
		graphics::canvas_rounded ( paint, box [ 0 ] + box [ 2 ] - RIG_PIN, box [ 1 ] + RIG_BOX_TITLE * 0.5f - RIG_PIN, RIG_PIN * 2.0f, RIG_PIN * 2.0f, RIG_PIN, accent );

	}

	for ( int32_t n = 0; n < shown.nodes.count ( ); n++ )
		views_wiring_draw_node ( made, paint, shown, n, x, y );

	graphics::canvas_clip_pop ( paint );

}

workshop::rig_spot workshop::views_wiring_at ( const shell& made, const animation::wiring& shown, float x, float y, float px, float py ) {

	int32_t nodes = shown.nodes.count ( );

	for ( int32_t i = nodes + shown.controls.count ( ) - 1; i >= 0; i-- ) {

		bool control = i >= nodes;
		rig_spot spot;
		float box [ 4 ] = { };
		float pin [ 2 ] = { };

		spot.from = control ? animation::wiring_from::CONTROL : animation::wiring_from::NODE;
		spot.index = control ? i - nodes : i;
		spot.output = control || shown.nodes [ i ].kind < animation::wiring_kind::MOVE;
		views_wiring_pin ( made, shown, { spot.from, spot.index, -1, true }, x, y, pin );

		if ( spot.output && stock::abs ( px - pin [ 0 ] ) <= RIG_PIN_PICK && stock::abs ( py - pin [ 1 ] ) <= RIG_PIN_PICK )
			return spot;

		spot.output = false;

		for ( int32_t s = 0; !control && s < animation::wiring_slots ( shown.nodes [ i ].kind ); s++ ) {

			views_wiring_pin ( made, shown, { spot.from, spot.index, s, false }, x, y, pin );

			if ( stock::abs ( px - pin [ 0 ] ) > RIG_PIN_PICK || stock::abs ( py - pin [ 1 ] ) > RIG_BOX_LINE * 0.5f )
				continue;

			spot.slot = s;

			return spot;

		}

		views_wiring_box ( made, shown, spot.from, spot.index, x, y, box );

		if ( px >= box [ 0 ] && px < box [ 0 ] + box [ 2 ] && py >= box [ 1 ] && py < box [ 1 ] + box [ 3 ] )
			return spot;

	}

	return { };

}

void workshop::views_wiring_drop ( shell& made, const animation::wiring& shown, float x, float y ) {

	wiring_sheet& sheet = made.wiring;
	float px = made.ui.pointer.x;
	float py = made.ui.pointer.y;
	int32_t was = sheet.drag;

	sheet.drag = RIG_DRAG_NONE;

	if ( was == RIG_DRAG_MOVE && sheet.drag_index < shown.nodes.count ( ) && ( stock::abs ( px - sheet.drag_x ) >= RIG_DRAG_START || stock::abs ( py - sheet.drag_y ) >= RIG_DRAG_START ) ) {

		const animation::wiring_node& node = shown.nodes [ sheet.drag_index ];

		shell_act ( made, stock::writer ( ).add ( views_wiring_node_line ( made, node ) ).add ( " x=" ).real ( stock::round ( ( node.place [ 0 ] + px - sheet.drag_x ) / RIG_SNAP ) * RIG_SNAP ).add ( " y=" ).real ( stock::round ( ( node.place [ 1 ] + py - sheet.drag_y ) / RIG_SNAP ) * RIG_SNAP ).get ( ) );

		return;

	}

	if ( was != RIG_DRAG_WIRE )
		return;

	rig_spot to = views_wiring_at ( made, shown, x, y, px, py );
	rig_spot from = { static_cast < animation::wiring_from > ( sheet.drag_from ), sheet.drag_index, -1, true };

	if ( to.slot < 0 || from.index >= ( from.from == animation::wiring_from::CONTROL ? shown.controls.count ( ) : shown.nodes.count ( ) ) )
		return;

	const animation::wiring_node& into = shown.nodes [ to.index ];

	shell_act ( made, stock::writer ( ).add ( views_wiring_node_line ( made, into ) ).add ( " input=" ).add ( animation::wiring_shape_of ( into.kind ).slots [ to.slot ].name ).add ( " value=" ).add ( actions_quoted ( views_wiring_link ( shown, from, into, to.slot ) ) ).get ( ) );

}

void workshop::views_wiring_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	wiring_sheet& sheet = made.wiring;
	const animation::wiring* shown = views_wiring_load ( made );

	if ( !shown || made.play.playing ) {

		sheet.drag = RIG_DRAG_NONE;

		return;

	}

	if ( sheet.drag != RIG_DRAG_NONE && !ui.pointer.down ) {

		views_wiring_drop ( made, *shown, x, y );

		return;

	}

	if ( sheet.drag == RIG_DRAG_PAN ) {

		sheet.pan [ 0 ] += ui.pointer.x - sheet.drag_x;
		sheet.pan [ 1 ] += ui.pointer.y - sheet.drag_y;
		sheet.drag_x = ui.pointer.x;
		sheet.drag_y = ui.pointer.y;

		return;

	}

	if ( sheet.drag != RIG_DRAG_NONE || !ui.pointer.down || ui.was_down || !gui::input_hits ( ui.pointer, x, y, width, height ) || gui::nodes_over_block ( ui ) )
		return;

	rig_spot hit = views_wiring_at ( made, *shown, x, y, ui.pointer.x, ui.pointer.y );

	sheet.drag_x = ui.pointer.x;
	sheet.drag_y = ui.pointer.y;
	sheet.drag_index = hit.index;
	sheet.drag_from = static_cast < int32_t > ( hit.from );

	if ( hit.output ) {

		sheet.drag = RIG_DRAG_WIRE;

		return;

	}

	sheet.node = hit.from == animation::wiring_from::NODE ? hit.index : -1;
	sheet.control = hit.from == animation::wiring_from::CONTROL ? hit.index : -1;
	sheet.drag = hit.index < 0 ? RIG_DRAG_PAN : hit.from == animation::wiring_from::NODE ? RIG_DRAG_MOVE : RIG_DRAG_NONE;

}
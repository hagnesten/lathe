#include "workshop/views/composing/composing.h"
#include "workshop/views/body/body.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/rehearsal/rehearsal.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/spread/spread.h"
#include "workshop/views/wiring/wiring.h"
#include "workshop/machining/machining.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/input/input.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t workshop::views_composing_picked ( const shell& made, const animation::machine& shown ) {

	return made.machine.pose.empty ( ) ? MACHINES_NONE : animation::composing_find ( shown, made.machine.pose.get ( ) );

}

bool workshop::views_composing_held ( const shell& made, const animation::machine& shown ) {

	return made.play.playing || !shown.from.empty ( );

}

workshop::action_line workshop::views_composing_line ( const shell& made, const char* action, const stock::text& pose ) {

	action_line line ( action );

	line.text ( "path", made.machine.path ).text ( "pose", pose );

	return line;

}

stock::text workshop::views_composing_kind ( const animation::machine& shown, const animation::pose_node& node ) {

	stock::writer said;
	bool played = node.kind == animation::pose_kind::LAYER;

	said.add ( animation::composing_shape ( node.kind ).name );

	if ( played )
		said.letter ( ' ' ).add ( node.layer >= 0 ? shown.layers [ node.layer ].name.get ( ) : "not picked yet" );

	if ( node.kind == animation::pose_kind::CLIP )
		said.letter ( ' ' ).add ( node.clip.empty ( ) ? "not picked yet" : node.clip.get ( ) );

	return said.take ( );

}

bool workshop::views_composing_timed ( const animation::pose_node& node ) {

	return animation::composing_shape ( node.kind ).amount && ( node.kind != animation::pose_kind::CLIP || node.layer < 0 );

}

stock::text workshop::views_composing_amount ( const animation::machine& shown, const animation::pose_node& node, const play::character_work* running ) {

	stock::writer said;
	bool named = node.parameter >= 0;
	bool scaled = animation::composing_amount ( node.kind ) > 0.0f;

	if ( running )
		return said.add ( "amount now " ).real ( stock::round ( animation::composing_value ( shown, node, running->input ) * 100.0f ) / 100.0f ).take ( );

	said.add ( "amount " );

	if ( named )
		said.add ( shown.parameters [ node.parameter ].name );

	if ( !named )
		said.real ( node.amount );
	else if ( node.amount != animation::composing_amount ( node.kind ) )
		said.add ( scaled ? " times " : " plus " ).real ( node.amount );

	return said.take ( );

}

int32_t workshop::views_composing_lines ( const animation::pose_node& node ) {

	return views_composing_timed ( node ) ? 2 : 1;

}

void workshop::views_composing_box ( const shell& made, const animation::machine& shown, int32_t node, float x, float y, float* out ) {

	const machine_sheet& sheet = made.machine;
	float across = 0.0f;
	float down = 0.0f;
	int32_t lines = 1;

	if ( node < shown.nodes.count ( ) ) {

		const animation::pose_node& one = shown.nodes [ node ];

		across = one.place [ 0 ];
		down = one.place [ 1 ];
		lines = views_composing_lines ( one ) + animation::composing_slots ( one.kind );

	} else {

		for ( const animation::pose_node& one : shown.nodes )
			across = stock::max ( across, one.place [ 0 ] + COMPOSING_ACROSS );

		down = shown.result >= 0 ? shown.nodes [ shown.result ].place [ 1 ] : 0.0f;

	}

	if ( sheet.drag == MACHINING_DRAG_MOVE && sheet.drag_state == node ) {

		across = stock::round ( ( across + made.ui.pointer.x - sheet.drag_x ) / RIG_SNAP ) * RIG_SNAP;
		down = stock::round ( ( down + made.ui.pointer.y - sheet.drag_y ) / RIG_SNAP ) * RIG_SNAP;

	}

	out [ 0 ] = stock::round ( x + RIG_MARGIN + sheet.pan [ 0 ] + across );
	out [ 1 ] = stock::round ( y + RIG_MARGIN + sheet.pan [ 1 ] + down );
	out [ 2 ] = RIG_BOX_WIDTH;
	out [ 3 ] = RIG_BOX_TITLE + static_cast < float > ( lines ) * RIG_BOX_LINE + RIG_BOX_END;

}

void workshop::views_composing_pin ( const shell& made, const animation::machine& shown, const pose_spot& at, float x, float y, float* out ) {

	float box [ 4 ] = { };
	int32_t before = at.node < shown.nodes.count ( ) ? views_composing_lines ( shown.nodes [ at.node ] ) : 0;

	views_composing_box ( made, shown, at.node, x, y, box );
	out [ 0 ] = at.output ? box [ 0 ] + box [ 2 ] : box [ 0 ];
	out [ 1 ] = at.output ? box [ 1 ] + RIG_BOX_TITLE * 0.5f : box [ 1 ] + RIG_BOX_TITLE + ( static_cast < float > ( before + at.slot ) + 0.5f ) * RIG_BOX_LINE;

}

workshop::pose_spot workshop::views_composing_at ( const shell& made, const animation::machine& shown, float x, float y, float px, float py ) {

	int32_t nodes = shown.nodes.count ( );

	for ( int32_t n = nodes; n >= 0; n-- ) {

		float box [ 4 ] = { };
		float pin [ 2 ] = { };
		int32_t slots = n < nodes ? animation::composing_slots ( shown.nodes [ n ].kind ) : 1;

		views_composing_pin ( made, shown, { n, -1, true }, x, y, pin );

		if ( n < nodes && stock::abs ( px - pin [ 0 ] ) <= RIG_PIN_PICK && stock::abs ( py - pin [ 1 ] ) <= RIG_PIN_PICK )
			return { n, -1, true };

		for ( int32_t s = 0; s < slots; s++ ) {

			views_composing_pin ( made, shown, { n, s, false }, x, y, pin );

			if ( stock::abs ( px - pin [ 0 ] ) <= RIG_PIN_PICK && stock::abs ( py - pin [ 1 ] ) <= RIG_BOX_LINE * 0.5f )
				return { n, s, false };

		}

		views_composing_box ( made, shown, n, x, y, box );

		if ( px >= box [ 0 ] && px < box [ 0 ] + box [ 2 ] && py >= box [ 1 ] && py < box [ 1 ] + box [ 3 ] )
			return { n, -1, false };

	}

	return { };

}

void workshop::views_composing_frame ( const shell& made, graphics::canvas& paint, const float* box, bool picked ) {

	graphics::canvas_rounded ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 4.0f, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 4.0f, picked ? 2.0f : 1.0f, gui::style_color ( made.look, picked ? gui::tone::ACCENT : gui::tone::BORDER ) );

}

void workshop::views_composing_dot ( graphics::canvas& paint, const float* pin, const float* color ) {

	graphics::canvas_rounded ( paint, pin [ 0 ] - RIG_PIN, pin [ 1 ] - RIG_PIN, RIG_PIN * 2.0f, RIG_PIN * 2.0f, RIG_PIN, color );

}

void workshop::views_composing_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const animation::machine* shown = views_machine_load ( made );
	play::character_work running;
	uint8_t needed [ MACHINES_POSES_MOST ] = { };

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !shown )
		return;

	if ( shown->nodes.empty ( ) ) {

		views_scene_words ( made, paint, "The layers are put together in their order", x + made.look.space_large, y + made.look.space_large, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );

		return;

	}

	const play::character_work* live = shown->result >= 0 && views_rehearsal_running ( made, *shown, running ) ? &running : nullptr;

	if ( live )
		animation::composing_needs ( *shown, live->input, needed );

	graphics::canvas_clip_push ( paint, x, y, width, height );
	views_composing_draw_wires ( made, paint, *shown, live, needed, x, y );
	views_composing_draw_character ( made, paint, *shown, x, y );

	for ( int32_t n = 0; n < shown->nodes.count ( ); n++ )
		views_composing_draw_node ( made, paint, *shown, n, live, !live || needed [ n ], x, y );

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_composing_draw_wires ( shell& made, graphics::canvas& paint, const animation::machine& shown, const play::character_work* running, const uint8_t* needed, float x, float y ) {

	const machine_sheet& sheet = made.machine;
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	int32_t picked = views_composing_picked ( made, shown );
	float from [ 2 ] = { };
	float to [ 2 ] = { };

	for ( int32_t n = 0; n < shown.nodes.count ( ); n++ ) {

		const animation::pose_node& node = shown.nodes [ n ];

		for ( int32_t s = 0; s < animation::composing_slots ( node.kind ); s++ ) {

			if ( node.inputs [ s ] < 0 )
				continue;

			bool near = running ? needed [ n ] && animation::composing_uses ( shown, node, s, running->input ) : picked >= 0 && ( n == picked || node.inputs [ s ] == picked );

			views_composing_pin ( made, shown, { node.inputs [ s ], -1, true }, x, y, from );
			views_composing_pin ( made, shown, { n, s, false }, x, y, to );
			views_wiring_wire ( paint, from, to, near ? 2.0f : 1.5f, near ? accent : dim );

		}

	}

	if ( shown.result >= 0 ) {

		views_composing_pin ( made, shown, { shown.result, -1, true }, x, y, from );
		views_composing_pin ( made, shown, { shown.nodes.count ( ), 0, false }, x, y, to );
		views_wiring_wire ( paint, from, to, 2.0f, accent );

	}

	if ( sheet.drag != MACHINING_DRAG_LINK || sheet.drag_state >= shown.nodes.count ( ) )
		return;

	const float held [ 2 ] = { made.ui.pointer.x, made.ui.pointer.y };

	views_composing_pin ( made, shown, { sheet.drag_state, -1, true }, x, y, from );
	views_wiring_wire ( paint, from, held, 1.5f, accent );

}

void workshop::views_composing_draw_node ( shell& made, graphics::canvas& paint, const animation::machine& shown, int32_t index, const play::character_work* running, bool used, float x, float y ) {

	const animation::pose_node& node = shown.nodes [ index ];
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	float inset = made.look.space;
	float box [ 4 ] = { };
	float pin [ 2 ] = { };

	views_composing_box ( made, shown, index, x, y, box );
	views_composing_frame ( made, paint, box, index == views_composing_picked ( made, shown ) );
	graphics::canvas_clip_push ( paint, box [ 0 ], box [ 1 ], box [ 2 ] - inset, box [ 3 ] );
	views_scene_words ( made, paint, node.name.get ( ), box [ 0 ] + inset, stock::round ( box [ 1 ] + ( RIG_BOX_TITLE - made.look.text ) * 0.5f ) - 2.0f, used ? gui::style_color ( made.look, gui::tone::TEXT ) : dim );

	float down = box [ 1 ] + RIG_BOX_TITLE + stock::round ( ( RIG_BOX_LINE - made.look.text ) * 0.5f ) - 2.0f;

	views_scene_words ( made, paint, views_composing_kind ( shown, node ).get ( ), box [ 0 ] + inset, down, dim );
	down += RIG_BOX_LINE;

	if ( views_composing_timed ( node ) ) {

		views_scene_words ( made, paint, views_composing_amount ( shown, node, running ).get ( ), box [ 0 ] + inset, down, dim );
		down += RIG_BOX_LINE;

	}

	for ( int32_t s = 0; s < animation::composing_slots ( node.kind ); s++ ) {

		views_scene_words ( made, paint, animation::composing_shape ( node.kind ).slots [ s ], box [ 0 ] + inset, down, dim );
		down += RIG_BOX_LINE;

	}

	graphics::canvas_clip_pop ( paint );
	views_composing_pin ( made, shown, { index, -1, true }, x, y, pin );
	views_composing_dot ( paint, pin, accent );

	for ( int32_t s = 0; s < animation::composing_slots ( node.kind ); s++ ) {

		views_composing_pin ( made, shown, { index, s, false }, x, y, pin );
		views_composing_dot ( paint, pin, node.inputs [ s ] >= 0 ? accent : dim );

	}

}

void workshop::views_composing_draw_character ( shell& made, graphics::canvas& paint, const animation::machine& shown, float x, float y ) {

	float inset = made.look.space;
	float box [ 4 ] = { };
	float pin [ 2 ] = { };
	int32_t index = shown.nodes.count ( );

	views_composing_box ( made, shown, index, x, y, box );
	views_composing_frame ( made, paint, box, false );
	views_scene_words ( made, paint, "Character", box [ 0 ] + inset, stock::round ( box [ 1 ] + ( RIG_BOX_TITLE - made.look.text ) * 0.5f ) - 2.0f, gui::style_color ( made.look, gui::tone::TEXT ) );
	views_scene_words ( made, paint, "shows", box [ 0 ] + inset, box [ 1 ] + RIG_BOX_TITLE + stock::round ( ( RIG_BOX_LINE - made.look.text ) * 0.5f ) - 2.0f, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );
	views_composing_pin ( made, shown, { index, 0, false }, x, y, pin );
	views_composing_dot ( paint, pin, gui::style_color ( made.look, shown.result >= 0 ? gui::tone::ACCENT : gui::tone::TEXT_DIM ) );

}

void workshop::views_composing_bar ( shell& made, const animation::machine& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	int32_t bar = gui::row ( ui, "poses bar", made.look.space_small );
	bool own = shown.from.empty ( );
	stock::list < stock::text > kinds;
	int32_t picked = -1;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( views_space_tool_button ( made, "Back to the states", "machine_edit", gui::glyph::HIERARCHY, false ) )
		wanted = action_line ( "machine_edit" ).text ( "path", sheet.path ).truth ( "poses", false ).take ( );

	gui::tip ( ui, gui::label ( ui, stock::writer ( ).add ( "Poses of " ).add ( stock::path_name ( sheet.path ) ).get ( ), gui::tone::TEXT_DIM ), sheet.path.get ( ) );

	if ( own && shown.nodes.empty ( ) && views_space_tool_button ( made, "Wire poses", "machine_poses_start", gui::glyph::ADD, false ) )
		wanted = action_line ( "machine_poses_start" ).text ( "path", sheet.path ).take ( );

	for ( const animation::pose_shape& shape : animation::composing_shapes )
		kinds.push ( stock::text ( shape.name ) );

	if ( own && !shown.nodes.empty ( ) && gui::choice ( ui, "pose kind", "Add pose", kinds, picked ) && picked >= 0 && picked < kinds.count ( ) ) {

		animation::pose_node place;
		action_line line ( "machine_pose_add" );
		stock::list < stock::text > clips;
		stock::text name = views_machine_free_name ( stock::writer ( ).add ( kinds [ picked ] ).letter ( ' ' ).get ( ), 1, [ & ] ( const char* tried ) {

			return animation::composing_find ( shown, tried ) >= 0;

		} );

		animation::composing_place ( place, shown.nodes.count ( ) );
		views_spread_clips ( made, shown, clips );
		line.text ( "path", sheet.path ).text ( "name", name ).text ( "kind", kinds [ picked ] ).real ( "x", place.place [ 0 ] - sheet.pan [ 0 ] ).real ( "y", place.place [ 1 ] - sheet.pan [ 1 ] );

		if ( picked == static_cast < int32_t > ( animation::pose_kind::LAYER ) )
			line.text ( "layer", shown.layers [ 0 ].name );

		if ( picked == static_cast < int32_t > ( animation::pose_kind::CLIP ) && !clips.empty ( ) )
			line.text ( "clip", clips [ 0 ] );

		sheet.pose = name;
		wanted = line.take ( );

	}

	if ( own && !shown.nodes.empty ( ) && views_space_tool_button ( made, "Remove pose graph", "machine_poses_stop", gui::glyph::REMOVE, false ) )
		wanted = action_line ( "machine_poses_stop" ).text ( "path", sheet.path ).take ( );

	views_rehearsal_button ( made, REHEARSAL_MACHINE, wanted );

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ bar ].id );

	gui::space ( ui, "poses gap", 1.0f );

	if ( room && room->width >= MACHINE_HINT_ROOM && !shown.nodes.empty ( ) )
		gui::label ( ui, own ? "Drag from a dot on the right to one on the left to connect them" : stock::writer ( ).add ( "Its poses come from " ).add ( shown.from ).get ( ), gui::tone::TEXT_DIM );

	gui::end ( ui );

}

void workshop::views_composing_side ( shell& made, const animation::machine& shown, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t side = gui::scroller ( ui, "poses side", made.look.space_small, made.look.space_small );
	int32_t picked = views_composing_picked ( made, shown );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );
	views_machine_parameters ( made, shown, width, wanted );

	if ( picked >= 0 )
		views_composing_node ( made, shown, shown.nodes [ picked ], wanted );
	else if ( !shown.nodes.empty ( ) )
		gui::label ( ui, "No pose selected", gui::tone::TEXT_DIM );

	gui::end ( ui );

}

bool workshop::views_composing_field ( shell& made, const char* label, const char* value, bool held, int32_t index, stock::text& typed ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "pose field", made.look.space_small, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, label, gui::tone::TEXT_DIM, POSES_LABELS + index ), RIG_LABEL_WIDTH, 0.0f );

	int32_t place = ui.nodes.count ( );
	bool changed = views_machine_typed ( made, "pose value", value, held, POSES_LABELS + index, typed );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

	return changed;

}

bool workshop::views_composing_choice ( shell& made, const char* label, const char* now, const stock::list < stock::text >& options, bool held, int32_t index, stock::text& typed ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "pose choice", made.look.space_small, 0.0f, index );
	int32_t picked = options.find ( stock::text ( now ) );
	int32_t was = picked;

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, label, gui::tone::TEXT_DIM, POSES_LABELS + index ), RIG_LABEL_WIDTH, 0.0f );

	if ( held )
		gui::label ( ui, now, gui::tone::TEXT, POSES_SLOTS + index );

	bool changed = !held && gui::choice ( ui, label, now, options, picked, index ) && picked >= 0 && picked < options.count ( ) && picked != was;

	if ( changed )
		typed = options [ picked ];

	gui::end ( ui );

	return changed;

}

void workshop::views_composing_node ( shell& made, const animation::machine& shown, const animation::pose_node& node, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const animation::pose_shape& shape = animation::composing_shape ( node.kind );
	int32_t index = animation::composing_find ( shown, node.name.get ( ) );
	bool held = views_composing_held ( made, shown );
	bool clip = node.kind == animation::pose_kind::CLIP;
	stock::list < stock::text > names;
	stock::text typed;

	gui::tip ( ui, gui::label ( ui, stock::writer ( ).add ( "Pose, " ).add ( shape.name ).get ( ) ), shape.tip );

	if ( views_composing_field ( made, "Name", node.name.get ( ), held, 0, typed ) && !typed.empty ( ) ) {

		wanted = views_composing_line ( made, "machine_pose_set", node.name ).text ( "name", typed ).take ( );
		made.machine.pose = animation::composing_find ( shown, typed.get ( ) ) < 0 ? typed : node.name;

	}

	if ( shape.clip ) {

		views_spread_clips ( made, shown, names );

		if ( views_composing_choice ( made, "Clip", node.clip.empty ( ) ? "Pick a clip" : node.clip.get ( ), names, held, 1, typed ) )
			wanted = views_composing_line ( made, "machine_pose_set", node.name ).text ( "clip", typed ).take ( );

	}

	if ( shape.layer ) {

		names.clear ( );
		names.push ( stock::text ( "none" ) );

		for ( const animation::machine_layer& layer : shown.layers )
			names.push ( layer.name );

		if ( views_composing_choice ( made, clip ? "In step with" : "Layer", node.layer >= 0 ? shown.layers [ node.layer ].name.get ( ) : "none", names, held, 2, typed ) )
			wanted = views_composing_line ( made, "machine_pose_set", node.name ).text ( "layer", typed ).take ( );

	}

	if ( views_composing_timed ( node ) ) {

		const char* label = !clip ? "Amount" : node.parameter >= 0 ? "Starts at" : "Seconds";

		names.clear ( );
		names.push ( stock::text ( "none" ) );

		for ( const animation::machine_parameter& one : shown.parameters )
			names.push ( one.name );

		if ( views_composing_field ( made, label, stock::writer ( ).real ( node.amount ).get ( ), held, 3, typed ) && !typed.empty ( ) )
			wanted = views_composing_line ( made, "machine_pose_set", node.name ).text ( "amount", typed ).take ( );

		if ( views_composing_choice ( made, "Set by", node.parameter >= 0 ? shown.parameters [ node.parameter ].name.get ( ) : "none", names, held, 4, typed ) )
			wanted = views_composing_line ( made, "machine_pose_set", node.name ).text ( "parameter", typed ).take ( );

	}

	if ( shape.mask ) {

		stock::writer joints;

		for ( const stock::text& joint : node.mask )
			joints.add ( joints.size ( ) > 0 ? " " : "" ).add ( joint );

		if ( views_composing_field ( made, "Joints", node.mask.empty ( ) ? "all" : joints.get ( ), held, 5, typed ) )
			wanted = views_composing_line ( made, "machine_pose_set", node.name ).text ( "mask", typed.empty ( ) ? stock::text ( "all" ) : typed ).take ( );

	}

	names.clear ( );
	names.push ( stock::text ( "none" ) );

	for ( int32_t n = 0; n < shown.nodes.count ( ); n++ )
		if ( n != index )
			names.push ( shown.nodes [ n ].name );

	for ( int32_t s = 0; s < animation::composing_slots ( node.kind ); s++ )
		if ( views_composing_choice ( made, views_body_title ( shape.slots [ s ] ).get ( ), node.inputs [ s ] >= 0 ? shown.nodes [ node.inputs [ s ] ].name.get ( ) : "none", names, held, 6 + s, typed ) )
			wanted = views_composing_line ( made, "machine_pose_set", node.name ).text ( "input", shape.slots [ s ] ).text ( "value", typed ).take ( );

	gui::row ( ui, "pose buttons", made.look.space_small );

	if ( !held && index != shown.result && gui::button ( ui, "Show this", POSES_SHOW ) )
		wanted = views_composing_line ( made, "machine_pose_set", node.name ).truth ( "shown", true ).take ( );

	if ( !held && ( index != shown.result || shown.nodes.count ( ) == 1 ) && gui::button ( ui, "Remove", POSES_REMOVE ) )
		wanted = views_composing_line ( made, "machine_pose_remove", node.name ).take ( );

	gui::end ( ui );

}

void workshop::views_composing_drop ( shell& made, const animation::machine& shown, float x, float y ) {

	machine_sheet& sheet = made.machine;
	float across = made.ui.pointer.x - sheet.drag_x;
	float down = made.ui.pointer.y - sheet.drag_y;
	int32_t was = sheet.drag;
	int32_t from = sheet.drag_state;

	sheet.drag = MACHINING_DRAG_NONE;

	if ( from < 0 || from >= shown.nodes.count ( ) || views_composing_held ( made, shown ) )
		return;

	const animation::pose_node& node = shown.nodes [ from ];

	if ( was == MACHINING_DRAG_MOVE && ( stock::abs ( across ) >= RIG_DRAG_START || stock::abs ( down ) >= RIG_DRAG_START ) )
		shell_act ( made, views_composing_line ( made, "machine_pose_set", node.name ).real ( "x", stock::round ( ( node.place [ 0 ] + across ) / RIG_SNAP ) * RIG_SNAP ).real ( "y", stock::round ( ( node.place [ 1 ] + down ) / RIG_SNAP ) * RIG_SNAP ).take ( ).get ( ) );

	if ( was != MACHINING_DRAG_LINK )
		return;

	pose_spot to = views_composing_at ( made, shown, x, y, made.ui.pointer.x, made.ui.pointer.y );

	if ( to.slot < 0 )
		return;

	if ( to.node == shown.nodes.count ( ) ) {

		shell_act ( made, views_composing_line ( made, "machine_pose_set", node.name ).truth ( "shown", true ).take ( ).get ( ) );

		return;

	}

	const animation::pose_node& into = shown.nodes [ to.node ];

	shell_act ( made, views_composing_line ( made, "machine_pose_set", into.name ).text ( "input", animation::composing_shape ( into.kind ).slots [ to.slot ] ).text ( "value", node.name ).take ( ).get ( ) );

}

void workshop::views_composing_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	const animation::machine* shown = views_machine_load ( made );

	if ( !shown || shown->nodes.empty ( ) ) {

		sheet.drag = MACHINING_DRAG_NONE;

		return;

	}

	if ( sheet.drag != MACHINING_DRAG_NONE && !ui.pointer.down ) {

		views_composing_drop ( made, *shown, x, y );

		return;

	}

	if ( sheet.drag == MACHINING_DRAG_PAN ) {

		sheet.pan [ 0 ] += ui.pointer.x - sheet.drag_x;
		sheet.pan [ 1 ] += ui.pointer.y - sheet.drag_y;
		sheet.drag_x = ui.pointer.x;
		sheet.drag_y = ui.pointer.y;

		return;

	}

	if ( sheet.drag != MACHINING_DRAG_NONE || !ui.pointer.down || ui.was_down || !gui::input_hits ( ui.pointer, x, y, width, height ) || gui::nodes_over_block ( ui ) )
		return;

	pose_spot hit = views_composing_at ( made, *shown, x, y, ui.pointer.x, ui.pointer.y );
	bool node = hit.node >= 0 && hit.node < shown->nodes.count ( );
	bool held = views_composing_held ( made, *shown );

	sheet.drag_x = ui.pointer.x;
	sheet.drag_y = ui.pointer.y;
	sheet.drag_state = hit.node;

	if ( !hit.output )
		sheet.pose = node ? shown->nodes [ hit.node ].name : stock::text ( );

	if ( hit.node < 0 )
		sheet.drag = MACHINING_DRAG_PAN;
	else if ( node && !held )
		sheet.drag = hit.output ? MACHINING_DRAG_LINK : MACHINING_DRAG_MOVE;

}
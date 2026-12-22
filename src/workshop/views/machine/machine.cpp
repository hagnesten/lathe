#include "workshop/views/machine/machine.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/motion/motion.h"
#include "workshop/views/spread/spread.h"
#include "workshop/machining/machining.h"
#include "animation/skeletal/shelf/shelf.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/input/input.h"
#include "world/store/store.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::views_machine ( shell& made ) {

	gui::context& ui = made.ui;

	views_machine_follow ( made );

	const animation::machine* shown = views_machine_load ( made );
	int32_t box = gui::panel ( ui, "machine", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	const animation::machine_state* spread = shown ? views_spread_state ( made, *shown ) : nullptr;

	gui::grow ( ui, box, 1.0f );

	if ( spread ) {

		views_motion_play ( made );
		views_spread_bar ( made, *shown, *spread, wanted );

	} else {

		views_machine_bar ( made, shown, wanted );

	}

	int32_t body = gui::row ( ui, "machine body", made.look.space_small );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ body ].id );
	float side = room ? stock::clamp ( stock::round ( room->width * MACHINE_SIDE_SHARE ), MACHINE_SIDE_LEAST, MACHINE_SIDE ) : MACHINE_SIDE;

	gui::grow ( ui, body, 1.0f );

	int32_t at = spread ? gui::viewport ( ui, "spread plot", views_spread_draw, &made ) : gui::viewport ( ui, "machine graph", views_machine_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	gui::grow ( ui, at, 1.0f );

	if ( spread )
		views_spread_side ( made, *shown, *spread, side, wanted );
	else if ( shown )
		views_machine_side ( made, *shown, side, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) ) {

		shell_act ( made, wanted.get ( ) );

		return;

	}

	if ( before && spread )
		views_spread_input ( made, before->x, before->y, before->width, before->height );
	else if ( before )
		views_machine_input ( made, before->x, before->y, before->width, before->height );

}

void workshop::views_machine_follow ( shell& made ) {

	machine_sheet& sheet = made.machine;

	if ( made.selected == sheet.followed )
		return;

	sheet.followed = made.selected;

	if ( !made.doc || !made.doc->in || !made.selected )
		return;

	const world::world& in = *made.doc->in;
	world::entity one = world::scenes_find ( in, made.selected );

	if ( !one.valid ( ) || in.types.animator_3d < 0 || !world::world_has ( in, one, in.types.animator_3d ) )
		return;

	world::store_handle handle;

	stock::bytes_copy ( &handle, world::world_read ( in, one, in.types.animator_3d ), 8 );

	const char* path = world::store_text ( in.data, handle );

	if ( !path || !path [ 0 ] || sheet.path == path )
		return;

	sheet.path = stock::text ( path );
	sheet.layer = 0;
	sheet.state = -1;
	sheet.transition = -1;
	sheet.point = -1;
	sheet.spread = false;
	sheet.probed = false;
	sheet.drag = MACHINING_DRAG_NONE;

}

const animation::machine* workshop::views_machine_load ( const shell& made ) {

	if ( made.machine.path.empty ( ) )
		return nullptr;

	const animation::shelf_machine* kept = animation::shelf_machine_find ( made.machine.path.get ( ) );

	return kept && !kept->failed && made.machine.layer >= 0 && made.machine.layer < kept->made.layers.count ( ) ? &kept->made : nullptr;

}

stock::text workshop::views_machine_target ( const shell& made, const animation::machine& shown ) {

	stock::writer out;

	out.add ( " path=" ).add ( actions_quoted ( made.machine.path ) ).add ( " layer=" ).add ( actions_quoted ( shown.layers [ made.machine.layer ].name ) );

	return out.take ( );

}

stock::text workshop::views_machine_state_line ( const shell& made, const animation::machine& shown, const char* action, const stock::text& state ) {

	stock::writer out;

	out.add ( action ).add ( views_machine_target ( made, shown ) ).add ( " state=" ).add ( actions_quoted ( state ) );

	return out.take ( );

}

uint64_t workshop::views_machine_character ( const shell& made ) {

	if ( !made.doc || !made.doc->in || !made.selected )
		return 0;

	const world::world& in = *made.doc->in;
	world::entity one = world::scenes_find ( in, made.selected );

	if ( !one.valid ( ) || in.types.skeleton_3d < 0 || !world::world_has ( in, one, in.types.skeleton_3d ) || !world::world_has ( in, one, in.types.animator_3d ) )
		return 0;

	world::store_handle handle;

	stock::bytes_copy ( &handle, world::world_read ( in, one, in.types.animator_3d ), 8 );

	const char* path = world::store_text ( in.data, handle );

	return path && made.machine.path == path ? made.selected : 0;

}

void workshop::views_machine_bar ( shell& made, const animation::machine* shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	int32_t bar = gui::row ( ui, "machine bar", made.look.space_small );

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( !shown ) {

		gui::label ( ui, sheet.path.empty ( ) ? "No state machine" : sheet.path.get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	stock::text target = views_machine_target ( made, *shown );
	const animation::machine_layer& layer = shown->layers [ sheet.layer ];
	stock::list < stock::text > names;
	int32_t picked = sheet.layer;

	for ( const animation::machine_layer& one : shown->layers )
		names.push ( one.name );

	gui::label ( ui, sheet.path.get ( ), gui::tone::TEXT_DIM );

	if ( gui::choice ( ui, "machine layer", layer.name.get ( ), names, picked ) && picked >= 0 && picked < names.count ( ) )
		wanted = stock::text ( stock::writer ( ).add ( "machine_edit path=\"" ).add ( sheet.path ).add ( "\" layer=\"" ).add ( names [ picked ] ).letter ( '"' ).get ( ) );

	if ( views_space_tool_button ( made, "Add state", "machine_state_add", gui::glyph::ADD, false ) ) {

		int32_t count = layer.states.count ( );
		int32_t number = count + 1;
		stock::writer named;

		named.add ( "State " ).number ( number );

		while ( animation::machines_state_find ( layer, named.get ( ) ) >= 0 ) {

			named.clear ( );
			named.add ( "State " ).number ( ++number );

		}

		wanted = stock::text ( stock::writer ( ).add ( "machine_state_add" ).add ( target ).add ( " name=\"" ).add ( named.get ( ) ).add ( "\" clip=\"" ).add ( layer.states [ 0 ].points [ 0 ].clip ).add ( "\" x=" ).real ( static_cast < float > ( count % 4 ) * ( MACHINE_BOX_WIDTH + MACHINE_GAP ) - sheet.pan [ 0 ] ).add ( " y=" ).real ( static_cast < float > ( count / 4 ) * ( MACHINE_BOX_HEIGHT + MACHINE_GAP ) - sheet.pan [ 1 ] ).get ( ) );

	}

	if ( views_space_tool_button ( made, "Add parameter", "machine_parameter_add", gui::glyph::KEYS, false ) ) {

		int32_t number = shown->parameters.count ( ) + 1;
		stock::writer named;

		named.add ( "parameter" ).number ( number );

		while ( animation::machines_parameter_find ( *shown, named.get ( ) ) >= 0 ) {

			named.clear ( );
			named.add ( "parameter" ).number ( ++number );

		}

		wanted = stock::text ( stock::writer ( ).add ( "machine_parameter_add path=\"" ).add ( sheet.path ).add ( "\" name=" ).add ( named.get ( ) ).get ( ) );

	}

	if ( views_space_tool_button ( made, "Add layer", "machine_layer_add", gui::glyph::LIST, false ) ) {

		int32_t number = shown->layers.count ( ) + 1;
		stock::writer named;

		named.add ( "Layer " ).number ( number );

		while ( animation::machines_layer_find ( *shown, named.get ( ) ) >= 0 ) {

			named.clear ( );
			named.add ( "Layer " ).number ( ++number );

		}

		wanted = stock::text ( stock::writer ( ).add ( "machine_layer_add path=\"" ).add ( sheet.path ).add ( "\" name=\"" ).add ( named.get ( ) ).add ( "\" clip=\"" ).add ( layer.states [ 0 ].points [ 0 ].clip ).letter ( '"' ).get ( ) );

	}

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ bar ].id );

	gui::space ( ui, "machine gap", 1.0f );

	if ( room && room->width >= MACHINE_HINT_ROOM )
		gui::label ( ui, "Drag a state to move it, Shift+drag to connect it", gui::tone::TEXT_DIM );

	gui::end ( ui );

}

void workshop::views_machine_side ( shell& made, const animation::machine& shown, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	stock::text target = views_machine_target ( made, shown );
	const animation::machine_layer& layer = shown.layers [ sheet.layer ];
	int32_t side = gui::scroller ( ui, "machine side", made.look.space_small, made.look.space_small );
	stock::text typed;

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );
	gui::label ( ui, "Parameters" );

	if ( shown.parameters.empty ( ) )
		gui::label ( ui, "None yet", gui::tone::TEXT_DIM );

	for ( int32_t p = 0; p < shown.parameters.count ( ); p++ ) {

		const animation::machine_parameter& one = shown.parameters [ p ];
		bool trigger = one.kind == animation::machine_value::TRIGGER;
		int32_t line = gui::row ( ui, "machine parameter", made.look.space_small );
		stock::writer value;

		gui::align ( ui, line, gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, one.name.get ( ), gui::tone::TEXT, p ), stock::round ( width * 0.35f ), 0.0f );
		value.real ( one.value );

		if ( trigger )
			gui::label ( ui, "trigger", gui::tone::TEXT_DIM, p );
		else if ( gui::field_kept ( gui::text_field ( ui, "machine parameter value", value.get ( ), typed, p ) ) && !( typed == value.get ( ) ) )
			wanted = stock::text ( stock::writer ( ).add ( "machine_parameter_set path=\"" ).add ( sheet.path ).add ( "\" name=" ).add ( one.name ).add ( " value=" ).add ( typed ).get ( ) );

		if ( gui::button ( ui, "Remove", p ) )
			wanted = stock::text ( stock::writer ( ).add ( "machine_parameter_remove path=\"" ).add ( sheet.path ).add ( "\" name=" ).add ( one.name ).get ( ) );

		gui::end ( ui );

	}

	if ( sheet.state >= 0 && sheet.state < layer.states.count ( ) ) {

		const animation::machine_state& state = layer.states [ sheet.state ];
		stock::writer clips;
		stock::writer timing;

		gui::label ( ui, sheet.state == layer.start ? "State, where the layer starts" : "State" );

		if ( gui::field_kept ( gui::text_field ( ui, "machine state name", state.name.get ( ), typed ) ) && !typed.empty ( ) && !( typed == state.name ) )
			wanted = stock::text ( stock::writer ( ).add ( "machine_state_set" ).add ( target ).add ( " state=\"" ).add ( state.name ).add ( "\" name=\"" ).add ( typed ).letter ( '"' ).get ( ) );

		for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

			if ( i > 0 )
				clips.add ( ", " );

			clips.add ( state.points [ i ].clip );

			if ( state.x >= 0 )
				clips.add ( " at " ).real ( state.points [ i ].x );

		}

		if ( state.x >= 0 && state.x < shown.parameters.count ( ) )
			clips.add ( " by " ).add ( shown.parameters [ state.x ].name );

		timing.add ( "speed " ).real ( state.speed ).add ( state.loop ? ", loops" : ", plays once" );
		gui::label ( ui, clips.get ( ), gui::tone::TEXT_DIM );
		gui::label ( ui, timing.get ( ), gui::tone::TEXT_DIM, 1 );

		uint64_t character = views_machine_character ( made );

		if ( gui::button ( ui, "Spread clips" ) )
			wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_edit", state.name ) ).add ( " spread=true" ).take ( );

		gui::row ( ui, "machine state buttons", made.look.space_small );

		if ( sheet.state != layer.start && gui::button ( ui, "Start here" ) )
			wanted = stock::text ( stock::writer ( ).add ( "machine_start" ).add ( target ).add ( " state=\"" ).add ( state.name ).letter ( '"' ).get ( ) );

		if ( character && sheet.layer == 0 && gui::button ( ui, "Preview" ) )
			wanted = stock::text ( stock::writer ( ).add ( "animation_preview_3d id=@" ).natural ( character ).add ( " state=\"" ).add ( state.name ).letter ( '"' ).get ( ) );

		if ( layer.states.count ( ) > 1 && gui::button ( ui, "Remove", MACHINE_STATE_REMOVE ) ) {

			wanted = stock::text ( stock::writer ( ).add ( "machine_state_remove" ).add ( target ).add ( " state=\"" ).add ( state.name ).letter ( '"' ).get ( ) );
			sheet.state = -1;

		}

		gui::end ( ui );

	}

	if ( sheet.transition >= 0 && sheet.transition < layer.transitions.count ( ) ) {

		const animation::machine_transition& one = layer.transitions [ sheet.transition ];
		stock::writer route;
		stock::writer when;
		stock::writer blend;
		stock::writer exit;

		route.add ( one.from == MACHINES_ANY ? "From anywhere" : layer.states [ one.from ].name.get ( ) ).add ( " to " ).add ( layer.states [ one.to ].name );
		machining_conditions_write ( shown, one.conditions, when );
		blend.real ( one.blend );
		exit.real ( one.exit );
		gui::label ( ui, "Transition" );
		gui::label ( ui, route.get ( ), gui::tone::TEXT_DIM );
		gui::label ( ui, "When, such as speed above 2", gui::tone::TEXT_DIM, 2 );

		if ( gui::field_kept ( gui::text_field ( ui, "machine transition when", when.get ( ), typed ) ) && !( typed == when.get ( ) ) )
			wanted = stock::text ( stock::writer ( ).add ( "machine_transition_set" ).add ( target ).add ( " index=" ).number ( sheet.transition ).add ( " when=\"" ).add ( typed.empty ( ) ? "none" : typed.get ( ) ).letter ( '"' ).get ( ) );

		gui::label ( ui, "Blend seconds", gui::tone::TEXT_DIM, 3 );

		if ( gui::field_kept ( gui::text_field ( ui, "machine transition blend", blend.get ( ), typed ) ) && !( typed == blend.get ( ) ) )
			wanted = stock::text ( stock::writer ( ).add ( "machine_transition_set" ).add ( target ).add ( " index=" ).number ( sheet.transition ).add ( " blend=" ).add ( typed ).get ( ) );

		gui::label ( ui, "Exit share, below 0 leaves at once", gui::tone::TEXT_DIM, 4 );

		if ( gui::field_kept ( gui::text_field ( ui, "machine transition exit", exit.get ( ), typed ) ) && !( typed == exit.get ( ) ) )
			wanted = stock::text ( stock::writer ( ).add ( "machine_transition_set" ).add ( target ).add ( " index=" ).number ( sheet.transition ).add ( " exit=" ).add ( typed ).get ( ) );

		gui::row ( ui, "machine transition buttons", made.look.space_small );

		if ( gui::button ( ui, one.sync ? "Stop keeping in step" : "Keep in step" ) )
			wanted = stock::text ( stock::writer ( ).add ( "machine_transition_set" ).add ( target ).add ( " index=" ).number ( sheet.transition ).add ( one.sync ? " sync=false" : " sync=true" ).get ( ) );

		if ( gui::button ( ui, "Remove", MACHINE_TRANSITION_REMOVE ) ) {

			wanted = stock::text ( stock::writer ( ).add ( "machine_transition_remove" ).add ( target ).add ( " index=" ).number ( sheet.transition ).get ( ) );
			sheet.transition = -1;

		}

		gui::end ( ui );

	}

	gui::end ( ui );

}

void workshop::views_machine_box ( const shell& made, const animation::machine_layer& layer, int32_t state, float x, float y, float& left, float& top ) {

	const machine_sheet& sheet = made.machine;
	float origin_x = x + MACHINE_MARGIN + MACHINE_BOX_WIDTH + MACHINE_GAP + sheet.pan [ 0 ];
	float origin_y = y + MACHINE_MARGIN + sheet.pan [ 1 ];

	if ( state == MACHINES_ANY ) {

		left = origin_x - MACHINE_BOX_WIDTH - MACHINE_GAP;
		top = origin_y;

		return;

	}

	float place_x = layer.states [ state ].place [ 0 ];
	float place_y = layer.states [ state ].place [ 1 ];

	if ( sheet.drag == MACHINING_DRAG_MOVE && sheet.drag_state == state ) {

		place_x = stock::round ( ( place_x + made.ui.pointer.x - sheet.drag_x ) / MACHINE_SNAP ) * MACHINE_SNAP;
		place_y = stock::round ( ( place_y + made.ui.pointer.y - sheet.drag_y ) / MACHINE_SNAP ) * MACHINE_SNAP;

	}

	left = stock::round ( origin_x + place_x );
	top = stock::round ( origin_y + place_y );

}

bool workshop::views_machine_ends ( const shell& made, const animation::machine_layer& layer, const animation::machine_transition& one, float x, float y, float* out ) {

	float from_left = 0.0f;
	float from_top = 0.0f;
	float to_left = 0.0f;
	float to_top = 0.0f;

	if ( one.to < 0 || one.to >= layer.states.count ( ) || one.from == one.to || ( one.from != MACHINES_ANY && ( one.from < 0 || one.from >= layer.states.count ( ) ) ) )
		return false;

	views_machine_box ( made, layer, one.from, x, y, from_left, from_top );
	views_machine_box ( made, layer, one.to, x, y, to_left, to_top );

	float half_x = MACHINE_BOX_WIDTH * 0.5f;
	float half_y = MACHINE_BOX_HEIGHT * 0.5f;
	float ax = from_left + half_x;
	float ay = from_top + half_y;
	float bx = to_left + half_x;
	float by = to_top + half_y;
	float dx = bx - ax;
	float dy = by - ay;
	float span = stock::sqrt ( dx * dx + dy * dy );

	if ( span < 1.0f )
		return false;

	float reach = stock::min ( dx != 0.0f ? half_x / stock::abs ( dx ) : 1.0e9f, dy != 0.0f ? half_y / stock::abs ( dy ) : 1.0e9f );

	if ( reach >= 0.5f )
		return false;

	float side_x = -dy / span * MACHINE_TWIN;
	float side_y = dx / span * MACHINE_TWIN;

	out [ 0 ] = ax + dx * reach + side_x;
	out [ 1 ] = ay + dy * reach + side_y;
	out [ 2 ] = bx - dx * reach + side_x;
	out [ 3 ] = by - dy * reach + side_y;

	return true;

}

void workshop::views_machine_arrow ( graphics::canvas& paint, const float* ends, float width, const float* color ) {

	float dx = ends [ 2 ] - ends [ 0 ];
	float dy = ends [ 3 ] - ends [ 1 ];
	float span = stock::max ( stock::sqrt ( dx * dx + dy * dy ), 0.001f );
	float ux = dx / span;
	float uy = dy / span;

	graphics::canvas_line ( paint, ends [ 0 ], ends [ 1 ], ends [ 2 ], ends [ 3 ], width, color );
	graphics::canvas_line ( paint, ends [ 2 ], ends [ 3 ], ends [ 2 ] - ux * MACHINE_HEAD - uy * MACHINE_HEAD * 0.5f, ends [ 3 ] - uy * MACHINE_HEAD + ux * MACHINE_HEAD * 0.5f, width, color );
	graphics::canvas_line ( paint, ends [ 2 ], ends [ 3 ], ends [ 2 ] - ux * MACHINE_HEAD + uy * MACHINE_HEAD * 0.5f, ends [ 3 ] - uy * MACHINE_HEAD - ux * MACHINE_HEAD * 0.5f, width, color );

}

void workshop::views_machine_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const machine_sheet& sheet = made.machine;
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );
	const float* raised = gui::style_color ( made.look, gui::tone::RAISED );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	const animation::shelf_machine* kept = sheet.path.empty ( ) ? nullptr : animation::shelf_machine_find ( sheet.path.get ( ) );

	if ( !kept || kept->failed || sheet.layer < 0 || sheet.layer >= kept->made.layers.count ( ) ) {

		const char* said = kept && kept->failed ? kept->problem.get ( ) : "Select a character whose animator_3d names a state machine, or make one with Component, State machine";

		views_scene_words ( made, paint, said, x + made.look.space_large, y + made.look.space_large, kept && kept->failed ? gui::style_color ( made.look, gui::tone::DANGER ) : dim );

		return;

	}

	const animation::machine& shown = kept->made;
	const animation::machine_layer& layer = shown.layers [ sheet.layer ];
	float ends [ 4 ] = { };

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t t = 0; t < layer.transitions.count ( ); t++ )
		if ( views_machine_ends ( made, layer, layer.transitions [ t ], x, y, ends ) )
			views_machine_arrow ( paint, ends, t == sheet.transition ? 2.0f : 1.5f, t == sheet.transition ? accent : dim );

	if ( sheet.drag == MACHINING_DRAG_LINK ) {

		float left = 0.0f;
		float top = 0.0f;

		views_machine_box ( made, layer, sheet.drag_state, x, y, left, top );
		ends [ 0 ] = left + MACHINE_BOX_WIDTH * 0.5f;
		ends [ 1 ] = top + MACHINE_BOX_HEIGHT * 0.5f;
		ends [ 2 ] = made.ui.pointer.x;
		ends [ 3 ] = made.ui.pointer.y;
		views_machine_arrow ( paint, ends, 1.5f, accent );

	}

	for ( int32_t s = MACHINES_ANY; s < layer.states.count ( ); s++ ) {

		if ( s == MACHINES_NONE )
			continue;

		float left = 0.0f;
		float top = 0.0f;
		bool picked = s == sheet.state;

		views_machine_box ( made, layer, s, x, y, left, top );
		graphics::canvas_rounded ( paint, left, top, MACHINE_BOX_WIDTH, MACHINE_BOX_HEIGHT, 4.0f, raised );
		graphics::canvas_frame ( paint, left, top, MACHINE_BOX_WIDTH, MACHINE_BOX_HEIGHT, 4.0f, picked ? 2.0f : 1.0f, picked ? accent : border );
		graphics::canvas_clip_push ( paint, left, top, MACHINE_BOX_WIDTH - made.look.space_small, MACHINE_BOX_HEIGHT );

		float line = stock::round ( top + ( MACHINE_BOX_HEIGHT - made.look.text * 2.0f ) * 0.5f ) - 2.0f;

		if ( s == MACHINES_ANY ) {

			views_scene_words ( made, paint, "From anywhere", left + made.look.space, line, text );
			views_scene_words ( made, paint, "leaves from every state", left + made.look.space, line + made.look.text, dim );

		} else {

			const animation::machine_state& state = layer.states [ s ];
			stock::writer clips;

			if ( s == layer.start )
				graphics::canvas_rectangle ( paint, left + 1.0f, top + 1.0f, MACHINE_MARK, MACHINE_BOX_HEIGHT - 2.0f, accent );

			clips.add ( state.points [ 0 ].clip );

			if ( state.points.count ( ) > 1 )
				clips.add ( " and " ).number ( state.points.count ( ) - 1 ).add ( " more" );

			bool plain = state.points.count ( ) == 1 && state.points [ 0 ].clip == state.name;

			views_scene_words ( made, paint, state.name.get ( ), left + made.look.space, plain ? stock::round ( top + ( MACHINE_BOX_HEIGHT - made.look.text ) * 0.5f ) - 2.0f : line, text );

			if ( !plain )
				views_scene_words ( made, paint, clips.get ( ), left + made.look.space, line + made.look.text, dim );

		}

		graphics::canvas_clip_pop ( paint );

	}

	graphics::canvas_clip_pop ( paint );

}

int32_t workshop::views_machine_state_at ( const shell& made, const animation::machine_layer& layer, float x, float y, float px, float py ) {

	for ( int32_t s = layer.states.count ( ) - 1; s >= MACHINES_ANY; s-- ) {

		if ( s == MACHINES_NONE )
			continue;

		float left = 0.0f;
		float top = 0.0f;

		views_machine_box ( made, layer, s, x, y, left, top );

		if ( px >= left && px < left + MACHINE_BOX_WIDTH && py >= top && py < top + MACHINE_BOX_HEIGHT )
			return s;

	}

	return MACHINES_NONE;

}

int32_t workshop::views_machine_transition_at ( const shell& made, const animation::machine_layer& layer, float x, float y, float px, float py ) {

	int32_t best = -1;
	float nearest = MACHINE_PICK;
	float ends [ 4 ] = { };

	for ( int32_t t = 0; t < layer.transitions.count ( ); t++ ) {

		if ( !views_machine_ends ( made, layer, layer.transitions [ t ], x, y, ends ) )
			continue;

		float dx = ends [ 2 ] - ends [ 0 ];
		float dy = ends [ 3 ] - ends [ 1 ];
		float along = stock::clamp ( ( ( px - ends [ 0 ] ) * dx + ( py - ends [ 1 ] ) * dy ) / stock::max ( dx * dx + dy * dy, 0.001f ), 0.0f, 1.0f );
		float gap_x = ends [ 0 ] + dx * along - px;
		float gap_y = ends [ 1 ] + dy * along - py;
		float distance = stock::sqrt ( gap_x * gap_x + gap_y * gap_y );

		if ( distance <= nearest ) {

			nearest = distance;
			best = t;

		}

	}

	return best;

}

void workshop::views_machine_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	const animation::machine* shown = views_machine_load ( made );

	if ( !shown || made.play.playing ) {

		sheet.drag = MACHINING_DRAG_NONE;

		return;

	}

	const animation::machine_layer& layer = shown->layers [ sheet.layer ];
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down;
	float px = ui.pointer.x;
	float py = ui.pointer.y;

	if ( sheet.drag != MACHINING_DRAG_NONE && !ui.pointer.down ) {

		int32_t was = sheet.drag;
		stock::text target = views_machine_target ( made, *shown );

		sheet.drag = MACHINING_DRAG_NONE;

		if ( was == MACHINING_DRAG_MOVE && sheet.drag_state >= 0 && sheet.drag_state < layer.states.count ( ) && ( stock::abs ( px - sheet.drag_x ) >= MACHINE_DRAG_START || stock::abs ( py - sheet.drag_y ) >= MACHINE_DRAG_START ) ) {

			const animation::machine_state& state = layer.states [ sheet.drag_state ];
			float place_x = stock::round ( ( state.place [ 0 ] + px - sheet.drag_x ) / MACHINE_SNAP ) * MACHINE_SNAP;
			float place_y = stock::round ( ( state.place [ 1 ] + py - sheet.drag_y ) / MACHINE_SNAP ) * MACHINE_SNAP;

			shell_act ( made, stock::writer ( ).add ( "machine_state_set" ).add ( target ).add ( " state=\"" ).add ( state.name ).add ( "\" x=" ).real ( place_x ).add ( " y=" ).real ( place_y ).get ( ) );

		} else if ( was == MACHINING_DRAG_LINK ) {

			int32_t to = views_machine_state_at ( made, layer, x, y, px, py );

			if ( to >= 0 && to != sheet.drag_state )
				shell_act ( made, stock::writer ( ).add ( "machine_transition_add" ).add ( target ).add ( " from=\"" ).add ( sheet.drag_state == MACHINES_ANY ? "any" : layer.states [ sheet.drag_state ].name.get ( ) ).add ( "\" to=\"" ).add ( layer.states [ to ].name ).letter ( '"' ).get ( ) );

		}

		return;

	}

	if ( sheet.drag == MACHINING_DRAG_PAN ) {

		sheet.pan [ 0 ] += px - sheet.drag_x;
		sheet.pan [ 1 ] += py - sheet.drag_y;
		sheet.drag_x = px;
		sheet.drag_y = py;

		return;

	}

	if ( sheet.drag != MACHINING_DRAG_NONE || !over || !started )
		return;

	int32_t hit = views_machine_state_at ( made, layer, x, y, px, py );

	sheet.drag_x = px;
	sheet.drag_y = py;
	sheet.drag_state = hit;

	if ( hit == MACHINES_ANY || ( hit >= 0 && ui.pointer.shift ) ) {

		sheet.drag = MACHINING_DRAG_LINK;

		return;

	}

	if ( hit >= 0 ) {

		sheet.state = hit;
		sheet.transition = -1;
		sheet.drag = MACHINING_DRAG_MOVE;

		return;

	}

	sheet.transition = views_machine_transition_at ( made, layer, x, y, px, py );
	sheet.state = -1;

	if ( sheet.transition < 0 )
		sheet.drag = MACHINING_DRAG_PAN;

}
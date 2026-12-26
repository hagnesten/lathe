#include "workshop/views/machine/machine.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/motion/motion.h"
#include "workshop/views/rehearsal/rehearsal.h"
#include "workshop/views/spread/spread.h"
#include "workshop/views/choices/choices.h"
#include "workshop/views/composing/composing.h"
#include "workshop/views/gestures/gestures.h"
#include "workshop/machining/machining.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/variants/variants.h"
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
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_machine ( shell& made ) {

	gui::context& ui = made.ui;

	views_machine_follow ( made );

	const animation::machine* shown = views_machine_load ( made );
	int32_t box = gui::panel ( ui, "machine", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	machine_page page = views_machine_page ( made, shown );
	machine_canvas canvas = views_machine_canvas ( page );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	views_machine_top ( made, shown, page, wanted );

	int32_t body = gui::row ( ui, "machine body", made.look.space_small );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ body ].id );
	float side = room ? stock::clamp ( stock::round ( room->width * MACHINE_SIDE_SHARE ), MACHINE_SIDE_LEAST, MACHINE_SIDE ) : MACHINE_SIDE;

	gui::grow ( ui, body, 1.0f );

	bool beside = views_rehearsal_beside ( made, REHEARSAL_MACHINE, room ? room->width - side : 0.0f );
	int32_t stage = beside ? gui::row ( ui, "machine stage", made.look.space_small ) : gui::column ( ui, "machine stage", made.look.space_small );

	gui::grow ( ui, stage, 1.0f );

	int32_t at = gui::viewport ( ui, canvas.key, canvas.draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	gui::grow ( ui, at, 1.0f );
	views_rehearsal ( made, REHEARSAL_MACHINE, views_machine_character ( made ), wanted );
	gui::end ( ui );

	if ( shown )
		views_machine_beside ( made, *shown, page, side, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );
	else if ( before )
		views_machine_pointer ( made, page, *before );

}

workshop::machine_page workshop::views_machine_page ( const shell& made, const animation::machine* shown ) {

	if ( !shown )
		return machine_page::STATES;

	if ( made.machine.gestures )
		return machine_page::GESTURES;

	if ( made.machine.poses )
		return machine_page::POSES;

	return views_spread_state ( made, *shown ) ? machine_page::SPREAD : machine_page::STATES;

}

workshop::machine_canvas workshop::views_machine_canvas ( machine_page page ) {

	switch ( page ) {

		case machine_page::SPREAD: return { "spread plot", views_spread_draw };
		case machine_page::GESTURES: return { "gesture strips", views_gestures_draw };
		case machine_page::POSES: return { "pose graph", views_composing_draw };
		case machine_page::STATES: break;

	}

	return { "machine graph", views_machine_draw };

}

void workshop::views_machine_top ( shell& made, const animation::machine* shown, machine_page page, stock::text& wanted ) {

	switch ( page ) {

		case machine_page::SPREAD: {

			views_motion_play ( made );
			views_spread_bar ( made, *shown, *views_spread_state ( made, *shown ), wanted );

			break;

		}

		case machine_page::GESTURES: views_gestures_bar ( made, *shown, wanted ); break;
		case machine_page::POSES: views_composing_bar ( made, *shown, wanted ); break;
		case machine_page::STATES: views_machine_bar ( made, shown, wanted ); break;

	}

}

void workshop::views_machine_beside ( shell& made, const animation::machine& shown, machine_page page, float width, stock::text& wanted ) {

	switch ( page ) {

		case machine_page::SPREAD: views_spread_side ( made, shown, *views_spread_state ( made, shown ), width, wanted ); break;
		case machine_page::GESTURES: views_gestures_side ( made, shown, width, wanted ); break;
		case machine_page::POSES: views_composing_side ( made, shown, width, wanted ); break;
		case machine_page::STATES: views_machine_side ( made, shown, width, wanted ); break;

	}

}

void workshop::views_machine_pointer ( shell& made, machine_page page, const gui::node& room ) {

	switch ( page ) {

		case machine_page::SPREAD: views_spread_input ( made, room.x, room.y, room.width, room.height ); break;
		case machine_page::GESTURES: views_gestures_input ( made, room.x, room.y, room.width, room.height ); break;
		case machine_page::POSES: views_composing_input ( made, room.x, room.y, room.width, room.height ); break;
		case machine_page::STATES: views_machine_input ( made, room.x, room.y, room.width, room.height ); break;

	}

}

void workshop::views_machine_follow ( shell& made ) {

	machine_sheet& sheet = made.machine;

	if ( made.selected == sheet.followed )
		return;

	sheet.followed = made.selected;

	const world::world* in = shell_world ( made );

	if ( !in || !made.selected )
		return;

	world::entity one = world::scenes_find ( *in, made.selected );

	if ( !one.valid ( ) || in->types.animator_3d < 0 || !world::world_has ( *in, one, in->types.animator_3d ) )
		return;

	world::store_handle handle;

	stock::bytes_copy ( &handle, world::world_read ( *in, one, in->types.animator_3d ), 8 );

	const char* path = world::store_text ( in->data, handle );

	if ( !path || !path [ 0 ] || sheet.path == path )
		return;

	sheet.path = stock::text ( path );
	sheet.layer = 0;
	sheet.state = -1;
	sheet.transition = -1;
	sheet.point = -1;
	sheet.spread = false;
	sheet.gestures = false;
	sheet.gesture = -1;
	sheet.section = -1;
	sheet.probed = false;
	sheet.drag = MACHINING_DRAG_NONE;

}

const animation::machine* workshop::views_machine_load ( const shell& made ) {

	if ( made.machine.path.empty ( ) )
		return nullptr;

	const animation::shelf_machine* kept = animation::shelf_machine_find ( made.machine.path.get ( ) );

	return kept && !kept->failed && made.machine.layer >= 0 && made.machine.layer < kept->made.layers.count ( ) ? &kept->made : nullptr;

}

const stock::text& workshop::views_machine_lender ( const shell& made, const animation::machine& shown ) {

	return shown.from.empty ( ) ? shown.layers [ made.machine.layer ].from : shown.from;

}

bool workshop::views_machine_typed ( shell& made, const char* key, const char* shown, bool held, int32_t index, stock::text& typed ) {

	if ( !held )
		return gui::field_kept ( gui::text_field ( made.ui, key, shown, typed, index ) ) && !( typed == shown );

	gui::label ( made.ui, shown [ 0 ] ? shown : "always", gui::tone::TEXT, MACHINE_HELD + index );

	return false;

}

void workshop::views_machine_swaps ( shell& made, const animation::machine& shown, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const animation::shelf_machine* base = animation::shelf_machine_find ( shown.from.get ( ) );
	uint64_t character = views_machine_character ( made );
	stock::list < stock::text > clips;
	stock::list < stock::text > names;

	if ( !base || base->failed )
		return;

	animation::variants_clips ( base->made, clips );
	views_spread_clips ( made, base->made, names );
	gui::label ( ui, "Clips" );

	for ( int32_t c = 0; c < clips.count ( ); c++ ) {

		const stock::text& now = animation::variants_clip ( shown.swaps, clips [ c ] );
		int32_t picked = names.find ( now );
		int32_t line = gui::row ( ui, "machine swap", made.look.space_small );

		gui::align ( ui, line, gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, clips [ c ].get ( ), now == clips [ c ] ? gui::tone::TEXT_DIM : gui::tone::TEXT, c ), stock::round ( width * MACHINE_NAME_SHARE ), 0.0f );

		if ( gui::choice ( ui, "machine swap clip", now.get ( ), names, picked, c ) && picked >= 0 && picked < names.count ( ) ) {

			stock::writer change;

			change.add ( "machine_clip_swap path=" ).add ( actions_quoted ( made.machine.path ) ).add ( " clip=" ).add ( actions_quoted ( clips [ c ] ) ).add ( " to=" ).add ( actions_quoted ( names [ picked ] ) );

			if ( character )
				change.add ( " id=@" ).natural ( character );

			wanted = change.take ( );

		}

		gui::end ( ui );

	}

}

stock::text workshop::views_machine_clip ( const animation::machine& shown, int32_t layer ) {

	for ( const animation::machine_state& state : shown.layers [ layer ].states )
		if ( !state.points.empty ( ) )
			return state.points [ 0 ].clip;

	for ( const animation::machine_layer& other : shown.layers )
		for ( const animation::machine_state& state : other.states )
			if ( !state.points.empty ( ) )
				return state.points [ 0 ].clip;

	return stock::text ( );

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

	const world::world* in = shell_world ( made );

	if ( !in || !made.selected )
		return 0;

	world::entity one = world::scenes_find ( *in, made.selected );

	if ( !one.valid ( ) || in->types.skeleton_3d < 0 || !world::world_has ( *in, one, in->types.skeleton_3d ) || !world::world_has ( *in, one, in->types.animator_3d ) )
		return 0;

	world::store_handle handle;

	stock::bytes_copy ( &handle, world::world_read ( *in, one, in->types.animator_3d ), 8 );

	const char* path = world::store_text ( in->data, handle );

	return path && made.machine.path == path ? made.selected : 0;

}

bool workshop::views_machine_live ( const shell& made, const animation::machine& shown, play::character_work& out ) {

	uint64_t id = made.play.playing && made.play.in ? views_machine_character ( made ) : 0;

	return id && play::characters_work_read ( *made.play.in, world::scenes_find ( *made.play.in, id ), out ) && animation::animators_fits ( shown, out.run );

}

void workshop::views_machine_bar ( shell& made, const animation::machine* shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	int32_t bar = gui::row ( ui, "machine bar", made.look.space_small );

	ui.nodes [ bar ].inset = made.look.space;
	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( !shown ) {

		gui::label ( ui, sheet.path.empty ( ) ? "No state machine" : sheet.path.get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	const animation::machine_layer& layer = shown->layers [ sheet.layer ];
	stock::text path = actions_quoted ( sheet.path );
	stock::text clip = actions_quoted ( views_machine_clip ( *shown, sheet.layer ) );
	stock::list < stock::text > names;
	const stock::text& lender = views_machine_lender ( made, *shown );
	bool own = shown->from.empty ( );
	int32_t picked = sheet.layer;

	for ( const animation::machine_layer& one : shown->layers )
		names.push ( one.name );

	gui::tip ( ui, gui::label_name ( ui, stock::path_name ( sheet.path ).get ( ), gui::tone::TEXT_DIM ), sheet.path.get ( ) );

	if ( gui::choice ( ui, "machine layer", layer.name.get ( ), names, picked ) && picked >= 0 && picked < names.count ( ) )
		wanted = stock::writer ( ).add ( "machine_edit path=" ).add ( path ).add ( " layer=" ).add ( actions_quoted ( names [ picked ] ) ).take ( );

	if ( !lender.empty ( ) && views_space_tool_button ( made, stock::writer ( ).add ( "Open " ).add ( stock::path_name ( lender ) ).get ( ), "machine_edit", gui::glyph::HIERARCHY, false ) )
		wanted = stock::writer ( ).add ( "machine_edit path=" ).add ( actions_quoted ( lender ) ).take ( );

	if ( lender.empty ( ) && views_space_tool_button ( made, "Add state", "machine_state_add", gui::glyph::ADD, false ) ) {

		int32_t count = layer.states.count ( );
		stock::text name = views_machine_free_name ( "State ", count + 1, [ & ] ( const char* tried ) {

			return animation::machines_state_find ( layer, tried ) >= 0;

		} );

		wanted = stock::writer ( ).add ( "machine_state_add" ).add ( views_machine_target ( made, *shown ) ).add ( " name=" ).add ( actions_quoted ( name ) ).add ( " clip=" ).add ( clip ).add ( " x=" ).real ( static_cast < float > ( count % 4 ) * ( MACHINE_BOX_WIDTH + MACHINE_GAP ) - sheet.pan [ 0 ] ).add ( " y=" ).real ( static_cast < float > ( count / 4 ) * ( MACHINE_BOX_HEIGHT + MACHINE_GAP ) - sheet.pan [ 1 ] ).take ( );

	}

	if ( own && views_space_tool_button ( made, "Add parameter", "machine_parameter_add", gui::glyph::KEYS, false ) ) {

		stock::text name = views_machine_free_name ( "parameter", shown->parameters.count ( ) + 1, [ & ] ( const char* tried ) {

			return animation::machines_parameter_find ( *shown, tried ) >= 0;

		} );

		wanted = stock::writer ( ).add ( "machine_parameter_add path=" ).add ( path ).add ( " name=" ).add ( actions_quoted ( name ) ).take ( );

	}

	if ( own && views_space_tool_button ( made, "Add layer", "machine_layer_add", gui::glyph::LIST, false ) ) {

		stock::text name = views_machine_free_name ( "Layer ", shown->layers.count ( ) + 1, [ & ] ( const char* tried ) {

			return animation::machines_layer_find ( *shown, tried ) >= 0;

		} );

		wanted = stock::writer ( ).add ( "machine_layer_add path=" ).add ( path ).add ( " name=" ).add ( actions_quoted ( name ) ).add ( " clip=" ).add ( clip ).take ( );

	}

	if ( views_space_tool_button ( made, "Gestures", "machine_edit", gui::glyph::PLAY, false ) )
		wanted = stock::writer ( ).add ( "machine_edit path=" ).add ( path ).add ( " gestures=true" ).take ( );

	if ( views_space_tool_button ( made, "Poses", "machine_edit", gui::glyph::LAYERS, false ) )
		wanted = action_line ( "machine_edit" ).text ( "path", sheet.path ).truth ( "poses", true ).take ( );

	views_rehearsal_button ( made, REHEARSAL_MACHINE, wanted );

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ bar ].id );

	gui::space ( ui, "machine gap", 1.0f );

	if ( room && room->width >= MACHINE_HINT_ROOM )
		gui::label ( ui, lender.empty ( ) ? "Drag a state to move it, Shift+drag to connect it" : stock::writer ( ).add ( own ? "This layer's states come from " : "Its states come from " ).add ( lender ).get ( ), gui::tone::TEXT_DIM );

	gui::end ( ui );

}

void workshop::views_machine_parameters ( shell& made, const animation::machine& shown, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text path = actions_quoted ( made.machine.path );
	stock::text typed;
	play::character_work running;
	bool live = views_rehearsal_running ( made, shown, running );
	bool own = shown.from.empty ( );

	gui::label ( ui, live ? "Parameters now" : "Parameters" );

	if ( shown.parameters.empty ( ) )
		gui::label ( ui, "None yet", gui::tone::TEXT_DIM );

	for ( int32_t p = 0; p < shown.parameters.count ( ); p++ ) {

		const animation::machine_parameter& one = shown.parameters [ p ];
		bool trigger = one.kind == animation::machine_value::TRIGGER;
		int32_t line = gui::row ( ui, "machine parameter", made.look.space_small );
		float now = live ? animation::animators_value ( running.input, shown, p ) : one.value;
		stock::writer value;
		stock::writer change;

		gui::align ( ui, line, gui::node_align::CENTER );
		gui::size ( ui, gui::label_name ( ui, one.name.get ( ), gui::tone::TEXT, p ), stock::round ( width * MACHINE_NAME_SHARE ), 0.0f );
		value.real ( now );

		if ( live && !made.play.playing )
			change.add ( "rehearse_set" );
		else if ( live )
			change.add ( "machine_value id=@" ).natural ( made.selected );
		else
			change.add ( "machine_parameter_set path=" ).add ( path );

		change.add ( " name=" ).add ( actions_quoted ( one.name ) ).add ( " value=" );

		int32_t field = ui.nodes.count ( );

		if ( trigger )
			gui::label ( ui, live && now != 0.0f ? "set" : "trigger", gui::tone::TEXT_DIM, p );
		else if ( views_machine_typed ( made, "machine parameter value", value.get ( ), !own && !live, p, typed ) )
			wanted = change.add ( actions_quoted ( typed ) ).take ( );

		gui::grow ( ui, field, 1.0f );

		if ( live && trigger && gui::button ( ui, "Set", p ) )
			wanted = change.add ( "1" ).take ( );

		if ( own && !live && gui::button ( ui, "Remove", p ) )
			wanted = stock::writer ( ).add ( "machine_parameter_remove path=" ).add ( path ).add ( " name=" ).add ( actions_quoted ( one.name ) ).take ( );

		gui::end ( ui );

	}

}

void workshop::views_machine_side ( shell& made, const animation::machine& shown, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	const animation::machine_layer& layer = shown.layers [ sheet.layer ];
	int32_t side = gui::scroller ( ui, "machine side", made.look.space_small, made.look.space_small );
	stock::text typed;
	play::character_work running;
	bool live = views_rehearsal_running ( made, shown, running );
	bool held = !views_machine_lender ( made, shown ).empty ( );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );
	views_machine_parameters ( made, shown, width, wanted );

	if ( !shown.from.empty ( ) )
		views_machine_swaps ( made, shown, width, wanted );

	if ( sheet.state >= 0 && sheet.state < layer.states.count ( ) ) {

		const animation::machine_state& state = layer.states [ sheet.state ];
		stock::writer clips;
		stock::writer timing;

		gui::label ( ui, sheet.state == layer.start ? "State, where the layer starts" : "State" );

		if ( views_machine_typed ( made, "machine state name", state.name.get ( ), held, 0, typed ) && !typed.empty ( ) )
			wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_state_set", state.name ) ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

		for ( int32_t i = 0; i < state.points.count ( ) && !state.picks; i++ ) {

			if ( i > 0 )
				clips.add ( ", " );

			clips.add ( state.points [ i ].clip ).add ( state.points [ i ].mirror ? " mirrored" : "" );

			if ( state.x >= 0 )
				clips.add ( " at " ).real ( state.points [ i ].x );

		}

		if ( state.points.empty ( ) )
			clips.add ( sheet.layer > 0 ? "Plays nothing, the layers below show" : "Plays nothing, the model is at rest" );

		if ( state.x >= 0 && state.x < shown.parameters.count ( ) )
			clips.add ( " by " ).add ( shown.parameters [ state.x ].name );

		timing.add ( "speed " ).real ( state.speed ).add ( state.loop ? ", loops" : ", plays once" );

		if ( !state.picks )
			gui::label ( ui, clips.get ( ), gui::tone::TEXT_DIM );

		gui::label ( ui, timing.get ( ), gui::tone::TEXT_DIM, 1 );

		uint64_t character = views_machine_character ( made );
		int32_t playing = live && running.run.layers [ sheet.layer ].state == sheet.state ? running.run.layers [ sheet.layer ].choice : MACHINES_NONE;

		if ( state.picks )
			views_choices ( made, shown, state, playing, held, wanted );

		gui::row ( ui, "machine clip buttons", made.look.space_small );

		if ( !state.picks && gui::button ( ui, "Spread clips" ) )
			wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_edit", state.name ) ).add ( " spread=true" ).take ( );

		if ( !held && ( state.picks || ( state.points.count ( ) == 1 && state.x < 0 ) ) && gui::button ( ui, "Add choice" ) )
			wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_choice_add", state.name ) ).add ( " place=0 clip=" ).add ( actions_quoted ( state.points [ 0 ].clip ) ).take ( );

		gui::end ( ui );
		gui::row ( ui, "machine state buttons", made.look.space_small );

		if ( !held && sheet.state != layer.start && gui::button ( ui, "Start here" ) )
			wanted = views_machine_state_line ( made, shown, "machine_start", state.name );

		if ( character && sheet.layer == 0 && gui::button ( ui, "Preview" ) )
			wanted = stock::writer ( ).add ( "animation_preview_3d id=@" ).natural ( character ).add ( " state=" ).add ( actions_quoted ( state.name ) ).take ( );

		gui::end ( ui );
		gui::row ( ui, "machine state remove", made.look.space_small );

		if ( !held && layer.states.count ( ) > 1 && gui::button ( ui, "Remove", MACHINE_STATE_REMOVE ) ) {

			wanted = views_machine_state_line ( made, shown, "machine_state_remove", state.name );
			sheet.state = -1;

		}

		if ( !held && sheet.layer > 0 && !state.points.empty ( ) && gui::button ( ui, "Play nothing" ) )
			wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_state_set", state.name ) ).add ( " empty=true" ).take ( );

		gui::end ( ui );

	}

	if ( sheet.transition >= 0 && sheet.transition < layer.transitions.count ( ) ) {

		const animation::machine_transition& one = layer.transitions [ sheet.transition ];
		stock::text place = stock::writer ( ).add ( views_machine_target ( made, shown ) ).add ( " index=" ).number ( sheet.transition ).take ( );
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
		gui::label ( ui, held ? "When" : "When, such as speed above 2", gui::tone::TEXT_DIM, 2 );

		if ( views_machine_typed ( made, "machine transition when", when.get ( ), held, 1, typed ) )
			wanted = stock::writer ( ).add ( "machine_transition_set" ).add ( place ).add ( " when=" ).add ( typed.empty ( ) ? stock::text ( "none" ) : actions_quoted ( typed ) ).take ( );

		gui::label ( ui, "Blend seconds", gui::tone::TEXT_DIM, 3 );

		if ( views_machine_typed ( made, "machine transition blend", blend.get ( ), held, 2, typed ) )
			wanted = stock::writer ( ).add ( "machine_transition_set" ).add ( place ).add ( " blend=" ).add ( actions_quoted ( typed ) ).take ( );

		gui::label ( ui, "Exit share, below 0 leaves at once", gui::tone::TEXT_DIM, 4 );

		if ( views_machine_typed ( made, "machine transition exit", exit.get ( ), held, 3, typed ) )
			wanted = stock::writer ( ).add ( "machine_transition_set" ).add ( place ).add ( " exit=" ).add ( actions_quoted ( typed ) ).take ( );

		gui::row ( ui, "machine transition buttons", made.look.space_small );

		if ( !held && gui::button ( ui, one.sync ? "Stop keeping in step" : "Keep in step" ) )
			wanted = stock::writer ( ).add ( "machine_transition_set" ).add ( place ).add ( one.sync ? " sync=false" : " sync=true" ).take ( );

		if ( !held && gui::button ( ui, "Remove", MACHINE_TRANSITION_REMOVE ) ) {

			wanted = stock::writer ( ).add ( "machine_transition_remove" ).add ( place ).take ( );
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
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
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
	play::character_work running;
	animation::animator_layer now;

	now.state = MACHINES_NONE;

	if ( views_rehearsal_running ( made, shown, running ) )
		now = running.run.layers [ sheet.layer ];

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t t = 0; t < layer.transitions.count ( ); t++ ) {

		const animation::machine_transition& one = layer.transitions [ t ];
		bool bright = t == sheet.transition || ( now.previous >= 0 && one.to == now.state && ( one.from == now.previous || one.from == MACHINES_ANY ) );

		if ( views_machine_ends ( made, layer, one, x, y, ends ) )
			views_machine_arrow ( paint, ends, bright ? 2.0f : 1.5f, bright ? accent : dim );

	}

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

			clips.add ( state.points.empty ( ) ? stock::text ( "nothing" ) : state.points [ 0 ].clip );

			if ( state.points.count ( ) > 1 )
				clips.add ( state.picks ? " or " : " and " ).number ( state.points.count ( ) - 1 ).add ( " more" );

			bool plain = state.points.count ( ) == 1 && state.points [ 0 ].clip == state.name;

			views_scene_words ( made, paint, state.name.get ( ), left + made.look.space, plain ? views_words_top ( made, top, MACHINE_BOX_HEIGHT ) : line, text );

			if ( !plain )
				views_scene_words ( made, paint, clips.get ( ), left + made.look.space, line + made.look.text, dim );

		}

		if ( s >= 0 && ( s == now.state || s == now.previous ) ) {

			float share = animation::animators_share ( now );
			float phase = s == now.state ? now.phase : now.previous_phase;
			const float faded [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], accent [ 3 ] * ( s == now.state ? share : 1.0f - share ) };

			graphics::canvas_rectangle ( paint, left, top + MACHINE_BOX_HEIGHT - MACHINE_MARK, MACHINE_BOX_WIDTH * phase, MACHINE_MARK, faded );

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

		sheet.drag = MACHINING_DRAG_NONE;

		if ( was == MACHINING_DRAG_MOVE && sheet.drag_state >= 0 && sheet.drag_state < layer.states.count ( ) && ( stock::abs ( px - sheet.drag_x ) >= MACHINE_DRAG_START || stock::abs ( py - sheet.drag_y ) >= MACHINE_DRAG_START ) ) {

			const animation::machine_state& state = layer.states [ sheet.drag_state ];
			float place_x = stock::round ( ( state.place [ 0 ] + px - sheet.drag_x ) / MACHINE_SNAP ) * MACHINE_SNAP;
			float place_y = stock::round ( ( state.place [ 1 ] + py - sheet.drag_y ) / MACHINE_SNAP ) * MACHINE_SNAP;

			shell_act ( made, stock::writer ( ).add ( views_machine_state_line ( made, *shown, "machine_state_set", state.name ) ).add ( " x=" ).real ( place_x ).add ( " y=" ).real ( place_y ).get ( ) );

		} else if ( was == MACHINING_DRAG_LINK ) {

			int32_t to = views_machine_state_at ( made, layer, x, y, px, py );

			if ( to >= 0 && to != sheet.drag_state )
				shell_act ( made, stock::writer ( ).add ( "machine_transition_add" ).add ( views_machine_target ( made, *shown ) ).add ( " from=" ).add ( sheet.drag_state == MACHINES_ANY ? stock::text ( "any" ) : actions_quoted ( layer.states [ sheet.drag_state ].name ) ).add ( " to=" ).add ( actions_quoted ( layer.states [ to ].name ) ).get ( ) );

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

	if ( hit != sheet.state )
		sheet.point = -1;

	if ( !views_machine_lender ( made, *shown ).empty ( ) && hit != MACHINES_NONE ) {

		sheet.state = hit >= 0 ? hit : sheet.state;
		sheet.transition = hit >= 0 ? -1 : sheet.transition;

		return;

	}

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
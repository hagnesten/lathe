#include "workshop/views/spread/spread.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/motion/motion.h"
#include "workshop/views/rehearsal/rehearsal.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/machining/machining.h"
#include "play/characters/characters.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/spaces/spaces.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/input/input.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const animation::machine_state* workshop::views_spread_state ( const shell& made, const animation::machine& shown ) {

	const machine_sheet& sheet = made.machine;

	if ( !sheet.spread || sheet.layer < 0 || sheet.layer >= shown.layers.count ( ) )
		return nullptr;

	const animation::machine_layer& layer = shown.layers [ sheet.layer ];

	return sheet.state >= 0 && sheet.state < layer.states.count ( ) && !layer.states [ sheet.state ].picks ? &layer.states [ sheet.state ] : nullptr;

}

void workshop::views_spread_range ( const animation::machine_state& state, float* out ) {

	for ( int32_t axis = 0; axis < 2; axis++ ) {

		float low = 0.0f;
		float high = 0.0f;

		for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

			float value = axis == 0 ? state.points [ i ].x : state.points [ i ].y;

			low = i == 0 ? value : stock::min ( low, value );
			high = i == 0 ? value : stock::max ( high, value );

		}

		float room = high > low ? ( high - low ) * SPREAD_ROOM : 1.0f;

		out [ axis * 2 ] = low - room;
		out [ axis * 2 + 1 ] = high + room;

	}

}

workshop::spread_box workshop::views_spread_box ( const shell& made, const animation::machine_state& state, float x, float y, float width, float height ) {

	const machine_sheet& sheet = made.machine;
	spread_box box;
	float range [ 4 ] = { };

	views_spread_range ( state, range );

	if ( sheet.drag == MACHINING_DRAG_POINT || sheet.drag == MACHINING_DRAG_PROBE )
		for ( int32_t i = 0; i < 4; i++ )
			range [ i ] = sheet.range [ i ];

	box.flat = state.y < 0;
	box.x = stock::round ( x + SPREAD_LEFT );
	box.y = stock::round ( y + SPREAD_TOP );
	box.width = stock::max ( stock::round ( width - SPREAD_LEFT - SPREAD_RIGHT ), SPREAD_LEAST );
	box.height = stock::max ( stock::round ( height - SPREAD_TOP - SPREAD_BOTTOM ), SPREAD_LEAST );
	box.low [ 0 ] = range [ 0 ];
	box.high [ 0 ] = range [ 1 ];
	box.low [ 1 ] = box.flat ? 0.0f : range [ 2 ];
	box.high [ 1 ] = box.flat ? 1.0f : range [ 3 ];

	return box;

}

void workshop::views_spread_place ( const spread_box& box, float across, float up, float& x, float& y ) {

	x = box.x + ( across - box.low [ 0 ] ) / ( box.high [ 0 ] - box.low [ 0 ] ) * box.width;
	y = box.y + box.height - ( up - box.low [ 1 ] ) / ( box.high [ 1 ] - box.low [ 1 ] ) * box.height;

}

void workshop::views_spread_dot ( const spread_box& box, const animation::machine_point& point, float& x, float& y ) {

	views_spread_place ( box, point.x, box.flat ? 1.0f : point.y, x, y );

}

void workshop::views_spread_value ( const spread_box& box, float x, float y, float& across, float& up ) {

	across = box.low [ 0 ] + ( x - box.x ) / box.width * ( box.high [ 0 ] - box.low [ 0 ] );
	up = box.low [ 1 ] + ( box.y + box.height - y ) / box.height * ( box.high [ 1 ] - box.low [ 1 ] );

}

stock::text workshop::views_spread_words ( const animation::machine_point& point, float weight ) {

	stock::writer words;

	words.add ( point.clip ).add ( point.mirror ? " mirrored" : "" );

	if ( weight > 0.0f )
		words.letter ( ' ' ).number ( stock::round_to_int64 ( static_cast < double > ( weight ) * 100.0 ) ).letter ( '%' );

	return stock::text ( words.get ( ) );

}

stock::text workshop::views_spread_preview ( const shell& made, const animation::machine& shown, const animation::machine_state& state, uint64_t character, bool playing ) {

	const shown_figure& figure = made.animation.figure;
	stock::writer line;
	float probe [ 2 ] = { };

	views_spread_probe ( made, shown, state, probe );
	line.add ( "animation_preview_3d id=@" ).natural ( character ).add ( " layer=" ).add ( actions_quoted ( shown.layers [ made.machine.layer ].name ) ).add ( " state=" ).add ( actions_quoted ( state.name ) );
	line.add ( " x=" ).real ( probe [ 0 ] ).add ( " y=" ).real ( probe [ 1 ] ).add ( " time=" ).real ( figure.id == character ? figure.time : 0.0f ).add ( playing ? " playing=true" : " playing=false" );

	return stock::text ( line.get ( ) );

}

float workshop::views_spread_step ( float span, float pixels ) {

	const float grow [ 3 ] = { 2.0f, 2.5f, 2.0f };
	float step = 0.001f;

	for ( int32_t i = 0; i < 60 && step * pixels < SPREAD_LABEL_GAP * span; i++ )
		step *= grow [ i % 3 ];

	return step;

}

float workshop::views_spread_round ( float value ) {

	return static_cast < float > ( stock::round ( static_cast < double > ( value ) * SPREAD_FINE ) / SPREAD_FINE );

}

void workshop::views_spread_probe ( const shell& made, const animation::machine& shown, const animation::machine_state& state, float* out ) {

	play::character_work running;
	bool tried = made.machine.probed && !views_machine_live ( made, shown, running );

	out [ 0 ] = tried ? made.machine.probe [ 0 ] : animation::animators_value ( running.input, shown, state.x );
	out [ 1 ] = tried ? made.machine.probe [ 1 ] : animation::animators_value ( running.input, shown, state.y );

}

int32_t workshop::views_spread_moved ( const shell& made, const spread_box& box, animation::machine_state& state ) {

	const machine_sheet& sheet = made.machine;
	int32_t index = sheet.point;

	if ( index < 0 || index >= state.points.count ( ) )
		return -1;

	float dx = made.ui.pointer.x - sheet.drag_x;
	float dy = made.ui.pointer.y - sheet.drag_y;

	if ( sheet.drag != MACHINING_DRAG_POINT || ( stock::abs ( dx ) < SPREAD_DRAG_START && ( box.flat || stock::abs ( dy ) < SPREAD_DRAG_START ) ) )
		return index;

	animation::machine_point point = state.points [ index ];
	float x = 0.0f;
	float y = 0.0f;
	float across = 0.0f;
	float up = 0.0f;
	float snap_x = views_spread_step ( box.high [ 0 ] - box.low [ 0 ], box.width ) * SPREAD_SNAP;
	float snap_y = views_spread_step ( box.high [ 1 ] - box.low [ 1 ], box.height ) * SPREAD_SNAP;

	views_spread_dot ( box, point, x, y );
	views_spread_value ( box, stock::clamp ( x + dx, box.x, box.x + box.width ), stock::clamp ( y + dy, box.y, box.y + box.height ), across, up );
	point.x = views_spread_round ( stock::round ( across / snap_x ) * snap_x );

	if ( !box.flat )
		point.y = views_spread_round ( stock::round ( up / snap_y ) * snap_y );

	return animation::machines_point_move ( state, index, point );

}

int32_t workshop::views_spread_point_at ( const spread_box& box, const animation::machine_state& state, float x, float y ) {

	int32_t best = -1;
	float nearest = SPREAD_PICK * SPREAD_PICK;

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		float px = 0.0f;
		float py = 0.0f;

		views_spread_dot ( box, state.points [ i ], px, py );

		float apart = ( px - x ) * ( px - x ) + ( py - y ) * ( py - y );

		if ( apart <= nearest ) {

			nearest = apart;
			best = i;

		}

	}

	return best;

}

void workshop::views_spread_clips ( const shell& made, const animation::machine& shown, stock::list < stock::text >& out ) {

	uint64_t character = views_machine_character ( made );
	world::entity one = character ? world::scenes_find ( *made.doc->in, character ) : world::entity ( );
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *made.doc->in, one ) : nullptr;

	out.clear ( );

	if ( model && !model->failed ) {

		for ( const models::model_clip& clip : model->clips )
			out.push ( clip.name );

		return;

	}

	for ( const animation::machine_layer& layer : shown.layers )
		for ( const animation::machine_state& state : layer.states )
			for ( const animation::machine_point& point : state.points )
				if ( out.find ( point.clip ) < 0 )
					out.push ( point.clip );

}

void workshop::views_spread_bar ( shell& made, const animation::machine& shown, const animation::machine_state& state, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	const animation::machine_layer& layer = shown.layers [ sheet.layer ];
	stock::list < stock::text > names;
	int32_t bar = gui::row ( ui, "spread bar", made.look.space_small );
	int32_t picked = sheet.state;
	uint64_t character = views_machine_character ( made );
	bool playing = character && made.animation.figure.id == character && made.animation.figure.playing;

	for ( const animation::machine_state& one : layer.states )
		names.push ( one.name );

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( views_space_tool_button ( made, "Back to the states", "machine_edit", gui::glyph::HIERARCHY, false ) )
		wanted = stock::writer ( ).add ( "machine_edit" ).add ( views_machine_target ( made, shown ) ).add ( " spread=false" ).take ( );

	gui::label_name ( ui, layer.name.get ( ), gui::tone::TEXT_DIM );

	if ( gui::choice ( ui, "spread state", state.name.get ( ), names, picked ) && picked >= 0 && picked < names.count ( ) )
		wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_edit", names [ picked ] ) ).add ( " spread=true" ).take ( );

	float probe [ 2 ] = { };

	views_spread_probe ( made, shown, state, probe );

	if ( views_space_tool_button ( made, "Add a clip at the probe", "machine_point_add", gui::glyph::ADD, false ) )
		wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_point_add", state.name ) ).add ( " clip=" ).add ( actions_quoted ( state.points.empty ( ) ? views_machine_clip ( shown, sheet.layer ) : state.points [ stock::clamp ( sheet.point, 0, state.points.count ( ) - 1 ) ].clip ) ).add ( " x=" ).real ( probe [ 0 ] ).add ( " y=" ).real ( probe [ 1 ] ).take ( );

	if ( character && views_space_tool_button ( made, playing ? "Pause" : "Play", "animation_preview_3d", playing ? gui::glyph::PAUSE : gui::glyph::PLAY, playing ) )
		wanted = views_spread_preview ( made, shown, state, character, !playing );

	views_rehearsal_button ( made, REHEARSAL_MACHINE, wanted );

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ bar ].id );

	gui::space ( ui, "spread gap", 1.0f );

	if ( room && room->width >= MACHINE_HINT_ROOM )
		gui::label ( ui, "Drag a clip to move it, drag elsewhere to try a value", gui::tone::TEXT_DIM );

	gui::end ( ui );

}

void workshop::views_spread_axis ( shell& made, const animation::machine& shown, const animation::machine_state& state, bool down, stock::text& wanted ) {

	stock::list < stock::text > names;
	int32_t used = down ? state.y : state.x;
	int32_t picked = used + 1;

	names.push ( stock::text ( "none" ) );

	for ( const animation::machine_parameter& one : shown.parameters )
		names.push ( one.name );

	gui::label ( made.ui, down ? "Up" : "Across", gui::tone::TEXT_DIM, SPREAD_LABELS );

	if ( gui::choice ( made.ui, down ? "spread up" : "spread across", used >= 0 && used < shown.parameters.count ( ) ? shown.parameters [ used ].name.get ( ) : "none", names, picked ) && picked >= 0 && picked < names.count ( ) )
		wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_state_set", state.name ) ).add ( down ? " blend_y=" : " blend_x=" ).add ( actions_quoted ( names [ picked ] ) ).take ( );

}

void workshop::views_spread_field ( shell& made, const char* title, const char* argument, float value, int32_t index, const stock::text& target, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::writer shown;
	stock::text typed;
	int32_t line = gui::row ( ui, "spread field", made.look.space_small, 0.0f, index );

	shown.real ( value );
	gui::align ( ui, line, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, title, gui::tone::TEXT_DIM, SPREAD_LABELS ), SPREAD_LABEL_WIDTH, 0.0f );

	if ( gui::field_kept ( gui::text_field ( ui, "spread value", shown.get ( ), typed, index ) ) && !typed.empty ( ) && !( typed == shown.get ( ) ) )
		wanted = stock::writer ( ).add ( target ).letter ( ' ' ).add ( argument ).letter ( '=' ).add ( actions_quoted ( typed ) ).take ( );

	gui::end ( ui );

}

void workshop::views_spread_side ( shell& made, const animation::machine& shown, const animation::machine_state& state, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	float weights [ MACHINES_POINTS_MOST ] = { };
	float probe [ 2 ] = { };
	int32_t side = gui::scroller ( ui, "spread side", made.look.space_small, made.look.space_small );

	views_spread_probe ( made, shown, state, probe );
	animation::spaces_weights ( state, probe [ 0 ], probe [ 1 ], weights );
	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );
	gui::label ( ui, "Spread over" );
	views_spread_axis ( made, shown, state, false, wanted );

	if ( state.x >= 0 )
		views_spread_axis ( made, shown, state, true, wanted );

	gui::label ( ui, "Clips" );

	for ( int32_t i = 0; i < state.points.count ( ); i++ )
		if ( gui::selectable ( ui, views_spread_words ( state.points [ i ], weights [ i ] ).get ( ), sheet.point == i, i ) )
			sheet.point = i;

	if ( sheet.point >= 0 && sheet.point < state.points.count ( ) ) {

		const animation::machine_point& point = state.points [ sheet.point ];
		stock::list < stock::text > names;
		stock::text line = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_point_set", state.name ) ).add ( " index=" ).number ( sheet.point ).take ( );
		int32_t picked = 0;

		views_spread_clips ( made, shown, names );
		gui::label ( ui, "Selected clip" );

		if ( gui::choice ( ui, "spread clip", point.clip.get ( ), names, picked ) && picked >= 0 && picked < names.count ( ) )
			wanted = stock::writer ( ).add ( line ).add ( " clip=" ).add ( actions_quoted ( names [ picked ] ) ).take ( );

		if ( state.x >= 0 )
			views_spread_field ( made, "Across", "x", point.x, SPREAD_FIELD_X, line, wanted );

		if ( state.y >= 0 )
			views_spread_field ( made, "Up", "y", point.y, SPREAD_FIELD_Y, line, wanted );

		views_spread_field ( made, "Speed", "speed", point.speed, SPREAD_FIELD_SPEED, line, wanted );

		int32_t mirror = gui::row ( ui, "spread mirror", made.look.space_small );

		gui::align ( ui, mirror, gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, "Mirrored", gui::tone::TEXT_DIM ), SPREAD_LABEL_WIDTH, 0.0f );

		if ( gui::check ( ui, "spread mirrored", point.mirror ) )
			wanted = stock::writer ( ).add ( line ).add ( point.mirror ? " mirror=false" : " mirror=true" ).take ( );

		gui::end ( ui );

		if ( state.points.count ( ) > 1 && gui::button ( ui, "Remove" ) ) {

			wanted = stock::writer ( ).add ( views_machine_state_line ( made, shown, "machine_point_remove", state.name ) ).add ( " index=" ).number ( sheet.point ).take ( );
			sheet.point = -1;

		}

	}

	gui::end ( ui );

}

void workshop::views_spread_grid ( const shell& made, graphics::canvas& paint, const spread_box& box ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* line = gui::style_color ( made.look, gui::tone::BORDER );

	for ( int32_t axis = 0; axis < 2; axis++ ) {

		float span = box.high [ axis ] - box.low [ axis ];
		float step = axis == 1 && box.flat ? 0.25f : views_spread_step ( span, axis == 0 ? box.width : box.height );
		int32_t first = static_cast < int32_t > ( stock::ceil ( box.low [ axis ] / step ) );

		for ( int32_t i = first; static_cast < float > ( i ) * step <= box.high [ axis ] + step * 0.001f; i++ ) {

			float value = static_cast < float > ( i ) * step;
			float x = 0.0f;
			float y = 0.0f;
			stock::writer words;

			views_spread_place ( box, axis == 0 ? value : box.low [ 0 ], axis == 0 ? box.low [ 1 ] : value, x, y );
			x = stock::round ( x );
			y = stock::round ( y );

			if ( axis == 1 && box.flat )
				words.number ( i * 25 ).letter ( '%' );
			else
				words.real ( views_spread_round ( value ) );

			if ( axis == 0 ) {

				graphics::canvas_rectangle ( paint, x, box.y, 1.0f, box.height, line );
				views_scene_words ( made, paint, words.get ( ), x + 3.0f, box.y + box.height + made.look.space_small, dim );

			} else {

				graphics::canvas_rectangle ( paint, box.x, y, box.width, 1.0f, line );
				views_scene_words ( made, paint, words.get ( ), box.x - SPREAD_LEFT + made.look.space, views_words_top ( made, y, 1.0f ), dim );

			}

		}

	}

}

void workshop::views_spread_shares ( const shell& made, graphics::canvas& paint, const spread_box& box, const animation::machine_state& state ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	int32_t count = state.points.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		float x = 0.0f;
		float top = 0.0f;
		float side = 0.0f;
		float foot = 0.0f;

		views_spread_place ( box, state.points [ i ].x, 1.0f, x, top );
		views_spread_place ( box, i > 0 ? state.points [ i - 1 ].x : box.low [ 0 ], i > 0 ? 0.0f : 1.0f, side, foot );
		graphics::canvas_line ( paint, side, foot, x, top, 1.5f, dim );
		views_spread_place ( box, i + 1 < count ? state.points [ i + 1 ].x : box.high [ 0 ], i + 1 < count ? 0.0f : 1.0f, side, foot );
		graphics::canvas_line ( paint, x, top, side, foot, 1.5f, dim );

	}

}

float workshop::views_spread_width ( const shell& made, const char* words ) {

	if ( !made.font )
		return 0.0f;

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;
	fonts::layout_text ( *made.font, words, stock::length ( words ), style, laid );

	return laid.width;

}

bool workshop::views_spread_free ( const stock::list < spread_label >& taken, const spread_label& one ) {

	for ( const spread_label& other : taken )
		if ( one.x < other.x + other.width && other.x < one.x + one.width && one.y < other.y + other.height && other.y < one.y + one.height )
			return false;

	return true;

}

bool workshop::views_spread_alone ( const spread_box& box, const animation::machine_state& state, const spread_label& one, int32_t point ) {

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		float x = 0.0f;
		float y = 0.0f;

		views_spread_dot ( box, state.points [ i ], x, y );

		if ( i != point && x >= one.x && x <= one.x + one.width && stock::abs ( y - one.y - one.height * 0.5f ) < one.height * 2.0f )
			return false;

	}

	return true;

}

void workshop::views_spread_labels ( const shell& made, const spread_box& box, const animation::machine_state& state, const float* weights, int32_t picked, const spread_label& view, stock::list < spread_label >& out ) {

	stock::list < spread_label > taken;
	int32_t count = state.points.count ( );

	taken.push ( { view.words, view.x + made.look.space, view.y + made.look.space_small, views_spread_width ( made, view.words.get ( ) ), made.look.text } );

	for ( int32_t i = 0; i < count; i++ ) {

		spread_label dot;
		float radius = SPREAD_DOT + weights [ i ] * SPREAD_DOT_GROW;

		views_spread_dot ( box, state.points [ i ], dot.x, dot.y );
		dot.x -= radius;
		dot.y -= radius;
		dot.width = radius * 2.0f;
		dot.height = radius * 2.0f;
		taken.push ( dot );

	}

	for ( int32_t turn = 0; turn < 3; turn++ ) {

		for ( int32_t i = 0; i < count; i++ ) {

			if ( turn != ( i == picked ? 0 : weights [ i ] > 0.0f ? 1 : 2 ) )
				continue;

			spread_label one;
			float cx = 0.0f;
			float cy = 0.0f;
			float radius = SPREAD_DOT + weights [ i ] * SPREAD_DOT_GROW;
			float away = radius + made.look.space_small;

			views_spread_dot ( box, state.points [ i ], cx, cy );
			one.words = views_spread_words ( state.points [ i ], weights [ i ] );
			one.width = views_spread_width ( made, one.words.get ( ) );
			one.height = made.look.text;

			for ( int32_t side = 0; side < SPREAD_SIDES; side++ ) {

				float least = box.x;
				float most = view.x + view.width - made.look.space_small - one.width;

				one.x = stock::round ( side >= 4 ? stock::max ( stock::min ( cx - one.width * 0.5f, most ), least ) : side % 2 == 0 ? cx + away : cx - away - one.width );
				one.y = stock::round ( side == 2 || side == 3 || side == 5 ? cy + radius : cy - radius - one.height );

				if ( one.x < least || one.x > most || !views_spread_free ( taken, one ) || !views_spread_alone ( box, state, one, i ) )
					continue;

				taken.push ( one );
				out.push ( one );

				break;

			}

		}

	}

}

void workshop::views_spread_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const animation::machine* shown = views_machine_load ( made );
	const animation::machine_state* kept = shown ? views_spread_state ( made, *shown ) : nullptr;
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !kept )
		return;

	if ( kept->x < 0 ) {

		views_scene_words ( made, paint, shown->parameters.empty ( ) ? "Add a parameter to the machine first, then spread this state's clips over it" : "Pick the parameter to spread this state's clips over, on the right", x + made.look.space_large, y + made.look.space_large, dim );

		return;

	}

	spread_box box = views_spread_box ( made, *kept, x, y, width, height );
	animation::machine_state state = *kept;
	int32_t picked = views_spread_moved ( made, box, state );
	stock::text title = box.flat ? stock::text ( "share" ) : shown->parameters [ kept->y ].name;
	float weights [ MACHINES_POINTS_MOST ] = { };
	float probe [ 2 ] = { };
	float px = 0.0f;
	float py = 0.0f;

	views_spread_probe ( made, *shown, state, probe );
	animation::spaces_weights ( state, probe [ 0 ], probe [ 1 ], weights );
	views_spread_place ( box, stock::clamp ( probe [ 0 ], box.low [ 0 ], box.high [ 0 ] ), stock::clamp ( probe [ 1 ], box.low [ 1 ], box.high [ 1 ] ), px, py );
	graphics::canvas_clip_push ( paint, x, y, width, height );
	views_spread_grid ( made, paint, box );
	views_scene_words ( made, paint, shown->parameters [ kept->x ].name.get ( ), box.x, box.y + box.height + made.look.space_small + made.look.text, text );
	views_scene_words ( made, paint, title.get ( ), x + made.look.space, y + made.look.space_small, text );

	if ( box.flat ) {

		views_spread_shares ( made, paint, box, state );
		graphics::canvas_rectangle ( paint, stock::round ( px ), box.y, 1.0f, box.height, accent );

	}

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		float cx = 0.0f;
		float cy = 0.0f;
		bool heard = weights [ i ] > 0.0f;

		if ( box.flat && heard ) {

			views_spread_place ( box, box.low [ 0 ], weights [ i ], cx, cy );
			graphics::canvas_circle ( paint, px, cy, 3.0f, accent );

		}

		views_spread_dot ( box, state.points [ i ], cx, cy );

		if ( !box.flat && heard )
			graphics::canvas_line ( paint, px, py, cx, cy, 1.0f + weights [ i ] * 3.0f, dim );

	}

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		float cx = 0.0f;
		float cy = 0.0f;
		float radius = SPREAD_DOT + weights [ i ] * SPREAD_DOT_GROW;

		views_spread_dot ( box, state.points [ i ], cx, cy );

		if ( i == picked )
			graphics::canvas_circle ( paint, cx, cy, radius + 2.0f, text );

		graphics::canvas_circle ( paint, cx, cy, radius, weights [ i ] > 0.0f ? accent : dim );

	}

	stock::list < spread_label > labels;

	views_spread_labels ( made, box, state, weights, picked, { title, x, y, width, height }, labels );

	for ( const spread_label& one : labels )
		views_scene_words ( made, paint, one.words.get ( ), one.x, one.y, text );

	if ( !box.flat ) {

		graphics::canvas_line ( paint, px - 7.0f, py, px + 7.0f, py, 2.0f, text );
		graphics::canvas_line ( paint, px, py - 7.0f, px, py + 7.0f, 2.0f, text );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_spread_pose ( shell& made, const animation::machine_state& state ) {

	machine_sheet& sheet = made.machine;
	shown_figure& figure = made.animation.figure;
	uint64_t character = views_machine_character ( made );
	world::entity one = character ? world::scenes_find ( *made.doc->in, character ) : world::entity ( );
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *made.doc->in, one ) : nullptr;

	if ( !model || model->failed )
		return;

	bool same = figure.id == character && figure.state == state.name && figure.layer == sheet.layer;
	float phase = same ? figure.time / views_motion_length ( made, one, *model ) : 0.0f;

	figure.id = character;
	figure.clip = stock::text ( );
	figure.state = state.name;
	figure.layer = sheet.layer;
	figure.playing = same && figure.playing;
	figure.probed = true;
	figure.probe [ 0 ] = sheet.probe [ 0 ];
	figure.probe [ 1 ] = sheet.probe [ 1 ];
	figure.time = phase * views_motion_length ( made, one, *model );
	views_motion_pose ( made, one, *model );

}

void workshop::views_spread_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	const animation::machine* shown = views_machine_load ( made );
	const animation::machine_state* state = shown ? views_spread_state ( made, *shown ) : nullptr;

	if ( !state || state->x < 0 || made.play.playing ) {

		sheet.drag = MACHINING_DRAG_NONE;

		return;

	}

	spread_box box = views_spread_box ( made, *state, x, y, width, height );

	if ( sheet.drag == MACHINING_DRAG_POINT && !ui.pointer.down ) {

		animation::machine_state moved = *state;
		int32_t before = sheet.point;
		int32_t after = views_spread_moved ( made, box, moved );

		sheet.drag = MACHINING_DRAG_NONE;

		if ( after < 0 || ( moved.points [ after ].x == state->points [ before ].x && moved.points [ after ].y == state->points [ before ].y ) )
			return;

		stock::writer line;

		line.add ( views_machine_state_line ( made, *shown, "machine_point_set", state->name ) ).add ( " index=" ).number ( before ).add ( " x=" ).real ( moved.points [ after ].x );

		if ( !box.flat )
			line.add ( " y=" ).real ( moved.points [ after ].y );

		sheet.point = after;
		shell_act ( made, line.get ( ) );

		return;

	}

	if ( sheet.drag == MACHINING_DRAG_PROBE && !ui.pointer.down ) {

		uint64_t character = views_machine_character ( made );

		sheet.drag = MACHINING_DRAG_NONE;

		if ( character )
			shell_act ( made, views_spread_preview ( made, *shown, *state, character, made.animation.figure.playing ).get ( ) );

		return;

	}

	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );

	if ( sheet.drag == MACHINING_DRAG_NONE && over && ui.pointer.down && !ui.was_down ) {

		int32_t hit = views_spread_point_at ( box, *state, ui.pointer.x, ui.pointer.y );

		views_spread_range ( *state, sheet.range );
		sheet.drag_x = ui.pointer.x;
		sheet.drag_y = ui.pointer.y;
		sheet.drag = hit >= 0 ? MACHINING_DRAG_POINT : MACHINING_DRAG_PROBE;

		if ( hit >= 0 )
			sheet.point = hit;

	}

	if ( sheet.drag != MACHINING_DRAG_PROBE )
		return;

	float across = 0.0f;
	float up = 0.0f;

	views_spread_value ( box, stock::clamp ( ui.pointer.x, box.x, box.x + box.width ), stock::clamp ( ui.pointer.y, box.y, box.y + box.height ), across, up );
	sheet.probed = true;
	sheet.probe [ 0 ] = across;
	sheet.probe [ 1 ] = box.flat ? 0.0f : up;
	views_spread_pose ( made, *state );

}
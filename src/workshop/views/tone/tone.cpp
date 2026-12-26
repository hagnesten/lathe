#include "workshop/views/tone/tone.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "fonts/text/layout/layout.h"
#include "gui/input/input.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_tone ( shell& made ) {

	gui::context& ui = made.ui;
	toning_sheet& sheet = made.toning;
	int32_t box = gui::panel ( ui, "tone", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	toning_look ( sheet, made.at ? made.at->game : nullptr );
	views_tone_bar ( made, wanted );

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float side = room ? stock::clamp ( stock::round ( room->width * TONE_SIDE_SHARE ), TONE_SIDE_LEAST, TONE_SIDE ) : TONE_SIDE;
	int32_t body = gui::row ( ui, "tone body", made.look.space );

	gui::grow ( ui, body, 1.0f );

	int32_t left = gui::column ( ui, "tone left", made.look.space );

	gui::grow ( ui, left, 1.0f );
	ui.nodes [ left ].want_width = 1.0f;

	int32_t graph = gui::viewport ( ui, "tone graph", views_tone_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ graph ].id );

	gui::grow ( ui, graph, 1.0f );

	int32_t picture = gui::viewport ( ui, "tone picture", views_tone_picture, &made );

	gui::grow ( ui, picture, 0.0f );
	gui::size ( ui, picture, 0.0f, TONE_PICTURE_HEIGHT );
	gui::end ( ui );

	if ( sheet.ready )
		views_tone_side ( made, side, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );
	else if ( before && sheet.ready )
		views_tone_pointer ( made, before->x, before->y, before->width, before->height );

}

void workshop::views_tone_bar ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	toning_sheet& sheet = made.toning;
	int32_t bar = gui::row ( ui, "tone bar", made.look.space );

	ui.nodes [ bar ].inset = made.look.space;
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::size ( ui, bar, 0.0f, made.look.control_height );

	if ( sheet.path.empty ( ) ) {

		gui::label ( ui, "No tone is open", gui::tone::TEXT_DIM );

		if ( made.at && made.at->game && shell_button ( made, "Make tone", "tone_make" ) ) {

			stock::text path = stock::text ( "new.tone" );

			for ( int32_t n = 2; os::file_exists ( browsing_place ( *made.at->game, path ) ); n++ )
				path = stock::writer ( ).add ( "new" ).number ( n ).add ( TONE_EXTENSION ).take ( );

			wanted = stock::writer ( ).add ( "tone_make path=" ).add ( path ).take ( );

		}

		gui::end ( ui );

		return;

	}

	stock::list < stock::text > kinds;
	int32_t picked = -1;
	bool plays = trying_plays ( made.trying, sheet.path );

	if ( views_space_tool_button ( made, plays ? "Stop sound" : "Play sound", plays ? "sound_try_stop" : "sound_try", plays ? gui::glyph::STOP : gui::glyph::PLAY, false ) )
		wanted = plays ? stock::text ( "sound_try_stop" ) : stock::writer ( ).add ( "sound_try path=" ).add ( actions_quoted ( sheet.path ) ).take ( );

	for ( const sound::tone_about& each : sound::tone_abouts )
		kinds.push ( stock::text ( each.shown ) );

	if ( sheet.ready && gui::choice ( ui, "tone node add", "Add node", kinds, picked ) ) {

		float down = static_cast < float > ( sheet.file.nodes.count ( ) % 4 ) * TONE_SNAP * 3.0f;

		wanted = stock::writer ( ).add ( views_tone_line ( made, "tone_node_add" ) ).add ( " kind=" ).add ( sound::tone_abouts [ picked ].name ).add ( " x=" ).real ( stock::round ( ( TONE_SNAP - sheet.pan [ 0 ] + down ) / TONE_SNAP ) * TONE_SNAP ).add ( " y=" ).real ( stock::round ( ( TONE_SNAP - sheet.pan [ 1 ] + down ) / TONE_SNAP ) * TONE_SNAP ).take ( );

	}

	int32_t said = gui::label ( ui, sheet.problem.empty ( ) ? sheet.path.get ( ) : sheet.problem.get ( ), sheet.problem.empty ( ) ? gui::tone::TEXT_DIM : gui::tone::DANGER );

	views_mixer_fill ( ui, said );
	ui.nodes [ said ].cut_end = true;
	gui::end ( ui );

}

stock::text workshop::views_tone_line ( const shell& made, const char* action ) {

	return stock::writer ( ).add ( action ).add ( " path=" ).add ( actions_quoted ( made.toning.path ) ).take ( );

}

void workshop::views_tone_side ( shell& made, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t side = gui::scroller ( ui, "tone side", made.look.space_small );
	int32_t picked = sound::tone_find ( made.toning.file, made.toning.node.get ( ) );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );

	if ( picked >= 0 )
		views_tone_node ( made, made.toning.file.nodes [ picked ], wanted );

	views_tone_whole ( made, wanted );
	views_tone_knobs ( made, wanted );
	views_tone_waves ( made, wanted );
	gui::end ( ui );

}

void workshop::views_tone_name ( shell& made, const char* key, const stock::text& name, const stock::text& line, stock::text& wanted, int32_t index ) {

	gui::context& ui = made.ui;
	stock::text typed;
	int32_t at = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, key, name.get ( ), typed, index ) ) && !typed.empty ( ) && !( typed == name ) )
		wanted = stock::writer ( ).add ( line ).add ( actions_quoted ( typed ) ).take ( );

	views_mixer_fill ( ui, at );

}

void workshop::views_tone_number ( shell& made, const char* words, float value, float least, float most, const stock::text& line, stock::text& wanted ) {

	mixer_dial how;

	how.least = least;
	how.most = most;
	how.open = true;
	how.line = line;
	views_mixer_named ( made, words );
	views_mixer_dial ( made, "tone number", value, how, wanted );
	gui::end ( made.ui );

}

void workshop::views_tone_node ( shell& made, const sound::tone_node& one, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const sound::tone_about& about = sound::tone_abouts [ static_cast < int32_t > ( one.kind ) ];
	stock::text line = stock::writer ( ).add ( views_tone_line ( made, "tone_node_set" ) ).add ( " node=" ).add ( one.name ).take ( );
	stock::list < stock::text > choices;
	int32_t picked = -1;

	gui::tip ( ui, gui::label ( ui, about.shown ), about.tip );
	views_mixer_named ( made, "Name" );
	views_tone_name ( made, "tone node name", one.name, stock::writer ( ).add ( line ).add ( " name=" ).take ( ), wanted );

	if ( views_space_tool_button ( made, "Remove node", "tone_remove", gui::glyph::REMOVE, false ) )
		wanted = stock::writer ( ).add ( views_tone_line ( made, "tone_remove" ) ).add ( " name=" ).add ( one.name ).take ( );

	gui::end ( ui );

	if ( one.kind == sound::tone_kind::GRAINS ) {

		stock::text file = stock::writer ( ).add ( line ).add ( " file=" ).take ( );

		int32_t row = gui::row ( ui, "tone sound", made.look.space );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, row, 0.0f, made.look.control_height );
		views_tone_name ( made, "tone node file", one.from, file, wanted );

		if ( gui::button ( ui, "Browse..." ) )
			made.mixing.browse = file;

		gui::end ( ui );

	}

	if ( one.kind == sound::tone_kind::WAVE ) {

		for ( const sound::tone_wave& each : made.toning.file.waves )
			choices.push ( each.name );

		views_mixer_named ( made, "Wave" );

		int32_t at = ui.nodes.count ( );

		if ( gui::choice ( ui, "tone node wave", one.from.get ( ), choices, picked ) )
			wanted = stock::writer ( ).add ( line ).add ( " wave=" ).add ( choices [ picked ] ).take ( );

		views_mixer_fill ( ui, at );
		gui::end ( ui );

	}

	for ( int32_t i = 0; i < about.count; i++ )
		views_tone_input ( made, one, i, wanted );

}

void workshop::views_tone_input ( shell& made, const sound::tone_node& one, int32_t input, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const sound::tone& in = made.toning.file;
	const sound::tone_input_about& about = sound::tone_abouts [ static_cast < int32_t > ( one.kind ) ].inputs [ input ];
	const sound::tone_input& now = one.inputs [ input ];
	stock::text line = stock::writer ( ).add ( views_tone_line ( made, "tone_input_set" ) ).add ( " node=" ).add ( one.name ).add ( " input=" ).add ( about.name ).take ( );
	stock::list < stock::text > choices;
	float value = now.plus;
	mixer_dial how;
	int32_t picked = -1;

	choices.push ( stock::text ( TONE_NUMBER ) );

	for ( const sound::tone_knob& each : in.knobs )
		choices.push ( each.name );

	for ( const sound::tone_node& each : in.nodes )
		if ( !sound::mending_leads ( in, one.name.get ( ), each.name.get ( ) ) )
			choices.push ( each.name );

	int32_t row = gui::row ( ui, "tone input", made.look.space, 0.0f, input );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	int32_t name = gui::label ( ui, about.name, gui::tone::TEXT_DIM );

	ui.nodes [ name ].want_width = TONE_WORD;

	int32_t source = ui.nodes.count ( );

	if ( gui::choice ( ui, "tone source", now.source.empty ( ) ? TONE_NUMBER : now.source.get ( ), choices, picked ) )
		wanted = stock::writer ( ).add ( line ).add ( " source=" ).add ( picked == 0 ? "none" : choices [ picked ].get ( ) ).take ( );

	views_mixer_fill ( ui, source );

	if ( now.source.empty ( ) ) {

		how.least = about.least;
		how.most = about.most;
		how.open = true;
		how.line = stock::writer ( ).add ( line ).add ( " value=" ).take ( );
		views_mixer_dial ( made, "tone value", value, how, wanted );

	}

	gui::end ( ui );

	if ( now.source.empty ( ) )
		return;

	float times = now.times;
	int32_t fit = gui::row ( ui, "tone fit", made.look.space, 0.0f, input );

	gui::align ( ui, fit, gui::node_align::CENTER );
	gui::size ( ui, fit, 0.0f, made.look.control_height );
	how.least = -TONE_NUMBER_MOST;
	how.most = TONE_NUMBER_MOST;
	how.open = true;
	ui.nodes [ gui::label ( ui, "times", gui::tone::TEXT_DIM ) ].want_width = TONE_WORD;
	how.line = stock::writer ( ).add ( line ).add ( " times=" ).take ( );
	views_mixer_dial ( made, "tone times", times, how, wanted );
	gui::label ( ui, "plus", gui::tone::TEXT_DIM );
	how.line = stock::writer ( ).add ( line ).add ( " plus=" ).take ( );
	views_mixer_dial ( made, "tone plus", value, how, wanted );
	gui::end ( ui );

}

void workshop::views_tone_whole ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const sound::tone& in = made.toning.file;
	const char* names [ 2 ] = { in.out [ 1 ].empty ( ) ? "Heard" : "Left", "Right" };
	const char* sets [ 2 ] = { " left=", " right=" };
	stock::text line = views_tone_line ( made, "tone_set" );

	gui::keep_start ( ui, gui::label ( ui, "Tone" ) );
	views_tone_number ( made, "Length, s", in.seconds, 0.0f, TONE_SECONDS_MOST, stock::writer ( ).add ( line ).add ( " length=" ).take ( ), wanted );

	for ( int32_t side = 0; side < 2; side++ ) {

		stock::list < stock::text > choices;
		int32_t picked = -1;

		if ( side == 1 )
			choices.push ( stock::text ( TONE_BOTH ) );

		for ( const sound::tone_node& each : in.nodes )
			choices.push ( each.name );

		views_mixer_named ( made, names [ side ] );

		int32_t at = ui.nodes.count ( );

		if ( gui::choice ( ui, "tone out", in.out [ side ].empty ( ) ? side == 0 ? TONE_SILENT : TONE_BOTH : in.out [ side ].get ( ), choices, picked, side ) )
			wanted = stock::writer ( ).add ( line ).add ( sets [ side ] ).add ( side == 1 && picked == 0 ? "none" : choices [ picked ].get ( ) ).take ( );

		views_mixer_fill ( ui, at );
		gui::end ( ui );

	}

}

void workshop::views_tone_knobs ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const sound::tone& in = made.toning.file;

	gui::tip ( ui, gui::label ( ui, "Knobs" ), "What game code turns with sounds.tune: the usual number, the least and the most. An input picks one as its source." );

	for ( int32_t k = 0; k < in.knobs.count ( ); k++ ) {

		const sound::tone_knob& one = in.knobs [ k ];
		stock::text line = stock::writer ( ).add ( views_tone_line ( made, "tone_knob_set" ) ).add ( " knob=" ).add ( one.name ).take ( );
		const char* sets [ 3 ] = { " usual=", " least=", " most=" };
		float values [ 3 ] = { one.usual, one.least, one.most };
		int32_t row = gui::row ( ui, "tone knob", made.look.space_small, 0.0f, k );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, row, 0.0f, made.look.control_height );
		views_tone_name ( made, "tone knob name", one.name, stock::writer ( ).add ( line ).add ( " name=" ).take ( ), wanted );

		if ( views_space_tool_button ( made, "Remove knob", "tone_remove", gui::glyph::REMOVE, false ) )
			wanted = stock::writer ( ).add ( views_tone_line ( made, "tone_remove" ) ).add ( " name=" ).add ( one.name ).take ( );

		gui::end ( ui );

		int32_t numbers = gui::row ( ui, "tone knob numbers", made.look.space_small, 0.0f, k );

		gui::align ( ui, numbers, gui::node_align::CENTER );
		gui::size ( ui, numbers, 0.0f, made.look.control_height );

		for ( int32_t v = 0; v < 3; v++ ) {

			mixer_dial how;

			how.least = v == 0 ? one.least : -TONE_NUMBER_MOST;
			how.most = v == 0 ? one.most : TONE_NUMBER_MOST;
			how.open = true;
			how.line = stock::writer ( ).add ( line ).add ( sets [ v ] ).take ( );
			views_mixer_dial ( made, sets [ v ], values [ v ], how, wanted );

		}

		gui::end ( ui );

	}

	if ( in.knobs.count ( ) >= BLOCK_KNOBS_MOST )
		return;

	gui::row ( ui, "tone knob buttons" );

	if ( shell_button ( made, "Add knob", "tone_knob_set" ) )
		wanted = stock::writer ( ).add ( views_tone_line ( made, "tone_knob_set" ) ).add ( " knob=" ).add ( toning_free ( in, "knob" ) ).take ( );

	gui::end ( ui );

}

void workshop::views_tone_waves ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const sound::tone& in = made.toning.file;

	gui::tip ( ui, gui::label ( ui, "Waves" ), "What wave nodes play: the level of each overtone, such as 1 0.5 0 0.25" );

	for ( int32_t k = 0; k < in.waves.count ( ); k++ ) {

		const sound::tone_wave& one = in.waves [ k ];
		stock::text line = stock::writer ( ).add ( views_tone_line ( made, "tone_wave_set" ) ).add ( " wave=" ).add ( one.name ).take ( );
		stock::writer parts;
		int32_t row = gui::row ( ui, "tone wave", made.look.space_small, 0.0f, k );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, row, 0.0f, made.look.control_height );
		views_tone_name ( made, "tone wave name", one.name, stock::writer ( ).add ( line ).add ( " name=" ).take ( ), wanted );

		if ( views_space_tool_button ( made, "Remove wave", "tone_remove", gui::glyph::REMOVE, false ) )
			wanted = stock::writer ( ).add ( views_tone_line ( made, "tone_remove" ) ).add ( " name=" ).add ( one.name ).take ( );

		gui::end ( ui );

		for ( int32_t p = 0; p < one.parts.count ( ); p++ )
			parts.add ( p > 0 ? " " : "" ).real ( one.parts [ p ] );

		int32_t levels = gui::row ( ui, "tone wave levels", 0.0f, 0.0f, k );

		gui::size ( ui, levels, 0.0f, made.look.control_height );
		views_tone_name ( made, "tone wave parts", parts.take ( ), stock::writer ( ).add ( line ).add ( " parts=" ).take ( ), wanted );
		gui::end ( ui );

	}

	if ( in.waves.count ( ) >= TONE_WAVES_MOST )
		return;

	gui::row ( ui, "tone wave buttons" );

	if ( shell_button ( made, "Add wave", "tone_wave_set" ) )
		wanted = stock::writer ( ).add ( views_tone_line ( made, "tone_wave_set" ) ).add ( " wave=" ).add ( toning_free ( in, "wave" ) ).take ( );

	gui::end ( ui );

}

void workshop::views_tone_box ( const shell& made, int32_t node, float x, float y, float& left, float& top ) {

	const toning_sheet& sheet = made.toning;
	const sound::tone_node& one = sheet.file.nodes [ node ];

	left = one.x;
	top = one.y;

	if ( sheet.drag == toning_drag::MOVE && sheet.from == one.name ) {

		left = stock::round ( ( left + made.ui.pointer.x - sheet.drag_x ) / TONE_SNAP ) * TONE_SNAP;
		top = stock::round ( ( top + made.ui.pointer.y - sheet.drag_y ) / TONE_SNAP ) * TONE_SNAP;

	}

	left = stock::round ( left + x + TONE_MARGIN + sheet.pan [ 0 ] );
	top = stock::round ( top + y + TONE_MARGIN + sheet.pan [ 1 ] );

}

int32_t workshop::views_tone_at ( const shell& made, float x, float y, float px, float py ) {

	const sound::tone& in = made.toning.file;

	for ( int32_t n = in.nodes.count ( ) - 1; n >= 0; n-- ) {

		float left = 0.0f;
		float top = 0.0f;

		views_tone_box ( made, n, x, y, left, top );

		if ( px >= left - TONE_PIN_REACH && px < left + TONE_BOX + TONE_PIN_REACH && py >= top && py < top + sound::mending_height ( in.nodes [ n ].kind ) )
			return n;

	}

	return -1;

}

int32_t workshop::views_tone_row ( const shell& made, int32_t node, float x, float y, float py ) {

	const sound::tone_about& about = sound::tone_abouts [ static_cast < int32_t > ( made.toning.file.nodes [ node ].kind ) ];
	float left = 0.0f;
	float top = 0.0f;

	views_tone_box ( made, node, x, y, left, top );

	return py < top + MENDING_HEAD ? -1 : stock::min ( static_cast < int32_t > ( ( py - top - MENDING_HEAD ) / MENDING_ROW ), about.count - 1 );

}

void workshop::views_tone_wire ( graphics::canvas& paint, float x0, float y0, float x1, float y1, float width, const float* color ) {

	float reach = stock::clamp ( stock::abs ( x1 - x0 ) * 0.5f, 24.0f, 96.0f );
	float before_x = x0;
	float before_y = y0;

	for ( int32_t i = 1; i <= TONE_WIRE_PARTS; i++ ) {

		float t = static_cast < float > ( i ) / TONE_WIRE_PARTS;
		float u = 1.0f - t;
		float near = 3.0f * u * u * t;
		float far = 3.0f * u * t * t;
		float along = u * u * u * x0 + near * ( x0 + reach ) + far * ( x1 - reach ) + t * t * t * x1;
		float down = ( u * u * u + near ) * y0 + ( far + t * t * t ) * y1;

		graphics::canvas_line ( paint, before_x, before_y, along, down, width, color );
		before_x = along;
		before_y = down;

	}

}

void workshop::views_tone_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const toning_sheet& sheet = made.toning;
	const sound::tone& in = sheet.file;
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !sheet.ready ) {

		if ( sheet.path.empty ( ) )
			views_scene_words ( made, paint, "Make a tone here, or open a .tone file from Content", x + made.look.space_large, y + made.look.space_large, dim );

		return;

	}

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t n = 0; n < in.nodes.count ( ); n++ ) {

		float left = 0.0f;
		float top = 0.0f;

		views_tone_box ( made, n, x, y, left, top );

		for ( int32_t i = 0; i < TONE_INPUTS_MOST; i++ ) {

			int32_t source = sound::tone_find ( in, in.nodes [ n ].inputs [ i ].source.get ( ) );
			float from_left = 0.0f;
			float from_top = 0.0f;

			if ( source < 0 )
				continue;

			bool bright = sheet.node == in.nodes [ n ].name || sheet.node == in.nodes [ source ].name;

			views_tone_box ( made, source, x, y, from_left, from_top );
			views_tone_wire ( paint, from_left + TONE_BOX, from_top + MENDING_HEAD * 0.5f, left, top + MENDING_HEAD + ( static_cast < float > ( i ) + 0.5f ) * MENDING_ROW, 1.5f, bright ? accent : dim );

		}

	}

	int32_t from = sheet.drag == toning_drag::LINK ? sound::tone_find ( in, sheet.from.get ( ) ) : -1;

	if ( from >= 0 ) {

		float left = 0.0f;
		float top = 0.0f;

		views_tone_box ( made, from, x, y, left, top );
		views_tone_wire ( paint, left + TONE_BOX, top + MENDING_HEAD * 0.5f, made.ui.pointer.x, made.ui.pointer.y, 1.5f, accent );

	}

	for ( int32_t n = 0; n < in.nodes.count ( ); n++ ) {

		float left = 0.0f;
		float top = 0.0f;

		views_tone_box ( made, n, x, y, left, top );
		views_tone_draw_box ( made, paint, n, left, top );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_tone_draw_box ( shell& made, graphics::canvas& paint, int32_t node, float left, float top ) {

	const sound::tone& in = made.toning.file;
	const sound::tone_node& one = in.nodes [ node ];
	const sound::tone_about& about = sound::tone_abouts [ static_cast < int32_t > ( one.kind ) ];
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );
	float height = sound::mending_height ( one.kind );
	float words = views_words_top ( made, 0.0f, MENDING_HEAD );
	float inside = views_words_top ( made, 0.0f, MENDING_ROW );
	bool picked = made.toning.node == one.name;
	bool heard = in.out [ 0 ] == one.name || in.out [ 1 ] == one.name;
	fonts::text_style style;

	style.size = made.look.text;
	graphics::canvas_rounded ( paint, left, top, TONE_BOX, height, 4.0f, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, left, top, TONE_BOX, height, 4.0f, picked ? 2.0f : 1.0f, picked ? accent : border );
	graphics::canvas_rectangle ( paint, left + 1.0f, top + MENDING_HEAD, TONE_BOX - 2.0f, 1.0f, border );
	graphics::canvas_clip_push ( paint, left, top, TONE_BOX - made.look.space, height );
	views_scene_words ( made, paint, one.name.get ( ), left + made.look.space, top + words, text );

	if ( made.font && !( one.name == about.name ) ) {

		fonts::text_layout name;
		fonts::text_layout kind;

		fonts::layout_text ( *made.font, one.name.get ( ), one.name.size ( ), style, name );
		fonts::layout_text ( *made.font, about.name, stock::length ( about.name ), style, kind );

		if ( name.width + kind.width + made.look.space * 3.0f <= TONE_BOX )
			views_scene_words ( made, paint, about.name, stock::round ( left + TONE_BOX - made.look.space - kind.width ), top + words, dim );

	}

	for ( int32_t i = 0; i < about.count; i++ ) {

		float line = top + MENDING_HEAD + static_cast < float > ( i ) * MENDING_ROW;
		const sound::tone_input& input = one.inputs [ i ];
		fonts::text_layout laid;
		stock::text shown = input.source.empty ( ) ? stock::writer ( ).real ( input.plus ).take ( ) : sound::tone_find ( in, input.source.get ( ) ) < 0 ? input.source : stock::text ( );

		views_scene_words ( made, paint, about.inputs [ i ].name, left + made.look.space, line + inside, input.source.empty ( ) ? dim : text );

		if ( !made.font || shown.empty ( ) )
			continue;

		fonts::layout_text ( *made.font, shown.get ( ), shown.size ( ), style, laid );
		views_scene_words ( made, paint, shown.get ( ), stock::round ( left + TONE_BOX - made.look.space - laid.width ), line + inside, input.source.empty ( ) ? dim : accent );

	}

	graphics::canvas_clip_pop ( paint );
	graphics::canvas_circle ( paint, left + TONE_BOX, top + MENDING_HEAD * 0.5f, TONE_PIN, heard ? accent : dim );

	for ( int32_t i = 0; i < about.count; i++ )
		graphics::canvas_circle ( paint, left, top + MENDING_HEAD + ( static_cast < float > ( i ) + 0.5f ) * MENDING_ROW, TONE_PIN, one.inputs [ i ].source.empty ( ) ? border : text );

}

void workshop::views_tone_picture ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const toning_sheet& sheet = made.toning;
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	float middle = stock::round ( y + height * 0.5f );
	float half = stock::floor ( height * 0.5f ) - made.look.space_small;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	graphics::canvas_rectangle ( paint, x, middle, width, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	if ( !sheet.ready )
		return;

	for ( int32_t c = 0; c < static_cast < int32_t > ( width ); c++ ) {

		int32_t first = c * TONING_PICTURE / static_cast < int32_t > ( width );
		int32_t last = stock::max ( ( c + 1 ) * TONING_PICTURE / static_cast < int32_t > ( width ), first + 1 );
		float low = 0.0f;
		float high = 0.0f;

		for ( int32_t i = first; i < last; i++ ) {

			low = stock::min ( low, sheet.picture [ i ] [ 0 ] );
			high = stock::max ( high, sheet.picture [ i ] [ 1 ] );

		}

		float over = stock::round ( stock::min ( high, 1.0f ) * half );
		float under = stock::round ( stock::min ( -low, 1.0f ) * half );

		if ( over + under > 0.0f )
			graphics::canvas_rectangle ( paint, x + static_cast < float > ( c ), middle - over, 1.0f, over + under + 1.0f, accent );

	}

	if ( !made.font )
		return;

	stock::text said = stock::writer ( ).add ( sheet.file.seconds > sheet.seconds || sheet.file.seconds == 0.0f ? "First " : "" ).real ( sheet.seconds ).add ( " s" ).take ( );
	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;
	fonts::layout_text ( *made.font, said.get ( ), said.size ( ), style, laid );
	views_scene_words ( made, paint, said.get ( ), stock::round ( x + width - made.look.space - laid.width ), y, dim );

}

void workshop::views_tone_drop ( shell& made, float x, float y ) {

	toning_sheet& sheet = made.toning;
	toning_drag was = sheet.drag;
	float px = made.ui.pointer.x;
	float py = made.ui.pointer.y;
	int32_t from = sound::tone_find ( sheet.file, sheet.from.get ( ) );
	bool moved = stock::abs ( px - sheet.drag_x ) >= TONE_DRAG_START || stock::abs ( py - sheet.drag_y ) >= TONE_DRAG_START;

	sheet.drag = toning_drag::NONE;

	if ( from < 0 || !moved )
		return;

	if ( was == toning_drag::MOVE ) {

		const sound::tone_node& one = sheet.file.nodes [ from ];
		float left = stock::round ( ( one.x + px - sheet.drag_x ) / TONE_SNAP ) * TONE_SNAP;
		float top = stock::round ( ( one.y + py - sheet.drag_y ) / TONE_SNAP ) * TONE_SNAP;

		shell_act ( made, stock::writer ( ).add ( views_tone_line ( made, "tone_node_set" ) ).add ( " node=" ).add ( one.name ).add ( " x=" ).real ( left ).add ( " y=" ).real ( top ).take ( ).get ( ) );

		return;

	}

	int32_t to = was == toning_drag::LINK ? views_tone_at ( made, x, y, px, py ) : -1;
	int32_t row = to < 0 ? -1 : views_tone_row ( made, to, x, y, py );

	if ( row >= 0 )
		shell_act ( made, stock::writer ( ).add ( views_tone_line ( made, "tone_input_set" ) ).add ( " node=" ).add ( sheet.file.nodes [ to ].name ).add ( " input=" ).add ( sound::tone_abouts [ static_cast < int32_t > ( sheet.file.nodes [ to ].kind ) ].inputs [ row ].name ).add ( " source=" ).add ( sheet.from ).take ( ).get ( ) );

}

void workshop::views_tone_pointer ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	toning_sheet& sheet = made.toning;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down;
	float px = ui.pointer.x;
	float py = ui.pointer.y;

	if ( sheet.drag != toning_drag::NONE && !ui.pointer.down ) {

		views_tone_drop ( made, x, y );

		return;

	}

	if ( sheet.drag == toning_drag::PAN ) {

		sheet.pan [ 0 ] += px - sheet.drag_x;
		sheet.pan [ 1 ] += py - sheet.drag_y;
		sheet.drag_x = px;
		sheet.drag_y = py;

		return;

	}

	if ( sheet.drag != toning_drag::NONE || !over || !started )
		return;

	int32_t hit = views_tone_at ( made, x, y, px, py );

	sheet.drag_x = px;
	sheet.drag_y = py;
	sheet.drag = toning_drag::PAN;
	sheet.node = hit < 0 ? stock::text ( ) : sheet.file.nodes [ hit ].name;

	if ( hit < 0 )
		return;

	float left = 0.0f;
	float top = 0.0f;
	int32_t row = views_tone_row ( made, hit, x, y, py );

	views_tone_box ( made, hit, x, y, left, top );
	sheet.from = sheet.node;
	sheet.drag = row < 0 && px >= left + TONE_BOX - TONE_PIN_REACH ? toning_drag::LINK : toning_drag::MOVE;

	if ( row < 0 || px > left + TONE_PIN_REACH )
		return;

	const sound::tone_input& input = sheet.file.nodes [ hit ].inputs [ row ];

	if ( sound::tone_find ( sheet.file, input.source.get ( ) ) < 0 )
		return;

	stock::text line = stock::writer ( ).add ( views_tone_line ( made, "tone_input_set" ) ).add ( " node=" ).add ( sheet.node ).add ( " input=" ).add ( sound::tone_abouts [ static_cast < int32_t > ( sheet.file.nodes [ hit ].kind ) ].inputs [ row ].name ).add ( " source=none" ).take ( );

	sheet.from = input.source;
	sheet.drag = toning_drag::LINK;
	shell_act ( made, line.get ( ) );
	sheet.drag = toning_drag::LINK;

}
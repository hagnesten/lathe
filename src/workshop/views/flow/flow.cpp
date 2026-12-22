#include "workshop/views/flow/flow.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/profiler/profiler.h"
#include "gui/input/input.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_flow ( shell& made ) {

	gui::context& ui = made.ui;
	flow_spot spots [ DESK_BUSES_MOST ];
	int32_t deepest = 0;
	int32_t rows = views_flow_lay ( made.mixing.laid, spots, deepest );

	int32_t down = gui::scroller ( ui, "flow down" );
	int32_t across = gui::scroller_across ( ui, "flow across" );
	int32_t picture = gui::viewport ( ui, "flow picture", views_flow_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ picture ].id );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ down ].id );
	float tall = static_cast < float > ( rows ) * ( FLOW_BOX_HEIGHT + FLOW_BETWEEN ) - FLOW_BETWEEN + made.look.space_large * 2.0f;

	gui::grow ( ui, across, 1.0f );
	gui::grow ( ui, picture, 1.0f );
	ui.nodes [ picture ].want_height = room ? stock::max ( tall, room->height ) : tall;
	ui.nodes [ picture ].want_width = static_cast < float > ( deepest + 1 ) * ( FLOW_BOX + FLOW_GAP ) - FLOW_GAP + made.look.space_large * 2.0f;
	gui::end ( ui );
	gui::end ( ui );

	bool pressed = ui.pointer.down && !ui.was_down;

	if ( !before || !pressed || !gui::input_hits ( ui.pointer, before->x, before->y, before->width, before->height ) || gui::nodes_over_block ( ui ) )
		return;

	int32_t hit = views_flow_at ( made, before->x, before->y, ui.pointer.x, ui.pointer.y );

	made.mixing.bus = hit < 0 ? stock::text ( ) : made.mixing.laid.buses [ hit ].name;
	made.mixing.effect = stock::text ( );

}

int32_t workshop::views_flow_parent ( const sound::desk& in, int32_t bus ) {

	if ( bus == 0 )
		return -1;

	return in.buses [ bus ].parent.empty ( ) ? 0 : stock::max ( sound::desk_find ( in, in.buses [ bus ].parent.get ( ) ), 0 );

}

int32_t workshop::views_flow_lay ( const sound::desk& in, flow_spot* spots, int32_t& deepest ) {

	int32_t rows = 0;

	views_flow_branch ( in, 0, 0, spots, rows, deepest );

	return rows;

}

float workshop::views_flow_branch ( const sound::desk& in, int32_t bus, int32_t depth, flow_spot* spots, int32_t& rows, int32_t& deepest ) {

	float first = -1.0f;
	float last = -1.0f;

	for ( int32_t b = 1; b < in.buses.count ( ); b++ ) {

		if ( views_flow_parent ( in, b ) != bus )
			continue;

		last = views_flow_branch ( in, b, depth + 1, spots, rows, deepest );
		first = first < 0.0f ? last : first;

	}

	spots [ bus ].depth = depth;
	spots [ bus ].row = first < 0.0f ? static_cast < float > ( rows++ ) : ( first + last ) * 0.5f;
	deepest = stock::max ( deepest, depth );

	return spots [ bus ].row;

}

void workshop::views_flow_place ( const flow_spot& spot, int32_t deepest, float x, float y, float& left, float& top ) {

	left = stock::round ( x + static_cast < float > ( deepest - spot.depth ) * ( FLOW_BOX + FLOW_GAP ) );
	top = stock::round ( y + spot.row * ( FLOW_BOX_HEIGHT + FLOW_BETWEEN ) );

}

workshop::flow_wire workshop::views_flow_wire ( const flow_spot* spots, int32_t deepest, int32_t from, int32_t to, bool send, float x, float y ) {

	flow_wire made;

	views_flow_place ( spots [ from ], deepest, x, y, made.x0, made.y0 );
	views_flow_place ( spots [ to ], deepest, x, y, made.x1, made.y1 );
	made.x0 += FLOW_BOX;
	made.y0 += send ? FLOW_BOX_HEIGHT - FLOW_LINE * 0.5f : FLOW_BOX_HEIGHT * 0.5f;
	made.y1 += send ? FLOW_LINE * 0.5f : FLOW_BOX_HEIGHT * 0.5f;
	made.back = made.x1 < made.x0;
	made.x1 += made.back ? FLOW_BOX : 0.0f;

	return made;

}

void workshop::views_flow_wire_at ( const flow_wire& wire, float along, float& x, float& y ) {

	float bend = wire.back ? along : stock::inverse_lerp ( FLOW_LANE, wire.x1 - wire.x0, along * ( wire.x1 - wire.x0 ) );
	float t = stock::saturate ( bend );
	float s = t * t * ( 3.0f - 2.0f * t );

	if ( wire.back ) {

		float away = ( 2.0f * t - 1.0f ) * ( 2.0f * t - 1.0f );

		x = stock::max ( wire.x0, wire.x1 ) + ( 1.0f - away * away ) * FLOW_LANE * 0.6f;
		x = stock::lerp ( x, t < 0.5f ? wire.x0 : wire.x1, away * away );
		y = stock::lerp ( wire.y0, wire.y1, s );

		return;

	}

	x = stock::lerp ( wire.x0, wire.x1, along );
	y = stock::lerp ( wire.y0, wire.y1, s );

}

void workshop::views_flow_wire_draw ( graphics::canvas& paint, const flow_wire& wire, float width, const float* color ) {

	int32_t parts = wire.y0 == wire.y1 && !wire.back ? 1 : FLOW_WIRE_PARTS;
	float before_x = wire.x0;
	float before_y = wire.y0;

	for ( int32_t i = 1; i <= parts; i++ ) {

		float x = 0.0f;
		float y = 0.0f;

		views_flow_wire_at ( wire, static_cast < float > ( i ) / static_cast < float > ( parts ), x, y );
		graphics::canvas_line ( paint, before_x, before_y, x, y, width, color );
		before_x = x;
		before_y = y;

	}

}

stock::text workshop::views_flow_effects ( const sound::desk_bus& bus ) {

	stock::writer said;

	for ( const sound::desk_effect& one : bus.effects )
		if ( !one.off )
			said.add ( said.size ( ) > 0 ? ", " : "" ).add ( one.name );

	if ( said.size ( ) == 0 )
		said.add ( bus.effects.empty ( ) ? "No effects" : "Effects off" );

	return said.take ( );

}

int32_t workshop::views_flow_at ( const shell& made, float x, float y, float px, float py ) {

	flow_spot spots [ DESK_BUSES_MOST ];
	int32_t deepest = 0;

	views_flow_lay ( made.mixing.laid, spots, deepest );

	for ( int32_t b = 0; b < made.mixing.laid.buses.count ( ); b++ ) {

		float left = 0.0f;
		float top = 0.0f;

		views_flow_place ( spots [ b ], deepest, x + made.look.space_large, y + made.look.space_large, left, top );

		if ( px >= left && px < left + FLOW_BOX && py >= top && py < top + FLOW_BOX_HEIGHT )
			return b;

	}

	return -1;

}

void workshop::views_flow_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const shell& made = *static_cast < const shell* > ( given );
	const mixing_sheet& sheet = made.mixing;
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	flow_spot spots [ DESK_BUSES_MOST ];
	int32_t deepest = 0;
	float pad = made.look.space_large;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	views_flow_lay ( sheet.laid, spots, deepest );
	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t b = 0; b < sheet.laid.buses.count ( ); b++ ) {

		const sound::desk_bus& each = sheet.laid.buses [ b ];
		int32_t parent = views_flow_parent ( sheet.laid, b );

		if ( parent >= 0 ) {

			flow_wire wire = views_flow_wire ( spots, deepest, b, parent, false, x + pad, y + pad );

			views_flow_wire_draw ( paint, wire, 2.0f, sheet.bus == each.name ? accent : dim );

		}

		for ( const sound::desk_send& send : each.sends ) {

			int32_t to = sound::desk_find ( sheet.laid, send.to.get ( ) );

			if ( to < 0 )
				continue;

			flow_wire wire = views_flow_wire ( spots, deepest, b, to, true, x + pad, y + pad );

			views_flow_wire_draw ( paint, wire, 1.0f, sheet.bus == each.name || sheet.bus == send.to ? accent : dim );

		}

	}
	for ( int32_t b = 0; b < sheet.laid.buses.count ( ); b++ ) {

		float left = 0.0f;
		float top = 0.0f;

		views_flow_place ( spots [ b ], deepest, x + pad, y + pad, left, top );
		views_flow_draw_box ( made, paint, b, left, top );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_flow_draw_box ( const shell& made, graphics::canvas& paint, int32_t bus, float left, float top ) {

	const mixing_sheet& sheet = made.mixing;
	const sound::desk_bus& each = sheet.laid.buses [ bus ];
	const mixing_level* level = mixing_level_of ( sheet, each.name );
	const float* text = gui::style_color ( made.look, each.mute ? gui::tone::TEXT_DIM : gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	float pad = made.look.space;
	float room = FLOW_BOX - pad * 2.0f;
	int32_t voices = 0;

	for ( const play::hearing_line& one : sheet.voices )
		voices += one.bus == each.name ? 1 : 0;

	stock::text gain = each.mute ? stock::text ( "Muted" ) : stock::writer ( ).fixed ( static_cast < double > ( each.decibels ), 1 ).add ( " dB" ).take ( );
	stock::text heard = made.play.playing ? stock::writer ( ).number ( voices ).add ( voices == 1 ? " voice" : " voices" ).take ( ) : stock::text ( );
	float gain_wide = views_profiler_measure ( made, gain.get ( ) );

	graphics::canvas_rounded ( paint, left, top, FLOW_BOX, FLOW_BOX_HEIGHT, made.look.radius, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, left, top, FLOW_BOX, FLOW_BOX_HEIGHT, made.look.radius, 1.0f, gui::style_color ( made.look, sheet.bus == each.name ? gui::tone::ACCENT : gui::tone::BORDER ) );
	views_profiler_words ( made, paint, each.name.get ( ), left + pad, top + pad - 2.0f, text, room - gain_wide - pad );
	views_profiler_words ( made, paint, gain.get ( ), stock::round ( left + FLOW_BOX - pad - gain_wide ), top + pad - 2.0f, dim, gain_wide + 1.0f );
	views_profiler_words ( made, paint, views_flow_effects ( each ).get ( ), left + pad, top + pad - 2.0f + FLOW_LINE, dim, room );
	views_profiler_words ( made, paint, heard.get ( ), left + pad, top + pad - 2.0f + FLOW_LINE * 2.0f, dim, room );

	float meter = top + FLOW_BOX_HEIGHT - pad - FLOW_METER + 2.0f;

	graphics::canvas_rectangle ( paint, left + pad, meter, room, FLOW_METER, gui::style_color ( made.look, gui::tone::CONTROL_PRESS ) );

	if ( level && level->shown > DESK_SILENT )
		graphics::canvas_rectangle ( paint, left + pad, meter, stock::round ( views_mixer_place ( level->shown ) * room ), FLOW_METER, gui::style_color ( made.look, level->shown > 0.0f ? gui::tone::DANGER : gui::tone::ACCENT ) );

}

void workshop::views_flow_log ( shell& made ) {

	gui::context& ui = made.ui;
	mixing_sheet& sheet = made.mixing;
	int32_t column = gui::column ( ui, "sound log", made.look.space );
	int32_t find = ui.nodes.count ( );
	stock::text typed;
	int32_t shown = 0;

	gui::grow ( ui, column, 1.0f );

	if ( gui::field_kept ( gui::text_field ( ui, "sound log find", sheet.find.get ( ), typed ) ) )
		sheet.find = typed;

	gui::field_hint ( ui, find, "Search" );
	gui::with_icon ( ui, find, gui::glyph::SEARCH, gui::tone::TEXT_DIM );

	stock::text words = ui.nodes [ find ].focused ? ui.editing : sheet.find;
	int32_t list = gui::scroller ( ui, "sound log rows" );

	gui::grow ( ui, list, 1.0f );

	float time = sheet.log.empty ( ) ? 0.0f : stock::max ( FLOW_LOG_TIME, stock::ceil ( views_profiler_measure ( made, stock::writer ( ).fixed ( sheet.log.back ( ).second, 3 ).take ( ).get ( ) ) ) );

	for ( int32_t i = sheet.log.count ( ) - 1; i >= 0 && shown < FLOW_LOG_ROWS; i-- )
		if ( play::log_matches ( sheet.log [ i ], words.get ( ) ) )
			views_flow_log_row ( made, sheet.log [ i ], time, shown++ );

	if ( shown == 0 )
		gui::label ( ui, sheet.log.empty ( ) ? "Play the game to see what its sound does" : "Nothing in the log matches", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_flow_log_row ( shell& made, const play::log_entry& one, float time, int32_t index ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "sound log row", made.look.space, 0.0f, index );
	bool wrong = one.kind == play::log_kind::PROBLEM || one.kind == play::log_kind::REFUSED;

	ui.nodes [ row ].inset = made.look.space;
	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	ui.nodes [ gui::label ( ui, stock::writer ( ).fixed ( one.second, 3 ).take ( ).get ( ), gui::tone::TEXT_DIM ) ].want_width = time;
	ui.nodes [ gui::label ( ui, play::log_word ( one.kind ), wrong ? gui::tone::DANGER : gui::tone::TEXT_DIM ) ].want_width = FLOW_LOG_WORD;

	int32_t name = gui::label ( ui, play::log_words ( one ).get ( ) );

	views_mixer_fill ( ui, name );
	ui.nodes [ name ].cut_end = true;

	if ( !one.bus.empty ( ) ) {

		int32_t bus = gui::label ( ui, one.bus.get ( ), gui::tone::TEXT_DIM );

		if ( views_profiler_measure ( made, one.bus.get ( ) ) > FLOW_LOG_BUS ) {

			ui.nodes [ bus ].want_width = FLOW_LOG_BUS;
			ui.nodes [ bus ].cut_end = true;

		}

	}

	gui::end ( ui );

}
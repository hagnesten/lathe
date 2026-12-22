#include "workshop/views/picking/picking.h"
#include "workshop/journal/journal.h"
#include "workshop/keyframes/keyframes.h"
#include "animation/channels/channels.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_picking_zoom ( gui::context& ui, sheet_zoom& near, float left, float scale, float length, bool over, bool ruler ) {

	if ( near.asked_to > near.asked_from ) {

		near.zoom = stock::clamp ( length / stock::max ( stock::min ( near.asked_to, length ) - near.asked_from, 0.001f ), 1.0f, PICKING_ZOOM_MOST );
		near.offset = near.asked_from;
		near.asked_to = near.asked_from;

	}

	if ( over && ruler && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		float under = near.offset + ( ui.pointer.x - left ) / scale;
		float before = near.zoom;

		near.zoom = stock::clamp ( ui.pointer.wheel > 0.0f ? near.zoom * PICKING_ZOOM_STEP : near.zoom / PICKING_ZOOM_STEP, 1.0f, PICKING_ZOOM_MOST );
		near.offset = under - ( under - near.offset ) * before / near.zoom;
		ui.wheel_used = true;

	}

	if ( over && ui.pointer.wheel_across != 0.0f )
		near.offset += ui.pointer.wheel_across * PICKING_ACROSS / scale;

	if ( over && ui.pointer.middle && !near.panning ) {

		near.panning = true;
		near.from = ui.pointer.x;
		near.start = near.offset;

	}

	near.panning = near.panning && ui.pointer.middle;

	if ( near.panning )
		near.offset = near.start - ( ui.pointer.x - near.from ) / scale;

	near.offset = stock::clamp ( near.offset, 0.0f, stock::max ( 0.0f, length - length / near.zoom ) );

}

void workshop::views_picking_box ( const shell& made, float left, float from_x, float from_y, float to_x, float to_y, graphics::canvas& paint ) {

	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	const float soft [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], PICKING_BOX_FILL };
	float x = stock::max ( stock::min ( from_x, to_x ), left );
	float y = stock::min ( from_y, to_y );
	float wide = stock::max ( from_x, to_x ) - x;
	float tall = stock::abs ( to_y - from_y );

	graphics::canvas_rectangle ( paint, x, y, wide, tall, soft );
	graphics::canvas_rectangle ( paint, x, y, wide, 1.0f, accent );
	graphics::canvas_rectangle ( paint, x, y + tall - 1.0f, wide, 1.0f, accent );
	graphics::canvas_rectangle ( paint, x, y, 1.0f, tall, accent );
	graphics::canvas_rectangle ( paint, x + wide - 1.0f, y, 1.0f, tall, accent );

}

void workshop::views_picking_copies ( const shell& made, world::entity animator, const animation::clip_data& data, stock::list < key_copy >& out ) {

	out.clear ( );

	for ( int32_t t = 0; t < data.tracks.count ( ); t++ ) {

		stock::writer times;
		sheet_row row;
		key_copy one;

		one.first = data.length;

		for ( const key_pick& pick : made.animation.picked ) {

			if ( pick.track != t )
				continue;

			times.real ( pick.time ).letter ( ' ' );
			one.first = stock::min ( one.first, pick.time );

		}

		if ( times.empty ( ) )
			continue;

		row.kind = data.tracks [ t ].channel == CHANNELS_EVENT ? ANIMATION_ROW_EVENTS : ANIMATION_ROW_TRACK;
		row.target = data.tracks [ t ].target;
		row.track = t;
		one.filter = views_animation_filter ( made, animator, data, row );
		one.times = times.take ( );
		out.push ( stock::move ( one ) );

	}

}

void workshop::views_picking_each ( shell& made, const stock::list < key_copy >& copies, const char* action, const char* title, const char* rest ) {

	if ( copies.empty ( ) || !made.doc )
		return;

	journal_begin ( *made.doc, title, made.at ? made.at->actor.get ( ) : "" );

	for ( const key_copy& one : copies )
		shell_act ( made, stock::writer ( ).add ( action ).add ( " id=@" ).natural ( made.animation.clip ).add ( " times=\"" ).add ( one.times ).letter ( '"' ).add ( one.filter ).add ( rest ).get ( ) );

	journal_end ( *made.doc );

}

void workshop::views_picking_move ( shell& made, world::entity animator, const animation::clip_data& data ) {

	stock::list < key_copy > copies;
	float by = made.animation.drag_time;

	for ( const key_pick& pick : made.animation.picked )
		by = stock::clamp ( by, -pick.time, stock::max ( data.length - pick.time, -pick.time ) );

	if ( by == 0.0f )
		return;

	views_picking_copies ( made, animator, data, copies );
	views_picking_each ( made, copies, "animation_keys_move", "Move keys", stock::writer ( ).add ( " by=" ).real ( by ).get ( ) );

}

void workshop::views_picking_paste ( shell& made ) {

	const animation_state& state = made.animation;
	float first = CLIPS_LENGTH_MOST;

	if ( state.copied.empty ( ) || !made.doc )
		return;

	for ( const key_copy& one : state.copied )
		first = stock::min ( first, one.first );

	journal_begin ( *made.doc, "Copy keys", made.at ? made.at->actor.get ( ) : "" );

	for ( const key_copy& one : state.copied )
		shell_act ( made, stock::writer ( ).add ( "animation_keys_copy id=@" ).natural ( state.copied_clip ).add ( " times=\"" ).add ( one.times ).letter ( '"' ).add ( one.filter ).add ( " to=" ).real ( state.time + one.first - first ).add ( " into=@" ).natural ( state.clip ).get ( ) );

	journal_end ( *made.doc );

}

void workshop::views_picking_everything ( shell& made, const animation::clip_data& data ) {

	made.animation.picked.clear ( );

	for ( int32_t t = 0; t < data.tracks.count ( ); t++ ) {

		for ( const animation::clip_key& key : data.tracks [ t ].keys ) {

			key_pick pick;

			pick.track = t;
			pick.time = key.time;
			made.animation.picked.push ( pick );

		}

	}

}

void workshop::views_picking_dropped ( shell& made, const animation::clip_data& data, const sheet_box& box, const stock::list < sheet_row >& rows ) {

	animation_state& state = made.animation;
	bool boxed = stock::abs ( state.drag_to_x - state.drag_x ) >= PICKING_BOX_LEAST || stock::abs ( state.drag_to_y - state.drag_y ) >= PICKING_BOX_LEAST;
	stock::list < float > times;

	if ( !state.drag_adding )
		state.picked.clear ( );

	if ( !boxed ) {

		shell_act ( made, stock::writer ( ).add ( "animation_time time=" ).real ( views_animation_time ( box, data, state.drag_x ) ).get ( ) );

		return;

	}

	float left = stock::min ( state.drag_x, state.drag_to_x );
	float right = stock::max ( state.drag_x, state.drag_to_x );
	float top = stock::min ( state.drag_y, state.drag_to_y ) - box.rows_top + state.rows_scroll;
	float bottom = stock::max ( state.drag_y, state.drag_to_y ) - box.rows_top + state.rows_scroll;

	for ( int32_t r = 0; r < rows.count ( ); r++ ) {

		float middle = ( static_cast < float > ( r ) + 0.5f ) * ANIMATION_ROW;

		if ( middle < top || middle > bottom )
			continue;

		views_animation_times ( data, rows [ r ], times );

		for ( float time : times ) {

			float x = views_animation_x ( box, time );

			if ( x >= left && x <= right )
				views_animation_pick ( made, data, rows [ r ], time, true );

		}

	}

}

bool workshop::views_picking_shortcut ( shell& made, const char* chord ) {

	animation_state& state = made.animation;
	world::entity clip;
	world::entity animator;
	animation::clip_data data;

	if ( !state.active || made.play.playing || !views_animation_load ( made, clip, animator, data ) )
		return false;

	if ( stock::equal ( chord, "Delete" ) && !state.picked.empty ( ) ) {

		views_animation_delete ( made, clip, animator, data );

	} else if ( stock::equal ( chord, "Ctrl+C" ) && !state.picked.empty ( ) ) {

		views_picking_copies ( made, animator, data, state.copied );
		state.copied_clip = state.clip;
		shell_say ( made, stock::writer ( ).number ( state.picked.count ( ) ).add ( state.picked.count ( ) == 1 ? " key to paste at the playhead" : " keys to paste at the playhead" ).get ( ) );

	} else if ( stock::equal ( chord, "Ctrl+V" ) && !state.copied.empty ( ) ) {

		views_picking_paste ( made );

	} else if ( stock::equal ( chord, "Ctrl+A" ) ) {

		views_picking_everything ( made, data );

	} else {

		return false;

	}

	return true;

}
#include "workshop/views/animation/animation.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/motion/motion.h"
#include "workshop/views/picking/picking.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "animation/channels/channels.h"
#include "animation/posing/posing.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity workshop::views_animation_owner ( const shell& made ) {

	if ( !made.doc || !made.doc->in )
		return world::entity ( );

	const world::world& in = *made.doc->in;
	world::entity clip = made.animation.clip ? world::scenes_find ( in, made.animation.clip ) : world::entity ( );

	if ( clip.valid ( ) && animation::clips_is ( in, clip ) )
		return keyframes_animator ( in, clip );

	world::entity at = made.selected ? world::scenes_find ( in, made.selected ) : world::entity ( );

	for ( int32_t steps = 0; at.valid ( ) && steps < POSING_DEPTH; steps++ ) {

		if ( in.types.animator_2d >= 0 && world::world_has ( in, at, in.types.animator_2d ) )
			return at;

		at = world::hierarchy_parent ( in, at );

	}

	return world::entity ( );

}

bool workshop::views_animation_load ( const shell& made, world::entity& clip, world::entity& animator, animation::clip_data& data ) {

	stock::text why;

	clip = world::entity ( );
	animator = world::entity ( );

	if ( !made.doc || !made.doc->in || !made.animation.clip )
		return false;

	const world::world& in = *made.doc->in;

	clip = world::scenes_find ( in, made.animation.clip );

	if ( !clip.valid ( ) || !animation::clips_read ( in, clip, data, why ) )
		return false;

	animator = keyframes_animator ( in, clip );

	return animator.valid ( );

}

stock::text workshop::views_animation_label ( const animation::clip_data& data, uint32_t target ) {

	if ( target == CLIPS_SELF || target >= static_cast < uint32_t > ( data.names.count ( ) ) )
		return stock::text ( "Itself" );

	const stock::text& path = data.names [ target ];
	int32_t slash = path.find_last ( '/' );

	return slash >= 0 ? path.part ( slash + 1, path.size ( ) - slash - 1 ) : path;

}

stock::text workshop::views_animation_channel ( const animation::clip_data& data, uint32_t channel ) {

	const char* field = animation::clips_field ( data, channel );

	if ( !field )
		return stock::text ( animation::clips_channel_name ( data, channel ) );

	stock::text path ( field );
	int32_t dot = path.find ( "." );
	stock::text owner = path.part ( 0, dot );
	stock::text rest = path.part ( dot + 1, path.size ( ) - dot - 1 );

	if ( rest.starts ( "value." ) )
		rest = rest.part ( 6, rest.size ( ) - 6 );

	return stock::text ( stock::writer ( ).add ( naming_label ( owner.get ( ) ) ).letter ( ' ' ).add ( rest ).get ( ) );

}

void workshop::views_animation_rows ( const animation::clip_data& data, stock::list < sheet_row >& out ) {

	stock::list < uint32_t > targets;
	bool events = false;

	out.clear ( );

	for ( const animation::clip_track& track : data.tracks ) {

		if ( track.channel == CHANNELS_EVENT ) {

			events = true;

			continue;

		}

		if ( !targets.has ( track.target ) )
			targets.push ( track.target );

	}

	for ( uint32_t target : targets ) {

		sheet_row head;

		head.kind = ANIMATION_ROW_TARGET;
		head.target = target;
		head.label = views_animation_label ( data, target );
		out.push ( head );

		for ( int32_t t = 0; t < data.tracks.count ( ); t++ ) {

			if ( data.tracks [ t ].target != target || data.tracks [ t ].channel == CHANNELS_EVENT )
				continue;

			sheet_row row;

			row.kind = ANIMATION_ROW_TRACK;
			row.target = target;
			row.track = t;
			row.label = views_animation_channel ( data, data.tracks [ t ].channel );
			out.push ( row );

		}

	}

	if ( events ) {

		sheet_row row;

		row.kind = ANIMATION_ROW_EVENTS;
		row.label = stock::text ( "Events" );
		row.track = animation::clips_track_find ( data, CLIPS_SELF, CHANNELS_EVENT );
		out.push ( row );

	}

}

workshop::sheet_box workshop::views_animation_box ( const shell& made, float x, float y, float width, float height, const animation::clip_data& data ) {

	sheet_box box;
	bool curves = made.animation.curves && made.animation.curve_track >= 0 && made.animation.curve_track < data.tracks.count ( );

	box.x = x;
	box.y = y;
	box.width = width;
	box.height = height;
	box.time_left = x + stock::min ( ANIMATION_NAMES, width * 0.3f ) + made.look.space;
	box.time_right = stock::max ( box.time_left + 1.0f, x + width - made.look.space_large );
	box.rows_top = y + ANIMATION_RULER;
	box.rows_bottom = curves ? y + height * ( 1.0f - ANIMATION_CURVE_SHARE ) : y + height;
	box.curve_top = box.rows_bottom + made.look.space;
	box.curve_bottom = y + height - made.look.space;
	box.scale = ( box.time_right - box.time_left ) / stock::max ( data.length, 0.001f ) * made.animation.near.zoom;
	box.offset = made.animation.near.offset;

	return box;

}

float workshop::views_animation_x ( const sheet_box& box, float time ) {

	return box.time_left + ( time - box.offset ) * box.scale;

}

bool workshop::views_animation_inside ( const sheet_box& box, float x ) {

	return x >= box.time_left - 1.0f && x < box.x + box.width;

}

float workshop::views_animation_beside ( float x, float right, int32_t digits ) {

	float wide = static_cast < float > ( digits ) * ANIMATION_DIGIT;

	return x + 3.0f + wide <= right ? x + 3.0f : x - 3.0f - wide;

}

float workshop::views_animation_time ( const sheet_box& box, const animation::clip_data& data, float px ) {

	return animation::clips_snap ( stock::clamp ( box.offset + ( px - box.time_left ) / box.scale, 0.0f, data.length ), data.rate );

}

void workshop::views_animation_times ( const animation::clip_data& data, const sheet_row& row, stock::list < float >& out ) {

	out.clear ( );

	for ( int32_t t = 0; t < data.tracks.count ( ); t++ ) {

		bool mine = row.kind == ANIMATION_ROW_TARGET ? data.tracks [ t ].target == row.target && data.tracks [ t ].channel != CHANNELS_EVENT : t == row.track;

		if ( !mine )
			continue;

		for ( const animation::clip_key& key : data.tracks [ t ].keys ) {

			bool seen = false;

			for ( float one : out )
				seen = seen || stock::abs ( one - key.time ) < 1.0e-5f;

			if ( !seen )
				out.push ( key.time );

		}

	}

}

bool workshop::views_animation_picked ( const shell& made, const animation::clip_data& data, const sheet_row& row, float time ) {

	for ( const key_pick& pick : made.animation.picked ) {

		if ( stock::abs ( pick.time - time ) >= 1.0e-5f || pick.track < 0 || pick.track >= data.tracks.count ( ) )
			continue;

		if ( row.kind == ANIMATION_ROW_TARGET ? data.tracks [ pick.track ].target == row.target && data.tracks [ pick.track ].channel != CHANNELS_EVENT : pick.track == row.track )
			return true;

	}

	return false;

}

void workshop::views_animation_key ( graphics::canvas& paint, float x, float y, uint32_t curve, const float* color ) {

	graphics::shape mark;

	mark.kind = curve == CLIPS_BEZIER ? graphics::shape_kind::ELLIPSE : graphics::shape_kind::BOX;
	mark.center [ 0 ] = x;
	mark.center [ 1 ] = y;
	mark.size [ 0 ] = curve == CLIPS_STEP ? ANIMATION_KEY - 2.0f : ANIMATION_KEY;
	mark.size [ 1 ] = mark.size [ 0 ];
	mark.angle = curve == CLIPS_LINEAR ? 0.78539816f : 0.0f;

	for ( int32_t c = 0; c < 4; c++ )
		mark.color [ c ] = color [ c ];

	graphics::canvas_shape ( paint, mark );

}

void workshop::views_animation_ruler ( const shell& made, const animation::clip_data& data, const sheet_box& box, graphics::canvas& paint ) {

	const int32_t steps [ 10 ] = { 1, 2, 5, 10, 15, 30, 60, 120, 300, 600 };
	float frame = box.scale / data.rate;
	int32_t label = steps [ 9 ];
	int32_t frames = static_cast < int32_t > ( stock::round ( data.length * data.rate ) );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* line = gui::style_color ( made.look, gui::tone::BORDER );

	for ( int32_t i = 9; i >= 0; i-- )
		if ( static_cast < float > ( steps [ i ] ) * frame >= ANIMATION_LABEL_GAP )
			label = steps [ i ];

	int32_t tick = frame >= 5.0f ? 1 : stock::max ( 1, label / 5 );

	graphics::canvas_rectangle ( paint, box.x, box.y, box.width, ANIMATION_RULER, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_rectangle ( paint, box.x, box.y + ANIMATION_RULER - 1.0f, box.width, 1.0f, line );

	for ( int32_t f = static_cast < int32_t > ( box.offset * data.rate ) / tick * tick; f <= frames; f += tick ) {

		float x = stock::round ( views_animation_x ( box, static_cast < float > ( f ) / data.rate ) );
		bool labeled = f % label == 0;

		if ( x >= box.x + box.width )
			break;

		if ( !views_animation_inside ( box, x ) )
			continue;

		graphics::canvas_rectangle ( paint, x, box.y + ANIMATION_RULER - ( labeled ? 8.0f : 4.0f ), 1.0f, labeled ? 7.0f : 3.0f, dim );

		if ( labeled ) {

			stock::writer words;

			words.number ( f );
			views_scene_words ( made, paint, words.get ( ), views_animation_beside ( x, box.x + box.width, words.size ( ) ), views_words_top ( made, box.y, ANIMATION_RULER - 1.0f ), dim );
			graphics::canvas_rectangle ( paint, x, box.rows_top, 1.0f, box.rows_bottom - box.rows_top, line );

		}

	}

	float end = stock::round ( views_animation_x ( box, data.length ) );

	if ( views_animation_inside ( box, end ) )
		graphics::canvas_rectangle ( paint, end, box.rows_top, 1.0f, box.rows_bottom - box.rows_top, dim );

}

bool workshop::views_animation_range ( const animation::clip_track& track, float& low, float& high ) {

	if ( track.keys.empty ( ) )
		return false;

	low = track.keys [ 0 ].value;
	high = low;

	for ( const animation::clip_key& key : track.keys ) {

		low = stock::min ( low, key.value );
		high = stock::max ( high, key.value );

	}

	float pad = stock::max ( ( high - low ) * 0.15f, 0.1f );

	low -= pad;
	high += pad;

	return true;

}

float workshop::views_animation_value_y ( const sheet_box& box, float low, float high, float value ) {

	return box.curve_bottom - ( value - low ) / ( high - low ) * ( box.curve_bottom - box.curve_top );

}

void workshop::views_animation_curve ( const shell& made, const animation::clip_data& data, const sheet_box& box, graphics::canvas& paint ) {

	const animation::clip_track& track = data.tracks [ made.animation.curve_track ];
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	float low = 0.0f;
	float high = 1.0f;

	graphics::canvas_rectangle ( paint, box.x, box.rows_bottom, box.width, box.y + box.height - box.rows_bottom, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	graphics::canvas_rectangle ( paint, box.x, box.rows_bottom, box.width, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	stock::writer title;

	title.add ( views_animation_label ( data, track.target ) ).letter ( ' ' ).add ( views_animation_channel ( data, track.channel ) );
	views_scene_words ( made, paint, gui::paint_fit ( made.ui, title.take ( ), made.look.text, box.time_left - ANIMATION_KEY - box.x - made.look.space ).get ( ), box.x + made.look.space, box.curve_top, text );

	if ( !views_animation_range ( track, low, high ) )
		return;

	stock::writer top;
	stock::writer bottom;

	top.fixed ( high, 2 );
	bottom.fixed ( low, 2 );
	views_scene_words ( made, paint, top.get ( ), box.x + made.look.space, box.curve_top + made.look.text + made.look.space_small, dim );
	views_scene_words ( made, paint, bottom.get ( ), box.x + made.look.space, box.curve_bottom - made.look.text, dim );

	graphics::canvas_clip_push ( paint, box.time_left - ANIMATION_KEY, box.rows_bottom, box.x + box.width - box.time_left + ANIMATION_KEY, box.y + box.height - box.rows_bottom );

	float last_x = 0.0f;
	float last_y = 0.0f;

	float right = stock::min ( views_animation_x ( box, data.length ), box.x + box.width + 2.0f );

	for ( float x = box.time_left; x <= right + 0.01f; x += 2.0f ) {

		float time = box.offset + ( x - box.time_left ) / box.scale;
		float y = views_animation_value_y ( box, low, high, animation::clips_sample ( track, time ) );

		if ( x > box.time_left )
			graphics::canvas_line ( paint, last_x, last_y, x, y, 1.5f, accent );

		last_x = x;
		last_y = y;

	}

	for ( int32_t k = 0; k < track.keys.count ( ); k++ ) {

		const animation::clip_key& key = track.keys [ k ];
		float x = views_animation_x ( box, key.time );
		float y = views_animation_value_y ( box, low, high, key.value );

		if ( key.curve == CLIPS_BEZIER && k + 1 < track.keys.count ( ) ) {

			const animation::clip_key& next = track.keys [ k + 1 ];
			float span = next.time - key.time;
			float change = next.value - key.value;
			float first_x = views_animation_x ( box, key.time + key.handles [ 0 ] * span );
			float first_y = views_animation_value_y ( box, low, high, key.value + key.handles [ 1 ] * change );
			float second_x = views_animation_x ( box, key.time + key.handles [ 2 ] * span );
			float second_y = views_animation_value_y ( box, low, high, key.value + key.handles [ 3 ] * change );

			graphics::canvas_line ( paint, x, y, first_x, first_y, 1.0f, dim );
			graphics::canvas_line ( paint, views_animation_x ( box, next.time ), views_animation_value_y ( box, low, high, next.value ), second_x, second_y, 1.0f, dim );
			graphics::canvas_rectangle ( paint, first_x - ANIMATION_HANDLE * 0.5f, first_y - ANIMATION_HANDLE * 0.5f, ANIMATION_HANDLE, ANIMATION_HANDLE, text );
			graphics::canvas_rectangle ( paint, second_x - ANIMATION_HANDLE * 0.5f, second_y - ANIMATION_HANDLE * 0.5f, ANIMATION_HANDLE, ANIMATION_HANDLE, text );

		}

		views_animation_key ( paint, x, y, key.curve, text );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_animation_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	world::entity clip;
	world::entity animator;
	animation::clip_data data;
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::PANEL ) );

	if ( !views_animation_load ( made, clip, animator, data ) ) {

		views_scene_words ( made, paint, made.selected ? "Make a clip for the selected entity with New clip, or pick one above" : "Select an entity to animate, then make a clip for it with New clip", x + made.look.space_large, y + made.look.space_large, dim );

		return;

	}

	sheet_box box = views_animation_box ( made, x, y, width, height, data );
	stock::list < sheet_row > rows;
	stock::list < float > times;

	views_animation_rows ( data, rows );
	graphics::canvas_clip_push ( paint, x, y, width, height );
	views_animation_ruler ( made, data, box, paint );
	graphics::canvas_clip_push ( paint, x, box.rows_top, width, box.rows_bottom - box.rows_top );

	for ( int32_t r = 0; r < rows.count ( ); r++ ) {

		const sheet_row& row = rows [ r ];
		float top = box.rows_top + static_cast < float > ( r ) * ANIMATION_ROW - made.animation.rows_scroll;
		float middle = top + ANIMATION_ROW * 0.5f;
		bool chosen = row.kind == ANIMATION_ROW_TRACK && row.track == made.animation.curve_track;

		if ( top > box.rows_bottom )
			break;

		if ( top + ANIMATION_ROW < box.rows_top )
			continue;

		if ( chosen )
			graphics::canvas_rectangle ( paint, x, top, width, ANIMATION_ROW, gui::style_color ( made.look, gui::tone::ACCENT_SOFT ) );
		else if ( row.kind != ANIMATION_ROW_TRACK )
			graphics::canvas_rectangle ( paint, x, top, width, ANIMATION_ROW, gui::style_color ( made.look, gui::tone::RAISED ) );

		float left = x + made.look.space + ( row.kind == ANIMATION_ROW_TRACK ? ANIMATION_INDENT : 0.0f );

		views_motion_words ( made, paint, gui::paint_fit ( made.ui, row.label, made.look.text, box.time_left - ANIMATION_KEY - left ).get ( ), left, middle, row.kind == ANIMATION_ROW_TRACK ? dim : text );
		views_animation_times ( data, row, times );

		for ( float time : times ) {

			uint32_t curve = CLIPS_LINEAR;

			if ( row.track >= 0 ) {

				int32_t at = animation::clips_key_at ( data.tracks [ row.track ], time );

				curve = at >= 0 ? data.tracks [ row.track ].keys [ at ].curve : CLIPS_LINEAR;

			}

			bool picked = views_animation_picked ( made, data, row, time );
			float shown = time;

			if ( picked && made.animation.drag == KEYFRAMES_DRAG_KEYS )
				shown = animation::clips_snap ( time + made.animation.drag_time, data.rate );

			if ( !views_animation_inside ( box, views_animation_x ( box, shown ) ) )
				continue;

			views_animation_key ( paint, views_animation_x ( box, shown ), middle, row.kind == ANIMATION_ROW_EVENTS ? CLIPS_STEP : curve, picked ? gui::style_color ( made.look, gui::tone::MARK ) : row.kind == ANIMATION_ROW_TRACK ? dim : text );

			if ( row.kind == ANIMATION_ROW_EVENTS && row.track >= 0 ) {

				int32_t at = animation::clips_key_at ( data.tracks [ row.track ], time );

				if ( at >= 0 )
					views_motion_words ( made, paint, animation::posing_picture ( data, data.tracks [ row.track ].keys [ at ].value ), views_animation_x ( box, shown ) + ANIMATION_KEY, middle, dim );

			}

		}

	}

	if ( made.animation.drag == KEYFRAMES_DRAG_BOX )
		views_picking_box ( made, box.time_left - made.look.space * 0.5f, made.animation.drag_x, made.animation.drag_y, made.animation.drag_to_x, made.animation.drag_to_y, paint );

	graphics::canvas_clip_pop ( paint );

	if ( box.rows_bottom < y + height )
		views_animation_curve ( made, data, box, paint );

	float head = stock::round ( views_animation_x ( box, made.animation.time ) );
	const float* mark = gui::style_color ( made.look, made.animation.recording ? gui::tone::DANGER : gui::tone::MARK );

	if ( views_animation_inside ( box, head ) ) {

		graphics::canvas_rectangle ( paint, head - 0.5f, y, 2.0f, height, mark );
		graphics::canvas_rectangle ( paint, head - 5.0f, y + 2.0f, 11.0f, ANIMATION_RULER - 8.0f, mark );

	}

	if ( made.animation.recording )
		graphics::canvas_frame ( paint, x + 1.0f, y + 1.0f, width - 2.0f, height - 2.0f, 0.0f, 2.0f, mark );

	graphics::canvas_clip_pop ( paint );

}

bool workshop::views_animation_hit ( const shell& made, const animation::clip_data& data, const sheet_box& box, const stock::list < sheet_row >& rows, float px, float py, int32_t& row, float& time ) {

	stock::list < float > times;

	row = -1;

	if ( py < box.rows_top || py >= box.rows_bottom || px < box.x || px >= box.x + box.width )
		return false;

	row = static_cast < int32_t > ( ( py - box.rows_top + made.animation.rows_scroll ) / ANIMATION_ROW );

	if ( row >= rows.count ( ) ) {

		row = -1;

		return false;

	}

	views_animation_times ( data, rows [ row ], times );

	float best = ANIMATION_PICK + 1.0f;

	for ( float one : times ) {

		float distance = stock::abs ( views_animation_x ( box, one ) - px );

		if ( distance < best ) {

			best = distance;
			time = one;

		}

	}

	return best <= ANIMATION_PICK;

}

stock::text workshop::views_animation_filter ( const shell& made, world::entity animator, const animation::clip_data& data, const sheet_row& row ) {

	stock::writer filter;
	const world::world& in = *made.doc->in;

	if ( row.kind == ANIMATION_ROW_EVENTS ) {

		filter.add ( " channel=event" );

		return stock::text ( filter.get ( ) );

	}

	world::entity target = row.target == CLIPS_SELF ? animator : animation::posing_find ( in, animator, data.names [ row.target ].get ( ) );

	if ( target.valid ( ) )
		filter.add ( " target=@" ).natural ( world::scene_key ( in, target ) );

	if ( row.kind == ANIMATION_ROW_TRACK && row.track >= 0 )
		filter.add ( " channel=" ).add ( animation::clips_channel_name ( data, data.tracks [ row.track ].channel ) );

	return stock::text ( filter.get ( ) );

}

void workshop::views_animation_pick ( shell& made, const animation::clip_data& data, const sheet_row& row, float time, bool adding ) {

	if ( !adding )
		made.animation.picked.clear ( );

	for ( int32_t t = 0; t < data.tracks.count ( ); t++ ) {

		bool mine = row.kind == ANIMATION_ROW_TARGET ? data.tracks [ t ].target == row.target && data.tracks [ t ].channel != CHANNELS_EVENT : t == row.track;

		if ( !mine || animation::clips_key_at ( data.tracks [ t ], time ) < 0 || stock::abs ( data.tracks [ t ].keys [ animation::clips_key_at ( data.tracks [ t ], time ) ].time - time ) >= 1.0e-5f )
			continue;

		key_pick pick;

		pick.track = t;
		pick.time = time;
		made.animation.picked.push ( pick );

	}

}

void workshop::views_animation_curves_set ( shell& made, world::entity clip, world::entity animator, const animation::clip_data& data, uint32_t curve ) {

	if ( made.animation.picked.empty ( ) || !made.doc )
		return;

	journal_begin ( *made.doc, "Set curve", made.at ? made.at->actor.get ( ) : "" );

	for ( int32_t t = 0; t < data.tracks.count ( ); t++ ) {

		stock::writer times;
		sheet_row row;

		for ( const key_pick& pick : made.animation.picked )
			if ( pick.track == t )
				times.real ( pick.time ).letter ( ' ' );

		if ( times.empty ( ) || keyframes_stepped ( made.doc->in->types, data, data.tracks [ t ].channel ) )
			continue;

		row.kind = ANIMATION_ROW_TRACK;
		row.target = data.tracks [ t ].target;
		row.track = t;
		shell_act ( made, stock::writer ( ).add ( "animation_curve id=@" ).natural ( world::scene_key ( *made.doc->in, clip ) ).add ( " times=\"" ).add ( times.get ( ) ).letter ( '"' ).add ( views_animation_filter ( made, animator, data, row ) ).add ( " curve=" ).add ( keyframes_curve_name ( curve ) ).get ( ) );

	}

	journal_end ( *made.doc );

}

void workshop::views_animation_delete ( shell& made, world::entity clip, world::entity animator, const animation::clip_data& data ) {

	if ( made.animation.picked.empty ( ) || !made.doc )
		return;

	stock::list < key_pick > picked = made.animation.picked;

	journal_begin ( *made.doc, "Delete keys", made.at ? made.at->actor.get ( ) : "" );

	for ( int32_t t = 0; t < data.tracks.count ( ); t++ ) {

		stock::writer times;
		sheet_row row;

		for ( const key_pick& pick : picked )
			if ( pick.track == t )
				times.real ( pick.time ).letter ( ' ' );

		if ( times.empty ( ) )
			continue;

		row.kind = data.tracks [ t ].channel == CHANNELS_EVENT ? ANIMATION_ROW_EVENTS : ANIMATION_ROW_TRACK;
		row.target = data.tracks [ t ].target;
		row.track = t;
		shell_act ( made, stock::writer ( ).add ( "animation_key_delete id=@" ).natural ( world::scene_key ( *made.doc->in, clip ) ).add ( " times=\"" ).add ( times.get ( ) ).letter ( '"' ).add ( views_animation_filter ( made, animator, data, row ) ).get ( ) );

	}

	journal_end ( *made.doc );
	made.animation.picked.clear ( );

}

void workshop::views_animation_bar ( shell& made, world::entity clip, world::entity animator, const animation::clip_data& data, bool loaded ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "animation bar", made.look.space_small );
	world::entity owner = views_animation_owner ( made );
	stock::list < stock::text > names;
	stock::list < uint64_t > ids;
	int32_t chosen = -1;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( owner.valid ( ) && made.doc ) {

		const world::world& in = *made.doc->in;
		const world::entity* children = nullptr;
		int32_t count = world::hierarchy_children ( in, owner, children );

		for ( int32_t c = 0; c < count; c++ ) {

			if ( !animation::clips_is ( in, children [ c ] ) )
				continue;

			uint64_t key = world::scene_key ( in, children [ c ] );

			if ( key == made.animation.clip )
				chosen = names.count ( );

			names.push ( naming_title ( in, children [ c ] ) );
			ids.push ( key );

		}

	}

	if ( !names.empty ( ) ) {

		int32_t picked = chosen < 0 ? 0 : chosen;

		if ( gui::choice ( ui, "animation clip", chosen < 0 ? "Pick a clip" : names [ picked ].get ( ), names, picked ) )
			shell_act ( made, stock::writer ( ).add ( "animation_edit id=@" ).natural ( ids [ picked ] ).get ( ) );

	} else {

		gui::label ( ui, "No clips", gui::tone::TEXT_DIM );

	}

	uint64_t making = owner.valid ( ) && made.doc ? world::scene_key ( *made.doc->in, owner ) : made.selected;

	if ( views_space_tool_button ( made, "New clip", "animation_clip_create", gui::glyph::FILE, false ) && making )
		shell_act ( made, stock::writer ( ).add ( "animation_clip_create id=@" ).natural ( making ).get ( ) );

	if ( !loaded ) {

		gui::end ( ui );

		return;

	}

	int32_t room = gui::row ( ui, "animation rule", 0.0f );
	int32_t rule = gui::column ( ui, "line" );

	ui.nodes [ room ].padding = 3.0f;
	ui.nodes [ rule ].fill = gui::tone::BORDER;
	ui.nodes [ rule ].want_width = 1.0f;
	ui.nodes [ rule ].want_height = made.look.control_height - 14.0f;
	gui::end ( ui );
	gui::end ( ui );

	if ( views_space_tool_button ( made, made.animation.playing ? "Pause" : "Play", "animation_play", made.animation.playing ? gui::glyph::PAUSE : gui::glyph::PLAY, made.animation.playing ) )
		shell_act ( made, "animation_play" );

	int32_t record = ui.nodes.count ( );

	if ( views_space_tool_button ( made, "Record", "animation_record", gui::glyph::RECORD, made.animation.recording ) )
		shell_act ( made, "animation_record" );

	if ( made.animation.recording )
		ui.nodes [ record ].icon_ink = gui::tone::DANGER;

	if ( views_space_tool_button ( made, "Key", "animation_key", gui::glyph::ADD, false ) && made.selected )
		shell_act ( made, stock::writer ( ).add ( "animation_key id=@" ).natural ( made.selected ).get ( ) );

	stock::writer when;

	when.fixed ( made.animation.time, 2 ).add ( " s  " ).number ( static_cast < int64_t > ( stock::round ( made.animation.time * data.rate ) ) ).add ( " / " ).number ( static_cast < int64_t > ( stock::round ( data.length * data.rate ) ) );
	gui::label ( ui, when.get ( ), gui::tone::TEXT_DIM );
	gui::space ( ui, "animation gap", 1.0f );

	if ( !made.animation.picked.empty ( ) ) {

		const char* curves [ 3 ] = { "Linear", "Step", "Bezier" };

		for ( uint32_t c = 0; c < 3; c++ )
			if ( gui::button ( ui, curves [ c ], static_cast < int32_t > ( c ) ) )
				views_animation_curves_set ( made, clip, animator, data, c );

		if ( views_space_tool_button ( made, "Delete keys", "animation_key_delete", gui::glyph::REMOVE, false ) )
			views_animation_delete ( made, clip, animator, data );

	}

	if ( views_space_tool_button ( made, "Curves", "animation_curves", gui::glyph::CURVE, made.animation.curves ) )
		shell_act ( made, "animation_curves" );

	gui::end ( ui );

}

void workshop::views_animation_preview ( shell& made ) {

	double now = made.ui.pointer.time;
	double step = now > made.animation.clock && made.animation.clock > 0.0 ? stock::min ( now - made.animation.clock, ANIMATION_STEP_MOST ) : 1.0 / 60.0;

	made.animation.clock = now;

	if ( !made.animation.playing || !made.at )
		return;

	world::entity clip;
	world::entity animator;
	animation::clip_data data;

	if ( made.play.playing || !views_animation_load ( made, clip, animator, data ) ) {

		made.animation.playing = false;

		return;

	}

	float next = made.animation.time + static_cast < float > ( step );

	if ( next >= data.length && !data.loop ) {

		next = data.length;
		made.animation.playing = false;

	}

	made.animation.time = animation::clips_wrap ( next, data.length, data.loop );
	keyframes_pose ( *made.at );

}

bool workshop::views_animation_handle_hit ( const shell& made, const animation::clip_data& data, const sheet_box& box, float px, float py, int32_t& key, int32_t& handle ) {

	const animation::clip_track& track = data.tracks [ made.animation.curve_track ];
	float low = 0.0f;
	float high = 1.0f;

	key = -1;
	handle = -1;

	if ( !views_animation_range ( track, low, high ) )
		return false;

	for ( int32_t k = 0; k < track.keys.count ( ); k++ ) {

		const animation::clip_key& one = track.keys [ k ];

		if ( one.curve == CLIPS_BEZIER && k + 1 < track.keys.count ( ) ) {

			const animation::clip_key& next = track.keys [ k + 1 ];

			for ( int32_t h = 0; h < 2; h++ ) {

				float hx = views_animation_x ( box, one.time + one.handles [ h * 2 ] * ( next.time - one.time ) );
				float hy = views_animation_value_y ( box, low, high, one.value + one.handles [ h * 2 + 1 ] * ( next.value - one.value ) );

				if ( stock::abs ( hx - px ) > ANIMATION_PICK || stock::abs ( hy - py ) > ANIMATION_PICK )
					continue;

				key = k;
				handle = h;

				return true;

			}

		}

		if ( stock::abs ( views_animation_x ( box, one.time ) - px ) <= ANIMATION_PICK && stock::abs ( views_animation_value_y ( box, low, high, one.value ) - py ) <= ANIMATION_PICK ) {

			key = k;

			return true;

		}

	}

	return false;

}

void workshop::views_animation_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	animation_state& state = made.animation;
	world::entity clip;
	world::entity animator;
	animation::clip_data data;

	if ( made.play.playing || !views_animation_load ( made, clip, animator, data ) ) {

		state.drag = KEYFRAMES_DRAG_NONE;

		return;

	}

	sheet_box box = views_animation_box ( made, x, y, width, height, data );
	stock::list < sheet_row > rows;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down;
	float px = ui.pointer.x;
	float py = ui.pointer.y;
	uint64_t clip_id = world::scene_key ( *made.doc->in, clip );
	world::world& in = *made.doc->in;

	views_animation_rows ( data, rows );

	float scroll_most = stock::max ( 0.0f, static_cast < float > ( rows.count ( ) ) * ANIMATION_ROW - ( box.rows_bottom - box.rows_top ) );

	if ( started )
		state.active = over;

	if ( started && over && made.at )
		keyframes_lead ( *made.at );

	views_picking_zoom ( ui, state.near, box.time_left, box.scale, data.length, over, py < box.rows_top && px >= box.time_left - made.look.space * 0.5f );
	box = views_animation_box ( made, x, y, width, height, data );

	if ( over && ui.pointer.wheel != 0.0f && py >= box.rows_top && py < box.rows_bottom && !ui.wheel_used ) {

		state.rows_scroll -= ui.pointer.wheel * ANIMATION_ROW * 2.0f;
		ui.wheel_used = true;

	}

	state.rows_scroll = stock::clamp ( state.rows_scroll, 0.0f, scroll_most );

	if ( state.drag != KEYFRAMES_DRAG_NONE && !ui.pointer.down ) {

		int32_t was = state.drag;

		state.drag = KEYFRAMES_DRAG_NONE;

		if ( was == KEYFRAMES_DRAG_SCRUB ) {

			shell_act ( made, stock::writer ( ).add ( "animation_time time=" ).real ( state.time ).get ( ) );

		} else if ( was == KEYFRAMES_DRAG_KEYS ) {

			views_picking_move ( made, animator, data );

		} else if ( was == KEYFRAMES_DRAG_BOX ) {

			views_picking_dropped ( made, data, box, rows );

		} else if ( ( was == KEYFRAMES_DRAG_VALUE || was == KEYFRAMES_DRAG_HANDLE ) && state.curve_track >= 0 && state.curve_track < data.tracks.count ( ) && state.drag_key >= 0 ) {

			animation::clip_data edited = data;
			stock::text ignored;
			sheet_row row;

			world::scene_apply ( in, world::scene_of ( in, clip ), state.drag_before.get ( ), state.drag_before.size ( ), ignored );
			animation::clips_read ( in, clip, data, ignored );
			row.kind = ANIMATION_ROW_TRACK;
			row.target = edited.tracks [ state.curve_track ].target;
			row.track = state.curve_track;

			const animation::clip_key& key = edited.tracks [ state.curve_track ].keys [ state.drag_key ];

			if ( was == KEYFRAMES_DRAG_VALUE )
				shell_act ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( clip_id ).add ( views_animation_filter ( made, animator, edited, row ) ).add ( " time=" ).real ( key.time ).add ( " value=" ).real ( key.value ).get ( ) );
			else
				shell_act ( made, stock::writer ( ).add ( "animation_curve id=@" ).natural ( clip_id ).add ( views_animation_filter ( made, animator, edited, row ) ).add ( " times=" ).real ( key.time ).add ( " curve=bezier handles=\"" ).real ( key.handles [ 0 ] ).letter ( ' ' ).real ( key.handles [ 1 ] ).letter ( ' ' ).real ( key.handles [ 2 ] ).letter ( ' ' ).real ( key.handles [ 3 ] ).letter ( '"' ).get ( ) );

		}

		return;

	}

	if ( state.drag == KEYFRAMES_DRAG_SCRUB ) {

		float time = views_animation_time ( box, data, px );

		if ( time != state.time && made.at ) {

			state.time = time;
			keyframes_pose ( *made.at );

		}

		return;

	}

	if ( state.drag == KEYFRAMES_DRAG_BOX ) {

		state.drag_to_x = px;
		state.drag_to_y = py;

		return;

	}

	if ( state.drag == KEYFRAMES_DRAG_KEYS ) {

		state.drag_time = animation::clips_snap ( ( px - state.drag_x ) / box.scale, data.rate );

		return;

	}

	if ( ( state.drag == KEYFRAMES_DRAG_VALUE || state.drag == KEYFRAMES_DRAG_HANDLE ) && state.curve_track >= 0 && state.curve_track < data.tracks.count ( ) ) {

		float low = 0.0f;
		float high = 1.0f;
		stock::text ignored;

		world::scene_apply ( in, world::scene_of ( in, clip ), state.drag_before.get ( ), state.drag_before.size ( ), ignored );

		if ( !animation::clips_read ( in, clip, data, ignored ) || state.curve_track >= data.tracks.count ( ) || state.drag_key >= data.tracks [ state.curve_track ].keys.count ( ) )
			return;

		animation::clip_track& fresh = data.tracks [ state.curve_track ];

		views_animation_range ( fresh, low, high );

		float value = low + ( box.curve_bottom - py ) / stock::max ( box.curve_bottom - box.curve_top, 1.0f ) * ( high - low );
		float wanted = low + ( box.curve_bottom - state.drag_y ) / stock::max ( box.curve_bottom - box.curve_top, 1.0f ) * ( high - low );
		animation::clip_key& key = fresh.keys [ state.drag_key ];

		if ( state.drag == KEYFRAMES_DRAG_VALUE ) {

			key.value += value - wanted;

		} else if ( state.drag_key + 1 < fresh.keys.count ( ) ) {

			const animation::clip_key& next = fresh.keys [ state.drag_key + 1 ];
			float span = next.time - key.time;
			float change = next.value - key.value;
			float share_x = stock::clamp ( ( box.offset + ( px - box.time_left ) / box.scale - key.time ) / stock::max ( span, 1.0e-6f ), 0.0f, 1.0f );
			float share_y = change != 0.0f ? ( value - key.value ) / change : key.handles [ state.drag_handle * 2 + 1 ];

			key.handles [ state.drag_handle * 2 ] = share_x;
			key.handles [ state.drag_handle * 2 + 1 ] = share_y;

		}

		animation::clips_write ( in, clip, data );

		if ( made.at )
			keyframes_pose ( *made.at );

		return;

	}

	if ( !started || !over )
		return;

	if ( py < box.rows_top && py >= box.y ) {

		state.drag = KEYFRAMES_DRAG_SCRUB;
		state.time = views_animation_time ( box, data, px );

		if ( made.at )
			keyframes_pose ( *made.at );

		return;

	}

	if ( py >= box.rows_bottom && px >= box.time_left - ANIMATION_KEY && state.curve_track >= 0 && state.curve_track < data.tracks.count ( ) ) {

		int32_t key = -1;
		int32_t handle = -1;

		if ( views_animation_handle_hit ( made, data, box, px, py, key, handle ) ) {

			state.drag = handle >= 0 ? KEYFRAMES_DRAG_HANDLE : KEYFRAMES_DRAG_VALUE;
			state.drag_key = key;
			state.drag_handle = handle;
			state.drag_y = py;
			state.drag_before = journal_capture ( in, clip, in.types.clip_2d );

		}

		return;

	}

	int32_t row = -1;
	float time = 0.0f;
	bool on_key = views_animation_hit ( made, data, box, rows, px, py, row, time );

	if ( row < 0 )
		return;

	if ( px < box.time_left - made.look.space * 0.5f ) {

		if ( rows [ row ].kind == ANIMATION_ROW_TRACK ) {

			shell_act ( made, stock::writer ( ).add ( "animation_curves shown=true" ).add ( views_animation_filter ( made, animator, data, rows [ row ] ) ).get ( ) );

		} else if ( rows [ row ].kind == ANIMATION_ROW_TARGET ) {

			world::entity target = rows [ row ].target == CLIPS_SELF ? animator : animation::posing_find ( in, animator, data.names [ rows [ row ].target ].get ( ) );

			if ( target.valid ( ) )
				made.selected = world::scene_key ( in, target );

		}

		return;

	}

	if ( on_key ) {

		bool picked = views_animation_picked ( made, data, rows [ row ], time );

		if ( !picked || ui.pointer.shift )
			views_animation_pick ( made, data, rows [ row ], time, ui.pointer.shift );

		if ( rows [ row ].kind == ANIMATION_ROW_TRACK )
			state.curve_track = rows [ row ].track;

		state.drag = KEYFRAMES_DRAG_KEYS;
		state.drag_x = px;
		state.drag_time = 0.0f;

		return;

	}

	if ( ui.pointer.twice && rows [ row ].kind != ANIMATION_ROW_EVENTS ) {

		float at = views_animation_time ( box, data, px );

		journal_begin ( *made.doc, "Add keys", made.at ? made.at->actor.get ( ) : "" );

		for ( int32_t t = 0; t < data.tracks.count ( ); t++ ) {

			bool mine = rows [ row ].kind == ANIMATION_ROW_TARGET ? data.tracks [ t ].target == rows [ row ].target && data.tracks [ t ].channel != CHANNELS_EVENT : t == rows [ row ].track;
			sheet_row one;

			if ( !mine || keyframes_stepped ( made.doc->in->types, data, data.tracks [ t ].channel ) )
				continue;

			one.kind = ANIMATION_ROW_TRACK;
			one.target = data.tracks [ t ].target;
			one.track = t;
			shell_act ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( clip_id ).add ( views_animation_filter ( made, animator, data, one ) ).add ( " time=" ).real ( at ).add ( " value=" ).real ( animation::clips_sample ( data.tracks [ t ], at ) ).get ( ) );

		}

		journal_end ( *made.doc );

		return;

	}

	state.drag = KEYFRAMES_DRAG_BOX;
	state.drag_adding = ui.pointer.shift;
	state.drag_x = px;
	state.drag_y = py;
	state.drag_to_x = px;
	state.drag_to_y = py;

}

void workshop::views_animation ( shell& made ) {

	gui::context& ui = made.ui;
	world::entity clip;
	world::entity animator;
	animation::clip_data data;
	bool loaded = !made.play.playing && views_animation_load ( made, clip, animator, data );

	if ( !loaded && views_motion_wanted ( made ) ) {

		made.animation.active = false;
		views_motion ( made );

		return;

	}

	made.animation.joints.active = false;

	int32_t box = gui::panel ( ui, "animation", gui::tone::PANEL, made.look.space_small, made.look.space_small );

	gui::grow ( ui, box, 1.0f );
	views_animation_preview ( made );
	views_animation_bar ( made, clip, animator, data, loaded );

	int32_t at = gui::viewport ( ui, "dopesheet", views_animation_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

	if ( before )
		views_animation_input ( made, before->x, before->y, before->width, before->height );

}
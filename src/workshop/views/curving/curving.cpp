#include "workshop/views/curving/curving.h"
#include "workshop/views/animation/animation.h"
#include "workshop/views/joints/joints.h"
#include "workshop/views/scene/scene.h"
#include "workshop/handling/handling.h"
#include "workshop/motioning/motioning.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool workshop::views_curving_shown ( const shell& made ) {

	const animation_state& state = made.animation;

	return state.curves && state.joints.joint >= 0 && state.joints.id == state.figure.id && !state.joints.clip.empty ( );

}

void workshop::views_curving_near ( const float* before, float* value ) {

	float other [ CURVING_PARTS ] = { 180.0f - value [ 0 ], value [ 1 ] + 180.0f, value [ 2 ] + 180.0f };
	float away = 0.0f;
	float other_away = 0.0f;

	for ( int32_t p = 0; p < CURVING_PARTS; p++ ) {

		value [ p ] += 360.0f * stock::round ( ( before [ p ] - value [ p ] ) / 360.0f );
		other [ p ] += 360.0f * stock::round ( ( before [ p ] - other [ p ] ) / 360.0f );
		away += ( value [ p ] - before [ p ] ) * ( value [ p ] - before [ p ] );
		other_away += ( other [ p ] - before [ p ] ) * ( other [ p ] - before [ p ] );

	}

	for ( int32_t p = 0; p < CURVING_PARTS && other_away + 0.01f < away; p++ )
		value [ p ] = other [ p ];

}

void workshop::views_curving_push ( const animation::motion_track& track, float time, int32_t key, stock::list < curving_point >& out ) {

	const float rest [ CURVING_PARTS ] = { };
	float value [ 4 ] = { };
	curving_point made;

	made.time = time;
	made.key = key;
	animation::motions_sample ( track, time, value );
	motioning_value_shown ( track.channel, value, made.value );

	if ( track.channel == MODEL_TURN )
		views_curving_near ( out.empty ( ) ? rest : out.back ( ).value, made.value );

	out.push ( made );

}

void workshop::views_curving_points ( const animation::motion_track& track, const motion_box& box, float length, stock::list < curving_point >& out ) {

	float from = box.offset;
	float to = box.offset + ( box.x + box.width - box.time_left ) / box.scale;
	float coarse = stock::max ( length / CURVING_COARSE, MOTIONS_SAME );
	float fine = stock::clamp ( CURVING_FINE / box.scale, MOTIONS_STEP_GAP, coarse );

	out.clear ( );

	for ( int32_t k = -1; k < track.keys.count ( ); k++ ) {

		float time = k < 0 ? 0.0f : track.keys [ k ].time;
		float end = k + 1 < track.keys.count ( ) ? track.keys [ k + 1 ].time : length;

		if ( k < 0 && end <= 0.0f )
			continue;

		views_curving_push ( track, time, k, out );

		if ( k >= 0 && track.keys [ k ].curve == CLIPS_STEP ) {

			if ( end - time > MOTIONS_STEP_GAP * 2.0f )
				views_curving_push ( track, end - MOTIONS_STEP_GAP, -1, out );

			continue;

		}

		for ( ; ; ) {

			time += time >= from && time <= to ? fine : time < from ? stock::clamp ( from - time, fine, coarse ) : coarse;

			if ( time >= end - fine * 0.5f )
				break;

			views_curving_push ( track, time, -1, out );

		}

	}

	if ( out.empty ( ) || out.back ( ).time < length )
		views_curving_push ( track, length, -1, out );

}

void workshop::views_curving_range ( const shell& made, curving_sheet& sheet ) {

	bool any = false;

	for ( const curving_point& point : sheet.points ) {

		for ( int32_t p = 0; p < CURVING_PARTS; p++ ) {

			if ( made.animation.joints.hidden & ( 1 << p ) )
				continue;

			sheet.low = any ? stock::min ( sheet.low, point.value [ p ] ) : point.value [ p ];
			sheet.high = any ? stock::max ( sheet.high, point.value [ p ] ) : point.value [ p ];
			any = true;

		}

	}

	float pad = stock::max ( ( sheet.high - sheet.low ) * CURVING_PAD, sheet.track.channel == MODEL_TURN ? CURVING_PAD_TURN : CURVING_PAD_PLACE );

	sheet.low -= pad;
	sheet.high += pad;

}

bool workshop::views_curving_sheet ( const shell& made, world::entity one, const animation::shelf_model& model, const motion_box& box, curving_sheet& out ) {

	const joint_sheet& from = made.animation.joints;
	int32_t clip = views_motion_clip ( made, one, model );
	int32_t channel = from.channel >= 0 ? from.channel : MODEL_TURN;

	if ( clip < 0 || from.joint < 0 || from.joint >= model.bones.joints.count ( ) )
		return false;

	int32_t record = animation::motions_clip_find ( model.motions, model.clips [ clip ].name.get ( ) );
	int32_t track = record < 0 ? -1 : animation::motions_track_find ( model.motions.clips [ record ], model.bones.joints [ from.joint ].name.get ( ), channel );

	if ( track >= 0 )
		out.track = model.motions.clips [ record ].tracks [ track ];
	else
		animation::motions_track_copy ( model.clips [ clip ], from.joint, channel, model.bones, MOTIONS_SAME, out.track );

	out.length = model.clips [ clip ].length;

	if ( out.track.keys.empty ( ) )
		return false;

	views_curving_points ( out.track, box, out.length, out.points );
	views_curving_range ( made, out );

	return true;

}

float workshop::views_curving_y ( const curving_sheet& sheet, const motion_box& box, float value ) {

	return box.curve_bottom - ( value - sheet.low ) / ( sheet.high - sheet.low ) * ( box.curve_bottom - box.curve_top );

}

int32_t workshop::views_curving_next ( const curving_sheet& sheet, int32_t point ) {

	for ( int32_t i = point + 1; i < sheet.points.count ( ); i++ )
		if ( sheet.points [ i ].key >= 0 )
			return i;

	return -1;

}

void workshop::views_curving_handle ( const curving_sheet& sheet, const motion_box& box, int32_t point, int32_t part, int32_t handle, float& x, float& y ) {

	const curving_point& from = sheet.points [ point ];
	const curving_point& to = sheet.points [ views_curving_next ( sheet, point ) ];
	const float* handles = sheet.track.keys [ from.key ].handles + handle * 2;

	x = views_motion_x ( box, from.time + ( to.time - from.time ) * handles [ 0 ] );
	y = views_curving_y ( sheet, box, from.value [ part ] + ( to.value [ part ] - from.value [ part ] ) * handles [ 1 ] );

}

void workshop::views_curving_marks ( const curving_sheet& sheet, const motion_box& box, stock::list < int32_t >& out ) {

	float last = box.time_left - CURVING_APART * 2.0f;

	out.clear ( );

	for ( int32_t i = 0; i < sheet.points.count ( ); i++ ) {

		if ( sheet.points [ i ].key < 0 )
			continue;

		float x = views_motion_x ( box, sheet.points [ i ].time );

		if ( !views_motion_inside ( box, x ) || x - last < CURVING_APART )
			continue;

		out.push ( i );
		last = x;

	}

}

workshop::curving_place workshop::views_curving_legend ( const shell& made, const motion_box& box, int32_t part ) {

	curving_place at;
	float line = made.look.text + made.look.space_small;

	at.valued = box.curve_bottom - box.curve_top >= line * static_cast < float > ( CURVING_PARTS + 1 );
	at.x = box.x + made.look.space + ( at.valued ? 0.0f : static_cast < float > ( part ) * CURVING_LETTER );
	at.middle = box.curve_top + line * ( at.valued ? static_cast < float > ( part ) + 1.5f : 1.5f );
	at.width = at.valued ? ( box.time_left - box.x ) * 0.5f : CURVING_LETTER;

	return at;

}

bool workshop::views_curving_find ( const shell& made, const curving_sheet& sheet, const motion_box& box, float x, float y, curving_hit& out ) {

	stock::list < int32_t > marks;
	float nearest = CURVING_REACH * CURVING_REACH;

	views_curving_marks ( sheet, box, marks );

	for ( int32_t point : marks ) {

		const animation::motion_key& key = sheet.track.keys [ sheet.points [ point ].key ];
		int32_t handles = key.curve == CLIPS_BEZIER && views_curving_next ( sheet, point ) >= 0 ? 2 : 0;

		for ( int32_t p = 0; p < CURVING_PARTS; p++ ) {

			if ( made.animation.joints.hidden & ( 1 << p ) )
				continue;

			for ( int32_t h = -1; h < handles; h++ ) {

				float at_x = views_motion_x ( box, sheet.points [ point ].time );
				float at_y = views_curving_y ( sheet, box, sheet.points [ point ].value [ p ] );

				if ( h >= 0 )
					views_curving_handle ( sheet, box, point, p, h, at_x, at_y );

				float away = ( at_x - x ) * ( at_x - x ) + ( at_y - y ) * ( at_y - y );

				if ( away >= nearest )
					continue;

				nearest = away;
				out.point = point;
				out.part = p;
				out.handle = h;

			}

		}

	}

	return out.point >= 0;

}

void workshop::views_curving_drag ( shell& made, const curving_sheet& sheet, const motion_box& box ) {

	joint_sheet& drag = made.animation.joints;
	float across = ( made.ui.pointer.x - drag.from_x ) / box.scale;
	float up = ( drag.from_y - made.ui.pointer.y ) * ( sheet.high - sheet.low ) / ( box.curve_bottom - box.curve_top );

	drag.to_x = made.ui.pointer.x;
	drag.to_y = made.ui.pointer.y;

	for ( int32_t i = 0; i < 4; i++ )
		drag.bent [ i ] = drag.held [ i ];

	if ( drag.drag == KEYFRAMES_DRAG_VALUE ) {

		drag.bent [ drag.part ] += up;

		return;

	}

	int32_t point = -1;

	for ( int32_t i = 0; i < sheet.points.count ( ); i++ )
		if ( sheet.points [ i ].key >= 0 && stock::abs ( sheet.points [ i ].time - drag.at ) < MOTIONS_SAME )
			point = i;

	int32_t next = point < 0 ? -1 : views_curving_next ( sheet, point );

	if ( next < 0 )
		return;

	float span = sheet.points [ next ].time - sheet.points [ point ].time;
	float change = sheet.points [ next ].value [ drag.part ] - sheet.points [ point ].value [ drag.part ];

	drag.bent [ drag.handle * 2 ] = stock::clamp ( drag.held [ drag.handle * 2 ] + across / span, 0.0f, 1.0f );

	if ( stock::abs ( change ) > MOTIONS_SAME )
		drag.bent [ drag.handle * 2 + 1 ] += up / change;

}

void workshop::views_curving_bend ( const joint_sheet& dragged, animation::motion_track& track ) {

	int32_t found = animation::motions_key_find ( track, dragged.at );

	if ( found < 0 )
		return;

	if ( dragged.drag == KEYFRAMES_DRAG_VALUE )
		motioning_value_made ( track.channel, dragged.bent, track.keys [ found ].value );

	for ( int32_t h = 0; h < 4 && dragged.drag == KEYFRAMES_DRAG_HANDLE; h++ )
		track.keys [ found ].handles [ h ] = dragged.bent [ h ];

}

void workshop::views_curving_dropped ( shell& made, const animation::shelf_model& model, int32_t channel ) {

	joint_sheet& drag = made.animation.joints;
	bool turned = drag.drag == KEYFRAMES_DRAG_HANDLE;
	bool moved = stock::abs ( drag.to_x - drag.from_x ) >= JOINTS_BOX_LEAST || stock::abs ( drag.to_y - drag.from_y ) >= JOINTS_BOX_LEAST;
	stock::writer line;

	drag.drag = KEYFRAMES_DRAG_NONE;

	if ( !moved ) {

		shell_act ( made, line.add ( "animation_edit_3d id=@" ).natural ( drag.id ).add ( " time=" ).real ( drag.at ).get ( ) );

		return;

	}

	line.add ( views_joints_line ( made, turned ? "motion_curve_set" : "motion_key_set", drag.clip ) ).add ( " joint=" ).add ( actions_quoted ( model.bones.joints [ drag.joint ].name ) ).add ( " channel=" ).add ( animation::motions_channel_name ( channel ) );
	line.add ( turned ? " times=" : " time=" ).real ( drag.at ).add ( turned ? " curve=bezier handles=\"" : " value=\"" );

	for ( int32_t i = 0; i < ( turned ? 4 : CURVING_PARTS ); i++ )
		line.real ( drag.bent [ i ] ).letter ( ' ' );

	shell_act ( made, line.letter ( '"' ).get ( ) );

}

bool workshop::views_curving_input ( shell& made, world::entity one, const animation::shelf_model& model, const motion_box& box, bool over ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	joint_sheet& drag = made.animation.joints;
	bool dragging = drag.drag == KEYFRAMES_DRAG_VALUE || drag.drag == KEYFRAMES_DRAG_HANDLE;
	bool started = over && pointer.down && !made.ui.was_down && pointer.y >= box.rows_bottom;
	curving_sheet sheet;
	curving_hit hit;

	if ( !dragging && !started )
		return false;

	if ( !views_curving_shown ( made ) || !views_curving_sheet ( made, one, model, box, sheet ) ) {

		drag.drag = dragging ? KEYFRAMES_DRAG_NONE : drag.drag;

		return dragging;

	}

	if ( dragging ) {

		views_curving_drag ( made, sheet, box );

		if ( drag.drag == KEYFRAMES_DRAG_VALUE ) {

			for ( int32_t p = 0; p < CURVING_PARTS; p++ )
				drag.tried [ p ] = drag.bent [ p ];

			drag.trying = true;
			views_joints_try ( made, one, model, sheet.track.channel, drag.bent );

		}

		if ( !pointer.down )
			views_curving_dropped ( made, model, sheet.track.channel );

		return true;

	}

	for ( int32_t p = 0; p < CURVING_PARTS; p++ ) {

		curving_place at = views_curving_legend ( made, box, p );

		if ( pointer.x >= at.x - made.look.space && pointer.x < at.x + at.width - made.look.space && stock::abs ( pointer.y - at.middle ) <= ( made.look.text + made.look.space_small ) * 0.5f ) {

			drag.hidden ^= 1 << p;

			return true;

		}

	}

	if ( pointer.x < box.time_left - MOTION_KEY )
		return true;

	if ( !views_curving_find ( made, sheet, box, pointer.x, pointer.y, hit ) )
		return false;

	const curving_point& point = sheet.points [ hit.point ];

	drag.drag = hit.handle < 0 ? KEYFRAMES_DRAG_VALUE : KEYFRAMES_DRAG_HANDLE;
	drag.part = hit.part;
	drag.handle = stock::max ( hit.handle, 0 );
	drag.at = point.time;
	drag.from_x = pointer.x;
	drag.from_y = pointer.y;
	drag.to_x = pointer.x;
	drag.to_y = pointer.y;

	for ( int32_t i = 0; i < 4; i++ )
		drag.held [ i ] = hit.handle >= 0 ? sheet.track.keys [ point.key ].handles [ i ] : i < CURVING_PARTS ? point.value [ i ] : 0.0f;

	for ( int32_t i = 0; i < 4; i++ )
		drag.bent [ i ] = drag.held [ i ];

	made.animation.figure.playing = false;

	if ( hit.handle < 0 ) {

		made.animation.figure.time = point.time;
		views_motion_pose ( made, one, model );

	}

	return true;

}

void workshop::views_curving_draw_part ( const shell& made, const curving_sheet& sheet, const motion_box& box, int32_t part, graphics::canvas& paint ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	stock::list < int32_t > marks;
	float color [ 4 ] = { };
	float last_x = 0.0f;
	float last_y = 0.0f;

	handling_color ( static_cast < handle_part > ( static_cast < int32_t > ( handle_part::X ) + part ), handle_part::NONE, 1.0f, color );

	for ( int32_t i = 0; i < sheet.points.count ( ); i++ ) {

		float x = views_motion_x ( box, sheet.points [ i ].time );
		float y = views_curving_y ( sheet, box, sheet.points [ i ].value [ part ] );

		if ( i > 0 && x >= box.time_left && last_x <= box.x + box.width )
			graphics::canvas_line ( paint, last_x, last_y, x, y, 1.5f, color );

		last_x = x;
		last_y = y;

	}

	views_curving_marks ( sheet, box, marks );

	for ( int32_t point : marks ) {

		const curving_point& at = sheet.points [ point ];
		const animation::motion_key& key = sheet.track.keys [ at.key ];
		int32_t next = views_curving_next ( sheet, point );
		float x = views_motion_x ( box, at.time );
		float y = views_curving_y ( sheet, box, at.value [ part ] );

		for ( int32_t h = 0; h < 2 && key.curve == CLIPS_BEZIER && next >= 0; h++ ) {

			float to_x = 0.0f;
			float to_y = 0.0f;
			float from_x = h == 0 ? x : views_motion_x ( box, sheet.points [ next ].time );
			float from_y = h == 0 ? y : views_curving_y ( sheet, box, sheet.points [ next ].value [ part ] );

			views_curving_handle ( sheet, box, point, part, h, to_x, to_y );
			graphics::canvas_line ( paint, from_x, from_y, to_x, to_y, 1.0f, dim );
			graphics::canvas_rectangle ( paint, to_x - ANIMATION_HANDLE * 0.5f, to_y - ANIMATION_HANDLE * 0.5f, ANIMATION_HANDLE, ANIMATION_HANDLE, color );

		}

		views_animation_key ( paint, x, y, key.curve, color );

	}

}

void workshop::views_curving_draw_legend ( const shell& made, const animation::shelf_model& model, const curving_sheet& sheet, const motion_box& box, graphics::canvas& paint ) {

	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const joint_sheet& from = made.animation.joints;
	const char* letters [ CURVING_PARTS ] = { "x", "y", "z" };
	float half = ( made.look.text + made.look.space_small ) * 0.5f;
	int32_t decimals = sheet.track.channel == MODEL_TURN ? 1 : 3;
	int32_t under = 0;
	stock::writer title;

	while ( under + 1 < sheet.points.count ( ) && sheet.points [ under ].time < made.animation.figure.time )
		under++;

	title.add ( model.bones.joints [ from.joint ].name ).letter ( ' ' ).add ( animation::motions_channel_name ( sheet.track.channel ) );
	graphics::canvas_clip_push ( paint, box.x, box.rows_bottom, box.time_left - MOTION_KEY - box.x, box.y + box.height - box.rows_bottom );
	views_motion_words ( made, paint, title.get ( ), box.x + made.look.space, box.curve_top + half, text );

	for ( int32_t p = 0; p < CURVING_PARTS; p++ ) {

		curving_place at = views_curving_legend ( made, box, p );
		stock::writer words;
		float color [ 4 ] = { };

		handling_color ( static_cast < handle_part > ( static_cast < int32_t > ( handle_part::X ) + p ), handle_part::NONE, 1.0f, color );
		words.add ( letters [ p ] );

		if ( at.valued )
			words.add ( "  " ).fixed ( sheet.points [ under ].value [ p ], decimals );

		views_motion_words ( made, paint, words.get ( ), at.x, at.middle, from.hidden & ( 1 << p ) ? dim : color );

	}

	float named = box.x + made.look.space * 2.0f + static_cast < float > ( title.size ( ) ) * ANIMATION_DIGIT;

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::writer words;

		words.fixed ( i == 0 ? sheet.high : sheet.low, decimals );

		float left = box.time_left - MOTION_KEY - made.look.space - static_cast < float > ( words.size ( ) ) * ANIMATION_DIGIT;

		if ( left >= named )
			views_motion_words ( made, paint, words.get ( ), left, i == 0 ? box.curve_top + half : box.curve_bottom - half, dim );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_curving_draw ( const shell& made, world::entity one, const animation::shelf_model& model, const motion_box& box, graphics::canvas& paint ) {

	const joint_sheet& from = made.animation.joints;
	curving_sheet sheet;

	if ( !views_curving_shown ( made ) )
		return;

	graphics::canvas_rectangle ( paint, box.x, box.rows_bottom, box.width, box.y + box.height - box.rows_bottom, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	graphics::canvas_rectangle ( paint, box.x, box.rows_bottom, box.width, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	if ( !views_curving_sheet ( made, one, model, box, sheet ) )
		return;

	if ( from.drag == KEYFRAMES_DRAG_VALUE || from.drag == KEYFRAMES_DRAG_HANDLE ) {

		views_curving_bend ( from, sheet.track );
		views_curving_points ( sheet.track, box, sheet.length, sheet.points );

	}

	float zero = views_curving_y ( sheet, box, 0.0f );

	graphics::canvas_clip_push ( paint, box.time_left - MOTION_KEY, box.rows_bottom, box.x + box.width - box.time_left + MOTION_KEY, box.y + box.height - box.rows_bottom );

	if ( sheet.low < 0.0f && sheet.high > 0.0f )
		graphics::canvas_rectangle ( paint, box.time_left, stock::round ( zero ), box.x + box.width - box.time_left, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	for ( int32_t p = 0; p < CURVING_PARTS; p++ )
		if ( !( from.hidden & ( 1 << p ) ) )
			views_curving_draw_part ( made, sheet, box, p, paint );

	graphics::canvas_clip_pop ( paint );
	views_curving_draw_legend ( made, model, sheet, box, paint );

}
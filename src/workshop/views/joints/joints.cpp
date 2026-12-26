#include "workshop/views/joints/joints.h"
#include "workshop/views/animation/animation.h"
#include "workshop/views/curving/curving.h"
#include "workshop/views/picking/picking.h"
#include "workshop/views/space/space.h"
#include "workshop/figures/figures.h"
#include "workshop/motioning/motioning.h"
#include "animation/skeletal/sampling/sampling.h"
#include "play/characters/characters.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"

void workshop::views_joints_settle ( shell& made, world::entity one, const animation::shelf_model& model ) {

	joint_sheet& sheet = made.animation.joints;
	int32_t clip = views_motion_clip ( made, one, model );
	uint64_t id = world::scene_key ( *made.doc->in, one );
	stock::text name = clip >= 0 ? model.clips [ clip ].name : stock::text ( );

	if ( sheet.id == id && sheet.clip == name )
		return;

	if ( sheet.id != id ) {

		sheet.open.clear ( );
		sheet.copied.clear ( );
		sheet.joint = -1;
		sheet.channel = -1;

	}

	sheet.id = id;
	sheet.clip = name;
	sheet.picked.clear ( );
	sheet.drag = KEYFRAMES_DRAG_NONE;
	sheet.trying = false;
	sheet.near = sheet_zoom ( );

}

bool workshop::views_joints_before ( const joint_pick& a, const joint_pick& b ) {

	if ( a.joint != b.joint )
		return a.joint < b.joint;

	if ( a.channel != b.channel )
		return a.channel < b.channel;

	return a.time < b.time - MOTIONS_SAME * 0.5f;

}

int32_t workshop::views_joints_place ( const stock::list < joint_pick >& in, const joint_pick& pick ) {

	int32_t low = 0;
	int32_t high = in.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( views_joints_before ( in [ middle ], pick ) )
			low = middle + 1;
		else
			high = middle;

	}

	return low;

}

bool workshop::views_joints_has ( const stock::list < joint_pick >& in, int32_t joint, int32_t channel, float time ) {

	joint_pick wanted;

	wanted.joint = joint;
	wanted.channel = channel;
	wanted.time = time;

	int32_t at = views_joints_place ( in, wanted );

	return at < in.count ( ) && !views_joints_before ( wanted, in [ at ] );

}

bool workshop::views_joints_picked ( const joint_sheet& sheet, const motion_row& row, float time ) {

	if ( row.channel >= 0 )
		return views_joints_has ( sheet.picked, row.joint, row.channel, time );

	for ( int32_t c = 0; c < MOTIONS_CHANNELS; c++ )
		if ( views_joints_has ( sheet.picked, row.joint, c, time ) )
			return true;

	return false;

}

int32_t workshop::views_joints_track ( const animation::shelf_model& model, int32_t clip, int32_t joint, int32_t channel ) {

	int32_t record = animation::motions_clip_find ( model.motions, model.clips [ clip ].name.get ( ) );

	if ( record < 0 || joint < 0 || joint >= model.bones.joints.count ( ) )
		return -1;

	return animation::motions_track_find ( model.motions.clips [ record ], model.bones.joints [ joint ].name.get ( ), channel );

}

void workshop::views_joints_times ( const animation::shelf_model& model, int32_t clip, const models::model_channel& channel, stock::list < float >& out ) {

	int32_t track = views_joints_track ( model, clip, channel.node, channel.path );

	out.clear ( );

	if ( track < 0 ) {

		out = channel.times;

		return;

	}

	for ( const animation::motion_key& key : model.motions.clips [ animation::motions_clip_find ( model.motions, model.clips [ clip ].name.get ( ) ) ].tracks [ track ].keys )
		out.push ( key.time );

}

void workshop::views_joints_pick ( joint_sheet& sheet, const animation::shelf_model& model, int32_t clip, const motion_row& row, float time, bool on ) {

	stock::list < float > times;

	for ( const models::model_channel& channel : model.clips [ clip ].channels ) {

		if ( channel.node != row.joint || channel.path >= MOTIONS_CHANNELS || ( row.channel >= 0 && channel.path != row.channel ) )
			continue;

		views_joints_times ( model, clip, channel, times );

		for ( float each : times ) {

			joint_pick pick;

			if ( stock::abs ( each - time ) >= MOTIONS_SAME * 0.5f )
				continue;

			pick.joint = channel.node;
			pick.channel = channel.path;
			pick.time = each;

			int32_t at = views_joints_place ( sheet.picked, pick );
			bool there = at < sheet.picked.count ( ) && !views_joints_before ( pick, sheet.picked [ at ] );

			if ( on && !there )
				sheet.picked.insert ( at, pick );
			else if ( !on && there )
				sheet.picked.remove ( at );

		}

	}

}

void workshop::views_joints_rest ( const joint_sheet& sheet, const animation::shelf_model& model, stock::list < motion_row >& rows ) {

	int32_t moved = rows.count ( );

	if ( !sheet.every && moved > 0 )
		return;

	for ( int32_t joint : model.bones.skinned ) {

		bool there = false;
		motion_row row;

		for ( int32_t r = 0; r < moved; r++ )
			there = there || rows [ r ].joint == joint;

		if ( there )
			continue;

		row.joint = joint;
		row.label = model.bones.joints [ joint ].name;
		rows.push ( stock::move ( row ) );

	}

}

void workshop::views_joints_open ( joint_sheet& sheet, const animation::shelf_model& model, int32_t clip, stock::list < motion_row >& rows ) {

	const char* names [ MOTIONS_CHANNELS ] = { "Move", "Turn", "Size" };

	for ( int32_t r = rows.count ( ) - 1; r >= 0; r-- ) {

		int32_t joint = rows [ r ].joint;

		if ( !sheet.open.has ( joint ) )
			continue;

		for ( int32_t c = MOTIONS_CHANNELS - 1; c >= 0; c-- ) {

			const models::model_channel* channel = animation::motions_channel_of ( model.clips [ clip ], joint, c );
			motion_row row;

			if ( !channel )
				continue;

			row.joint = joint;
			row.channel = c;
			row.label = stock::text ( names [ c ] );
			views_joints_times ( model, clip, *channel, row.times );
			rows.insert ( r + 1, stock::move ( row ) );

		}

	}

}

bool workshop::views_joints_keyed ( const animation::shelf_model& model, int32_t clip, int32_t joint, int32_t channel ) {

	for ( int32_t c = 0; c < MOTIONS_CHANNELS; c++ )
		if ( ( channel < 0 || channel == c ) && views_joints_track ( model, clip, joint, c ) >= 0 )
			return true;

	return false;

}

uint32_t workshop::views_joints_curve ( const animation::shelf_model& model, int32_t clip, const motion_row& row, float time ) {

	int32_t track = row.channel >= 0 ? views_joints_track ( model, clip, row.joint, row.channel ) : -1;

	if ( track < 0 )
		return CLIPS_LINEAR;

	const animation::motion_track& on = model.motions.clips [ animation::motions_clip_find ( model.motions, model.clips [ clip ].name.get ( ) ) ].tracks [ track ];
	uint32_t curve = on.keys [ animation::motions_key_before ( on, time + MOTIONS_SAME * 0.5f ) ].curve;

	return curve == MOTIONS_SMOOTH ? CLIPS_BEZIER : curve;

}

void workshop::views_joints_groups ( const stock::list < joint_pick >& picks, const animation::shelf_model& model, stock::list < joint_group >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < picks.count ( ); ) {

		joint_group made;
		stock::writer times;
		int32_t joint = picks [ i ].joint;
		bool joined = false;

		made.channel = picks [ i ].channel;
		made.first = picks [ i ].time;

		for ( ; i < picks.count ( ) && picks [ i ].joint == joint && picks [ i ].channel == made.channel; i++ )
			times.real ( picks [ i ].time ).letter ( ' ' );

		if ( joint < 0 || joint >= model.bones.joints.count ( ) )
			continue;

		made.times = times.take ( );
		made.joints = model.bones.joints [ joint ].name;

		for ( joint_group& one : out ) {

			if ( joined || one.channel != made.channel || !( one.times == made.times ) )
				continue;

			one.joints = stock::writer ( ).add ( one.joints ).letter ( ',' ).add ( made.joints ).take ( );
			joined = true;

		}

		if ( !joined )
			out.push ( stock::move ( made ) );

	}

}

stock::text workshop::views_joints_line ( const shell& made, const char* action, const stock::text& clip ) {

	return stock::writer ( ).add ( action ).add ( " id=@" ).natural ( made.animation.joints.id ).add ( " clip=" ).add ( actions_quoted ( clip ) ).take ( );

}

void workshop::views_joints_each ( shell& made, const animation::shelf_model& model, const char* action, const char* title, const char* rest ) {

	stock::list < joint_group > groups;

	views_joints_groups ( made.animation.joints.picked, model, groups );

	if ( groups.empty ( ) || !made.doc )
		return;

	stock::text line = views_joints_line ( made, action, made.animation.joints.clip );

	journal_begin ( *made.doc, title, made.at ? made.at->actor.get ( ) : "" );

	for ( const joint_group& one : groups )
		shell_act ( made, stock::writer ( ).add ( line ).add ( " joint=" ).add ( actions_quoted ( one.joints ) ).add ( " channel=" ).add ( animation::motions_channel_name ( one.channel ) ).add ( " times=\"" ).add ( one.times ).letter ( '"' ).add ( rest ).get ( ) );

	journal_end ( *made.doc );

}

void workshop::views_joints_delete ( shell& made, const animation::shelf_model& model ) {

	views_joints_each ( made, model, "motion_key_delete", "Delete joint keys", "" );
	made.animation.joints.picked.clear ( );

}

void workshop::views_joints_paste ( shell& made, const animation::shelf_model& model ) {

	const joint_sheet& sheet = made.animation.joints;
	stock::list < joint_group > groups;
	stock::writer into;

	views_joints_groups ( sheet.copied, model, groups );

	if ( groups.empty ( ) || !made.doc )
		return;

	float first = groups [ 0 ].first;
	bool alone = true;

	for ( const joint_pick& pick : sheet.copied )
		alone = alone && pick.joint == sheet.copied [ 0 ].joint;

	for ( const joint_group& one : groups )
		first = stock::min ( first, one.first );

	into.add ( " into_clip=" ).add ( actions_quoted ( sheet.clip ) );

	if ( alone && sheet.joint >= 0 && sheet.joint != sheet.copied [ 0 ].joint )
		into.add ( " into_joint=" ).add ( actions_quoted ( model.bones.joints [ sheet.joint ].name ) );

	stock::text line = views_joints_line ( made, "motion_keys_copy", sheet.copied_clip );
	float now = made.animation.figure.time;

	journal_begin ( *made.doc, "Copy joint keys", made.at ? made.at->actor.get ( ) : "" );

	for ( const joint_group& one : groups )
		shell_act ( made, stock::writer ( ).add ( line ).add ( " joint=" ).add ( actions_quoted ( one.joints ) ).add ( " channel=" ).add ( animation::motions_channel_name ( one.channel ) ).add ( " times=\"" ).add ( one.times ).add ( "\" to=" ).real ( now + one.first - first ).add ( into.get ( ) ).get ( ) );

	journal_end ( *made.doc );

}

void workshop::views_joints_everything ( shell& made, const animation::shelf_model& model ) {

	joint_sheet& sheet = made.animation.joints;
	int32_t clip = animation::shelf_clip_find ( model, sheet.clip.get ( ) );
	stock::list < float > times;

	sheet.picked.clear ( );

	for ( int32_t c = 0; clip >= 0 && c < model.clips [ clip ].channels.count ( ); c++ ) {

		const models::model_channel& channel = model.clips [ clip ].channels [ c ];

		if ( channel.path >= MOTIONS_CHANNELS || ( sheet.joint >= 0 && channel.node != sheet.joint ) || ( sheet.joint >= 0 && sheet.channel >= 0 && channel.path != sheet.channel ) )
			continue;

		views_joints_times ( model, clip, channel, times );

		for ( float time : times ) {

			joint_pick pick;

			pick.joint = channel.node;
			pick.channel = channel.path;
			pick.time = time;

			int32_t at = views_joints_place ( sheet.picked, pick );

			if ( at >= sheet.picked.count ( ) || views_joints_before ( pick, sheet.picked [ at ] ) )
				sheet.picked.insert ( at, pick );

		}

	}

}

bool workshop::views_joints_shortcut ( shell& made, const char* chord ) {

	joint_sheet& sheet = made.animation.joints;
	world::entity one = sheet.active ? views_motion_figure ( made ) : world::entity ( );
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *made.doc->in, one ) : nullptr;

	if ( made.play.playing || !model || model->failed || sheet.clip.empty ( ) || sheet.id != world::scene_key ( *made.doc->in, one ) )
		return false;

	if ( stock::equal ( chord, "Delete" ) && !sheet.picked.empty ( ) ) {

		views_joints_delete ( made, *model );

	} else if ( stock::equal ( chord, "Ctrl+C" ) && !sheet.picked.empty ( ) ) {

		sheet.copied = sheet.picked;
		sheet.copied_clip = sheet.clip;
		shell_say ( made, stock::writer ( ).number ( sheet.copied.count ( ) ).add ( sheet.copied.count ( ) == 1 ? " key to paste at the playhead" : " keys to paste at the playhead" ).get ( ) );

	} else if ( stock::equal ( chord, "Ctrl+V" ) && !sheet.copied.empty ( ) ) {

		views_joints_paste ( made, *model );

	} else if ( stock::equal ( chord, "Ctrl+A" ) ) {

		views_joints_everything ( made, *model );

	} else {

		return false;

	}

	return true;

}

void workshop::views_joints_reveal ( shell& made, const motion_box& box, const stock::list < motion_row >& rows ) {

	joint_sheet& sheet = made.animation.joints;
	float& scroll = made.animation.figure_scroll;
	float tall = box.rows_bottom - box.rows_top;

	if ( !sheet.revealing || tall < MOTION_ROW )
		return;

	sheet.revealing = false;

	for ( int32_t r = 0; r < rows.count ( ); r++ ) {

		if ( rows [ r ].joint != sheet.joint || rows [ r ].channel != -1 )
			continue;

		float top = static_cast < float > ( r ) * MOTION_ROW;
		float bottom = top + static_cast < float > ( 1 + MOTIONS_CHANNELS ) * MOTION_ROW;

		if ( top < scroll || bottom > scroll + tall )
			scroll = stock::max ( 0.0f, stock::floor ( ( top - stock::max ( 0.0f, tall - bottom + top ) * 0.5f ) / MOTION_ROW ) * MOTION_ROW );

		return;

	}

}

bool workshop::views_joints_input ( shell& made, world::entity one, const animation::shelf_model& model, const motion_box& box, const stock::list < motion_row >& rows, float length, bool over ) {

	gui::context& ui = made.ui;
	joint_sheet& sheet = made.animation.joints;
	const gui::pointer_state& pointer = ui.pointer;
	bool started = pointer.down && !ui.was_down;
	int32_t clip = views_motion_clip ( made, one, model );

	if ( started )
		sheet.active = over;

	if ( clip < 0 )
		return false;

	if ( views_curving_input ( made, one, model, box, over ) )
		return true;

	if ( sheet.drag == KEYFRAMES_DRAG_KEYS || sheet.drag == KEYFRAMES_DRAG_BOX ) {

		sheet.to_x = pointer.x;
		sheet.to_y = pointer.y;
		sheet.by = stock::abs ( pointer.x - sheet.from_x ) < JOINTS_BOX_LEAST ? 0.0f : stock::round ( ( sheet.at + ( pointer.x - sheet.from_x ) / box.scale ) / JOINTS_GRID ) * JOINTS_GRID - sheet.at;

		if ( !pointer.down )
			views_joints_dropped ( made, model, box, rows, length );

		return true;

	}

	if ( !started || !over || pointer.y < box.rows_top || pointer.y >= box.rows_bottom )
		return false;

	int32_t r = static_cast < int32_t > ( ( pointer.y - box.rows_top + made.animation.figure_scroll ) / MOTION_ROW );

	if ( r < 0 || r >= rows.count ( ) ) {

		if ( !pointer.shift )
			sheet.picked.clear ( );

		return false;

	}

	const motion_row& row = rows [ r ];

	if ( pointer.x < box.time_left - MOTION_KEY ) {

		if ( row.channel < 0 && pointer.x < box.x + made.look.space + JOINTS_FOLD ) {

			int32_t found = sheet.open.find ( row.joint );

			if ( found >= 0 )
				sheet.open.remove ( found );
			else
				sheet.open.push ( row.joint );

			return true;

		}

		bool again = sheet.joint == row.joint && sheet.channel == row.channel;

		sheet.joint = again ? -1 : row.joint;
		sheet.channel = again ? -1 : row.channel;

		return true;

	}

	float nearest = JOINTS_REACH;
	float time = -1.0f;

	for ( float each : row.times ) {

		float gap = stock::abs ( views_motion_x ( box, each ) - pointer.x );

		if ( gap > nearest )
			continue;

		nearest = gap;
		time = each;

	}

	sheet.joint = row.joint;
	sheet.channel = row.channel;
	sheet.adding = pointer.shift;
	sheet.from_x = pointer.x;
	sheet.from_y = pointer.y;
	sheet.to_x = pointer.x;
	sheet.to_y = pointer.y;
	sheet.by = 0.0f;

	if ( time < 0.0f ) {

		if ( pointer.twice ) {

			views_joints_double ( made, model, row, stock::clamp ( stock::round ( views_motion_time ( box, pointer.x ) / JOINTS_GRID ) * JOINTS_GRID, 0.0f, length ) );

			return true;

		}

		sheet.drag = KEYFRAMES_DRAG_BOX;
		sheet.at = views_motion_time ( box, pointer.x );

		return true;

	}

	bool was = views_joints_picked ( sheet, row, time );

	if ( !was && !pointer.shift )
		sheet.picked.clear ( );

	if ( !was || pointer.shift )
		views_joints_pick ( sheet, model, clip, row, time, !was );

	sheet.drag = KEYFRAMES_DRAG_KEYS;
	sheet.at = time;

	return true;

}

void workshop::views_joints_dropped ( shell& made, const animation::shelf_model& model, const motion_box& box, const stock::list < motion_row >& rows, float length ) {

	joint_sheet& sheet = made.animation.joints;
	int32_t was = sheet.drag;
	int32_t clip = animation::shelf_clip_find ( model, sheet.clip.get ( ) );

	sheet.drag = KEYFRAMES_DRAG_NONE;

	if ( was == KEYFRAMES_DRAG_KEYS && sheet.by != 0.0f && !sheet.picked.empty ( ) ) {

		float by = sheet.by;

		for ( const joint_pick& pick : sheet.picked )
			by = stock::clamp ( by, -pick.time, stock::max ( length - pick.time, -pick.time ) );

		views_joints_each ( made, model, "motion_keys_move", "Move joint keys", stock::writer ( ).add ( " by=" ).real ( by ).get ( ) );

		for ( joint_pick& pick : sheet.picked )
			pick.time += by;

		return;

	}

	bool boxed = was == KEYFRAMES_DRAG_BOX && ( stock::abs ( sheet.to_x - sheet.from_x ) >= JOINTS_BOX_LEAST || stock::abs ( sheet.to_y - sheet.from_y ) >= JOINTS_BOX_LEAST );

	if ( was == KEYFRAMES_DRAG_BOX && !sheet.adding )
		sheet.picked.clear ( );

	if ( !boxed ) {

		shell_act ( made, stock::writer ( ).add ( "animation_edit_3d id=@" ).natural ( sheet.id ).add ( " time=" ).real ( stock::clamp ( sheet.at, 0.0f, length ) ).get ( ) );

		return;

	}

	float left = views_motion_time ( box, stock::min ( sheet.from_x, sheet.to_x ) );
	float right = views_motion_time ( box, stock::max ( sheet.from_x, sheet.to_x ) );
	float top = stock::min ( sheet.from_y, sheet.to_y ) - box.rows_top + made.animation.figure_scroll;
	float bottom = stock::max ( sheet.from_y, sheet.to_y ) - box.rows_top + made.animation.figure_scroll;

	for ( int32_t r = 0; clip >= 0 && r < rows.count ( ); r++ ) {

		float middle = ( static_cast < float > ( r ) + 0.5f ) * MOTION_ROW;

		if ( middle < top || middle > bottom )
			continue;

		for ( float time : rows [ r ].times )
			if ( time >= left && time <= right )
				views_joints_pick ( sheet, model, clip, rows [ r ], time, true );

	}

}

void workshop::views_joints_double ( shell& made, const animation::shelf_model& model, const motion_row& row, float time ) {

	int32_t clip = animation::shelf_clip_find ( model, made.animation.joints.clip.get ( ) );
	bool wanted [ MOTIONS_CHANNELS ] = { };
	bool any = false;

	for ( int32_t c = 0; c < MOTIONS_CHANNELS; c++ ) {

		wanted [ c ] = ( row.channel < 0 || row.channel == c ) && clip >= 0 && animation::motions_channel_of ( model.clips [ clip ], row.joint, c );
		any = any || wanted [ c ];

	}

	wanted [ MODEL_TURN ] = wanted [ MODEL_TURN ] || !any;

	if ( clip < 0 || !made.doc )
		return;

	stock::text line = stock::writer ( ).add ( views_joints_line ( made, "motion_key_set", made.animation.joints.clip ) ).add ( " joint=" ).add ( actions_quoted ( model.bones.joints [ row.joint ].name ) ).add ( " time=" ).real ( time ).add ( " channel=" ).take ( );

	journal_begin ( *made.doc, "Set joint key", made.at ? made.at->actor.get ( ) : "" );

	for ( int32_t c = 0; c < MOTIONS_CHANNELS; c++ )
		if ( wanted [ c ] )
			shell_act ( made, stock::writer ( ).add ( line ).add ( animation::motions_channel_name ( c ) ).get ( ) );

	journal_end ( *made.doc );

}

void workshop::views_joints_draw ( const shell& made, const animation::shelf_model& model, const motion_box& box, const motion_row& row, float middle, graphics::canvas& paint ) {

	const joint_sheet& sheet = made.animation.joints;
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	int32_t clip = animation::shelf_clip_find ( model, sheet.clip.get ( ) );
	bool chosen = sheet.joint == row.joint && sheet.channel == row.channel;
	float left = box.x + made.look.space;

	if ( clip < 0 )
		return;

	const float* ink = views_joints_keyed ( model, clip, row.joint, row.channel ) ? text : dim;

	if ( chosen )
		graphics::canvas_rectangle ( paint, box.x, middle - MOTION_ROW * 0.5f, 2.0f, MOTION_ROW, gui::style_color ( made.look, gui::tone::MARK ) );

	if ( row.channel < 0 )
		gui::paint_icon ( made.ui, sheet.open.has ( row.joint ) ? gui::glyph::DOWN : gui::glyph::RIGHT, left, middle - JOINTS_FOLD_ICON * 0.5f, JOINTS_FOLD_ICON, dim, paint );

	graphics::canvas_clip_push ( paint, box.x, box.rows_top, box.time_left - MOTION_KEY - box.x, box.rows_bottom - box.rows_top );
	views_motion_words ( made, paint, row.label.get ( ), left + JOINTS_FOLD * ( row.channel < 0 ? 1.0f : 2.0f ), middle, chosen ? text : row.channel < 0 ? text : dim );
	graphics::canvas_clip_pop ( paint );

	for ( float time : row.times ) {

		bool picked = views_joints_picked ( sheet, row, time );
		float x = views_motion_x ( box, time + ( picked && sheet.drag == KEYFRAMES_DRAG_KEYS ? sheet.by : 0.0f ) );

		if ( views_motion_inside ( box, x ) )
			views_animation_key ( paint, x, middle, views_joints_curve ( model, clip, row, time ), picked ? gui::style_color ( made.look, gui::tone::MARK ) : ink );

	}

}

void workshop::views_joints_box ( const shell& made, const motion_box& box, graphics::canvas& paint ) {

	const joint_sheet& sheet = made.animation.joints;

	if ( sheet.drag == KEYFRAMES_DRAG_BOX )
		views_picking_box ( made, box.time_left - MOTION_KEY, sheet.from_x, sheet.from_y, sheet.to_x, sheet.to_y, paint );

}

void workshop::views_joints_bar ( shell& made, world::entity one, const animation::shelf_model& model, stock::text& wanted ) {

	gui::context& ui = made.ui;
	joint_sheet& sheet = made.animation.joints;
	int32_t clip = views_motion_clip ( made, one, model );

	if ( clip < 0 )
		return;

	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < JOINTS_NARROW;
	bool jointed = sheet.joint >= 0 && sheet.joint < model.bones.joints.count ( );
	int32_t bar = gui::row ( ui, "joint bar", made.look.space_small );

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( jointed )
		views_joints_bar_joint ( made, one, model, clip, narrow, wanted );
	else
		views_joints_bar_clip ( made, model, clip, narrow, wanted );

	if ( jointed && narrow ) {

		gui::end ( ui );
		gui::align ( ui, gui::row ( ui, "joint value bar", made.look.space_small ), gui::node_align::CENTER );
		views_joints_bar_values ( made, one, model, clip, wanted );

	}

	views_joints_bar_picked ( made, model, clip );
	gui::space ( ui, "joint gap", 1.0f );

	if ( jointed && views_space_tool_button ( made, "Curves", "animation_curves", gui::glyph::CURVE, made.animation.curves ) )
		wanted = stock::text ( "animation_curves" );

	int32_t all = ui.nodes.count ( );

	if ( views_space_tool_button ( made, "All joints", "motion_key_set", gui::glyph::EYE, sheet.every ) )
		sheet.every = !sheet.every;

	gui::tip ( ui, all, "All joints, those the clip does not move too" );
	gui::end ( ui );

}

bool workshop::views_joints_bar_thin ( shell& made ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = gui::button ( made.ui, "Thin" );

	gui::tip ( made.ui, at, shell_tip ( made, "motion_keys_thin" ).get ( ) );

	return clicked;

}

void workshop::views_joints_bar_clip ( shell& made, const animation::shelf_model& model, int32_t clip, bool narrow, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const stock::text& name = model.clips [ clip ].name;
	double length = static_cast < double > ( model.clips [ clip ].length );
	double changed = length;
	int32_t record = animation::motions_clip_find ( model.motions, name.get ( ) );
	bool own = clip < model.clips_own;
	bool cut_from = record >= 0 && !model.motions.clips [ record ].of.empty ( );
	int32_t source = cut_from ? animation::shelf_clip_find ( model, model.motions.clips [ record ].of.get ( ) ) : -1;

	if ( record >= 0 && !own ) {

		stock::text typed;
		int32_t named = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "clip name", name.get ( ), typed ) ) && !typed.empty ( ) && !( typed == name ) )
			wanted = stock::writer ( ).add ( views_joints_line ( made, "motion_clip_rename", name ) ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

		gui::size ( ui, named, JOINTS_NAME, made.look.control_height );
		gui::tip ( ui, named, shell_tip ( made, "motion_clip_rename" ).get ( ) );

	}

	if ( cut_from && ( source < 0 || source >= model.clips_own ) ) {

		gui::label ( ui, stock::writer ( ).add ( "Cut from " ).add ( model.motions.clips [ record ].of ).add ( ", which the model does not have" ).get ( ), gui::tone::DANGER );

	} else if ( cut_from ) {

		double start = static_cast < double > ( model.motions.clips [ record ].start );
		double moved = start;

		gui::label ( ui, "Start", gui::tone::TEXT_DIM );

		int32_t place = ui.nodes.count ( );

		if ( gui::number ( ui, "clip start", stock::writer ( ).fixed ( start, 2 ).get ( ), start, static_cast < double > ( JOINTS_GRID ), moved ) == NUMBER_DONE && moved >= 0.0 )
			wanted = stock::writer ( ).add ( views_joints_line ( made, "motion_clip_length", name ) ).add ( " start=" ).real ( moved ).take ( );

		gui::size ( ui, place, JOINTS_FIELD, 0.0f );
		gui::tip ( ui, place, stock::writer ( ).add ( "Where in " ).add ( model.motions.clips [ record ].of ).add ( " it starts" ).get ( ) );

	}

	gui::label ( ui, "Length", gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );

	if ( gui::number ( ui, "clip length", stock::writer ( ).fixed ( length, 2 ).get ( ), length, static_cast < double > ( JOINTS_GRID ), changed ) == NUMBER_DONE && changed > 0.0 )
		wanted = stock::writer ( ).add ( views_joints_line ( made, "motion_clip_length", name ) ).add ( " length=" ).real ( changed ).take ( );

	gui::size ( ui, field, JOINTS_FIELD, 0.0f );
	gui::label ( ui, "s", gui::tone::TEXT_DIM );

	if ( views_joints_bar_thin ( made ) )
		wanted = views_joints_line ( made, "motion_keys_thin", name );

	if ( narrow && record >= 0 && !own ) {

		gui::end ( ui );
		gui::align ( ui, gui::row ( ui, "joint clip bar", made.look.space_small ), gui::node_align::CENTER );

	}

	if ( own || cut_from ) {

		int32_t cut = ui.nodes.count ( );

		if ( gui::button ( ui, "Cut here" ) )
			made.animation.joints.cutting = true;

		gui::tip ( ui, cut, "Makes a clip of its own from the playhead to the end" );

	}

	if ( record >= 0 && views_space_tool_button ( made, own ? "Drop changes" : "Delete clip", "motion_clip_delete", own ? gui::glyph::UNDO : gui::glyph::REMOVE, false ) )
		wanted = views_joints_line ( made, "motion_clip_delete", name );

}

void workshop::views_joints_bar_joint ( shell& made, world::entity one, const animation::shelf_model& model, int32_t clip, bool narrow, stock::text& wanted ) {

	gui::context& ui = made.ui;
	joint_sheet& sheet = made.animation.joints;
	const stock::text& joint = model.bones.joints [ sheet.joint ].name;
	int32_t channel = sheet.channel >= 0 ? sheet.channel : MODEL_TURN;
	stock::list < stock::text > channels;
	int32_t next = channel;
	int32_t name = gui::label ( ui, joint.get ( ), gui::tone::TEXT, JOINTS_KEYS );

	gui::size ( ui, name, JOINTS_NAME, 0.0f );
	channels.push ( stock::text ( "Move" ) );
	channels.push ( stock::text ( "Turn" ) );
	channels.push ( stock::text ( "Size" ) );

	if ( gui::choice ( ui, "joint channel", channels [ channel ].get ( ), channels, next ) && next >= 0 && next < MOTIONS_CHANNELS )
		sheet.channel = next;

	if ( !narrow )
		views_joints_bar_values ( made, one, model, clip, wanted );

	stock::text on = stock::writer ( ).add ( " joint=" ).add ( actions_quoted ( joint ) ).add ( sheet.channel >= 0 ? " channel=" : "" ).add ( sheet.channel >= 0 ? animation::motions_channel_name ( sheet.channel ) : "" ).take ( );

	if ( views_space_tool_button ( made, "Key", "motion_key_set", gui::glyph::ADD, false ) )
		wanted = stock::writer ( ).add ( views_joints_line ( made, "motion_key_set", sheet.clip ) ).add ( " joint=" ).add ( actions_quoted ( joint ) ).add ( " channel=" ).add ( animation::motions_channel_name ( channel ) ).add ( " time=" ).real ( made.animation.figure.time ).take ( );

	if ( views_joints_bar_thin ( made ) )
		wanted = stock::writer ( ).add ( views_joints_line ( made, "motion_keys_thin", sheet.clip ) ).add ( on ).take ( );

	if ( views_joints_keyed ( model, clip, sheet.joint, sheet.channel ) && views_space_tool_button ( made, "Reset keys", "motion_track_reset", gui::glyph::UNDO, false ) )
		wanted = stock::writer ( ).add ( views_joints_line ( made, "motion_track_reset", sheet.clip ) ).add ( on ).take ( );

}

void workshop::views_joints_bar_values ( shell& made, world::entity one, const animation::shelf_model& model, int32_t clip, stock::text& wanted ) {

	gui::context& ui = made.ui;
	joint_sheet& sheet = made.animation.joints;
	int32_t channel = sheet.channel >= 0 ? sheet.channel : MODEL_TURN;
	float time = made.animation.figure.time;
	float value [ 4 ] = { };
	float shown [ 4 ] = { };
	const char* axes [ 3 ] = { "x", "y", "z" };

	animation::motions_value ( &model.clips [ clip ], model.bones, sheet.joint, channel, time, value );
	motioning_value_shown ( channel, value, shown );

	bool trying = false;
	bool done = false;

	for ( int32_t p = 0; p < 3; p++ ) {

		int32_t field = ui.nodes.count ( ) + 1;
		double changed = static_cast < double > ( shown [ p ] );
		float now = sheet.trying ? sheet.tried [ p ] : shown [ p ];

		gui::label ( ui, axes [ p ], gui::tone::TEXT_DIM, JOINTS_KEYS + p );

		int32_t how = gui::number ( ui, "joint value", stock::writer ( ).fixed ( now, channel == MODEL_TURN ? 1 : 3 ).get ( ), static_cast < double > ( shown [ p ] ), channel == MODEL_TURN ? 0.5 : 0.005, changed, p );

		gui::size ( ui, field, JOINTS_FIELD, 0.0f );

		if ( ui.nodes [ field ].hovered && !ui.nodes [ field ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( how != NUMBER_DRAGGING && how != NUMBER_DONE )
			continue;

		shown [ p ] = static_cast < float > ( changed );
		trying = how == NUMBER_DRAGGING;
		done = how == NUMBER_DONE;

	}

	if ( trying ) {

		for ( int32_t p = 0; p < 3; p++ )
			sheet.tried [ p ] = shown [ p ];

		views_joints_try ( made, one, model, channel, shown );

	}

	sheet.trying = trying;

	if ( !done )
		return;

	stock::writer line;

	line.add ( views_joints_line ( made, "motion_key_set", sheet.clip ) ).add ( " joint=" ).add ( actions_quoted ( model.bones.joints [ sheet.joint ].name ) ).add ( " channel=" ).add ( animation::motions_channel_name ( channel ) ).add ( " time=" ).real ( time );
	line.add ( " value=\"" ).real ( shown [ 0 ] ).letter ( ' ' ).real ( shown [ 1 ] ).letter ( ' ' ).real ( shown [ 2 ] ).letter ( '"' );
	wanted = line.take ( );

}

void workshop::views_joints_bar_picked ( shell& made, const animation::shelf_model& model, int32_t clip ) {

	gui::context& ui = made.ui;
	joint_sheet& sheet = made.animation.joints;

	if ( sheet.picked.empty ( ) )
		return;

	stock::list < stock::text > curves;
	uint32_t curve = CLIPS_LINEAR;
	motion_row row;

	row.joint = sheet.picked [ 0 ].joint;
	row.channel = sheet.picked [ 0 ].channel;
	curve = views_joints_curve ( model, clip, row, sheet.picked [ 0 ].time );

	for ( uint32_t c = 0; c < MOTIONS_CURVES; c++ )
		curves.push ( stock::text ( c == CLIPS_STEP ? "Step" : c == CLIPS_BEZIER ? "Bezier" : c == MOTIONS_SMOOTH ? "Smooth" : "Linear" ) );

	int32_t bent = static_cast < int32_t > ( curve );

	if ( gui::choice ( ui, "joint curve", curves [ bent ].get ( ), curves, bent ) && bent >= 0 && bent < curves.count ( ) )
		sheet.bending = bent;

	if ( views_space_tool_button ( made, "Delete keys", "motion_key_delete", gui::glyph::REMOVE, false ) )
		sheet.removing = true;

}

void workshop::views_joints_asked ( shell& made ) {

	joint_sheet& sheet = made.animation.joints;
	world::entity one = views_motion_figure ( made );
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *made.doc->in, one ) : nullptr;
	int32_t bending = sheet.bending;
	bool removing = sheet.removing;
	bool making = sheet.making;
	bool cutting = sheet.cutting;

	sheet.bending = -1;
	sheet.removing = false;
	sheet.making = false;
	sheet.cutting = false;

	if ( !model || model->failed )
		return;

	if ( making || cutting ) {

		stock::text name = actions_quoted ( views_motion_fresh ( *model ) );
		stock::text who = stock::writer ( ).add ( " id=@" ).natural ( sheet.id ).take ( );
		stock::writer line;

		line.add ( "motion_clip_create" ).add ( who ).add ( " name=" ).add ( name );

		if ( cutting )
			line.add ( " from=" ).add ( actions_quoted ( sheet.clip ) ).add ( " start=" ).real ( made.animation.figure.time );

		if ( !shell_act ( made, line.get ( ) ).fine )
			return;

		shell_act ( made, stock::writer ( ).add ( "animation_edit_3d" ).add ( who ).add ( " time=0 clip=" ).add ( name ).get ( ) );

		return;

	}

	if ( removing )
		views_joints_delete ( made, *model );
	else if ( bending >= 0 )
		views_joints_each ( made, *model, "motion_curve_set", "Set joint key curve", stock::writer ( ).add ( " curve=" ).add ( animation::motions_curve_name ( static_cast < uint32_t > ( bending ) ) ).get ( ) );

}

void workshop::views_joints_try ( shell& made, world::entity one, const animation::shelf_model& model, int32_t channel, const float* shown ) {

	animation::pose posed;
	stock::text why;
	world::world& in = *made.doc->in;
	float value [ 4 ] = { };

	motioning_value_made ( channel, shown, value );

	if ( !figures_preview_pose ( model, figures_machine ( in, one ), made.animation.figure, posed, why ) )
		return;

	animation::sampling_value ( model.bones, made.animation.joints.joint, channel, value, animation::motions_parts ( channel ), posed );
	play::characters_pose_write ( in, one, posed );

}
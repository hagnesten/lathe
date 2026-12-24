#include "workshop/views/motion/motion.h"
#include "workshop/views/animation/animation.h"
#include "workshop/views/body/body.h"
#include "workshop/views/doll/doll.h"
#include "workshop/views/picking/picking.h"
#include "workshop/views/cues/cues.h"
#include "workshop/views/curving/curving.h"
#include "workshop/views/joints/joints.h"
#include "workshop/views/rehearsal/rehearsal.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/figures/figures.h"
#include "workshop/naming/naming.h"
#include "play/characters/characters.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/sampling/sampling.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "world/lines/lines.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity workshop::views_motion_figure ( const shell& made ) {

	if ( !made.doc || !made.doc->in )
		return world::entity ( );

	const world::world& in = *made.doc->in;
	const uint64_t ids [ 2 ] = { made.selected, made.animation.figure.id };

	for ( uint64_t id : ids ) {

		world::entity one = id ? world::scenes_find ( in, id ) : world::entity ( );

		if ( one.valid ( ) && in.types.skeleton_3d >= 0 && world::world_has ( in, one, in.types.skeleton_3d ) && world::world_has ( in, one, in.types.model_3d ) )
			return one;

	}

	return world::entity ( );

}

bool workshop::views_motion_wanted ( const shell& made ) {

	return !made.play.playing && !views_animation_owner ( made ).valid ( ) && views_motion_figure ( made ).valid ( );

}

int32_t workshop::views_motion_clip ( const shell& made, world::entity one, const animation::shelf_model& model ) {

	const shown_figure& shown = made.animation.figure;

	if ( shown.id == world::scene_key ( *made.doc->in, one ) )
		return animation::shelf_clip_find ( model, shown.clip.get ( ) );

	return model.clips.empty ( ) ? -1 : 0;

}

float workshop::views_motion_length ( const shell& made, world::entity one, const animation::shelf_model& model ) {

	const animation_state& state = made.animation;
	uint64_t key = world::scene_key ( *made.doc->in, one );
	int32_t found = views_motion_clip ( made, one, model );

	if ( found >= 0 )
		return stock::max ( model.clips [ found ].length, 0.001f );

	const animation::shelf_machine* kept = state.figure.id == key && !state.figure.state.empty ( ) ? animation::shelf_machine_find ( figures_machine ( *made.doc->in, one ) ) : nullptr;

	if ( !kept || kept->failed || kept->made.layers.empty ( ) )
		return 1.0f;

	const animation::machine_state* picked = figures_state ( kept->made, state.figure );
	float weights [ MACHINES_POINTS_MOST ] = { };

	if ( !picked )
		return 1.0f;

	figures_weights ( kept->made, *picked, state.figure, weights );

	return stock::max ( animation::animators_length ( model, kept->made, *picked, weights ), 0.001f );

}

void workshop::views_motion_rows ( shell& made, world::entity one, const animation::shelf_model& model, stock::list < motion_row >& out ) {

	animation_state& state = made.animation;
	uint64_t key = world::scene_key ( *made.doc->in, one );
	int32_t found = views_motion_clip ( made, one, model );

	out.clear ( );

	if ( found >= 0 ) {

		stock::list < float > times;

		for ( const models::model_channel& channel : model.clips [ found ].channels ) {

			int32_t row = -1;

			for ( int32_t r = 0; r < out.count ( ) && row < 0; r++ )
				if ( out [ r ].joint == channel.node )
					row = r;

			if ( row < 0 ) {

				motion_row made_row;

				made_row.joint = channel.node;
				made_row.label = channel.node >= 0 && channel.node < model.bones.joints.count ( ) ? model.bones.joints [ channel.node ].name : stock::text ( "?" );
				out.push ( stock::move ( made_row ) );
				row = out.count ( ) - 1;

			}

			views_joints_times ( model, found, channel, times );

			for ( float time : times )
				out [ row ].times.push ( time );

		}

	} else if ( state.figure.id == key && !state.figure.state.empty ( ) ) {

		const animation::shelf_machine* kept = animation::shelf_machine_find ( figures_machine ( *made.doc->in, one ) );
		const animation::machine_state* picked = kept && !kept->failed ? figures_state ( kept->made, state.figure ) : nullptr;

		if ( !picked )
			return;

		const animation::machine_state& chosen = *picked;
		float weights [ MACHINES_POINTS_MOST ] = { };
		animation::mark_table marks;
		stock::list < float > phases;

		figures_weights ( kept->made, chosen, state.figure, weights );
		animation::marks_table ( model, kept->made, chosen, marks );

		for ( int32_t p = 0; p < chosen.points.count ( ); p++ ) {

			int32_t each = animation::shelf_clip_find ( model, chosen.points [ p ].clip.get ( ) );
			motion_row made_row;

			made_row.joint = p;
			made_row.label = stock::text ( stock::writer ( ).add ( chosen.points [ p ].clip ).letter ( ' ' ).number ( static_cast < int64_t > ( stock::round ( weights [ p ] * 100.0f ) ) ).letter ( '%' ).get ( ) );

			phases.clear ( );

			for ( int32_t c = 0; each >= 0 && c < model.clips [ each ].channels.count ( ); c++ )
				for ( float time : model.clips [ each ].channels [ c ].times )
					animation::marks_phases ( marks, p, time / stock::max ( model.clips [ each ].length, 0.001f ), phases );

			for ( float phase : phases )
				made_row.times.push ( animation::marks_seconds ( marks, weights, phase ) );

			out.push ( stock::move ( made_row ) );

		}

	}

	for ( motion_row& row : out ) {

		stock::sort_stable ( row.times, [ ] ( float a, float b ) {

			return a < b;

		} );

		int32_t kept = 0;

		for ( int32_t i = 0; i < row.times.count ( ); i++ )
			if ( kept == 0 || row.times [ i ] - row.times [ kept - 1 ] > 0.0001f )
				row.times [ kept++ ] = row.times [ i ];

		row.times.cut ( kept );

	}

	if ( found >= 0 ) {

		views_joints_rest ( state.joints, model, out );
		stock::sort_stable ( out, [ ] ( const motion_row& a, const motion_row& b ) {

			return a.joint < b.joint;

		} );

		views_joints_open ( state.joints, model, found, out );

	}

}

workshop::motion_box workshop::views_motion_box ( const shell& made, float x, float y, float width, float height, float length, int32_t cues ) {

	motion_box box;

	box.x = x;
	box.y = y;
	box.width = width;
	box.height = height;
	box.time_left = x + stock::min ( MOTION_NAMES, width * 0.3f ) + made.look.space;
	box.time_right = stock::max ( box.time_left + 1.0f, x + width - MOTION_END_ROOM );
	box.cues_top = y + MOTION_RULER;
	box.rows_top = box.cues_top + static_cast < float > ( cues ) * MOTION_ROW;
	box.rows_bottom = views_curving_shown ( made ) ? box.rows_top + stock::max ( 0.0f, stock::floor ( ( y + height * ( 1.0f - ANIMATION_CURVE_SHARE ) - box.rows_top ) / MOTION_ROW ) ) * MOTION_ROW : y + height;
	box.curve_top = box.rows_bottom + made.look.space;
	box.curve_bottom = stock::max ( box.curve_top + 1.0f, y + height - made.look.space );
	box.scale = ( box.time_right - box.time_left ) / stock::max ( length, 0.001f ) * made.animation.joints.near.zoom;
	box.offset = made.animation.joints.near.offset;

	return box;

}

float workshop::views_motion_x ( const motion_box& box, float time ) {

	return box.time_left + ( time - box.offset ) * box.scale;

}

float workshop::views_motion_time ( const motion_box& box, float x ) {

	return ( x - box.time_left ) / box.scale + box.offset;

}

bool workshop::views_motion_inside ( const motion_box& box, float x ) {

	return x >= box.time_left - 0.5f && x <= box.x + box.width;

}

stock::text workshop::views_motion_fresh ( const animation::shelf_model& model ) {

	for ( int32_t i = 1; ; i++ ) {

		stock::text name = stock::writer ( ).add ( "Clip " ).number ( i ).take ( );

		if ( animation::shelf_clip_find ( model, name.get ( ) ) < 0 )
			return name;

	}

}

void workshop::views_motion_words ( const shell& made, graphics::canvas& paint, const char* words, float x, float middle, const float* color ) {

	if ( !made.font )
		return;

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;
	fonts::layout_text ( *made.font, words, stock::length ( words ), style, laid );
	graphics::canvas_text ( paint, *made.font, made.ui.face, style.size, laid, x, gui::paint_text_top ( made.ui, style.size, middle, 0.0f, laid, made.font ), color );

}

void workshop::views_motion ( shell& made ) {

	gui::context& ui = made.ui;
	world::entity one = views_motion_figure ( made );
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *made.doc->in, one ) : nullptr;
	int32_t box = gui::panel ( ui, "animation", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	views_motion_play ( made );

	bool shown = model && !model->failed;

	if ( shown ) {

		views_joints_settle ( made, one, *model );
		views_motion_bar ( made, one, *model, wanted );

	}

	if ( shown && made.animation.page == figure_page::KEYS )
		views_joints_bar ( made, one, *model, wanted );

	const gui::node* before = nullptr;
	uint64_t key = shown ? world::scene_key ( *made.doc->in, one ) : 0;
	bool rehearsed = shown && made.rehearsals [ REHEARSAL_ANIMATION ].on;
	int32_t stage = gui::row ( ui, "motion stage", made.look.space_small );

	gui::grow ( ui, stage, 1.0f );
	gui::grow ( ui, gui::column ( ui, "motion main" ), MOTION_MAIN );

	if ( shown && made.animation.page == figure_page::BODY ) {

		views_body ( made, key, *model, wanted );

	} else if ( shown && made.animation.page == figure_page::RAGDOLL ) {

		views_doll ( made, one, *model, wanted );

	} else {

		int32_t at = gui::viewport ( ui, "motion sheet", views_motion_draw, &made );

		before = gui::nodes_before ( ui, ui.nodes [ at ].id );
		gui::grow ( ui, at, 1.0f );

	}

	gui::end ( ui );

	if ( rehearsed )
		views_rehearsal ( made, REHEARSAL_ANIMATION, key, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( before )
		views_motion_input ( made, before->x, before->y, before->width, before->height );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

	views_joints_asked ( made );

}

void workshop::views_motion_bar ( shell& made, world::entity one, const animation::shelf_model& model, stock::text& wanted ) {

	gui::context& ui = made.ui;
	animation_state& state = made.animation;
	uint64_t key = world::scene_key ( *made.doc->in, one );
	bool mine = state.figure.id == key;
	int32_t bar = gui::row ( ui, "motion bar", made.look.space_small );
	stock::list < stock::text > names;
	stock::list < stock::text > lines;
	int32_t chosen = 0;
	const animation::shelf_machine* kept = animation::shelf_machine_find ( figures_machine ( *made.doc->in, one ) );

	ui.nodes [ bar ].inset = made.look.space;
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::label ( ui, naming_title ( *made.doc->in, one ).get ( ), gui::tone::TEXT_DIM );

	for ( const models::model_clip& clip : model.clips ) {

		if ( mine && state.figure.state.empty ( ) && clip.name == state.figure.clip )
			chosen = names.count ( );

		names.push ( clip.name );
		lines.push ( stock::writer ( ).add ( " clip=" ).add ( actions_quoted ( clip.name ) ).take ( ) );

	}

	for ( int32_t s = 0; kept && !kept->failed && !kept->made.layers.empty ( ) && s < kept->made.layers [ 0 ].states.count ( ); s++ ) {

		const stock::text& named = kept->made.layers [ 0 ].states [ s ].name;

		if ( mine && state.figure.layer == 0 && named == state.figure.state )
			chosen = names.count ( );

		names.push ( stock::text ( stock::writer ( ).add ( "State " ).add ( named ).get ( ) ) );
		lines.push ( stock::writer ( ).add ( " state=" ).add ( actions_quoted ( named ) ).take ( ) );

	}

	stock::text shown = names.empty ( ) ? stock::text ( "No clips" ) : names [ chosen ];

	names.push ( stock::text ( "New clip" ) );

	if ( gui::choice ( ui, "motion clip", shown.get ( ), names, chosen ) && chosen >= 0 ) {

		if ( chosen < lines.count ( ) )
			wanted = stock::text ( stock::writer ( ).add ( "animation_edit_3d id=@" ).natural ( key ).add ( lines [ chosen ] ).add ( " time=0" ).get ( ) );
		else
			state.joints.making = true;

	}

	bool playing = mine && state.figure.playing;

	if ( views_space_tool_button ( made, playing ? "Pause" : "Play", "animation_edit_3d", playing ? gui::glyph::PAUSE : gui::glyph::PLAY, playing ) )
		wanted = stock::text ( stock::writer ( ).add ( "animation_edit_3d id=@" ).natural ( key ).add ( playing ? " playing=false" : " playing=true" ).get ( ) );

	stock::writer when;

	when.fixed ( mine ? state.figure.time : 0.0f, 2 ).add ( " s / " ).fixed ( views_motion_length ( made, one, model ), 2 ).add ( " s" );
	gui::label ( ui, when.get ( ), gui::tone::TEXT_DIM, 1 );

	if ( state.page == figure_page::KEYS )
		views_cues_bar ( made, views_cues_sheet ( made, one, model ), wanted );

	gui::space ( ui, "motion gap", 1.0f );
	views_rehearsal_button ( made, REHEARSAL_ANIMATION, wanted );

	if ( views_space_tool_button ( made, "Body", "body_edit", gui::glyph::HIERARCHY, state.page == figure_page::BODY ) )
		wanted = stock::text ( state.page == figure_page::BODY ? "body_edit shown=false" : "body_edit" );

	if ( views_space_tool_button ( made, "Ragdoll", "ragdoll_edit", gui::glyph::CYLINDER, state.page == figure_page::RAGDOLL ) )
		wanted = stock::text ( state.page == figure_page::RAGDOLL ? "ragdoll_edit shown=false" : "ragdoll_edit" );

	if ( views_space_tool_button ( made, "Rest pose", "animation_preview_3d", gui::glyph::UNDO, false ) )
		wanted = stock::text ( stock::writer ( ).add ( "animation_preview_3d id=@" ).natural ( key ).get ( ) );

	gui::end ( ui );

}

void workshop::views_motion_play ( shell& made ) {

	animation_state& state = made.animation;
	double now = made.ui.pointer.time;
	double step = state.figure_clock > 0.0 ? stock::min ( now - state.figure_clock, MOTION_STEP_MOST ) : 1.0 / 60.0;

	state.figure_clock = now;

	if ( !state.figure.playing )
		return;

	world::entity one = made.doc && made.doc->in && state.figure.id ? world::scenes_find ( *made.doc->in, state.figure.id ) : world::entity ( );
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *made.doc->in, one ) : nullptr;

	if ( made.play.playing || !model || model->failed ) {

		state.figure.playing = false;

		return;

	}

	state.figure.time = stock::wrap ( state.figure.time + static_cast < float > ( step ), 0.0f, views_motion_length ( made, one, *model ) );
	views_motion_pose ( made, one, *model );

}

void workshop::views_motion_pose ( shell& made, world::entity one, const animation::shelf_model& model ) {

	animation::pose posed;
	stock::text why;
	world::world& in = *made.doc->in;

	if ( figures_preview_pose ( model, figures_machine ( in, one ), made.animation.figure, posed, why ) )
		play::characters_pose_write ( in, one, posed );

}

void workshop::views_motion_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* line = gui::style_color ( made.look, gui::tone::BORDER );
	world::entity one = views_motion_figure ( made );
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *made.doc->in, one ) : nullptr;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::PANEL ) );

	if ( !model || model->failed ) {

		views_scene_words ( made, paint, model ? model->problem.get ( ) : "Select an animated character to see its clips", x + made.look.space_large, y + made.look.space_large, dim );

		return;

	}

	const animation_state& state = made.animation;
	bool mine = state.figure.id == world::scene_key ( *made.doc->in, one );
	float length = views_motion_length ( made, one, *model );
	cue_sheet cues = views_cues_sheet ( made, one, *model );
	motion_box box = views_motion_box ( made, x, y, width, height, length, views_cues_rows ( cues ) );
	stock::list < motion_row > rows;
	const float steps [ 11 ] = { 0.01f, 0.02f, 0.05f, 0.1f, 0.25f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 30.0f };
	float label = steps [ 10 ];

	views_motion_rows ( made, one, *model, rows );

	for ( int32_t i = 10; i >= 0; i-- )
		if ( steps [ i ] * box.scale >= MOTION_LABEL_GAP )
			label = steps [ i ];

	graphics::canvas_clip_push ( paint, x, y, width, height );
	graphics::canvas_rectangle ( paint, x, y, width, MOTION_RULER, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_rectangle ( paint, x, y + MOTION_RULER - 1.0f, width, 1.0f, line );

	int32_t decimals = label >= 1.0f ? 0 : stock::abs ( label * 10.0f - stock::round ( label * 10.0f ) ) < 0.001f ? 1 : 2;

	for ( int32_t i = 0; static_cast < float > ( i ) * label <= length + 0.0001f; i++ ) {

		float at = stock::round ( views_motion_x ( box, static_cast < float > ( i ) * label ) );
		stock::writer words;

		if ( !views_motion_inside ( box, at + 0.5f ) )
			continue;

		words.fixed ( static_cast < double > ( i ) * static_cast < double > ( label ), decimals );
		graphics::canvas_rectangle ( paint, at, y + MOTION_RULER - 8.0f, 1.0f, 7.0f, dim );
		graphics::canvas_rectangle ( paint, at, box.cues_top, 1.0f, box.rows_bottom - box.cues_top, line );
		views_scene_words ( made, paint, words.get ( ), views_animation_beside ( at, x + width, words.size ( ) ), views_words_top ( made, y, MOTION_RULER - 1.0f ), dim );

	}

	views_cues_draw ( made, cues, box, paint );

	graphics::canvas_clip_push ( paint, x, box.rows_top, width, box.rows_bottom - box.rows_top );

	bool clipped = views_motion_clip ( made, one, *model ) >= 0;

	for ( int32_t r = 0; r < rows.count ( ); r++ ) {

		float top = box.rows_top + static_cast < float > ( r ) * MOTION_ROW - state.figure_scroll;
		float middle = top + MOTION_ROW * 0.5f;

		if ( top > box.rows_bottom )
			break;

		if ( top + MOTION_ROW < box.rows_top )
			continue;

		if ( r % 2 == 1 )
			graphics::canvas_rectangle ( paint, x, top, width, MOTION_ROW, gui::style_color ( made.look, gui::tone::RAISED ) );

		if ( clipped ) {

			views_joints_draw ( made, *model, box, rows [ r ], middle, paint );

			continue;

		}

		views_motion_words ( made, paint, rows [ r ].label.get ( ), x + made.look.space, middle, text );

		for ( float time : rows [ r ].times )
			if ( views_motion_inside ( box, views_motion_x ( box, time ) ) )
				views_animation_key ( paint, views_motion_x ( box, time ), middle, CLIPS_LINEAR, dim );

	}

	views_joints_box ( made, box, paint );
	graphics::canvas_clip_pop ( paint );

	if ( clipped )
		views_curving_draw ( made, one, *model, box, paint );

	if ( rows.empty ( ) )
		views_scene_words ( made, paint, "At rest: pick a clip or a state above", x + made.look.space_large, box.rows_top + made.look.space_large, dim );

	float head = stock::round ( views_motion_x ( box, mine ? state.figure.time : 0.0f ) );
	const float* mark = gui::style_color ( made.look, gui::tone::ACCENT );

	if ( views_motion_inside ( box, head + 0.5f ) ) {

		graphics::canvas_rectangle ( paint, head - 0.5f, y, 2.0f, height, mark );
		graphics::canvas_rectangle ( paint, head - 5.0f, y + 2.0f, 11.0f, MOTION_RULER - 8.0f, mark );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_motion_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	animation_state& state = made.animation;
	world::entity one = views_motion_figure ( made );
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *made.doc->in, one ) : nullptr;

	if ( made.play.playing || !model || model->failed ) {

		state.figure_scrubbing = false;

		return;

	}

	uint64_t key = world::scene_key ( *made.doc->in, one );
	float length = views_motion_length ( made, one, *model );
	cue_sheet cues = views_cues_sheet ( made, one, *model );
	motion_box box = views_motion_box ( made, x, y, width, height, length, views_cues_rows ( cues ) );
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down;
	stock::list < motion_row > rows;

	views_motion_rows ( made, one, *model, rows );
	views_joints_reveal ( made, box, rows );
	views_picking_zoom ( ui, state.joints.near, box.time_left, box.scale, length, over, ui.pointer.y < box.cues_top && ui.pointer.x >= box.time_left - MOTION_KEY );
	box = views_motion_box ( made, x, y, width, height, length, views_cues_rows ( cues ) );

	if ( over && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		state.figure_scroll -= ui.pointer.wheel * MOTION_ROW * 2.0f;
		ui.wheel_used = true;

	}

	state.figure_scroll = stock::clamp ( state.figure_scroll, 0.0f, stock::max ( 0.0f, static_cast < float > ( rows.count ( ) ) * MOTION_ROW - ( box.rows_bottom - box.rows_top ) ) );

	if ( state.figure_scrubbing && !ui.pointer.down ) {

		state.figure_scrubbing = false;
		shell_act ( made, stock::writer ( ).add ( "animation_edit_3d id=@" ).natural ( key ).add ( " time=" ).real ( state.figure.time ).get ( ) );

		return;

	}

	if ( !state.figure_scrubbing && views_cues_input ( made, cues, box, over ) )
		return;

	if ( !state.figure_scrubbing && views_joints_input ( made, one, *model, box, rows, length, over ) )
		return;

	if ( !state.figure_scrubbing && !( over && started && ui.pointer.x >= box.time_left - MOTION_KEY ) )
		return;

	if ( state.figure.id != key )
		state.figure = figures_first ( key, *model );

	state.figure_scrubbing = true;
	state.figure.playing = false;
	state.figure.time = stock::clamp ( views_motion_time ( box, ui.pointer.x ), 0.0f, length );
	views_motion_pose ( made, one, *model );

}
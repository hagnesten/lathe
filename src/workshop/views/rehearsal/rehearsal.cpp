#include "workshop/views/rehearsal/rehearsal.h"
#include "workshop/calling/calling.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/input/input.h"
#include "gpu/formats/formats.h"
#include "play/drawing/drawing.h"
#include "play/solids/solids.h"
#include "world/scenes/scenes.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_rehearsal_button ( shell& made, int32_t which, stock::text& wanted ) {

	if ( views_space_tool_button ( made, "Rehearse", "rehearse", gui::glyph::CAMERA, made.rehearsals [ which ].on ) )
		wanted = action_line ( "rehearse" ).text ( "view", which == REHEARSAL_MACHINE ? "machine" : "animation" ).text ( "shown", made.rehearsals [ which ].on ? "off" : "on" ).take ( );

}

bool workshop::views_rehearsal_beside ( const shell& made, int32_t which, float width ) {

	return !made.rehearsals [ which ].on || width >= REHEARSAL_BESIDE;

}

void workshop::views_rehearsal ( shell& made, int32_t which, uint64_t id, stock::text& wanted ) {

	gui::context& ui = made.ui;
	rehearsal& kept = made.rehearsals [ which ];
	bool machine = which == REHEARSAL_MACHINE;
	const world::world* game = made.play.playing ? made.play.in : nullptr;

	if ( !kept.on || !made.doc || !made.doc->in )
		return;

	bool there = rehearsing_follow ( kept, *made.doc->in, id );

	if ( there && game )
		rehearsing_copy ( kept, *game, world::scenes_find ( *game, id ) );
	else if ( there && !machine )
		rehearsing_copy ( kept, *made.doc->in, world::scenes_find ( *made.doc->in, id ) );
	else if ( there )
		rehearsing_run ( kept, ui.pointer.time );

	int32_t pane = gui::column ( ui, "rehearsal", made.look.space_small );

	gui::grow ( ui, pane, machine ? REHEARSAL_WIDE : 1.0f );

	int32_t at = gui::viewport ( ui, "rehearsal view", machine ? views_rehearsal_draw_machine : views_rehearsal_draw_animation, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	gui::grow ( ui, at, 1.0f );

	if ( machine && there && !game )
		views_rehearsal_bar ( made, kept, wanted );

	gui::end ( ui );

	if ( before )
		views_rehearsal_input ( made, kept, before->x, before->y, before->width, before->height );

}

void workshop::views_rehearsal_bar ( shell& made, const rehearsal& kept, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "rehearsal bar", made.look.space_small );

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( views_space_tool_button ( made, kept.playing ? "Hold" : "Play", "rehearse_play", kept.playing ? gui::glyph::PAUSE : gui::glyph::PLAY, kept.playing ) )
		wanted = action_line ( "rehearse_play" ).truth ( "playing", !kept.playing ).take ( );

	if ( views_space_tool_button ( made, "Step", "rehearse_step", gui::glyph::STEP, false ) )
		wanted = stock::text ( "rehearse_step" );

	if ( views_space_tool_button ( made, "Start over", "rehearse_restart", gui::glyph::REPLAY, false ) )
		wanted = stock::text ( "rehearse_restart" );

	gui::label ( ui, stock::writer ( ).fixed ( static_cast < double > ( kept.ticks ) * REHEARSAL_STEP, 2 ).add ( " s" ).get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

}

void workshop::views_rehearsal_input ( shell& made, rehearsal& kept, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool turning = ui.pointer.down && !ui.pointer.shift;
	bool held = ui.pointer.down || ui.pointer.panning;
	bool started = held && !kept.dragging && ( ui.pointer.panning || !ui.was_down );

	if ( over && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		kept.orbit.distance = stock::clamp ( kept.orbit.distance * static_cast < float > ( stock::pow ( static_cast < double > ( SPACE_ZOOM ), static_cast < double > ( ui.pointer.wheel ) ) ), REHEARSAL_NEAREST * 0.5f, SPACE_FARTHEST );
		ui.wheel_used = true;

	}

	if ( over && ui.pointer.twice ) {

		rehearsing_frame ( kept );

		return;

	}

	if ( kept.dragging && held ) {

		float dx = ui.pointer.x - kept.from_x;
		float dy = ui.pointer.y - kept.from_y;

		if ( turning ) {

			kept.orbit.yaw -= dx * SPACE_TURN;
			kept.orbit.pitch = stock::clamp ( kept.orbit.pitch + dy * SPACE_TURN, -SPACE_PITCH_MOST, SPACE_PITCH_MOST );

		} else {

			views_space_pan ( kept.orbit, dx, dy, height );

		}

	}

	kept.dragging = held && ( kept.dragging || ( started && over ) );
	kept.from_x = ui.pointer.x;
	kept.from_y = ui.pointer.y;

}

void workshop::views_rehearsal_draw_animation ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );

	views_rehearsal_draw ( made, made.rehearsals [ REHEARSAL_ANIMATION ], paint, x, y, width, height );

}

void workshop::views_rehearsal_draw_machine ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );

	views_rehearsal_draw ( made, made.rehearsals [ REHEARSAL_MACHINE ], paint, x, y, width, height );

}

void workshop::views_rehearsal_draw ( shell& made, rehearsal& kept, graphics::canvas& paint, float x, float y, float width, float height ) {

	graphics::scene_view& view = kept.kept.view;
	const float dark_sky [ 4 ] = { 0.15f, 0.155f, 0.165f, 1.0f };
	const float light_sky [ 4 ] = { 0.8f, 0.81f, 0.83f, 1.0f };
	double eye [ 3 ] = { };

	if ( width <= 0.0f || height <= 0.0f )
		return;

	if ( !kept.in ) {

		graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::PANEL ) );
		views_scene_words ( made, paint, kept.problem.empty ( ) ? "Select a character to rehearse" : kept.problem.get ( ), x + made.look.space_large, y + made.look.space_large, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );

		return;

	}

	graphics::canvas_scene_clear ( view );
	views_space_eye ( kept.orbit, eye );
	views_space_matrix ( kept.orbit, width / height, view.view_projection );
	view.post.smoothing = 1.0f;
	gpu::format_srgb_light ( made.dark ? dark_sky : light_sky, view.clear );

	stock::vector3d origin = { eye [ 0 ], eye [ 1 ], eye [ 2 ] };
	const double tiled [ 3 ] = { stock::wrap ( eye [ 0 ], 0.0, REHEARSAL_TILE ), eye [ 1 ], stock::wrap ( eye [ 2 ], 0.0, REHEARSAL_TILE ) };

	play::drawing_light ( *kept.in, origin, { }, view.light );
	play::solids_gather ( *kept.in, kept.kept.standing );
	view.standing = &kept.kept.standing;
	play::drawing_files_gather ( *kept.in, origin, LATHE_LAYERS_ALL, kept.kept.models, view.items );
	views_space_grid ( tiled, made.dark, false, view_grid ( ), view.lines );
	graphics::canvas_scene ( paint, view, x, y, width, height );

}

bool workshop::views_rehearsal_running ( const shell& made, const animation::machine& shown, play::character_work& out ) {

	const rehearsal& kept = made.rehearsals [ REHEARSAL_MACHINE ];

	if ( made.play.playing )
		return views_machine_live ( made, shown, out );

	if ( !kept.on || !kept.in || kept.id != made.selected || !views_machine_character ( made ) || !play::characters_work_read ( *kept.in, kept.hero, out ) )
		return false;

	if ( !animation::animators_fits ( shown, out.run ) )
		animation::animators_reset ( shown, out.run );

	return true;

}
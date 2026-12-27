#include "workshop/views/sketches/sketches.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/notes/notes.h"
#include "workshop/views/physics/physics.h"
#include "gui/paint/paint.h"
#include "play/joint_lines/joint_lines.h"
#include "play/rope_looks/rope_looks.h"
#include "play/region_lines/region_lines.h"
#include "play/zone_lines/zone_lines.h"
#include "play/reach_lines/reach_lines.h"
#include "play/enclosure_lines/enclosure_lines.h"
#include "play/surface_lines/surface_lines.h"
#include "play/moving_lines/moving_lines.h"
#include "workshop/views/aiming/aiming.h"
#include "workshop/views/measure/measure.h"
#include "workshop/choosing/choosing.h"
#include "workshop/selecting/selecting.h"
#include "play/drawing/drawing.h"
#include "play/bodies/bodies.h"
#include "play/casting/casting.h"
#include "play/ribbons/ribbons.h"
#include "play/stretching/stretching.h"
#include "play/tilewalking/tilewalking.h"
#include "play/tiling/tiling.h"
#include "play/stenciling/stenciling.h"
#include "play/trimming/trimming.h"
#include "workshop/views/palette/palette.h"
#include "play/graining/graining.h"
#include "workshop/views/pouring/pouring.h"
#include "workshop/views/reaches/reaches.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/space/space.h"
#include "workshop/views/bones/bones.h"
#include "workshop/views/lamps/lamps.h"
#include "workshop/views/molding/molding.h"
#include "workshop/views/webbing/webbing.h"
#include "workshop/views/weights/weights.h"
#include "workshop/views/contour/contour.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/resting/resting.h"
#include "workshop/overlaying/overlaying.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "gui/widgets/viewport/viewport.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "fonts/text/layout/layout.h"
#include "stock/math/scalar/scalar.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::views_scene ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* shown = shell_world ( made );

	if ( !made.scene.chosen && shown && made.doc ) {

		made.scene.space = views_space_wanted ( *shown, journal_span ( *made.doc ) );
		made.scene.chosen = true;

	}

	int32_t at = gui::viewport ( ui, "scene", made.scene.space ? views_space_draw : views_scene_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	if ( !before )
		return;

	gui::node area = *before;

	made.scene_drop.seen = true;
	made.scene_drop.x = area.x;
	made.scene_drop.y = area.y;
	made.scene_drop.width = area.width;
	made.scene_drop.height = area.height;
	views_space_modes ( made, area.x, area.y );

	if ( made.scene.space ) {

		views_space ( made, area.x, area.y, area.width, area.height );

		return;

	}

	before = &area;

	if ( made.handles.frame ) {

		double fx = 0.0;
		double fy = 0.0;

		made.handles.frame = false;

		if ( shown && made.selected && views_scene_place ( *shown, world::scenes_find ( *shown, made.selected ), fx, fy ) ) {

			made.scene.camera.x = fx;
			made.scene.camera.y = fy;

		} else {

			made.scene.camera.framed = false;

		}

	}

	if ( !made.scene.camera.framed )
		views_scene_frame ( made, before->width, before->height );

	views_scene_move ( made, before->x, before->y, before->width, before->height );

}

void workshop::views_scene_frame ( shell& made, float width, float height ) {

	const world::world* in = shell_world ( made );

	if ( !in || !made.doc || width <= 0.0f || height <= 0.0f )
		return;

	double least_x = 0.0;
	double least_y = 0.0;
	double most_x = 0.0;
	double most_y = 0.0;
	bool any = false;

	for ( int32_t index = 0; index < in->entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in->entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || !journal_holds ( *made.doc, world::scene_of ( *in, one ) ) )
			continue;

		world::placed_transform placed = play::drawing_place ( *in, one );
		double half_x = 0.5 * stock::abs ( static_cast < double > ( placed.scale.x ) );
		double half_y = 0.5 * stock::abs ( static_cast < double > ( placed.scale.y ) );

		if ( play::drawing_turn ( placed.rotation ) != 0.0f ) {

			half_x = stock::sqrt ( half_x * half_x + half_y * half_y );
			half_y = half_x;

		}

		double x = placed.position.x;
		double y = placed.position.y;

		least_x = any ? stock::min ( least_x, x - half_x ) : x - half_x;
		least_y = any ? stock::min ( least_y, y - half_y ) : y - half_y;
		most_x = any ? stock::max ( most_x, x + half_x ) : x + half_x;
		most_y = any ? stock::max ( most_y, y + half_y ) : y + half_y;
		any = true;

	}

	made.scene.camera.framed = true;

	if ( !any )
		return;

	double wide = most_x - least_x + SCENE_MARGIN * 2.0;
	double tall = most_y - least_y + SCENE_MARGIN * 2.0;

	made.scene.camera.x = ( least_x + most_x ) * 0.5;
	made.scene.camera.y = ( least_y + most_y ) * 0.5;
	made.scene.camera.scale = stock::clamp ( stock::min ( width / wide, height / tall ), SCENE_LEAST_SCALE, SCENE_FRAME_MOST );

}

void workshop::views_scene_move ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );

	if ( !in || !made.doc )
		return;

	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	float px = ui.pointer.x;
	float py = ui.pointer.y;

	made.scene.over = over;

	if ( over && ui.pointer.wheel != 0.0f && !views_palette_wheel ( made, x, y, width, height ) ) {

		double wx = 0.0;
		double wy = 0.0;

		views_scene_to_world ( made.scene.camera, x, y, width, height, px, py, wx, wy );
		made.scene.camera.scale = stock::clamp ( made.scene.camera.scale * stock::pow ( SCENE_ZOOM, static_cast < double > ( ui.pointer.wheel ) ), SCENE_LEAST_SCALE, SCENE_MOST_SCALE );
		made.scene.camera.x = wx - ( px - ( x + width * 0.5f ) ) / made.scene.camera.scale;
		made.scene.camera.y = wy + ( py - ( y + height * 0.5f ) ) / made.scene.camera.scale;

	}

	if ( ui.pointer.panning && ( over || made.scene.panning ) ) {

		if ( made.scene.panning ) {

			made.scene.camera.x -= ( px - made.scene.pan_x ) / made.scene.camera.scale;
			made.scene.camera.y += ( py - made.scene.pan_y ) / made.scene.camera.scale;

		}

		made.scene.panning = true;
		made.scene.pan_x = px;
		made.scene.pan_y = py;

	} else {

		made.scene.panning = false;

	}

	if ( made.scene.drag.id == 0 && views_aiming_flat ( made, x, y, width, height, over ) )
		return;

	if ( made.scene.drag.id == 0 && views_measure_flat ( made, x, y, width, height, over ) )
		return;

	if ( made.scene.drag.id == 0 && views_weights_input ( made, x, y, width, height ) )
		return;

	if ( made.scene.drag.id == 0 && views_molding_input ( made, x, y, width, height ) )
		return;

	if ( made.scene.drag.id == 0 && views_webbing_input ( made, x, y, width, height ) )
		return;

	if ( made.scene.drag.id == 0 && views_palette_input ( made, x, y, width, height ) )
		return;

	if ( made.scene.drag.id == 0 && views_contour_input ( made, x, y, width, height ) )
		return;

	if ( made.scene.drag.id == 0 && views_pouring_input ( made, x, y, width, height ) )
		return;

	bool started = ui.pointer.down && !ui.was_down;

	views_scene_hover ( made, *in, x, y, width, height, px, py );

	int32_t handle = started && over && made.scene.drag.id == 0 ? views_scene_grab ( made, *in, x, y, width, height, px, py ) : -1;

	int32_t axis = started && over && handle < 0 && made.scene.drag.id == 0 ? views_scene_arrow ( made, *in, x, y, width, height, px, py ) : SCENE_AXIS_BOTH;

	if ( axis != SCENE_AXIS_BOTH ) {

		double wx = 0.0;
		double wy = 0.0;

		views_scene_to_world ( made.scene.camera, x, y, width, height, px, py, wx, wy );
		views_scene_lift ( made, *in, world::scenes_find ( *in, made.selected ), axis, wx, wy );

	} else if ( handle >= 0 ) {

		made.scene.drag = scene_drag ( );
		made.scene.drag.id = made.selected;
		made.scene.drag.mode = handle;
		made.scene.drag.cursor = made.cursor;
		made.scene.drag.from_x = px;
		made.scene.drag.from_y = py;

	} else if ( started && over && made.scene.drag.id == 0 ) {

		uint64_t picked = views_scene_pick ( made, *in, x, y, width, height, px, py );
		world::entity one = picked ? world::scenes_find ( *in, picked ) : world::entity ( );

		if ( !one.valid ( ) ) {

			made.scene.band = scene_band ( );
			made.scene.band.active = true;
			made.scene.band.adding = ui.pointer.control || ui.pointer.shift;
			made.scene.band.from_x = px;
			made.scene.band.from_y = py;
			made.scene.band.to_x = px;
			made.scene.band.to_y = py;

			if ( !made.scene.band.adding )
				choosing_only ( made, 0 );

		} else if ( ui.pointer.shift ) {

			choosing_toggle ( made, picked );
			made.status = stock::text ( stock::writer ( ).number ( made.chosen.count ( ) ).add ( made.chosen.count ( ) == 1 ? " entity selected" : " entities selected" ).get ( ) );

		} else {

			if ( choosing_has ( made, picked ) )
				made.selected = picked;
			else
				choosing_only ( made, picked );

			made.status = stock::text ( stock::writer ( ).add ( "Selected " ).add ( naming_title ( *in, one ) ).get ( ) );

			double wx = 0.0;
			double wy = 0.0;

			views_scene_to_world ( made.scene.camera, x, y, width, height, px, py, wx, wy );
			views_scene_lift ( made, *in, one, SCENE_AXIS_BOTH, wx, wy );


		}

	}

	if ( made.scene.band.active ) {

		made.scene.band.to_x = px;
		made.scene.band.to_y = py;

		if ( !ui.pointer.down ) {

			views_scene_band ( made, *in, x, y, width, height );
			made.scene.band = scene_band ( );

		}

	}

	if ( made.scene.drag.id && ui.pointer.down && !made.play.playing ) {

		world::entity one = world::scenes_find ( *in, made.scene.drag.id );
		double lx = 0.0;
		double ly = 0.0;
		double lz = 0.0;
		bool far = stock::abs ( px - made.scene.drag.from_x ) + stock::abs ( py - made.scene.drag.from_y ) >= 2.0f;
		double wx = 0.0;
		double wy = 0.0;

		views_scene_to_world ( made.scene.camera, x, y, width, height, px, py, wx, wy );

		if ( made.scene.drag.axis == SCENE_AXIS_X )
			wy = made.scene.drag.from_wy;
		else if ( made.scene.drag.axis == SCENE_AXIS_Y )
			wx = made.scene.drag.from_wx;

		if ( ( made.scene.drag.moved || far ) && one.valid ( ) && made.scene.drag.mode != SCENE_MOVE ) {

			views_scene_drag ( made, *in, one, wx, wy, ui.pointer.control );

		} else if ( ( made.scene.drag.moved || far ) && one.valid ( ) && views_scene_local ( *in, one, lx, ly, lz ) ) {

			double nx = 0.0;
			double ny = 0.0;

			views_scene_local_from ( *in, one, wx + made.scene.drag.grab_x, wy + made.scene.drag.grab_y, nx, ny );
			nx = ui.pointer.control ? views_scene_snap ( nx, views_scene_step ( made.scene.camera.scale ) ) : stock::round ( nx * 1000.0 ) / 1000.0;
			ny = ui.pointer.control ? views_scene_snap ( ny, views_scene_step ( made.scene.camera.scale ) ) : stock::round ( ny * 1000.0 ) / 1000.0;

			if ( !made.scene.drag.moved ) {

				if ( made.at )
					resting_settle ( *made.at );

				journal_begin ( *made.doc, made.scene.drag.others.empty ( ) ? "Move entity" : "Move entities", made.at ? made.at->actor.get ( ) : "" );
				made.scene.drag.moved = true;

			}

			views_scene_spot_write ( made, *in, one, nx, ny, lz );

			for ( int32_t k = 0; k < made.scene.drag.others.count ( ); k++ ) {

				world::entity other = world::scenes_find ( *in, made.scene.drag.others [ k ] );
				double ox = 0.0;
				double oy = 0.0;
				double oz = 0.0;

				if ( !other.valid ( ) || !views_scene_local ( *in, other, ox, oy, oz ) )
					continue;

				double tx = made.scene.drag.starts [ k * 2 ] + wx - made.scene.drag.from_wx;
				double ty = made.scene.drag.starts [ k * 2 + 1 ] + wy - made.scene.drag.from_wy;

				views_scene_local_from ( *in, other, tx, ty, ox, oy );
				ox = ui.pointer.control ? views_scene_snap ( ox, views_scene_step ( made.scene.camera.scale ) ) : stock::round ( ox * 1000.0 ) / 1000.0;
				oy = ui.pointer.control ? views_scene_snap ( oy, views_scene_step ( made.scene.camera.scale ) ) : stock::round ( oy * 1000.0 ) / 1000.0;

				views_scene_spot_write ( made, *in, other, ox, oy, oz );

			}

		}

	}

	if ( made.scene.drag.id && !ui.pointer.down ) {

		world::entity moved = world::scenes_find ( *in, made.scene.drag.id );

		const char* done = made.scene.drag.mode == SCENE_TURN ? "turned " : made.scene.drag.mode == SCENE_SIZE ? "sized " : "moved ";
		stock::text unkeyed;

		if ( made.scene.drag.moved && made.animation.recording && made.at ) {

			const uint32_t place [ 2 ] = { CHANNELS_X, CHANNELS_Y };
			const uint32_t turn [ 1 ] = { CHANNELS_ANGLE };
			const uint32_t size [ 2 ] = { CHANNELS_SCALE_X, CHANNELS_SCALE_Y };
			const uint32_t* channels = made.scene.drag.mode == SCENE_TURN ? turn : made.scene.drag.mode == SCENE_SIZE ? size : place;

			if ( !keyframes_capture ( *made.at, made.scene.drag.id, channels, made.scene.drag.mode == SCENE_TURN ? 1 : 2, unkeyed ) && unkeyed.empty ( ) )
				unkeyed = stock::text ( "the clip could not be read" );

		}

		bool ended = made.scene.drag.moved && journal_end ( *made.doc );

		if ( made.scene.drag.moved && made.at )
			resting_resume ( *made.at );

		if ( ended && moved.valid ( ) && !unkeyed.empty ( ) ) {

			made.status = stock::text ( stock::writer ( ).add ( done ).add ( naming_title ( *in, moved ) ).add ( ", but no key was written: " ).add ( unkeyed ).get ( ) );
			made.status_wrong = true;

		} else if ( ended && moved.valid ( ) ) {

			shell_say ( made, stock::text ( stock::writer ( ).add ( done ).add ( naming_title ( *in, moved ) ).get ( ) ).get ( ) );

		}

		made.scene.drag = scene_drag ( );

	}

}

void workshop::views_scene_band ( shell& made, const world::world& in, float x, float y, float width, float height ) {

	float left = stock::min ( made.scene.band.from_x, made.scene.band.to_x );
	float right = stock::max ( made.scene.band.from_x, made.scene.band.to_x );
	float top = stock::min ( made.scene.band.from_y, made.scene.band.to_y );
	float bottom = stock::max ( made.scene.band.from_y, made.scene.band.to_y );

	if ( right - left < SCENE_BAND_LEAST && bottom - top < SCENE_BAND_LEAST )
		return;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		float sx = 0.0f;
		float sy = 0.0f;

		if ( !one.valid ( ) || !made.doc || !journal_holds ( *made.doc, world::scene_of ( in, one ) ) || !hiding_pickable ( made.hiding, in, one ) )
			continue;

		world::placed_transform placed = play::drawing_place ( in, one );

		views_scene_to_screen ( made.scene.camera, x, y, width, height, placed.position.x, placed.position.y, sx, sy );

		if ( sx >= left && sx <= right && sy >= top && sy <= bottom )
			choosing_add ( made, world::scene_key ( in, one ) );

	}

	made.status = stock::text ( stock::writer ( ).number ( made.chosen.count ( ) ).add ( made.chosen.count ( ) == 1 ? " entity selected" : " entities selected" ).get ( ) );

}

void workshop::views_scene_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	world::world* in = shell_world ( made );

	views_scene_grid ( made, paint, x, y, width, height );

	if ( !in || !made.doc )
		return;

	stock::list < play::drawing_item > items;
	stock::list < world::entity > picked;
	scene_cuts cuts;
	world::entity chosen;

	views_scene_order ( made, *in, items );

	views_scene_stencils ( made, *in, items, paint, x, y, width, height, cuts );

	for ( const play::drawing_item& item : items ) {

		bool shown = true;

		if ( !made.handles.cuts || !play::stenciling_read ( *in, item.one, shown ) || shown ) {

			views_scene_cut ( *in, item.one, cuts, cuts.stencils.count ( ), paint );
			views_scene_art ( made, *in, item.one, paint, x, y, width, height );
			graphics::canvas_cut_by ( paint, -1, false, 0.0f );

		}

		views_scene_entity ( made, *in, item.one, paint, x, y, width, height, false );

		if ( made.selected && item.key == made.selected )
			chosen = item.one;
		else if ( choosing_has ( made, item.key ) )
			picked.push ( item.one );

	}

	views_scene_ropes ( made, *in, paint, x, y, width, height );
	views_bones_overlay ( made, *in, items, paint, x, y, width, height );

	for ( world::entity one : picked )
		views_scene_entity ( made, *in, one, paint, x, y, width, height, true );

	if ( chosen.valid ( ) ) {

		views_lamps_draw ( made, *in, chosen, paint, x, y, width, height );
		views_reaches_draw ( made, *in, chosen, paint, x, y, width, height );
		views_scene_entity ( made, *in, chosen, paint, x, y, width, height, true );
		views_scene_collider ( made, *in, chosen, paint, x, y, width, height );
		views_contour_draw ( made, *in, paint, x, y, width, height );

	}

	views_physics_draw_flat ( made, *in, paint, x, y, width, height );

	if ( made.play.playing )
		views_sketches_flat ( made, paint, x, y, width, height );

	if ( made.scene.band.active ) {

		float left = stock::min ( made.scene.band.from_x, made.scene.band.to_x );
		float top = stock::min ( made.scene.band.from_y, made.scene.band.to_y );
		float wide = stock::abs ( made.scene.band.to_x - made.scene.band.from_x );
		float tall = stock::abs ( made.scene.band.to_y - made.scene.band.from_y );
		const float* accent = gui::style_color ( made.look, gui::tone::MARK );
		float soft [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], SCENE_BAND_FILL };

		graphics::canvas_rounded ( paint, left, top, wide, tall, 0.0f, soft );
		graphics::canvas_frame ( paint, left, top, wide, tall, 0.0f, 1.0f, accent );

	}

	views_palette_draw ( made, *in, paint, x, y, width, height );
	views_pouring_draw ( made, *in, paint, x, y, width, height );
	views_weights_draw ( made, *in, paint, x, y, width, height );
	views_molding_draw ( made, *in, paint, x, y, width, height );
	views_webbing_draw ( made, *in, paint, x, y, width, height );
	views_notes_draw ( made, *in, paint, x, y, width, height );
	views_measure_draw ( made, paint, x, y, width, height );
	views_aiming_draw ( made, paint, x, y, width, height );

	if ( made.profiling.overlay_scene )
		overlaying_draw ( made, paint, x + width - OVERLAYING_MARGIN, y + made.look.control_height + made.look.space * 2.0f );

}

void workshop::views_scene_ropes ( const shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	stock::list < lathe::shape > ropes;

	play::rope_looks_flat ( in, views_scene_view_frame ( made, x, y, width, height ), ropes );

	for ( const lathe::shape& piece : ropes ) {

		graphics::shape drawn;

		drawn.kind = piece.kind == lathe::shape_kind::ELLIPSE ? graphics::shape_kind::ELLIPSE : graphics::shape_kind::BOX;
		drawn.angle = piece.angle;
		stock::bytes_copy ( drawn.center, piece.center, sizeof ( drawn.center ) );
		stock::bytes_copy ( drawn.size, piece.size, sizeof ( drawn.size ) );
		stock::bytes_copy ( drawn.color, piece.color, sizeof ( drawn.color ) );
		graphics::canvas_shape ( paint, drawn );

	}

}

void workshop::views_scene_collider ( const shell& made, world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height ) {

	const float colors [ 11 ] [ 4 ] = { { 0.36f, 0.86f, 0.46f, 0.95f }, { 0.36f, 0.74f, 0.98f, 0.95f }, { 0.36f, 0.74f, 0.98f, 0.95f }, { 0.36f, 0.74f, 0.98f, 0.95f }, { 0.36f, 0.86f, 0.46f, 0.95f }, { 0.36f, 0.86f, 0.46f, 0.95f }, { 0.36f, 0.74f, 0.98f, 0.95f }, { 0.36f, 0.74f, 0.98f, 0.95f }, { 0.98f, 0.82f, 0.3f, 0.95f }, { 0.96f, 0.62f, 0.28f, 0.95f }, { 0.36f, 0.74f, 0.98f, 0.95f } };
	stock::list < stock::vector3d > outline;

	for ( int32_t pass = 0; pass < 11; pass++ ) {

		if ( !( pass == 0 ? play::bodies_collider_lines ( in, one, outline ) : pass == 1 ? play::joint_lines ( in, one, true, outline ) : pass == 2 ? play::zone_lines ( in, one, true, outline ) : pass == 3 ? play::surface_lines ( in, one, true, outline ) : pass == 4 ? play::rope_looks_lines ( in, one, true, outline ) : pass == 5 ? play::moving_lines ( in, one, outline ) : pass == 6 ? play::enclosure_lines ( in, one, true, outline ) : pass == 7 ? play::reach_lines ( in, one, true, outline ) : pass == 8 ? play::tilewalking_lines ( in, one, outline ) : pass == 9 ? play::casting_lines ( in, one, outline ) : play::region_lines ( in, one, true, outline ) ) )
			continue;

		for ( int32_t i = 0; i + 1 < outline.count ( ); i += 2 ) {

			float ax = 0.0f;
			float ay = 0.0f;
			float bx = 0.0f;
			float by = 0.0f;

			views_scene_to_screen ( made.scene.camera, x, y, width, height, outline [ i ].x, outline [ i ].y, ax, ay );
			views_scene_to_screen ( made.scene.camera, x, y, width, height, outline [ i + 1 ].x, outline [ i + 1 ].y, bx, by );
			graphics::canvas_line ( paint, ax, ay, bx, by, 1.0f, colors [ pass ] );

		}

	}

}

play::drawing_frame workshop::views_scene_view_frame ( const shell& made, float x, float y, float width, float height ) {

	play::drawing_frame frame;

	frame.x = made.scene.camera.x;
	frame.y = made.scene.camera.y;
	frame.scale = static_cast < float > ( made.scene.camera.scale );
	frame.left = x;
	frame.top = y;
	frame.width = width;
	frame.height = height;

	return frame;

}

void workshop::views_scene_stencils ( const shell& made, const world::world& in, const stock::list < play::drawing_item >& items, graphics::canvas& paint, float x, float y, float width, float height, scene_cuts& out ) {

	int32_t most = made.at && made.at->game ? made.at->game->time.stencils : STENCILING_MOST;
	stock::list < world::entity > path;

	if ( !made.handles.cuts )
		return;

	for ( const play::drawing_item& item : items ) {

		play::stenciling_by cut = play::stenciling_of ( in, item.one );

		if ( cut.stencil.valid ( ) )
			play::stenciling_add ( in, cut.stencil, path, out.stencils );

	}

	for ( int32_t i = 0; i < out.stencils.count ( ); i++ ) {

		int32_t place = -1;

		views_scene_cut ( in, out.stencils [ i ], out, i, paint );

		if ( i < most && graphics::canvas_stencil_open ( paint ) ) {

			views_scene_art ( made, in, out.stencils [ i ], paint, x, y, width, height );
			place = graphics::canvas_stencil_close ( paint );

		}

		out.places.push ( place );

	}

	graphics::canvas_cut_by ( paint, -1, false, 0.0f );

}

void workshop::views_scene_cut ( const world::world& in, world::entity one, const scene_cuts& cuts, int32_t below, graphics::canvas& paint ) {

	play::stenciling_by cut = play::stenciling_of ( in, one );
	int32_t at = cut.stencil.valid ( ) ? cuts.stencils.find ( cut.stencil ) : -1;

	graphics::canvas_cut_by ( paint, at >= 0 && at < below ? cuts.places [ at ] : -1, cut.outside, at >= 0 ? play::stenciling_edge ( in, cut.stencil ) : 0.0f );

}

void workshop::views_scene_art ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height ) {

	world::placed_transform placed = play::drawing_place ( in, one );
	lathe::shape_2d look;
	graphics::coat_wish wish;

	graphics::canvas_coat ( paint, play::drawing_coat_of ( in, one, placed, views_scene_view_frame ( made, x, y, width, height ), wish ) ? &wish : nullptr );

	if ( views_bones_art ( made, in, one, paint, x, y, width, height ) ) {

		graphics::canvas_coat ( paint, nullptr );

		return;

	}

	if ( world::cells_read ( in, one, in.types.shape_2d, look ) ) {

		graphics::shape filled;

		stock::bytes_copy ( filled.color, &look.color, sizeof ( look.color ) );
		filled.kind = look.kind == lathe::SHAPE_2D_CIRCLE ? graphics::shape_kind::ELLIPSE : graphics::shape_kind::BOX;
		views_scene_to_screen ( made.scene.camera, x, y, width, height, placed.position.x, placed.position.y, filled.center [ 0 ], filled.center [ 1 ] );
		filled.size [ 0 ] = static_cast < float > ( made.scene.camera.scale ) * stock::abs ( placed.scale.x );
		filled.size [ 1 ] = static_cast < float > ( made.scene.camera.scale ) * stock::abs ( placed.scale.y );
		filled.angle = -play::drawing_turn ( placed.rotation );
		graphics::canvas_shape ( paint, filled );

	}

	views_scene_pictures ( made, in, one, placed, paint, x, y, width, height );
	graphics::canvas_coat ( paint, nullptr );

}

void workshop::views_scene_pictures ( const shell& made, const world::world& in, world::entity one, const world::placed_transform& placed, graphics::canvas& paint, float x, float y, float width, float height ) {

	play::drawing_frame frame = views_scene_view_frame ( made, x, y, width, height );

	if ( in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d ) ) {

		play::drawing_item item;
		stock::list < code::module_picture > pieces;

		item.one = one;
		item.placed = placed;
		play::stretching_pictures ( in, item, frame, pieces );

		for ( const code::module_picture& picture : pieces )
			graphics::canvas_game_picture ( paint, stock::text ( picture.path ), picture.center, picture.size, picture.angle, picture.window, picture.color, picture.flip_x, picture.flip_y, picture.crisp, picture.normals );

	}

	play::ribbon_mesh fill;
	play::ribbon_mesh edge;
	play::drawing_item laid;

	laid.one = one;
	laid.placed = placed;

	play::ribbons_meshes ( in, laid, frame, fill, edge );

	const play::ribbon_mesh* meshes [ 2 ] = { &fill, &edge };

	for ( const play::ribbon_mesh* mesh : meshes )
		if ( mesh->shown.count >= 3 )
			graphics::canvas_game_mesh ( paint, stock::text ( mesh->shown.path ), mesh->shown.points, mesh->shown.corners, mesh->shown.count, mesh->shown.color, mesh->shown.crisp );

	code::module_picture field;

	if ( play::graining_picture ( in, one, placed, frame, field ) ) {

		graphics::canvas_picture_feed ( paint, stock::text ( field.path ), field.width, field.height, field.pixels, field.version );
		graphics::canvas_game_picture ( paint, stock::text ( field.path ), field.center, field.size, field.angle, field.window, field.color, field.flip_x, field.flip_y, field.crisp );

	}

	stock::list < code::module_picture > cells;

	play::tiling_pictures ( in, one, placed, frame, cells );

	if ( cells.empty ( ) )
		return;

	stock::text path ( cells [ 0 ].path );

	for ( const code::module_picture& cell : cells )
		graphics::canvas_game_picture ( paint, path, cell.center, cell.size, cell.angle, cell.window, cell.color, cell.flip_x, cell.flip_y, cell.crisp );

}

void workshop::views_scene_map_bounds ( const shell& made, const world::world& in, world::entity one, const world::placed_transform& placed, graphics::canvas& paint, float x, float y, float width, float height, const float* color ) {

	play::tiling_map map;
	play::graining_map field;
	bool tiled = play::tiling_read ( in, one, map ) && map.width > 0 && map.height > 0;

	if ( !tiled && !play::graining_read ( in, one, field ) )
		return;

	const float corners [ 4 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
	float points [ 4 ] [ 2 ] = { };
	play::tiling_solid whole;

	if ( tiled )
		play::tiling_bounds ( map, whole );

	for ( int32_t c = 0; c < 4; c++ ) {

		double wx = 0.0;
		double wy = 0.0;

		if ( tiled )
			play::tiling_place ( placed, whole.x + whole.corners [ c ].x, whole.y + whole.corners [ c ].y, wx, wy );
		else
			play::graining_place_of ( field, placed, corners [ c ] [ 0 ] * field.width, corners [ c ] [ 1 ] * field.height, wx, wy );

		views_scene_to_screen ( made.scene.camera, x, y, width, height, wx, wy, points [ c ] [ 0 ], points [ c ] [ 1 ] );

	}

	for ( int32_t c = 0; c < 4; c++ )
		graphics::canvas_line ( paint, points [ c ] [ 0 ], points [ c ] [ 1 ], points [ ( c + 1 ) % 4 ] [ 0 ], points [ ( c + 1 ) % 4 ] [ 1 ], 1.0f, color );

}

void workshop::views_scene_order ( const shell& made, const world::world& in, stock::list < play::drawing_item >& out ) {

	out.clear ( );

	if ( !made.doc )
		return;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || !journal_holds ( *made.doc, world::scene_of ( in, one ) ) || hiding_hidden ( made.hiding, in, one ) )
			continue;

		out.push ( play::drawing_item_of ( in, one ) );

	}

	stock::sort_stable ( out, [ ] ( const play::drawing_item& a, const play::drawing_item& b ) {

		return play::depths_compare ( a.depth, b.depth ) < 0;

	} );

}

void workshop::views_scene_grid ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height ) {

	double step = views_scene_step ( made.scene.camera.scale );
	double left = 0.0;
	double top = 0.0;
	double right = 0.0;
	double bottom = 0.0;
	const float* minor = gui::style_color ( made.look, gui::tone::RAISED );
	const float* major = gui::style_color ( made.look, gui::tone::BORDER );
	const float* axis = gui::style_color ( made.look, gui::tone::MARK );
	float faint [ 4 ] = { axis [ 0 ], axis [ 1 ], axis [ 2 ], 0.55f };

	views_scene_to_world ( made.scene.camera, x, y, width, height, x, y, left, top );
	views_scene_to_world ( made.scene.camera, x, y, width, height, x + width, y + height, right, bottom );

	stock::list < double > across;
	stock::list < double > down;

	views_scene_grid_lines ( left, right, step, static_cast < int32_t > ( width / SCENE_GRID_LEAST ) + 2, across );
	views_scene_grid_lines ( bottom, top, step, static_cast < int32_t > ( height / SCENE_GRID_LEAST ) + 2, down );

	for ( double line : across ) {

		float sx = 0.0f;
		float sy = 0.0f;

		views_scene_to_screen ( made.scene.camera, x, y, width, height, line * step, 0.0, sx, sy );
		graphics::canvas_rectangle ( paint, stock::round ( sx ), y, 1.0f, height, line == 0.0 ? faint : stock::floor ( line / 5.0 ) * 5.0 == line ? major : minor );

	}

	for ( double line : down ) {

		float sx = 0.0f;
		float sy = 0.0f;

		views_scene_to_screen ( made.scene.camera, x, y, width, height, 0.0, line * step, sx, sy );
		graphics::canvas_rectangle ( paint, x, stock::round ( sy ), width, 1.0f, line == 0.0 ? faint : stock::floor ( line / 5.0 ) * 5.0 == line ? major : minor );

	}

}

void workshop::views_scene_grid_lines ( double from, double to, double step, int32_t most, stock::list < double >& out ) {

	out.clear ( );

	if ( !( step > 0.0 ) || !( from <= to ) || from - from != 0.0 || to - to != 0.0 )
		return;

	double first = stock::floor ( from / step );

	for ( int32_t i = 0; i < most; i++ ) {

		double line = first + static_cast < double > ( i );

		if ( line * step > to || ( !out.empty ( ) && line == out.back ( ) ) )
			return;

		out.push ( line );

	}

}

void workshop::views_scene_entity ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height, bool over ) {

	if ( views_bones_entity ( made, in, one, paint, x, y, width, height, over ) )
		return;

	float sx = 0.0f;
	float sy = 0.0f;
	bool chosen = over && choosing_has ( made, world::scene_key ( in, one ) );
	world::placed_transform placed = play::drawing_place ( in, one );
	float angle = play::drawing_turn ( placed.rotation );

	views_scene_to_screen ( made.scene.camera, x, y, width, height, placed.position.x, placed.position.y, sx, sy );

	const float* color = gui::style_color ( made.look, chosen ? gui::tone::MARK : gui::tone::TEXT_DIM );
	float half [ 2 ];
	float middle [ 2 ];

	views_scene_extent ( in, one, half, middle );

	float size_x = static_cast < float > ( made.scene.camera.scale ) * stock::abs ( placed.scale.x );
	float size_y = static_cast < float > ( made.scene.camera.scale ) * stock::abs ( placed.scale.y );
	float across = size_x * half [ 0 ];
	float up = size_y * half [ 1 ];
	bool pictured = views_scene_pictured ( in, one );
	bool pointed = !over && made.scene.hover && world::scene_key ( in, one ) == made.scene.hover;
	const uint8_t* look = in.types.shape_2d >= 0 ? world::world_read ( in, one, in.types.shape_2d ) : nullptr;

	if ( !over )
		views_scene_map_bounds ( made, in, one, placed, paint, x, y, width, height, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );

	float turn_cos = stock::cos ( angle );
	float turn_sin = stock::sin ( angle );
	const float corners [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
	float points [ 4 ] [ 2 ];

	for ( int32_t c = 0; c < 4; c++ ) {

		float cx = corners [ c ] [ 0 ] * across + middle [ 0 ] * size_x;
		float cy = corners [ c ] [ 1 ] * up + middle [ 1 ] * size_y;

		points [ c ] [ 0 ] = sx + cx * turn_cos - cy * turn_sin;
		points [ c ] [ 1 ] = sy - ( cx * turn_sin + cy * turn_cos );

	}

	if ( pointed )
		color = gui::style_color ( made.look, gui::tone::MARK );

	for ( int32_t c = 0; c < 4 && ( chosen || pointed || !pictured ); c++ )
		graphics::canvas_line ( paint, points [ c ] [ 0 ], points [ c ] [ 1 ], points [ ( c + 1 ) % 4 ] [ 0 ], points [ ( c + 1 ) % 4 ] [ 1 ], chosen ? 2.0f : 1.0f, color );

	if ( !look && !pictured )
		graphics::canvas_rectangle ( paint, stock::round ( sx - SCENE_MARK * 0.5f ), stock::round ( sy - SCENE_MARK * 0.5f ), SCENE_MARK, SCENE_MARK, color );

	if ( chosen && !made.play.playing && world::scene_key ( in, one ) == made.selected ) {

		float handles [ 8 ];
		float turn_x = 0.0f;
		float turn_y = 0.0f;

		views_scene_handles ( made, in, one, x, y, width, height, handles, turn_x, turn_y );
		graphics::canvas_line ( paint, turn_x + turn_sin * SCENE_HANDLE_REACH, turn_y + turn_cos * SCENE_HANDLE_REACH, turn_x, turn_y, 1.0f, color );
		graphics::canvas_circle ( paint, turn_x, turn_y, SCENE_HANDLE * 0.75f, color );

		for ( int32_t c = 0; c < 4 && stock::max ( across, up ) * 2.0f >= SCENE_CORNERS_LEAST; c++ )
			graphics::canvas_rectangle ( paint, stock::round ( handles [ c * 2 ] - SCENE_HANDLE * 0.5f ), stock::round ( handles [ c * 2 + 1 ] - SCENE_HANDLE * 0.5f ), SCENE_HANDLE, SCENE_HANDLE, color );

		views_scene_arrows ( made, paint, sx, sy );

	}

	if ( !chosen )
		return;

	float reach = 0.0f;
	float least = points [ 0 ] [ 1 ];
	float most = points [ 0 ] [ 1 ];

	for ( int32_t c = 0; c < 4; c++ ) {

		reach = stock::max ( reach, points [ c ] [ 0 ] - sx );
		least = stock::min ( least, points [ c ] [ 1 ] );
		most = stock::max ( most, points [ c ] [ 1 ] );

	}

	least = stock::max ( least, y );
	most = stock::min ( most, y + height );

	if ( !made.play.playing && world::scene_key ( in, one ) == made.selected )
		reach = stock::max ( reach, SCENE_ARROW + SCENE_ARROW_HEAD );

	if ( sx - reach < x + width && least <= most )
		views_scene_tag ( made, paint, naming_title ( in, one ).get ( ), sx + stock::max ( reach, SCENE_MARK * 0.5f ) + made.look.space, ( least + most ) * 0.5f, x + width );

}

bool workshop::views_scene_local ( const world::world& in, world::entity one, double& x, double& y, double& z ) {

	if ( !one.valid ( ) )
		return false;

	double value [ 3 ] = { 0.0, 0.0, 0.0 };

	if ( world::world_has ( in, one, in.types.position ) )
		stock::bytes_copy ( value, world::world_read ( in, one, in.types.position ), 24 );

	if ( world::world_has ( in, one, in.types.position_2d ) )
		stock::bytes_copy ( value, world::world_read ( in, one, in.types.position_2d ), 16 );

	x = value [ 0 ];
	y = value [ 1 ];
	z = value [ 2 ];

	return true;

}

bool workshop::views_scene_place ( const world::world& in, world::entity one, double& x, double& y ) {

	if ( !one.valid ( ) )
		return false;

	world::placed_transform placed = play::drawing_place ( in, one );

	x = placed.position.x;
	y = placed.position.y;

	return true;

}

void workshop::views_scene_local_from ( const world::world& in, world::entity one, double wx, double wy, double& lx, double& ly ) {

	world::entity above = world::hierarchy_parent ( in, one );

	if ( !above.valid ( ) ) {

		lx = wx;
		ly = wy;

		return;

	}

	world::placed_transform parent = play::drawing_place ( in, above );
	double turn = -static_cast < double > ( play::drawing_turn ( parent.rotation ) );
	double dx = wx - parent.position.x;
	double dy = wy - parent.position.y;
	double rx = dx * stock::cos ( turn ) - dy * stock::sin ( turn );
	double ry = dx * stock::sin ( turn ) + dy * stock::cos ( turn );

	lx = parent.scale.x != 0.0f ? rx / parent.scale.x : rx;
	ly = parent.scale.y != 0.0f ? ry / parent.scale.y : ry;

}

void workshop::views_scene_to_screen ( const scene_camera& camera, float x, float y, float width, float height, double wx, double wy, float& sx, float& sy ) {

	sx = static_cast < float > ( x + width * 0.5 + ( wx - camera.x ) * camera.scale );
	sy = static_cast < float > ( y + height * 0.5 - ( wy - camera.y ) * camera.scale );

}

void workshop::views_scene_to_world ( const scene_camera& camera, float x, float y, float width, float height, float sx, float sy, double& wx, double& wy ) {

	wx = camera.x + ( static_cast < double > ( sx ) - ( x + width * 0.5 ) ) / camera.scale;
	wy = camera.y - ( static_cast < double > ( sy ) - ( y + height * 0.5 ) ) / camera.scale;

}

uint64_t workshop::views_scene_pick ( const shell& made, const world::world& in, float x, float y, float width, float height, float px, float py ) {

	stock::list < play::drawing_item > items;

	uint64_t noted = views_notes_pick ( made, in, x, y, width, height, px, py );

	if ( noted )
		return noted;

	play::drawing_frame frame = views_scene_view_frame ( made, x, y, width, height );

	views_scene_order ( made, in, items );

	for ( int32_t i = items.count ( ) - 1; i >= 0; i-- ) {

		if ( !hiding_pickable ( made.hiding, in, items [ i ].one ) || ( made.handles.cuts && !play::trimming_shows ( in, items [ i ].one, frame, { px, py } ) ) )
			continue;

		int32_t special = views_bones_hit ( made, in, items [ i ].one, x, y, width, height, px, py );

		if ( special == 1 )
			return items [ i ].key;

		if ( special < 0 && ( views_scene_hit ( made, in, items [ i ], x, y, width, height, px, py ) || views_scene_map_hit ( made, in, items [ i ], x, y, width, height, px, py ) ) )
			return items [ i ].key;

	}

	return 0;

}

bool workshop::views_scene_map_hit ( const shell& made, const world::world& in, const play::drawing_item& item, float x, float y, float width, float height, float px, float py ) {

	play::tiling_map map;
	double wx = 0.0;
	double wy = 0.0;
	int32_t cx = 0;
	int32_t cy = 0;
	play::graining_map field;
	double fx = 0.0;
	double fy = 0.0;

	views_scene_to_world ( made.scene.camera, x, y, width, height, px, py, wx, wy );

	if ( play::tiling_read ( in, item.one, map ) )
		return play::tiling_cell_of ( map, item.placed, wx, wy, cx, cy );

	return play::graining_read ( in, item.one, field ) && play::graining_cell_of ( field, item.placed, wx, wy, fx, fy ) && fx >= 0.0 && fy >= 0.0 && fx < field.width && fy < field.height;

}

bool workshop::views_scene_hit ( const shell& made, const world::world& in, const play::drawing_item& item, float x, float y, float width, float height, float px, float py ) {

	float sx = 0.0f;
	float sy = 0.0f;
	float angle = play::drawing_turn ( item.placed.rotation );

	views_scene_to_screen ( made.scene.camera, x, y, width, height, item.placed.position.x, item.placed.position.y, sx, sy );

	float dx = px - sx;
	float dy = sy - py;
	float along = dx * stock::cos ( angle ) + dy * stock::sin ( angle );
	float across = dy * stock::cos ( angle ) - dx * stock::sin ( angle );
	float half [ 2 ];
	float middle [ 2 ];

	views_scene_extent ( in, item.one, half, middle );

	float size_x = static_cast < float > ( made.scene.camera.scale ) * stock::abs ( item.placed.scale.x );
	float size_y = static_cast < float > ( made.scene.camera.scale ) * stock::abs ( item.placed.scale.y );

	return stock::abs ( along - middle [ 0 ] * size_x ) <= stock::max ( SCENE_PICK * 0.5f, size_x * half [ 0 ] ) && stock::abs ( across - middle [ 1 ] * size_y ) <= stock::max ( SCENE_PICK * 0.5f, size_y * half [ 1 ] );

}

bool workshop::views_scene_pictured ( const world::world& in, world::entity one ) {

	play::tiling_map map;

	return ( in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d ) ) || ( in.types.ribbon_2d >= 0 && world::world_has ( in, one, in.types.ribbon_2d ) ) || play::tiling_read ( in, one, map );

}

bool workshop::views_scene_ribboned ( const world::world& in, world::entity one, float* half, float* middle ) {

	lathe::outline_2d outline;

	if ( in.types.ribbon_2d < 0 || !world::world_has ( in, one, in.types.ribbon_2d ) || !world::cells_read ( in, one, in.types.outline_2d, outline ) || !outline.count )
		return false;

	world::placed_transform placed = play::drawing_place ( in, one );
	lathe::vector2 least = outline.points [ 0 ];
	lathe::vector2 most = outline.points [ 0 ];

	for ( uint32_t i = 1; i < stock::min < uint32_t > ( outline.count, LATHE_OUTLINE_POINTS ); i++ ) {

		least.x = stock::min ( least.x, outline.points [ i ].x );
		least.y = stock::min ( least.y, outline.points [ i ].y );
		most.x = stock::max ( most.x, outline.points [ i ].x );
		most.y = stock::max ( most.y, outline.points [ i ].y );

	}

	half [ 0 ] = ( most.x - least.x ) * 0.5f;
	half [ 1 ] = ( most.y - least.y ) * 0.5f;
	middle [ 0 ] = ( least.x + most.x ) * ( placed.scale.x < 0.0f ? -0.5f : 0.5f );
	middle [ 1 ] = ( least.y + most.y ) * ( placed.scale.y < 0.0f ? -0.5f : 0.5f );

	return true;

}

void workshop::views_scene_extent ( const world::world& in, world::entity one, float* half, float* middle ) {

	const uint8_t* cell = in.types.sprite_2d >= 0 ? world::world_read ( in, one, in.types.sprite_2d ) : nullptr;

	half [ 0 ] = 0.5f;
	half [ 1 ] = 0.5f;
	middle [ 0 ] = 0.0f;
	middle [ 1 ] = 0.0f;

	if ( views_scene_ribboned ( in, one, half, middle ) || !cell || ( in.types.shape_2d >= 0 && world::world_has ( in, one, in.types.shape_2d ) ) )
		return;

	lathe::sprite_2d look;

	stock::bytes_copy ( &look, cell, sizeof ( look ) );
	half [ 0 ] = stock::max ( 0.01f, stock::abs ( look.size.x ) * 0.5f );
	half [ 1 ] = stock::max ( 0.01f, stock::abs ( look.size.y ) * 0.5f );
	middle [ 0 ] = ( 0.5f - look.pivot.x ) * half [ 0 ] * 2.0f;
	middle [ 1 ] = ( 0.5f - look.pivot.y ) * half [ 1 ] * 2.0f;

}

bool workshop::views_scene_spot_write ( shell& made, const world::world& in, world::entity one, double lx, double ly, double lz ) {

	bool flat = world::world_has ( in, one, in.types.position_2d );
	stock::writer value;

	value.fixed ( lx, 3 ).letter ( ' ' ).fixed ( ly, 3 );

	if ( !flat )
		value.letter ( ' ' ).fixed ( lz, 3 );

	return journal_set ( *made.doc, world::scene_key ( in, one ), flat ? "position_2d.value" : "position.value", value.get ( ) );

}

void workshop::views_scene_lift ( shell& made, const world::world& in, world::entity one, int32_t axis, double wx, double wy ) {

	double ex = 0.0;
	double ey = 0.0;
	uint64_t id = world::scene_key ( in, one );

	if ( made.play.playing || !views_scene_place ( in, one, ex, ey ) )
		return;

	made.scene.drag = scene_drag ( );
	made.scene.drag.id = id;
	made.scene.drag.axis = axis;
	made.scene.drag.grab_x = ex - wx;
	made.scene.drag.grab_y = ey - wy;
	made.scene.drag.from_x = made.ui.pointer.x;
	made.scene.drag.from_y = made.ui.pointer.y;
	made.scene.drag.from_wx = wx;
	made.scene.drag.from_wy = wy;
	made.scene.drag.cursor = axis == SCENE_AXIS_X ? SHELL_CURSOR_ACROSS : axis == SCENE_AXIS_Y ? SHELL_CURSOR_DOWN : SHELL_CURSOR_MOVE;

	for ( uint64_t other : made.chosen ) {

		world::entity each = world::scenes_find ( in, other );
		double ox = 0.0;
		double oy = 0.0;

		if ( other == id || !each.valid ( ) || selecting_under ( in, each, made.chosen ) || !views_scene_place ( in, each, ox, oy ) )
			continue;

		made.scene.drag.others.push ( other );
		made.scene.drag.starts.push ( ox );
		made.scene.drag.starts.push ( oy );

	}

}

int32_t workshop::views_scene_arrow ( const shell& made, const world::world& in, float x, float y, float width, float height, float px, float py ) {

	world::entity one = made.selected && !made.play.playing ? world::scenes_find ( in, made.selected ) : world::entity ( );
	double wx = 0.0;
	double wy = 0.0;
	float sx = 0.0f;
	float sy = 0.0f;

	if ( !one.valid ( ) || animation::bones_is ( in, one ) || animation::skins_is ( in, one ) || !views_scene_place ( in, one, wx, wy ) )
		return SCENE_AXIS_BOTH;

	views_scene_to_screen ( made.scene.camera, x, y, width, height, wx, wy, sx, sy );

	float end = SCENE_ARROW + SCENE_ARROW_HEAD;

	if ( px - sx >= SCENE_ARROW_FROM && px - sx <= end && stock::abs ( py - sy ) <= SCENE_ARROW_REACH )
		return SCENE_AXIS_X;

	if ( sy - py >= SCENE_ARROW_FROM && sy - py <= end && stock::abs ( px - sx ) <= SCENE_ARROW_REACH )
		return SCENE_AXIS_Y;

	return SCENE_AXIS_BOTH;

}

void workshop::views_scene_arrows ( const shell& made, graphics::canvas& paint, float sx, float sy ) {

	const float colors [ 2 ] [ 4 ] = { { 0.90f, 0.33f, 0.36f, 1.0f }, { 0.42f, 0.76f, 0.38f, 1.0f } };
	int32_t held = made.scene.drag.id ? made.scene.drag.axis : SCENE_AXIS_BOTH;
	float half = SCENE_ARROW_HEAD * 0.5f;

	for ( int32_t step = 0; step < static_cast < int32_t > ( SCENE_ARROW_HEAD ); step++ ) {

		float along = SCENE_ARROW + static_cast < float > ( step );
		float wide = half * ( 1.0f - static_cast < float > ( step ) / SCENE_ARROW_HEAD );

		graphics::canvas_line ( paint, sx + along, sy - wide, sx + along, sy + wide, 1.5f, colors [ 0 ] );
		graphics::canvas_line ( paint, sx - wide, sy - along, sx + wide, sy - along, 1.5f, colors [ 1 ] );

	}

	graphics::canvas_line ( paint, sx + SCENE_ARROW_FROM * 0.5f, sy, sx + SCENE_ARROW, sy, held == SCENE_AXIS_X ? 3.0f : 2.0f, colors [ 0 ] );
	graphics::canvas_line ( paint, sx, sy - SCENE_ARROW_FROM * 0.5f, sx, sy - SCENE_ARROW, held == SCENE_AXIS_Y ? 3.0f : 2.0f, colors [ 1 ] );

}

void workshop::views_scene_hover ( shell& made, const world::world& in, float x, float y, float width, float height, float px, float py ) {

	made.scene.hover = 0;

	if ( made.scene.panning )
		made.cursor = SHELL_CURSOR_HAND;
	else if ( made.scene.drag.id )
		made.cursor = made.scene.drag.cursor;

	if ( !made.scene.over || made.scene.panning || made.scene.drag.id || made.scene.band.active || made.play.playing )
		return;

	int32_t handle = views_scene_grab ( made, in, x, y, width, height, px, py );
	int32_t axis = handle < 0 ? views_scene_arrow ( made, in, x, y, width, height, px, py ) : SCENE_AXIS_BOTH;

	if ( handle == SCENE_SIZE ) {

		double wx = 0.0;
		double wy = 0.0;
		float sx = 0.0f;
		float sy = 0.0f;

		views_scene_place ( in, world::scenes_find ( in, made.selected ), wx, wy );
		views_scene_to_screen ( made.scene.camera, x, y, width, height, wx, wy, sx, sy );
		made.cursor = ( px > sx ) == ( py > sy ) ? SHELL_CURSOR_SLANT_DOWN : SHELL_CURSOR_SLANT_UP;

	} else if ( handle >= 0 ) {

		made.cursor = SHELL_CURSOR_HAND;

	} else if ( axis != SCENE_AXIS_BOTH ) {

		made.cursor = axis == SCENE_AXIS_X ? SHELL_CURSOR_ACROSS : SHELL_CURSOR_DOWN;

	} else if ( ( made.scene.hover = views_scene_pick ( made, in, x, y, width, height, px, py ) ) ) {

		made.cursor = SHELL_CURSOR_MOVE;

	}

}

double workshop::views_scene_step ( double scale ) {

	double step = 1.0;

	while ( step * scale < SCENE_GRID_LEAST )
		step *= 5.0;

	while ( step * scale > SCENE_GRID_LEAST * 8.0 )
		step /= 5.0;

	return step;

}

void workshop::views_scene_handles ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float* corners, float& turn_x, float& turn_y ) {

	world::placed_transform placed = play::drawing_place ( in, one );
	float angle = play::drawing_turn ( placed.rotation );
	float sx = 0.0f;
	float sy = 0.0f;
	float half [ 2 ];
	float middle [ 2 ];

	views_scene_extent ( in, one, half, middle );

	float size_x = static_cast < float > ( made.scene.camera.scale ) * stock::abs ( placed.scale.x );
	float size_y = static_cast < float > ( made.scene.camera.scale ) * stock::abs ( placed.scale.y );
	float across = size_x * half [ 0 ];
	float up = size_y * half [ 1 ];
	float turn_cos = stock::cos ( angle );
	float turn_sin = stock::sin ( angle );
	const float signs [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };

	views_scene_to_screen ( made.scene.camera, x, y, width, height, placed.position.x, placed.position.y, sx, sy );

	for ( int32_t c = 0; c < 4; c++ ) {

		float cx = signs [ c ] [ 0 ] * across + middle [ 0 ] * size_x;
		float cy = signs [ c ] [ 1 ] * up + middle [ 1 ] * size_y;

		corners [ c * 2 ] = sx + cx * turn_cos - cy * turn_sin;
		corners [ c * 2 + 1 ] = sy - ( cx * turn_sin + cy * turn_cos );

	}

	float reach = stock::max ( up + middle [ 1 ] * size_y + SCENE_HANDLE_REACH, SCENE_TURN_LEAST );

	turn_x = sx - turn_sin * reach;
	turn_y = sy - turn_cos * reach;

}

int32_t workshop::views_scene_grab ( const shell& made, const world::world& in, float x, float y, float width, float height, float px, float py ) {

	world::entity one = made.selected && !made.play.playing ? world::scenes_find ( in, made.selected ) : world::entity ( );

	if ( !one.valid ( ) )
		return -1;

	if ( animation::bones_is ( in, one ) )
		return views_bones_turning ( made, in, one, x, y, width, height, px, py ) ? SCENE_TURN : -1;

	if ( animation::skins_held ( in, one ) || ( ( made.scene.molds.held || made.scene.webs.held ) && animation::skins_is ( in, one ) ) )
		return -1;

	float corners [ 8 ];
	float turn_x = 0.0f;
	float turn_y = 0.0f;
	float reach = SCENE_HANDLE + 4.0f;

	views_scene_handles ( made, in, one, x, y, width, height, corners, turn_x, turn_y );

	if ( stock::abs ( px - turn_x ) <= reach && stock::abs ( py - turn_y ) <= reach )
		return SCENE_TURN;

	if ( stock::max ( stock::abs ( corners [ 0 ] - corners [ 4 ] ), stock::abs ( corners [ 1 ] - corners [ 5 ] ) ) < SCENE_CORNERS_LEAST )
		return -1;

	for ( int32_t c = 0; c < 4; c++ )
		if ( stock::abs ( px - corners [ c * 2 ] ) <= reach && stock::abs ( py - corners [ c * 2 + 1 ] ) <= reach )
			return SCENE_SIZE;

	return -1;

}

void workshop::views_scene_drag ( shell& made, const world::world& in, world::entity one, double wx, double wy, bool snap ) {

	world::placed_transform placed = play::drawing_place ( in, one );
	world::entity above = world::hierarchy_parent ( in, one );
	world::placed_transform parent = above.valid ( ) ? play::drawing_place ( in, above ) : world::placed_transform ( );
	stock::writer value;
	const char* field = nullptr;

	if ( made.scene.drag.mode == SCENE_TURN && animation::bones_is ( in, one ) ) {

		animation::bone_shape shape;
		double turn = 0.0;

		animation::bones_read ( in, one, shape );
		turn = static_cast < double > ( animation::bones_aim ( in, one, static_cast < double > ( shape.length ), 0.0, wx, wy ) );

		if ( snap )
			turn = views_scene_snap ( turn, SCENE_TURN_SNAP * SCENE_HALF_TURN / 180.0 );

		value.fixed ( turn, 4 );
		field = "rotation_2d.angle";

	} else if ( made.scene.drag.mode == SCENE_TURN ) {

		double turn = stock::atan2 ( wy - placed.position.y, wx - placed.position.x ) - SCENE_QUARTER - static_cast < double > ( play::drawing_turn ( parent.rotation ) );

		while ( turn > SCENE_HALF_TURN )
			turn -= SCENE_HALF_TURN * 2.0;

		while ( turn <= -SCENE_HALF_TURN )
			turn += SCENE_HALF_TURN * 2.0;

		if ( snap )
			turn = views_scene_snap ( turn, SCENE_TURN_SNAP * SCENE_HALF_TURN / 180.0 );

		value.fixed ( turn, 4 );
		field = "rotation_2d.angle";

	} else {

		bool panel = views_scene_panel ( made, in, one );
		double angle = -static_cast < double > ( play::drawing_turn ( placed.rotation ) );
		double dx = wx - placed.position.x;
		double dy = wy - placed.position.y;
		double lx = dx * stock::cos ( angle ) - dy * stock::sin ( angle );
		double ly = dx * stock::sin ( angle ) + dy * stock::cos ( angle );
		float half [ 2 ];
		float middle [ 2 ];

		views_scene_extent ( in, one, half, middle );

		double reach_x = stock::max ( 0.01, static_cast < double > ( half [ 0 ] + ( lx >= 0.0 ? middle [ 0 ] : -middle [ 0 ] ) ) );
		double reach_y = stock::max ( 0.01, static_cast < double > ( half [ 1 ] + ( ly >= 0.0 ? middle [ 1 ] : -middle [ 1 ] ) ) );
		bool flat = world::world_has ( in, one, in.types.scale_2d ) || ( world::world_has ( in, one, in.types.position_2d ) && !world::world_has ( in, one, in.types.scale ) );
		double size_x = stock::max ( SCENE_SIZE_LEAST, stock::abs ( lx ) / reach_x ) / stock::max ( 1.0e-6, stock::abs ( static_cast < double > ( parent.scale.x ) ) );
		double size_y = stock::max ( SCENE_SIZE_LEAST, stock::abs ( ly ) / reach_y ) / stock::max ( 1.0e-6, stock::abs ( static_cast < double > ( parent.scale.y ) ) );
		float depth [ 3 ] = { 1.0f, 1.0f, 1.0f };
		lathe::sprite_2d shown;

		if ( panel && world::cells_read ( in, one, in.types.sprite_2d, shown ) ) {

			size_x = stock::max ( SCENE_SIZE_LEAST, stock::abs ( lx ) / reach_x * stock::abs ( static_cast < double > ( shown.size.x ) ) / stock::max ( 1.0e-6, stock::abs ( static_cast < double > ( placed.scale.x ) ) ) );
			size_y = stock::max ( SCENE_SIZE_LEAST, stock::abs ( ly ) / reach_y * stock::abs ( static_cast < double > ( shown.size.y ) ) / stock::max ( 1.0e-6, stock::abs ( static_cast < double > ( placed.scale.y ) ) ) );

		}

		if ( snap ) {

			size_x = stock::max ( SCENE_SIZE_SNAP, views_scene_snap ( size_x, SCENE_SIZE_SNAP ) );
			size_y = stock::max ( SCENE_SIZE_SNAP, views_scene_snap ( size_y, SCENE_SIZE_SNAP ) );

		}

		if ( world::world_has ( in, one, in.types.scale ) )
			stock::bytes_copy ( depth, world::world_read ( in, one, in.types.scale ), 12 );

		value.fixed ( size_x, 3 ).letter ( ' ' ).fixed ( size_y, 3 );

		if ( !flat && !panel )
			value.letter ( ' ' ).fixed ( static_cast < double > ( depth [ 2 ] ), 3 );

		field = panel ? "sprite_2d.size" : flat ? "scale_2d.value" : "scale.value";

	}

	if ( !made.scene.drag.moved ) {

		if ( made.at )
			resting_settle ( *made.at );

		journal_begin ( *made.doc, made.scene.drag.mode == SCENE_TURN ? "Turn entity" : "Size entity", made.at ? made.at->actor.get ( ) : "" );
		made.scene.drag.moved = true;

	}

	journal_set ( *made.doc, made.scene.drag.id, field, value.get ( ) );

}

bool workshop::views_scene_panel ( const shell& made, const world::world& in, world::entity one ) {

	return !made.animation.recording && in.types.stretch_2d >= 0 && in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.stretch_2d ) && world::world_has ( in, one, in.types.sprite_2d );

}

double workshop::views_scene_snap ( double value, double step ) {

	return step > 0.0 ? stock::round ( value / step ) * step : value;

}

void workshop::views_scene_preparing ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height ) {

	if ( paint.preparing )
		views_scene_tag ( made, paint, gui::phrases_say ( made.ui.phrases, "Preparing graphics" ), x + width * 0.5f - SCENE_PREPARING, y + height * 0.5f, x + width );

}

void workshop::views_scene_tag ( const shell& made, graphics::canvas& paint, const char* words, float left, float middle, float edge ) {

	if ( !made.font )
		return;

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;
	fonts::layout_text ( *made.font, words, stock::length ( words ), style, laid );

	float inset = made.look.space_small;
	float wide = stock::ceil ( laid.width ) + inset * 2.0f;
	float tall = stock::ceil ( laid.height );
	float at = stock::round ( stock::min ( left, edge - wide - inset ) );
	float top = stock::round ( middle - tall * 0.5f );

	graphics::canvas_rounded ( paint, at, top - inset, wide, tall + inset * 2.0f, SCENE_TAG_RADIUS, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_text ( paint, *made.font, made.ui.face, style.size, laid, at + inset, top, gui::style_color ( made.look, gui::tone::TEXT ) );

}

float workshop::views_words_top ( const shell& made, float top, float height ) {

	if ( !made.font )
		return top;

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;
	fonts::layout_text ( *made.font, "0", 1, style, laid );

	return gui::paint_text_top ( made.ui, style.size, top, height, laid, made.font );

}

void workshop::views_scene_words ( const shell& made, graphics::canvas& paint, const char* words, float x, float y, const float* color ) {

	if ( !made.font )
		return;

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;
	fonts::layout_text ( *made.font, words, stock::length ( words ), style, laid );
	graphics::canvas_text ( paint, *made.font, made.ui.face, style.size, laid, x, y, color );

}
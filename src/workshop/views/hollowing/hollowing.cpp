#include "workshop/views/hollowing/hollowing.h"
#include "workshop/views/space/space.h"
#include "workshop/hollowing/hollowing.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/input/input.h"
#include "sim/voxels/seeking/seeking.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity workshop::views_hollowing_volume ( const shell& made, const world::world& in ) {

	if ( !made.doc || !made.selected || made.play.playing || made.network.running || !made.scene.space )
		return world::entity ( );

	world::entity one = world::scenes_find ( in, made.selected );

	return one.valid ( ) && in.types.voxels_3d >= 0 && world::world_has ( in, one, in.types.voxels_3d ) ? one : world::entity ( );

}

bool workshop::views_hollowing_kinds ( const world::world& in, const uint8_t* cell, stock::list < stock::text >& out ) {

	lathe::voxels_3d rule;

	stock::bytes_copy ( &rule, cell, sizeof ( rule ) );

	const play::carving_kit& kit = *play::carving_kit_find ( world::cells_text ( in, rule.kinds ) );

	if ( !kit.problem.empty ( ) || kit.kit.kinds.empty ( ) )
		return false;

	out.push ( stock::text ( "none" ) );

	for ( int32_t i = 1; i < kit.kit.kinds.count ( ); i++ )
		out.push ( kit.kit.kinds [ i ].name );

	return true;

}

bool workshop::views_hollowing_box ( const world::world& in, world::entity one, world::placed_transform& out ) {

	play::carving_volume what;

	if ( in.types.voxels_3d < 0 || !world::world_has ( in, one, in.types.voxels_3d ) || !play::carving_look_up ( in, one, what ) )
		return false;

	out.position = what.placed.position;
	out.rotation = what.placed.rotation;
	out.scale = stock::vector3 { static_cast < float > ( what.cells.x ), static_cast < float > ( what.cells.y ), static_cast < float > ( what.cells.z ) } * what.wide;

	return true;

}

bool workshop::views_hollowing_met ( const world::world& in, world::entity one, const double* from, const float* toward, float& distance ) {

	play::carving_volume what;
	sim::seek_hit hit;

	if ( in.types.voxels_3d < 0 || !world::world_has ( in, one, in.types.voxels_3d ) || !play::carving_open ( in, one, what ) || what.grid.head->solid == 0 )
		return true;

	stock::vector3 start = play::carving_into ( what, { from [ 0 ], from [ 1 ], from [ 2 ] } );
	stock::vector3 along = stock::rotate ( stock::conjugate ( what.placed.rotation ), stock::vector3 { toward [ 0 ], toward [ 1 ], toward [ 2 ] } );

	if ( !sim::seeking_ray ( what.grid, start, along, HOLLOWING_VIEW_FAR, hit ) )
		return false;

	distance = hit.distance * what.wide;

	return true;

}

bool workshop::views_hollowing_scene ( const shell& made, const world::world& in ) {

	return made.scene.cells.held && !made.scene.measure.held && views_hollowing_volume ( made, in ).valid ( );

}

bool workshop::views_hollowing_open ( shell& made, const world::world& in, world::entity one ) {

	cell_brush& brush = made.scene.cells;
	play::carving_volume now;

	if ( !play::carving_look_up ( in, one, now ) ) {

		brush.seen_id = 0;

		return false;

	}

	uint64_t mark = play::carving_mark ( in, now );

	if ( brush.seen_id == made.selected && brush.seen_mark == mark ) {

		brush.seen.placed = now.placed;
		brush.seen.wide = now.wide;

		return true;

	}

	bool fine = play::carving_open ( in, one, brush.seen );

	brush.seen_id = fine ? made.selected : 0;
	brush.seen_mark = mark;

	return fine;

}

bool workshop::views_hollowing_aim ( cell_brush& brush, const handle_view& view, float x, float y ) {

	const play::carving_volume& seen = brush.seen;
	double from [ 3 ] = { };
	stock::vector3 toward;

	brush.aimed = false;
	handling_ray ( view, x, y, from, toward );

	stock::vector3 start = play::carving_into ( seen, { from [ 0 ], from [ 1 ], from [ 2 ] } );
	stock::vector3 along = stock::rotate ( stock::conjugate ( seen.placed.rotation ), toward );
	const float begin [ 3 ] = { start.x, start.y, start.z };
	const float way [ 3 ] = { along.x, along.y, along.z };
	const float size [ 3 ] = { static_cast < float > ( seen.cells.x ), static_cast < float > ( seen.cells.y ), static_cast < float > ( seen.cells.z ) };
	float near = 0.0f;
	float leave = HOLLOWING_VIEW_FAR;
	int32_t axis = -1;
	sim::seek_hit hit;

	if ( !sim::seeking_enter ( begin, way, size, HOLLOWING_VIEW_FAR, near, axis ) )
		return false;

	if ( sim::seeking_ray ( seen.grid, start, along, HOLLOWING_VIEW_FAR, hit ) ) {

		brush.at = play::carving_out ( seen, start + along * hit.distance );
		brush.aimed = true;

		return true;

	}

	for ( int32_t i = 0; i < 3; i++ )
		if ( way [ i ] != 0.0f )
			leave = stock::min ( leave, ( ( way [ i ] > 0.0f ? size [ i ] : 0.0f ) - begin [ i ] ) / way [ i ] );

	if ( brush.mode == BRUSHES_CELLS_FILL ) {

		brush.at = play::carving_out ( seen, start + along * leave );
		brush.aimed = true;

	}

	return true;

}

void workshop::views_hollowing_stroke ( shell& made, world::world& in, world::entity one, const handle_view& view, bool first ) {

	cell_brush& brush = made.scene.cells;
	float px = made.ui.pointer.x;
	float py = made.ui.pointer.y;
	float far = stock::max ( stock::abs ( px - brush.last_x ), stock::abs ( py - brush.last_y ) );
	uint32_t strengths [ CHUNKS_STORED ] = { };
	sim::carve_tally tally;
	play::carving_edit edit;

	if ( far == 0.0f && !first )
		return;

	float apart = static_cast < float > ( stock::distance ( brush.at, { view.eye [ 0 ], view.eye [ 1 ], view.eye [ 2 ] } ) );
	float reach = brush.radius / stock::max ( apart * view.spread, 0.001f ) * view.height * 0.5f;
	int32_t dabs = stock::clamp ( static_cast < int32_t > ( stock::ceil ( far / stock::max ( reach * HOLLOWING_VIEW_SHARE, HOLLOWING_VIEW_STEP ) ) ), 1, HOLLOWING_VIEW_STEPS );

	edit.into = one;
	edit.shape = brush.shape;
	edit.radius = brush.radius;
	edit.half = stock::vector3 { brush.radius, brush.radius, brush.radius };
	edit.turn = brush.made.placed.rotation;
	edit.fills = brush.mode != BRUSHES_CELLS_CUT;
	edit.kind = brush.kind;

	for ( int32_t i = 1; i <= dabs; i++ ) {

		float share = static_cast < float > ( i ) / static_cast < float > ( dabs );

		views_hollowing_aim ( brush, view, stock::lerp ( brush.last_x, px, share ), stock::lerp ( brush.last_y, py, share ) );

		if ( !brush.aimed )
			continue;

		edit.at = brush.at;
		hollowing_dab ( brush.made, edit, brush.mode, strengths, tally );

	}

	brush.last_x = px;
	brush.last_y = py;

	if ( tally.count == 0 )
		return;

	stock::writer line;
	stock::text why;

	brush.changed += tally.count;
	line.letter ( '@' ).natural ( brush.id ).add ( " voxels_3d.start " ).add ( hollowing_runs ( brush.made.grid ) ).letter ( '\n' );
	world::scene_set_line ( in, journal_home ( *made.doc, brush.id ), line.get ( ), line.size ( ), why );

}

bool workshop::views_hollowing_input ( shell& made, const handle_view& view, bool over ) {

	gui::context& ui = made.ui;
	cell_brush& brush = made.scene.cells;

	if ( !made.doc || !made.doc->in || made.play.playing || made.network.running ) {

		brush.stroking = false;
		brush.aimed = false;

		return false;

	}

	world::world& in = *made.doc->in;

	if ( brush.stroking ) {

		world::entity held = world::scenes_find ( in, brush.id );

		if ( ui.pointer.down && held.valid ( ) )
			views_hollowing_stroke ( made, in, held, view, false );
		else
			views_hollowing_finish ( made, in );

		return true;

	}

	brush.aimed = false;

	if ( !over || made.scene.orbiting || ui.pointer.alt || made.scene.handling.id || made.scene.lifting.id || !views_hollowing_scene ( made, in ) )
		return false;

	world::entity one = views_hollowing_volume ( made, in );

	if ( !views_hollowing_open ( made, in, one ) || !views_hollowing_aim ( brush, view, ui.pointer.x, ui.pointer.y ) )
		return false;

	if ( !ui.pointer.down || ui.was_down )
		return true;

	const play::carving_kit& kit = *play::carving_kit_find ( world::cells_text ( in, brush.seen.rule.kinds ) );

	if ( brush.mode != BRUSHES_CELLS_CUT && brush.kind >= static_cast < uint32_t > ( kit.kit.kinds.count ( ) ) ) {

		shell_say ( made, "the volume does not have the brush's kind; pick another one" );

		return true;

	}

	brush.made = brush.seen;

	if ( !sim::chunks_open ( brush.made.bytes.data ( ), brush.made.bytes.count ( ), brush.made.grid ) )
		return true;

	brush.id = made.selected;
	brush.before = journal_capture ( in, one, in.types.voxels_3d );
	brush.stroking = true;
	brush.changed = 0;
	brush.last_x = ui.pointer.x;
	brush.last_y = ui.pointer.y;
	views_hollowing_stroke ( made, in, one, view, true );

	return true;

}

void workshop::views_hollowing_finish ( shell& made, world::world& in ) {

	const char* titles [ HOLLOWING_MODES ] = { "Fill cells", "Cut cells", "Paint cells" };
	cell_brush& brush = made.scene.cells;
	world::entity held = world::scenes_find ( in, brush.id );

	brush.stroking = false;

	if ( !held.valid ( ) || journal_capture ( in, held, in.types.voxels_3d ) == brush.before )
		return;

	journal_record ( *made.doc, brush.id, in.types.voxels_3d, brush.before, titles [ brush.mode ] );
	shell_say ( made, stock::writer ( ).number ( brush.changed ).add ( hollowing_done ( brush.mode ) ).add ( brush.mode == BRUSHES_CELLS_CUT ? " of " : " in " ).add ( naming_title ( in, held ) ).get ( ) );

}

void workshop::views_hollowing_draw ( const shell& made, const world::world& in, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	const cell_brush& brush = made.scene.cells;
	world::placed_transform box;

	if ( !brush.aimed || !views_hollowing_scene ( made, in ) )
		return;

	if ( brush.shape != lathe::CARVE_BOX ) {

		views_space_rings ( brush.at, brush.radius, eye, color, out );

		return;

	}

	box.position = brush.at;
	box.rotation = brush.seen.placed.rotation;
	box.scale = stock::vector3 { 2.0f, 2.0f, 2.0f } * brush.radius;
	views_space_box ( box, 0.0f, eye, color, out );

}

bool workshop::views_hollowing_tools ( shell& made, float x, float y ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );
	world::entity one = in ? views_hollowing_volume ( made, *in ) : world::entity ( );
	lathe::voxels_3d rule;

	if ( !one.valid ( ) || !world::cells_read ( *in, one, in->types.voxels_3d, rule ) )
		return false;

	const char* titles [ HOLLOWING_MODES ] = { "Fill cells", "Cut cells", "Paint cells" };
	const gui::glyph marks [ HOLLOWING_MODES ] = { gui::glyph::BOX, gui::glyph::ERASER, gui::glyph::BRUSH };
	const play::carving_kit& kit = *play::carving_kit_find ( world::cells_text ( *in, rule.kinds ) );
	const cell_brush& brush = made.scene.cells;
	bool held = views_hollowing_scene ( made, *in );
	int32_t bar = gui::overlay ( ui, "cells", x, y, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ bar ].axis = gui::node_axis::ROW;
	ui.nodes [ bar ].padding = 2.0f;
	ui.nodes [ bar ].gap = 2.0f;
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::blocking ( ui, bar );

	for ( int32_t i = 0; i < HOLLOWING_MODES; i++ )
		if ( views_space_tool_button ( made, titles [ i ], "voxels_brush", marks [ i ], held && brush.mode == i ) )
			shell_act ( made, action_line ( "voxels_brush" ).text ( "mode", hollowing_mode_name ( i ) ) );

	if ( !kit.problem.empty ( ) ) {

		gui::label ( ui, kit.problem.get ( ) );

	} else if ( held ) {

		const stock::text forms [ HOLLOWING_BRUSHES ] = { stock::text ( "Ball" ), stock::text ( "Box" ) };
		stock::list < stock::text > names;
		stock::list < stock::text > shapes;
		int32_t kind = static_cast < int32_t > ( brush.kind ) - 1;
		int32_t shape = static_cast < int32_t > ( brush.shape );
		double reach = stock::round ( static_cast < double > ( brush.radius ) * 1000.0 ) / 1000.0;
		double typed = reach;

		for ( int32_t i = 1; i < kit.kit.kinds.count ( ); i++ )
			names.push ( naming_label ( kit.kit.kinds [ i ].name.get ( ) ) );

		for ( const stock::text& form : forms )
			shapes.push ( form );

		int32_t field = ui.nodes.count ( );

		if ( brush.mode != BRUSHES_CELLS_CUT ) {

			bool picked = gui::choice ( ui, "cell kind", kind < names.count ( ) ? names [ kind ].get ( ) : "none", names, kind );

			gui::size ( ui, field, 0.0f, made.look.control_height - 2.0f );

			if ( picked )
				shell_act ( made, action_line ( "voxels_brush" ).number ( "kind", kind + 1 ) );

		}

		field = ui.nodes.count ( );

		bool shaped = gui::choice ( ui, "cell shape", shapes [ shape ].get ( ), shapes, shape );

		gui::size ( ui, field, 0.0f, made.look.control_height - 2.0f );

		if ( shaped )
			shell_act ( made, action_line ( "voxels_brush" ).text ( "shape", hollowing_forms [ shape ] ) );

		field = ui.nodes.count ( );

		int32_t done = gui::number ( ui, "cell reach", stock::writer ( ).real ( reach ).get ( ), reach, HOLLOWING_VIEW_DRAG, typed );

		gui::size ( ui, field, HOLLOWING_VIEW_NUMBER, made.look.control_height - 2.0f );
		gui::tip ( ui, field, "How far the brush reaches from its middle, in meters" );

		if ( ui.nodes [ field ].hovered && !ui.nodes [ field ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done == NUMBER_DRAGGING || done == NUMBER_DONE )
			made.scene.cells.radius = stock::clamp ( static_cast < float > ( typed ), HOLLOWING_REACH_LEAST, HOLLOWING_REACH_MOST );

	}

	gui::end ( ui );

	return true;

}
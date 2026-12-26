#include "workshop/views/cels/cels.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/cels/cels.h"
#include "workshop/naming/naming.h"
#include "workshop/views/dicing/dicing.h"
#include "workshop/views/inspector/inspector.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/viewport/viewport.h"
#include "os/time/clock/clock.h"
#include "play/cels/playing/playing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"

void workshop::views_cels ( shell& made ) {

	gui::context& ui = made.ui;
	cels_shown shown;
	stock::text wanted;
	int32_t box = gui::panel ( ui, "cels", gui::tone::PANEL, made.look.space_small, made.look.space );

	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ box ].id );

	gui::grow ( ui, box, 1.0f );
	shown.narrow = last && last->width < CELS_VIEW_NARROW;

	if ( !views_cels_read ( made, shown ) ) {

		views_cels_start ( made, shown.problem.get ( ), shown.one.valid ( ) );
		gui::end ( ui );

		return;

	}

	if ( !( made.dicing.sheet == shown.path ) ) {

		made.dicing.sheet = shown.path;
		made.dicing.open = shown.sheet->clips.empty ( );
		made.dicing.picked = static_cast < int32_t > ( shown.sprite.frame );
		made.dicing.zoom = 0.0f;
		made.dicing.hold = dicing_hold::NONE;

	}

	if ( made.dicing.open ) {

		views_dicing ( made, shown, wanted );
		gui::end ( ui );

		if ( !wanted.empty ( ) )
			shell_act ( made, wanted.get ( ) );

		return;

	}

	gui::grow ( ui, gui::row ( ui, "cels body", made.look.space ), 1.0f );
	views_cels_clips ( made, shown, wanted );

	int32_t middle = gui::column ( ui, "cels sheet side", made.look.space_small );

	gui::grow ( ui, middle, 2.0f );

	int32_t sheet = gui::viewport ( ui, "cels sheet", views_cels_sheet_draw, &made );

	gui::tip ( ui, sheet, "Click a cell to add it after the picked step" );
	views_cels_sheet_input ( made, shown, views_cels_place ( made, sheet ), wanted );
	gui::end ( ui );

	int32_t right = gui::column ( ui, "cels preview side", made.look.space_small );

	gui::grow ( ui, right, 1.0f );

	int32_t preview = gui::viewport ( ui, "cels preview", views_cels_preview_draw, &made );

	views_cels_preview_input ( made, shown, views_cels_place ( made, preview ), wanted );
	views_cels_points ( made, shown, wanted );
	gui::end ( ui );
	gui::end ( ui );

	if ( shown.clip >= 0 ) {

		views_cels_clip ( made, shown, wanted );

		int32_t strip = gui::viewport ( ui, "cels strip", views_cels_strip_draw, &made );

		ui.nodes [ strip ].grow = 0.0f;
		ui.nodes [ strip ].want_height = CELS_VIEW_STRIP;
		views_cels_strip_input ( made, shown, views_cels_place ( made, strip ) );
		views_cels_step ( made, shown, wanted );

	}

	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

bool workshop::views_cels_read ( const shell& made, cels_shown& out ) {

	lathe::cels_2d held;

	out.problem = stock::text ( "Select a 2D sprite to see its cel sheet" );

	if ( !made.doc || !made.doc->in || !made.selected || made.chosen.count ( ) > 1 )
		return false;

	const world::world& in = *made.doc->in;
	world::entity one = world::scenes_find ( in, made.selected );

	if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.sprite_2d, out.sprite ) )
		return false;

	if ( !world::cells_read ( in, one, in.types.cels_2d, held ) ) {

		out.one = one;
		out.problem = stock::text ( "This sprite has no cel sheet yet. One keeps its named clips, their events, its looks and points to hold things at." );

		return false;

	}

	const play::cel_file* file = play::cel_find ( world::cells_text ( in, held.sheet ) );

	if ( !file || !file->problem.empty ( ) ) {

		out.problem = file ? file->problem : stock::text ( "The entity's cels_2d names no sheet" );

		return false;

	}

	out.one = one;
	out.sheet = &file->made;
	out.path = stock::text ( world::cells_text ( in, held.sheet ) );
	out.picture = stock::text ( world::cells_text ( in, out.sprite.picture ) );

	const play::cel_clip* playing = play::cel_clip_of ( file->made, held.clip, world::cells_text ( in, held.first ) );

	for ( int32_t i = 0; i < file->made.clips.count ( ); i++ ) {

		if ( file->made.clips [ i ].name == made.cels.clip ) {

			out.clip = i;

			return true;

		}

		if ( &file->made.clips [ i ] == playing )
			out.clip = i;

	}

	return true;

}

void workshop::views_cels_start ( shell& made, const char* words, bool sprite ) {

	gui::context& ui = made.ui;
	int32_t said = gui::label ( ui, words, gui::tone::TEXT_DIM );

	ui.nodes [ said ].wraps = true;

	if ( !sprite || made.play.playing )
		return;

	gui::row ( ui, "cels start", made.look.space );

	if ( shell_button ( made, "Make cel sheet", "cels_create" ) )
		shell_act ( made, action_line ( "cels_create" ).entity ( "id", made.selected ) );

	gui::end ( ui );

}

void workshop::views_cels_clips ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t side = gui::column ( ui, "cels clips", made.look.space_small );
	stock::text typed;

	gui::size ( ui, side, shown.narrow ? CELS_VIEW_LIST_NARROW : CELS_VIEW_LIST, 0.0f );
	views_dicing_switch ( made );

	int32_t list = gui::scroller ( ui, "cels clip rows" );

	gui::grow ( ui, list, 1.0f );

	for ( int32_t i = 0; i < shown.sheet->clips.count ( ); i++ ) {

		if ( !gui::selectable ( ui, shown.sheet->clips [ i ].name.get ( ), i == shown.clip, i ) )
			continue;

		made.cels.clip = shown.sheet->clips [ i ].name;
		made.cels.step = 0;
		made.cels.began = os::clock_now ( );

	}

	gui::end ( ui );

	if ( !made.play.playing ) {

		int32_t field = ui.nodes.count ( );

		if ( gui::text_field ( ui, "cels new clip", "", typed ) == gui::field_end::ENTERED && !typed.empty ( ) ) {

			wanted = views_cels_line ( made, "cels_clip" ).text ( "name", typed ).text ( "frames", stock::writer ( ).number ( views_cels_frame ( made, shown ) ).take ( ) ).take ( );
			made.cels.clip = typed;
			made.cels.step = 0;

		}

		gui::field_hint ( ui, field, "New clip" );
		gui::tip ( ui, field, "Type a name and press Enter to make a clip that starts with the cell shown" );

	}

	gui::end ( ui );

}

void workshop::views_cels_clip ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const play::cel_clip& clip = shown.sheet->clips [ shown.clip ];
	stock::list < stock::text > ways;
	stock::text typed;
	double rate = 0.0;
	int32_t picked = -1;
	int32_t row = gui::row ( ui, "cels clip", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	if ( shell_icon_tool ( made, made.cels.still ? "Play the clip here" : "Stop on the picked step", "cels_use", made.cels.still ? gui::glyph::PLAY : gui::glyph::PAUSE, gui::tone::NONE ) ) {

		made.cels.still = !made.cels.still;
		made.cels.began = os::clock_now ( );

	}

	if ( made.play.playing ) {

		gui::label_name ( ui, clip.name.get ( ) );
		gui::space ( ui, "cels clip rest", 1.0f );
		gui::end ( ui );

		return;

	}

	if ( views_cels_named ( made, "cels clip name", "Clip", clip.name.get ( ), CELS_VIEW_NAME, shown.narrow, typed ) && !typed.empty ( ) && !( typed == clip.name ) ) {

		wanted = views_cels_line ( made, "cels_clip" ).text ( "name", clip.name ).text ( "rename", typed ).take ( );
		made.cels.clip = typed;

	}

	if ( views_cels_number ( made, "cels clip rate", "Rate", static_cast < double > ( clip.rate ), 0.1, shown.narrow, rate ) )
		wanted = views_cels_line ( made, "cels_clip" ).text ( "name", clip.name ).real ( "rate", rate ).take ( );

	for ( int32_t i = 0; i < 3; i++ )
		ways.push ( naming_label ( play::cel_way_word ( static_cast < play::cel_way > ( i ) ) ) );

	int32_t way = ui.nodes.count ( );

	if ( gui::choice ( ui, "cels clip way", ways [ static_cast < int32_t > ( clip.way ) ].get ( ), ways, picked ) && picked >= 0 && picked != static_cast < int32_t > ( clip.way ) )
		wanted = views_cels_line ( made, "cels_clip" ).text ( "name", clip.name ).text ( "way", stock::text ( play::cel_way_word ( static_cast < play::cel_way > ( picked ) ) ) ).take ( );

	gui::size ( ui, way, shown.narrow ? CELS_VIEW_WAY_NARROW : CELS_VIEW_NAME, made.look.control_height );

	if ( !shown.narrow )
		gui::space ( ui, "cels clip rest", 1.0f );

	bool start = shown.narrow ? shell_icon_tool ( made, "Start with it", "cels_use", gui::glyph::PIN, gui::tone::NONE ) : shell_button ( made, "Start with it", "cels_use" );

	if ( start )
		wanted = views_cels_line ( made, "cels_use" ).text ( "clip", clip.name ).take ( );

	if ( shell_icon_tool ( made, "Remove the clip", "cels_remove", gui::glyph::REMOVE, gui::tone::NONE ) )
		wanted = views_cels_line ( made, "cels_remove" ).text ( "part", stock::text ( "clip" ) ).text ( "name", clip.name ).take ( );

	gui::end ( ui );

}

void workshop::views_cels_step ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const play::cel_clip& clip = shown.sheet->clips [ shown.clip ];
	int32_t at = stock::clamp ( made.cels.step, 0, clip.steps.count ( ) - 1 );
	const play::cel_step& step = clip.steps [ at ];
	stock::text typed;
	stock::text frames;
	double hold = 0.0;
	int32_t row = gui::row ( ui, "cels step", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::label ( ui, stock::writer ( ).add ( "Step " ).number ( at ).add ( " of " ).number ( clip.steps.count ( ) ).add ( ", cell " ).number ( step.frame ).get ( ), gui::tone::TEXT_DIM );

	if ( made.play.playing ) {

		gui::end ( ui );

		return;

	}

	if ( views_cels_number ( made, "cels step hold", "Hold", static_cast < double > ( step.hold ), 0.05, shown.narrow, hold ) )
		wanted = views_cels_line ( made, "cels_step" ).text ( "clip", clip.name ).number ( "step", at ).real ( "hold", hold ).take ( );

	if ( views_cels_named ( made, "cels step event", "Event", step.event.get ( ), CELS_VIEW_NAME, shown.narrow, typed ) && !( typed == step.event ) )
		wanted = views_cels_line ( made, "cels_step" ).text ( "clip", clip.name ).number ( "step", at ).text ( "event", typed ).take ( );

	if ( !shown.narrow )
		gui::space ( ui, "cels step rest", 1.0f );

	if ( shell_icon_tool ( made, "Take the step out", "cels_clip", gui::glyph::REMOVE, gui::tone::NONE, clip.steps.count ( ) > 1 ) && views_cels_frames ( clip, at, -1, frames ) )
		wanted = views_cels_line ( made, "cels_clip" ).text ( "name", clip.name ).text ( "frames", frames ).take ( );

	gui::end ( ui );

}

void workshop::views_cels_points ( shell& made, const cels_shown& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;
	int32_t frame = views_cels_frame ( made, shown );
	bool known = false;

	if ( made.play.playing )
		return;

	if ( frame < shown.sheet->frames.count ( ) )
		for ( const play::cel_point& point : shown.sheet->frames [ frame ].points )
			known = known || point.name == made.cels.point;

	int32_t row = gui::row ( ui, "cels point", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	if ( views_cels_named ( made, "cels point name", "Point", made.cels.point.get ( ), 0.0f, shown.narrow, typed ) && !typed.empty ( ) ) {

		bool placed = typed == CELS_VIEW_PIVOT;

		for ( int32_t i = 0; frame < shown.sheet->frames.count ( ) && i < shown.sheet->frames [ frame ].points.count ( ); i++ )
			placed = placed || shown.sheet->frames [ frame ].points [ i ].name == typed;

		made.cels.point = typed;

		if ( !placed )
			wanted = views_cels_line ( made, "cels_point" ).number ( "frame", frame ).text ( "name", typed ).text ( "x", stock::text ( "0.5" ) ).text ( "y", stock::text ( "0.5" ) ).take ( );

	}

	if ( shell_icon_tool ( made, "Take the point off every frame", "cels_remove", gui::glyph::REMOVE, gui::tone::NONE, known ) )
		wanted = views_cels_line ( made, "cels_remove" ).text ( "part", stock::text ( "point" ) ).text ( "name", made.cels.point ).take ( );

	gui::end ( ui );

}

void workshop::views_cels_sheet_input ( shell& made, const cels_shown& shown, const cels_box& box, stock::text& wanted ) {

	gui::context& ui = made.ui;
	float wide = 0.0f;
	float high = 0.0f;
	stock::text frames;

	if ( made.play.playing || !ui.pointer.down || ui.was_down || !gui::input_hits ( ui.pointer, box.x, box.y, box.width, box.height ) || gui::nodes_over_block ( ui ) || !views_cels_measure ( shown, wide, high ) )
		return;

	cels_box sheet = views_cels_fit ( box, wide, high );

	for ( int32_t i = 0; i < play::cel_frame_count ( *shown.sheet ); i++ ) {

		cels_box cell = views_cels_cell ( shown, sheet, i );

		if ( !gui::input_hits ( ui.pointer, cell.x, cell.y, cell.width, cell.height ) )
			continue;

		if ( shown.clip >= 0 && views_cels_frames ( shown.sheet->clips [ shown.clip ], made.cels.step, i, frames ) ) {

			wanted = views_cels_line ( made, "cels_clip" ).text ( "name", shown.sheet->clips [ shown.clip ].name ).text ( "frames", frames ).take ( );
			made.cels.step++;

		}

		return;

	}

}

void workshop::views_cels_strip_input ( shell& made, const cels_shown& shown, const cels_box& box ) {

	gui::context& ui = made.ui;
	const play::cel_clip& clip = shown.sheet->clips [ shown.clip ];

	if ( !gui::input_hits ( ui.pointer, box.x, box.y, box.width, box.height ) || gui::nodes_over_block ( ui ) )
		return;

	if ( ui.pointer.wheel != 0.0f )
		made.cels.scroll = stock::max ( made.cels.scroll - ui.pointer.wheel * CELS_VIEW_STEP, 0.0f );

	if ( !ui.pointer.down || ui.was_down )
		return;

	for ( int32_t i = 0; i < clip.steps.count ( ); i++ ) {

		cels_box step = views_cels_step_box ( made, clip, box, i );

		if ( !gui::input_hits ( ui.pointer, step.x, step.y, step.width, step.height ) )
			continue;

		made.cels.step = i;
		made.cels.still = true;

	}

}

void workshop::views_cels_preview_input ( shell& made, const cels_shown& shown, const cels_box& box, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t frame = views_cels_frame ( made, shown );
	cels_box cell = views_cels_fit ( box, stock::abs ( shown.sprite.size.x ), stock::abs ( shown.sprite.size.y ) );

	if ( made.play.playing || !( cell.width > 0.0f ) || !( cell.height > 0.0f ) )
		return;

	stock::vector2 over = { ( ui.pointer.x - cell.x ) / cell.width, 1.0f - ( ui.pointer.y - cell.y ) / cell.height };

	if ( made.cels.dragging ) {

		made.cels.drag = { stock::clamp ( over.x, -1.0f, 2.0f ), stock::clamp ( over.y, -1.0f, 2.0f ) };

		if ( ui.pointer.down )
			return;

		bool pivot = made.cels.point == CELS_VIEW_PIVOT;

		made.cels.dragging = false;
		wanted = pivot ? views_cels_line ( made, "cels_pivot" ).number ( "frame", made.cels.held ).real ( "x", static_cast < double > ( made.cels.drag.x ) ).real ( "y", static_cast < double > ( made.cels.drag.y ) ).take ( ) : views_cels_line ( made, "cels_point" ).number ( "frame", made.cels.held ).text ( "name", made.cels.point ).real ( "x", static_cast < double > ( made.cels.drag.x ) ).real ( "y", static_cast < double > ( made.cels.drag.y ) ).real ( "turn", static_cast < double > ( made.cels.turn ) ).take ( );

		return;

	}

	if ( !ui.pointer.down || ui.was_down || !gui::input_hits ( ui.pointer, box.x, box.y, box.width, box.height ) || gui::nodes_over_block ( ui ) )
		return;

	stock::vector2 pivot = { shown.sprite.pivot.x, shown.sprite.pivot.y };
	const play::cel_frame* marks = frame < shown.sheet->frames.count ( ) ? &shown.sheet->frames [ frame ] : nullptr;

	if ( marks && marks->pivoted )
		pivot = marks->pivot;

	auto near = [ & ] ( stock::vector2 at ) {

		return stock::abs ( at.x - over.x ) * cell.width <= CELS_VIEW_GRIP && stock::abs ( at.y - over.y ) * cell.height <= CELS_VIEW_GRIP;

	};

	made.cels.still = true;
	made.cels.held = frame;
	made.cels.drag = over;

	if ( near ( pivot ) ) {

		made.cels.point = stock::text ( CELS_VIEW_PIVOT );
		made.cels.dragging = true;

	}

	for ( int32_t i = 0; marks && i < marks->points.count ( ); i++ ) {

		if ( !near ( marks->points [ i ].at ) )
			continue;

		made.cels.point = marks->points [ i ].name;
		made.cels.turn = marks->points [ i ].turn;
		made.cels.dragging = true;

	}

}

bool workshop::views_cels_frames ( const play::cel_clip& clip, int32_t at, int32_t frame, stock::text& out ) {

	stock::writer words;
	int32_t place = stock::clamp ( at, 0, clip.steps.count ( ) - 1 );

	if ( clip.steps.count ( ) + ( frame >= 0 ? 1 : -1 ) < 1 || ( frame >= 0 && clip.steps.count ( ) >= CEL_STEPS_MOST ) )
		return false;

	for ( int32_t i = 0; i < clip.steps.count ( ); i++ ) {

		if ( frame >= 0 || i != place )
			words.add ( words.empty ( ) ? "" : " " ).number ( clip.steps [ i ].frame );

		if ( frame >= 0 && i == place )
			words.letter ( ' ' ).number ( frame );

	}

	out = words.take ( );

	return true;

}

workshop::action_line workshop::views_cels_line ( const shell& made, const char* action ) {

	action_line line ( action );

	line.entity ( "id", made.selected );

	return line;

}

bool workshop::views_cels_named ( shell& made, const char* key, const char* name, const char* value, float width, bool narrow, stock::text& typed ) {

	gui::context& ui = made.ui;

	if ( !narrow )
		gui::label ( ui, name, gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );
	bool kept = gui::field_kept ( gui::text_field ( ui, key, value, typed ) );

	if ( width > 0.0f && !narrow )
		gui::size ( ui, field, width, made.look.control_height );
	else
		gui::grow ( ui, field, 1.0f );

	if ( narrow ) {

		gui::field_hint ( ui, field, name );
		gui::tip ( ui, field, name );

	}

	return kept;

}

bool workshop::views_cels_number ( shell& made, const char* key, const char* name, double value, double step, bool narrow, double& typed ) {

	gui::context& ui = made.ui;
	double shown = stock::round ( value * 1000.0 ) / 1000.0;

	if ( !narrow )
		gui::label ( ui, name, gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );
	int32_t done = gui::number ( ui, key, stock::writer ( ).real ( shown ).get ( ), shown, step, typed );

	gui::size ( ui, field, narrow ? CELS_VIEW_NUMBER_NARROW : CELS_VIEW_NUMBER, made.look.control_height );

	if ( narrow )
		gui::tip ( ui, field, name );

	if ( ui.nodes [ field ].hovered && !ui.nodes [ field ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	return done != NUMBER_NONE && done != NUMBER_WRONG && typed > 0.0 && typed != shown;

}

workshop::cels_box workshop::views_cels_place ( const shell& made, int32_t node ) {

	const gui::node* before = gui::nodes_before ( made.ui, made.ui.nodes [ node ].id );

	return before ? cels_box { before->x, before->y, before->width, before->height } : cels_box ( );

}

bool workshop::views_cels_window ( const cels_shown& shown, int32_t frame, float* window ) {

	const play::cel_sheet& sheet = *shown.sheet;

	if ( frame < 0 || frame >= play::cel_frame_count ( sheet ) )
		return false;

	if ( sheet.cells.empty ( ) ) {

		window [ 0 ] = static_cast < float > ( frame % sheet.columns ) / static_cast < float > ( sheet.columns );
		window [ 1 ] = static_cast < float > ( frame / sheet.columns ) / static_cast < float > ( sheet.rows );
		window [ 2 ] = 1.0f / static_cast < float > ( sheet.columns );
		window [ 3 ] = 1.0f / static_cast < float > ( sheet.rows );

		return true;

	}

	const play::cel_cell& cell = sheet.cells [ frame ];

	window [ 0 ] = static_cast < float > ( cell.x ) / static_cast < float > ( sheet.width );
	window [ 1 ] = static_cast < float > ( cell.y ) / static_cast < float > ( sheet.height );
	window [ 2 ] = static_cast < float > ( cell.width ) / static_cast < float > ( sheet.width );
	window [ 3 ] = static_cast < float > ( cell.height ) / static_cast < float > ( sheet.height );

	return true;

}

workshop::cels_box workshop::views_cels_fit ( const cels_box& in, float wide, float high ) {

	if ( !( wide > 0.0f ) || !( high > 0.0f ) )
		return cels_box ( );

	float scale = stock::min ( stock::max ( in.width - 2.0f * CELS_VIEW_GRIP, 0.0f ) / wide, stock::max ( in.height - 2.0f * CELS_VIEW_GRIP, 0.0f ) / high );
	float width = stock::round ( wide * scale );
	float height = stock::round ( high * scale );

	return { stock::round ( in.x + ( in.width - width ) * 0.5f ), stock::round ( in.y + ( in.height - height ) * 0.5f ), width, height };

}

bool workshop::views_cels_measure ( const cels_shown& shown, float& wide, float& high ) {

	const play::cel_sheet& sheet = *shown.sheet;

	wide = sheet.width > 0 ? static_cast < float > ( sheet.width ) : stock::abs ( shown.sprite.size.x ) * static_cast < float > ( sheet.columns );
	high = sheet.width > 0 ? static_cast < float > ( sheet.height ) : stock::abs ( shown.sprite.size.y ) * static_cast < float > ( sheet.rows );

	return wide > 0.0f && high > 0.0f && !shown.picture.empty ( );

}

workshop::cels_box workshop::views_cels_cell ( const cels_shown& shown, const cels_box& sheet, int32_t frame ) {

	float window [ 4 ] = { };

	if ( !views_cels_window ( shown, frame, window ) )
		return cels_box ( );

	float left = stock::round ( sheet.x + window [ 0 ] * sheet.width );
	float top = stock::round ( sheet.y + window [ 1 ] * sheet.height );

	return { left, top, stock::round ( sheet.x + ( window [ 0 ] + window [ 2 ] ) * sheet.width ) - left, stock::round ( sheet.y + ( window [ 1 ] + window [ 3 ] ) * sheet.height ) - top };

}

workshop::cels_box workshop::views_cels_step_box ( const shell& made, const play::cel_clip& clip, const cels_box& strip, int32_t index ) {

	float left = CELS_VIEW_GAP;

	for ( int32_t i = 0; i < index; i++ )
		left += stock::clamp ( clip.steps [ i ].hold * CELS_VIEW_STEP, CELS_VIEW_STEP * 0.5f, CELS_VIEW_STEP_MOST ) + CELS_VIEW_GAP;

	return { stock::round ( strip.x + left - made.cels.scroll ), strip.y + CELS_VIEW_GAP, stock::round ( stock::clamp ( clip.steps [ index ].hold * CELS_VIEW_STEP, CELS_VIEW_STEP * 0.5f, CELS_VIEW_STEP_MOST ) ), strip.height - 2.0f * CELS_VIEW_GAP };

}

int32_t workshop::views_cels_frame ( const shell& made, const cels_shown& shown ) {

	if ( made.play.playing || shown.clip < 0 )
		return static_cast < int32_t > ( shown.sprite.frame );

	const play::cel_clip& clip = shown.sheet->clips [ shown.clip ];

	if ( made.cels.dragging )
		return made.cels.held;

	if ( made.cels.still || !( clip.length > 0.0f ) )
		return clip.steps [ stock::clamp ( made.cels.step, 0, clip.steps.count ( ) - 1 ) ].frame;

	double gone = static_cast < double > ( os::clock_now ( ) - made.cels.began ) * 1.0e-9;
	double length = static_cast < double > ( clip.length );
	float time = static_cast < float > ( gone - stock::floor ( gone / length ) * length );

	return clip.steps [ clip.path [ play::cel_place ( clip, time ) ] ].frame;

}

void workshop::views_cels_sheet_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const float* line = gui::style_color ( made.look, gui::tone::BORDER );
	const float* mark = gui::style_color ( made.look, gui::tone::MARK );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float whole [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	cels_shown shown;
	float wide = 0.0f;
	float high = 0.0f;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !views_cels_read ( made, shown ) || !views_cels_measure ( shown, wide, high ) )
		return;

	cels_box sheet = views_cels_fit ( { x, y, width, height }, wide, high );
	const float center [ 2 ] = { sheet.x + sheet.width * 0.5f, sheet.y + sheet.height * 0.5f };
	const float size [ 2 ] = { sheet.width, sheet.height };
	int32_t now = views_cels_frame ( made, shown );

	graphics::canvas_game_picture ( paint, shown.picture, center, size, 0.0f, whole, white, false, false, !shown.sprite.smooth );

	for ( int32_t i = 0; i < play::cel_frame_count ( *shown.sheet ); i++ ) {

		cels_box cell = views_cels_cell ( shown, sheet, i );

		graphics::canvas_frame ( paint, cell.x, cell.y, cell.width, cell.height, 0.0f, 1.0f, line );

	}

	cels_box cell = views_cels_cell ( shown, sheet, now );

	graphics::canvas_frame ( paint, cell.x, cell.y, cell.width, cell.height, 0.0f, 2.0f, mark );

}

void workshop::views_cels_strip_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const float* line = gui::style_color ( made.look, gui::tone::BORDER );
	const float* mark = gui::style_color ( made.look, gui::tone::MARK );
	const float* raised = gui::style_color ( made.look, gui::tone::RAISED );
	cels_shown shown;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !views_cels_read ( made, shown ) || shown.clip < 0 )
		return;

	const play::cel_clip& clip = shown.sheet->clips [ shown.clip ];

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t i = 0; i < clip.steps.count ( ); i++ ) {

		cels_box step = views_cels_step_box ( made, clip, { x, y, width, height }, i );

		if ( step.x > x + width || step.x + step.width < x )
			continue;

		graphics::canvas_rectangle ( paint, step.x, step.y, step.width, step.height, raised );
		views_cels_picture ( paint, shown, clip.steps [ i ].frame, views_cels_fit ( step, stock::abs ( shown.sprite.size.x ), stock::abs ( shown.sprite.size.y ) ) );

		if ( !clip.steps [ i ].event.empty ( ) )
			graphics::canvas_rectangle ( paint, step.x, step.y, step.width, CELS_VIEW_GAP, mark );

		graphics::canvas_frame ( paint, step.x, step.y, step.width, step.height, 0.0f, i == made.cels.step ? 2.0f : 1.0f, i == made.cels.step ? mark : line );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_cels_preview_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const float* mark = gui::style_color ( made.look, gui::tone::MARK );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	cels_shown shown;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !views_cels_read ( made, shown ) )
		return;

	int32_t frame = views_cels_frame ( made, shown );
	cels_box cell = views_cels_fit ( { x, y, width, height }, stock::abs ( shown.sprite.size.x ), stock::abs ( shown.sprite.size.y ) );
	const play::cel_frame* marks = frame < shown.sheet->frames.count ( ) ? &shown.sheet->frames [ frame ] : nullptr;
	stock::vector2 pivot = marks && marks->pivoted ? marks->pivot : stock::vector2 { shown.sprite.pivot.x, shown.sprite.pivot.y };

	views_cels_picture ( paint, shown, frame, cell );

	auto screen = [ & ] ( stock::vector2 at ) {

		return stock::vector2 { cell.x + at.x * cell.width, cell.y + ( 1.0f - at.y ) * cell.height };

	};

	for ( int32_t i = 0; marks && i < marks->shape.count ( ); i++ ) {

		stock::vector2 from = screen ( marks->shape [ i ] );
		stock::vector2 to = screen ( marks->shape [ ( i + 1 ) % marks->shape.count ( ) ] );

		graphics::canvas_line ( paint, from.x, from.y, to.x, to.y, 1.0f, mark );

	}

	bool held = made.cels.dragging && made.cels.point == CELS_VIEW_PIVOT;
	stock::vector2 stands = screen ( held ? made.cels.drag : pivot );

	graphics::canvas_line ( paint, stands.x - CELS_VIEW_GRIP, stands.y, stands.x + CELS_VIEW_GRIP, stands.y, 1.0f, text );
	graphics::canvas_line ( paint, stands.x, stands.y - CELS_VIEW_GRIP, stands.x, stands.y + CELS_VIEW_GRIP, 1.0f, text );

	for ( int32_t i = 0; marks && i < marks->points.count ( ); i++ ) {

		bool picked = marks->points [ i ].name == made.cels.point;
		stock::vector2 at = screen ( picked && made.cels.dragging ? made.cels.drag : marks->points [ i ].at );
		float turn = marks->points [ i ].turn * CEL_RADIANS;

		graphics::canvas_line ( paint, at.x, at.y, at.x + stock::cos ( turn ) * CELS_VIEW_GRIP * 2.0f, at.y - stock::sin ( turn ) * CELS_VIEW_GRIP * 2.0f, 1.0f, picked ? mark : text );
		graphics::canvas_circle ( paint, at.x, at.y, CELS_VIEW_MARK, picked ? mark : text );

	}

}

void workshop::views_cels_picture ( graphics::canvas& paint, const cels_shown& shown, int32_t frame, const cels_box& box ) {

	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float center [ 2 ] = { box.x + box.width * 0.5f, box.y + box.height * 0.5f };
	const float size [ 2 ] = { box.width, box.height };
	float window [ 4 ] = { };

	if ( views_cels_window ( shown, frame, window ) && !shown.picture.empty ( ) )
		graphics::canvas_game_picture ( paint, shown.picture, center, size, 0.0f, window, white, false, false, !shown.sprite.smooth );

}

bool workshop::views_cels_key ( shell& made, const world::world& in, world::entity one, const world::field_record& field, stock::text& pending ) {

	gui::context& ui = made.ui;
	lathe::cels_2d held;
	bool clips = field.name == "first";
	bool cells = field.name == "shows";

	if ( field.name == "clip" || field.name == "look" || field.name == "cell" )
		return true;

	if ( made.chosen.count ( ) > 1 || !( clips || cells || field.name == "wears" ) || !world::cells_read ( in, one, in.types.cels_2d, held ) )
		return false;

	const play::cel_file* file = play::cel_find ( world::cells_text ( in, held.sheet ) );

	if ( !file )
		return false;

	if ( !file->problem.empty ( ) ) {

		if ( clips )
			ui.nodes [ gui::label ( ui, file->problem.get ( ), gui::tone::DANGER ) ].wraps = true;

		return true;

	}

	stock::list < stock::text > names;
	const play::cel_clip* clip = play::cel_clip_of ( file->made, held.clip, world::cells_text ( in, held.first ) );
	const play::cel_look* look = play::cel_look_of ( file->made, held.look, world::cells_text ( in, held.wears ) );
	int32_t picked = -1;
	bool child = !clips && !cells && file->made.looks.count ( ) > 1 && world::hierarchy_parent ( in, one ).valid ( );
	bool follows = child && held.look == 0 && !world::cells_text ( in, held.wears ) [ 0 ];

	if ( child )
		names.push ( stock::text ( CELS_VIEW_FOLLOWS ) );

	for ( const play::cel_clip& other : file->made.clips )
		if ( clips )
			names.push ( other.name );

	for ( const play::cel_look& other : file->made.looks )
		if ( !clips && !cells )
			names.push ( other.name );

	if ( cells )
		names.push ( stock::text ( CELS_VIEW_PLAYS ) );

	for ( const play::cel_frame& other : file->made.frames )
		if ( cells && !other.name.empty ( ) )
			names.push ( other.name );

	if ( names.count ( ) < ( cells ? 2 : 1 ) )
		return true;

	int32_t cell = play::cel_cell_of ( file->made, held.cell, world::cells_text ( in, held.shows ) );
	const char* shown = cells ? cell >= 0 ? file->made.frames [ cell ].name.get ( ) : CELS_VIEW_PLAYS : clips ? clip ? clip->name.get ( ) : "No such clip" : follows ? CELS_VIEW_FOLLOWS : look ? look->name.get ( ) : "No such look";
	int32_t row = gui::row ( ui, field.name.get ( ), made.look.space );
	int32_t name = gui::label ( ui, cells ? "Cell" : clips ? "Clip" : "Look", gui::tone::TEXT_DIM );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small;
	gui::tip ( ui, name, field.tip.get ( ) );

	int32_t place = ui.nodes.count ( );

	if ( made.play.playing )
		gui::label ( ui, shown, gui::tone::TEXT, 1 );
	else if ( gui::choice ( ui, field.name.get ( ), shown, names, picked ) && picked >= 0 && picked < names.count ( ) && !( names [ picked ] == shown ) )
		pending = action_line ( "cels_use" ).entity ( "id", made.selected ).text ( cells ? "cell" : clips ? "clip" : "look", ( cells || child ) && picked == 0 ? stock::text ( ) : names [ picked ] ).take ( );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

	return true;

}
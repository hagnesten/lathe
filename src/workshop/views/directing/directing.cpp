#include "workshop/views/directing/directing.h"
#include "workshop/calling/calling.h"
#include "workshop/hiding/hiding.h"
#include "workshop/naming/naming.h"
#include "workshop/views/motion/motion.h"
#include "workshop/views/picking/picking.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/viewport/viewport.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"

void workshop::views_directing ( shell& made ) {

	gui::context& ui = made.ui;
	world::entity scene;
	lathe::cutscene what;
	bool loaded = views_directing_load ( made, scene, what );
	int32_t box = gui::panel ( ui, "cutscene", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ box ].id );

	gui::grow ( ui, box, 1.0f );
	views_directing_bar ( made, loaded, what );

	if ( loaded )
		views_directing_run ( made, what );

	int32_t both = gui::row ( ui, "cutscene both", made.look.space_small );

	gui::grow ( ui, both, 1.0f );

	int32_t at = gui::viewport ( ui, "cutscene lanes", views_directing_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	gui::grow ( ui, at, 1.0f );

	if ( loaded && made.directing.picture && room && room->width >= CUTSCENE_PICTURE_BESIDE ) {

		int32_t picture = gui::viewport ( ui, "cutscene picture", views_directing_picture, &made );

		gui::grow ( ui, picture, CUTSCENE_PICTURE );

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( before )
		views_directing_input ( made, before->x, before->y, before->width, before->height );

}

bool workshop::views_directing_load ( const shell& made, world::entity& scene, lathe::cutscene& what ) {

	return made.at && !made.play.playing && directing_read ( *made.at, made.directing.scene, scene, what );

}

void workshop::views_directing_bar ( shell& made, bool loaded, const lathe::cutscene& what ) {

	gui::context& ui = made.ui;
	directing_sheet& sheet = made.directing;
	int32_t bar = gui::row ( ui, "cutscene bar", made.look.space_small );
	bool ready = made.doc && made.doc->in && !made.play.playing;
	stock::list < stock::text > names;
	stock::list < uint64_t > ids;
	int32_t chosen = -1;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( ready ) {

		world::world& in = *made.doc->in;
		world::query_walk walk;
		world::query_chunk chunk;

		while ( in.types.cutscene >= 0 && world::query_each ( in, in.types.cutscene, walk, chunk ) ) {

			for ( int32_t r = 0; r < chunk.count; r++ ) {

				uint64_t key = world::scene_key ( in, chunk.ids [ r ] );

				if ( key == sheet.scene )
					chosen = names.count ( );

				names.push ( naming_title ( in, chunk.ids [ r ] ) );
				ids.push ( key );

			}

		}

	}

	if ( !names.empty ( ) ) {

		int32_t picked = chosen < 0 ? 0 : chosen;

		if ( gui::choice ( ui, "cutscene shown", chosen < 0 ? "Pick a cutscene" : names [ picked ].get ( ), names, picked ) )
			shell_act ( made, action_line ( "cutscene_edit" ).entity ( "id", ids [ picked ] ).take ( ).get ( ) );

	} else {

		gui::label ( ui, made.play.playing ? "Stop the game to edit cutscenes" : "No cutscenes", gui::tone::TEXT_DIM );

	}

	if ( ready && views_space_tool_button ( made, "New cutscene", "cutscene_make", gui::glyph::FILM, false ) )
		shell_act ( made, "cutscene_make" );

	if ( !loaded ) {

		gui::end ( ui );

		return;

	}

	int32_t room = gui::row ( ui, "cutscene rule", 0.0f );
	int32_t rule = gui::column ( ui, "line" );

	ui.nodes [ room ].padding = 3.0f;
	ui.nodes [ rule ].fill = gui::tone::BORDER;
	ui.nodes [ rule ].want_width = 1.0f;
	ui.nodes [ rule ].want_height = made.look.control_height - 14.0f;
	gui::end ( ui );
	gui::end ( ui );

	if ( views_space_tool_button ( made, sheet.playing ? "Pause" : "Play", "cutscene_play", sheet.playing ? gui::glyph::PAUSE : gui::glyph::PLAY, sheet.playing ) )
		shell_act ( made, "cutscene_play" );

	gui::label ( ui, stock::writer ( ).fixed ( sheet.time, 2 ).add ( " / " ).fixed ( what.length, 2 ).add ( " s" ).get ( ), gui::tone::TEXT_DIM );
	gui::space ( ui, "cutscene gap", 1.0f );

	stock::list < stock::text > kinds;
	int32_t kind = -1;

	for ( uint32_t i = 0; i < DIRECTING_KINDS; i++ )
		kinds.push ( stock::text ( directing_label ( i ) ) );

	if ( gui::choice ( ui, "cutscene part", "Add part", kinds, kind ) && kind >= 0 )
		shell_act ( made, action_line ( "cutscene_part_add" ).entity ( "id", sheet.scene ).text ( "kind", directing_word ( static_cast < uint32_t > ( kind ) ) ).take ( ).get ( ) );

	if ( views_space_tool_button ( made, "Picture", "cutscene_edit", gui::glyph::CAMERA, sheet.picture ) )
		sheet.picture = !sheet.picture;

	gui::end ( ui );

}

void workshop::views_directing_run ( shell& made, const lathe::cutscene& what ) {

	directing_sheet& sheet = made.directing;
	double now = made.ui.pointer.time;
	double step = now > sheet.clock && sheet.clock > 0.0 ? stock::min ( now - sheet.clock, ANIMATION_STEP_MOST ) : 0.0;

	sheet.clock = now;

	if ( !sheet.playing )
		return;

	float next = sheet.time + static_cast < float > ( step ) * stock::max ( what.speed, 0.0f );

	if ( next >= what.length ) {

		sheet.playing = what.loop && what.length > 0.0f;
		next = sheet.playing ? stock::wrap ( next, 0.0f, what.length ) : what.length;

	}

	directing_to ( *made.at, next );

}

void workshop::views_directing_blocks ( const shell& made, world::entity scene, stock::list < cut_block >& out ) {

	const world::world& in = *made.doc->in;
	const world::entity* below = nullptr;
	int32_t count = world::hierarchy_children ( in, scene, below );

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		cut_block one;

		if ( !world::cells_read ( in, below [ i ], in.types.cut_part, one.part ) )
			continue;

		one.id = world::scene_key ( in, below [ i ] );
		one.label = views_directing_label ( in, one.part );

		if ( made.directing.drag != directing_drag::NONE && made.directing.part == one.id && made.directing.moved ) {

			one.part.start = made.directing.next_start;
			one.part.length = made.directing.next_length;
			one.part.lane = made.directing.next_lane;

		}

		out.push ( one );

	}

}

int32_t workshop::views_directing_lanes ( const stock::list < cut_block >& blocks ) {

	int32_t highest = -1;

	for ( const cut_block& one : blocks )
		highest = stock::max ( highest, one.part.lane );

	return stock::clamp ( highest + 2, CUTSCENE_LANES_LEAST, DIRECTING_LANES );

}

workshop::sheet_box workshop::views_directing_box ( const shell& made, float x, float y, float width, float height, float span ) {

	sheet_box box;

	box.x = x;
	box.y = y;
	box.width = width;
	box.height = height;
	box.time_left = x + stock::min ( ANIMATION_NAMES, width * 0.3f ) + made.look.space;
	box.time_right = stock::max ( box.time_left + 1.0f, x + width - made.look.space_large );
	box.rows_top = y + ANIMATION_RULER;
	box.rows_bottom = y + height;
	box.scale = ( box.time_right - box.time_left ) / stock::max ( span, 0.001f ) * made.directing.near.zoom;
	box.offset = made.directing.near.offset;

	return box;

}

stock::text workshop::views_directing_label ( const world::world& in, const lathe::cut_part& part ) {

	world::entity target = world::cells_link ( in, part.target );
	stock::text words ( world::cells_text ( in, part.words ) );
	stock::text file ( world::cells_text ( in, part.file ) );

	if ( part.kind == lathe::CUT_SOUND && !file.empty ( ) )
		return stock::path_stem ( file );

	if ( ( part.kind == lathe::CUT_WORDS || part.kind == lathe::CUT_SEND || part.kind == lathe::CUT_MOTION ) && !words.empty ( ) )
		return words;

	if ( part.kind == lathe::CUT_CLIP && world::cells_link ( in, part.with ).valid ( ) )
		return naming_title ( in, world::cells_link ( in, part.with ) );

	return target.valid ( ) ? naming_title ( in, target ) : stock::text ( directing_label ( part.kind ) );

}

gui::glyph workshop::views_directing_glyph ( uint32_t kind ) {

	const gui::glyph shapes [ DIRECTING_KINDS ] = { gui::glyph::CAMERA, gui::glyph::SOUND, gui::glyph::SPEECH, gui::glyph::PERSON, gui::glyph::CURVE, gui::glyph::EYE, gui::glyph::HIDDEN, gui::glyph::BOLT, gui::glyph::FILM };

	return shapes [ kind < DIRECTING_KINDS ? kind : 0 ];

}

void workshop::views_directing_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	world::entity scene;
	lathe::cutscene what;
	stock::list < cut_block > blocks;
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* line = gui::style_color ( made.look, gui::tone::BORDER );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::PANEL ) );

	if ( !views_directing_load ( made, scene, what ) ) {

		views_scene_words ( made, paint, "Pick a cutscene above, or make one with New cutscene", x + made.look.space_large, y + made.look.space_large, dim );

		return;

	}

	float span = directing_span ( *made.doc->in, scene, what );
	sheet_box box = views_directing_box ( made, x, y, width, height, span );

	views_directing_blocks ( made, scene, blocks );

	int32_t lanes = views_directing_lanes ( blocks );

	graphics::canvas_clip_push ( paint, x, y, width, height );
	graphics::canvas_clip_push ( paint, x, box.rows_top, width, stock::max ( box.rows_bottom - box.rows_top, 0.0f ) );

	for ( int32_t i = 0; i < lanes; i++ ) {

		float top = box.rows_top + static_cast < float > ( i ) * CUTSCENE_LANE - made.directing.scroll;
		const cut_block* first = nullptr;

		if ( top > box.rows_bottom || top + CUTSCENE_LANE < box.rows_top )
			continue;

		for ( const cut_block& one : blocks )
			if ( one.part.lane == i && ( !first || one.part.start < first->part.start ) )
				first = &one;

		graphics::canvas_rectangle ( paint, x, top + CUTSCENE_LANE - 1.0f, width, 1.0f, line );

		if ( !first )
			continue;

		world::entity target = world::cells_link ( *made.doc->in, first->part.target );
		stock::text name = target.valid ( ) ? naming_title ( *made.doc->in, target ) : stock::text ( directing_label ( first->part.kind ) );
		float left = x + made.look.space + ICON_SIZE + made.look.space_small;

		gui::paint_icon ( made.ui, views_directing_glyph ( first->part.kind ), x + made.look.space, stock::round ( top + ( CUTSCENE_LANE - ICON_SIZE ) * 0.5f ), ICON_SIZE, dim, paint );
		views_motion_words ( made, paint, gui::paint_fit ( made.ui, name, made.look.text, box.time_left - made.look.space - left ).get ( ), left, top + CUTSCENE_LANE * 0.5f, text );

	}

	graphics::canvas_clip_pop ( paint );
	views_directing_ruler ( made, box, what.rate, span, paint );
	graphics::canvas_clip_push ( paint, box.time_left - 1.0f, box.rows_top, stock::max ( x + width - box.time_left + 1.0f, 0.0f ), stock::max ( box.rows_bottom - box.rows_top, 0.0f ) );

	for ( const cut_block& one : blocks )
		views_directing_block ( made, box, one, paint );

	float end = stock::round ( views_animation_x ( box, what.length ) );
	const float shade [ 4 ] = { 0.0f, 0.0f, 0.0f, made.dark ? 0.35f : 0.12f };

	if ( end < x + width )
		graphics::canvas_rectangle ( paint, end, box.rows_top, x + width - end, box.rows_bottom - box.rows_top, shade );

	graphics::canvas_clip_pop ( paint );
	graphics::canvas_rectangle ( paint, box.time_left - made.look.space * 0.5f, y, 1.0f, height, line );

	float head = stock::round ( views_animation_x ( box, made.directing.time ) );
	const float* mark = gui::style_color ( made.look, gui::tone::MARK );

	if ( views_animation_inside ( box, head ) ) {

		graphics::canvas_rectangle ( paint, head - 0.5f, y, 2.0f, height, mark );
		graphics::canvas_rectangle ( paint, head - 5.0f, y + 2.0f, 11.0f, ANIMATION_RULER - 8.0f, mark );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_directing_ruler ( const shell& made, const sheet_box& box, float rate, float span, graphics::canvas& paint ) {

	const float steps [ 12 ] = { 0.1f, 0.2f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 15.0f, 30.0f, 60.0f, 120.0f, 300.0f };
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* line = gui::style_color ( made.look, gui::tone::BORDER );
	float label = steps [ 11 ];

	for ( int32_t i = 11; i >= 0; i-- )
		if ( steps [ i ] * box.scale >= ANIMATION_LABEL_GAP )
			label = steps [ i ];

	float tick = rate > 0.0f && box.scale / rate >= 5.0f ? 1.0f / rate : label / 5.0f;
	int32_t first = static_cast < int32_t > ( box.offset / tick );

	graphics::canvas_rectangle ( paint, box.x, box.y, box.width, ANIMATION_RULER, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_rectangle ( paint, box.x, box.y + ANIMATION_RULER - 1.0f, box.width, 1.0f, line );

	for ( int32_t i = first; static_cast < float > ( i ) * tick <= span + 0.001f; i++ ) {

		float x = stock::round ( views_animation_x ( box, static_cast < float > ( i ) * tick ) );

		if ( x >= box.x + box.width )
			break;

		if ( views_animation_inside ( box, x ) )
			graphics::canvas_rectangle ( paint, x, box.y + ANIMATION_RULER - 4.0f, 1.0f, 3.0f, dim );

	}

	for ( int32_t i = static_cast < int32_t > ( box.offset / label ); static_cast < float > ( i ) * label <= span + 0.001f; i++ ) {

		float x = stock::round ( views_animation_x ( box, static_cast < float > ( i ) * label ) );
		stock::writer words;

		if ( x >= box.x + box.width )
			break;

		if ( !views_animation_inside ( box, x ) )
			continue;

		words.fixed ( static_cast < double > ( i ) * label, label < 1.0f ? 1 : 0 ).add ( " s" );
		graphics::canvas_rectangle ( paint, x, box.y + ANIMATION_RULER - 8.0f, 1.0f, 7.0f, dim );
		views_scene_words ( made, paint, words.get ( ), views_animation_beside ( x, box.x + box.width, words.size ( ) ), views_words_top ( made, box.y, ANIMATION_RULER - 1.0f ), dim );
		graphics::canvas_rectangle ( paint, x, box.rows_top, 1.0f, box.rows_bottom - box.rows_top, line );

	}

}

void workshop::views_directing_block ( const shell& made, const sheet_box& box, const cut_block& one, graphics::canvas& paint ) {

	float left = stock::round ( views_animation_x ( box, one.part.start ) );
	float right = stock::max ( stock::round ( views_animation_x ( box, one.part.start + one.part.length ) ), left + CUTSCENE_THIN );
	float top = box.rows_top + static_cast < float > ( one.part.lane ) * CUTSCENE_LANE - made.directing.scroll + CUTSCENE_INSET;
	float height = CUTSCENE_LANE - CUTSCENE_INSET * 2.0f - 1.0f;
	bool picked = made.selected == one.id;
	const float* ink = gui::style_color ( made.look, gui::tone::TEXT );

	if ( right < box.time_left || left > box.x + box.width || top > box.rows_bottom || top + height < box.rows_top )
		return;

	graphics::canvas_rounded ( paint, left, top, right - left, height, made.look.radius, gui::style_color ( made.look, picked ? gui::tone::ACCENT_SOFT : gui::tone::CONTROL_PRESS ) );
	graphics::canvas_frame ( paint, left, top, right - left, height, made.look.radius, 1.0f, gui::style_color ( made.look, picked ? gui::tone::MARK : gui::tone::BORDER ) );

	float ease = one.part.kind == lathe::CUT_CAMERA || one.part.kind == lathe::CUT_MOTION ? stock::min ( one.part.ease, one.part.length ) * box.scale : 0.0f;

	if ( ease >= 2.0f )
		graphics::canvas_rectangle ( paint, left + 1.0f, top + height - 3.0f, stock::min ( ease, right - left - 2.0f ), 2.0f, gui::style_color ( made.look, gui::tone::MARK ) );

	float from = stock::max ( left, box.time_left ) + made.look.space_small;
	float room = right - from - made.look.space_small;

	if ( room < ICON_SIZE )
		return;

	gui::paint_icon ( made.ui, views_directing_glyph ( one.part.kind ), from, stock::round ( top + ( height - ICON_SIZE ) * 0.5f ), ICON_SIZE, ink, paint );
	from += ICON_SIZE + made.look.space_small;
	room -= ICON_SIZE + made.look.space_small;

	if ( room >= ICON_SIZE )
		views_motion_words ( made, paint, gui::paint_fit ( made.ui, one.label, made.look.text, room ).get ( ), from, top + height * 0.5f, ink );

}

void workshop::views_directing_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	directing_sheet& sheet = made.directing;
	world::entity scene;
	lathe::cutscene what;
	stock::list < cut_block > blocks;

	if ( !views_directing_load ( made, scene, what ) ) {

		sheet.drag = directing_drag::NONE;

		return;

	}

	float span = directing_span ( *made.doc->in, scene, what );
	sheet_box box = views_directing_box ( made, x, y, width, height, span );
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down && over;
	float px = ui.pointer.x;
	float py = ui.pointer.y;

	views_picking_zoom ( ui, sheet.near, box.time_left, box.scale, span, over, py < box.rows_top && px >= box.time_left );
	box = views_directing_box ( made, x, y, width, height, span );
	views_directing_blocks ( made, scene, blocks );

	float most = stock::max ( 0.0f, static_cast < float > ( views_directing_lanes ( blocks ) ) * CUTSCENE_LANE - ( box.rows_bottom - box.rows_top ) );

	if ( over && ui.pointer.wheel != 0.0f && py >= box.rows_top && !ui.wheel_used ) {

		sheet.scroll -= ui.pointer.wheel * CUTSCENE_LANE * 2.0f;
		ui.wheel_used = true;

	}

	sheet.scroll = stock::clamp ( sheet.scroll, 0.0f, most );

	if ( started && py < box.rows_top && px >= box.time_left - CUTSCENE_EDGE ) {

		sheet.drag = directing_drag::SCRUB;
		sheet.playing = false;

	} else if ( started && px >= box.time_left ) {

		views_directing_grab ( made, box, blocks, px, py );

	}

	if ( sheet.drag == directing_drag::NONE )
		return;

	if ( sheet.drag == directing_drag::SCRUB ) {

		float time = directing_snap ( stock::clamp ( box.offset + ( px - box.time_left ) / box.scale, 0.0f, span ), what.rate );

		if ( ( time != sheet.time || started ) && made.at )
			directing_to ( *made.at, time );

	} else if ( ui.pointer.down ) {

		views_directing_move ( made, box, blocks, what, ui.pointer.shift );

	}

	if ( ui.pointer.down )
		return;

	bool places = sheet.drag != directing_drag::SCRUB && sheet.moved && ( sheet.next_start != sheet.start || sheet.next_length != sheet.length || sheet.next_lane != sheet.lane );

	sheet.drag = directing_drag::NONE;
	sheet.moved = false;

	if ( places )
		shell_act ( made, action_line ( "cutscene_part_place" ).entity ( "id", sheet.part ).real ( "start", sheet.next_start ).real ( "length", sheet.next_length ).number ( "lane", sheet.next_lane ).take ( ).get ( ) );

}

void workshop::views_directing_grab ( shell& made, const sheet_box& box, const stock::list < cut_block >& blocks, float px, float py ) {

	directing_sheet& sheet = made.directing;
	int32_t lane = static_cast < int32_t > ( ( py - box.rows_top + sheet.scroll ) / CUTSCENE_LANE );

	for ( int32_t i = blocks.count ( ) - 1; i >= 0; i-- ) {

		const cut_block& one = blocks [ i ];
		float left = views_animation_x ( box, one.part.start );
		float right = stock::max ( views_animation_x ( box, one.part.start + one.part.length ), left + CUTSCENE_THIN );
		bool wide = right - left > CUTSCENE_EDGE * 3.0f;

		if ( one.part.lane != lane || px < left - 1.0f || px > right + 1.0f )
			continue;

		made.selected = one.id;
		sheet.part = one.id;
		sheet.drag = px > right - CUTSCENE_EDGE && ( wide || px > right - CUTSCENE_THIN * 0.5f ) ? directing_drag::RIGHT : wide && px < left + CUTSCENE_EDGE ? directing_drag::LEFT : directing_drag::MOVE;
		sheet.from_x = px;
		sheet.from_y = py;
		sheet.start = sheet.next_start = one.part.start;
		sheet.length = sheet.next_length = one.part.length;
		sheet.lane = sheet.next_lane = one.part.lane;
		sheet.moved = false;

		return;

	}

	made.selected = sheet.scene;

}

void workshop::views_directing_move ( shell& made, const sheet_box& box, const stock::list < cut_block >& blocks, const lathe::cutscene& what, bool free ) {

	directing_sheet& sheet = made.directing;
	float across = made.ui.pointer.x - sheet.from_x;
	float down = made.ui.pointer.y - sheet.from_y;
	float least = what.rate > 0.0f ? 1.0f / what.rate : 0.01f;
	float end = sheet.start + sheet.length;

	if ( !sheet.moved && stock::abs ( across ) < 3.0f && stock::abs ( down ) < CUTSCENE_LANE * 0.5f )
		return;

	sheet.moved = true;

	if ( sheet.drag == directing_drag::MOVE ) {

		float start = stock::max ( sheet.start + across / box.scale, 0.0f );
		float ends = start + sheet.length;
		float near = free ? start : views_directing_near ( made, box, blocks, what, start );
		float far = free ? ends : views_directing_near ( made, box, blocks, what, ends );
		bool frames = near == directing_snap ( start, what.rate );

		sheet.next_start = stock::max ( frames && far != directing_snap ( ends, what.rate ) ? far - sheet.length : near, 0.0f );
		sheet.next_length = sheet.length;
		sheet.next_lane = stock::clamp ( static_cast < int32_t > ( stock::floor ( ( made.ui.pointer.y - box.rows_top + sheet.scroll ) / CUTSCENE_LANE ) ), 0, DIRECTING_LANES - 1 );

	} else if ( sheet.drag == directing_drag::LEFT ) {

		float start = sheet.start + across / box.scale;

		start = stock::clamp ( free ? start : views_directing_near ( made, box, blocks, what, start ), 0.0f, stock::max ( end - least, 0.0f ) );
		sheet.next_start = start;
		sheet.next_length = end - start;

	} else if ( sheet.drag == directing_drag::RIGHT ) {

		float ends = end + across / box.scale;

		ends = free ? ends : views_directing_near ( made, box, blocks, what, ends );
		sheet.next_length = stock::max ( ends - sheet.start, least );

	}

}

float workshop::views_directing_near ( const shell& made, const sheet_box& box, const stock::list < cut_block >& blocks, const lathe::cutscene& what, float time ) {

	float best = directing_snap ( time, what.rate );
	float nearest = CUTSCENE_NEAR / box.scale;
	stock::list < float > places;

	places.push ( made.directing.time );
	places.push ( what.length );

	for ( const cut_block& one : blocks ) {

		if ( one.id == made.directing.part )
			continue;

		places.push ( one.part.start );
		places.push ( one.part.start + one.part.length );

	}

	for ( float place : places ) {

		float gap = stock::abs ( place - time );

		if ( gap >= nearest )
			continue;

		nearest = gap;
		best = place;

	}

	return best;

}

void workshop::views_directing_picture ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	world::entity scene;
	lathe::cutscene what;
	play::drawing_eye eye;
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( width < 8.0f || height < 8.0f || !views_directing_load ( made, scene, what ) )
		return;

	world::world& in = *made.doc->in;

	if ( !directing_eye ( in, scene, made.directing.time, eye ) ) {

		views_scene_words ( made, paint, "The scene has no 3D camera", x + made.look.space_large, y + made.look.space_large, dim );

		return;

	}

	stock::list < directed_part > parts;
	stock::list < moved_motion > motions;
	hiding_state hiding;
	stock::text said;

	directing_gather ( in, scene, made.directing.time, true, 0, parts );

	for ( const directed_part& one : parts ) {

		world::entity target = world::cells_link ( in, one.part.target );
		moved_motion motion;

		if ( one.part.kind == lathe::CUT_HIDE && one.within && target.valid ( ) )
			hiding.hidden.push ( world::scene_key ( in, target ) );

		if ( one.part.kind == lathe::CUT_WORDS && one.within )
			said = stock::text ( world::cells_text ( in, one.part.words ) );

		if ( one.part.kind != lathe::CUT_MOTION || !target.valid ( ) || !world::cells_read ( in, target, in.types.animation_3d, motion.own ) )
			continue;

		lathe::animation_3d shown = motion.own;

		motion.one = target;
		world::store_text_set ( in.data, motion.words, world::cells_text ( in, one.part.words ) );
		stock::bytes_copy ( &shown.clip, &motion.words, sizeof ( motion.words ) );
		shown.time = one.part.from + one.passed * one.part.speed;
		shown.loop = one.part.loop;
		world::cells_write ( in, target, in.types.animation_3d, shown );
		motions.push ( motion );

	}

	float wide = stock::min ( width, height * CUTSCENE_ASPECT );
	float tall = wide / CUTSCENE_ASPECT;
	float left = stock::round ( x + ( width - wide ) * 0.5f );
	float top = stock::round ( y + ( height - tall ) * 0.5f );
	graphics::scene_keep& kept = made.directing.kept;

	in.shown = hiding.hidden.empty ( ) ? nullptr : hiding_shown;
	in.shown_given = &hiding;
	graphics::canvas_scene_clear ( kept.view );
	play::drawing_scene_view ( in, eye, wide / tall, kept );
	in.shown = nullptr;
	in.shown_given = nullptr;

	for ( int32_t i = motions.count ( ) - 1; i >= 0; i-- ) {

		world::cells_write ( in, motions [ i ].one, in.types.animation_3d, motions [ i ].own );
		world::store_free ( in.data, motions [ i ].words );

	}

	graphics::canvas_clip_push ( paint, left, top, wide, tall );
	graphics::canvas_scene ( paint, kept.view, left, top, wide, tall );

	if ( !said.empty ( ) ) {

		const float back [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.6f };
		const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float strip = made.look.control_height;

		graphics::canvas_rectangle ( paint, left, top + tall - strip, wide, strip, back );
		views_motion_words ( made, paint, gui::paint_fit ( made.ui, said, made.look.text, wide - made.look.space * 2.0f ).get ( ), left + made.look.space, top + tall - strip * 0.5f, white );

	}

	graphics::canvas_clip_pop ( paint );

}
#include "workshop/views/palette/palette.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/tiles/tiles.h"
#include "workshop/stamps/stamps.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/input/input.h"
#include "fonts/text/layout/layout.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity workshop::views_palette_map ( const shell& made, const world::world& in ) {

	if ( !made.doc || !made.selected || made.play.playing || made.scene.space || in.types.tile_map_2d < 0 )
		return world::entity ( );

	world::entity one = world::scenes_find ( in, made.selected );

	if ( !one.valid ( ) || !world::world_has ( in, one, in.types.tile_map_2d ) )
		return world::entity ( );

	return one;

}

workshop::palette_layout workshop::views_palette_layout ( const shell& made, const play::tiling_map& map, float x, float y, float width, float height ) {

	palette_layout made_layout;
	int32_t cells = static_cast < int32_t > ( map.columns * map.rows );
	int32_t columns = static_cast < int32_t > ( map.columns );

	if ( !map.picture || !map.picture [ 0 ] || cells <= 0 )
		return made_layout;

	bool whole = columns <= PALETTE_ACROSS_WIDE && PALETTE_PADDING * 2.0f + static_cast < float > ( columns ) * ( PALETTE_SWATCH + PALETTE_GAP ) <= width * PALETTE_WIDTH_SHARE;

	made_layout.count = cells;
	made_layout.across = whole ? columns : stock::min ( columns, PALETTE_ACROSS_MOST );

	const play::tilework_rules* rules = play::tiling_rules ( map );

	made_layout.stamps = rules ? stock::min ( rules->stamps.count ( ), PALETTE_STAMPS_MOST ) : 0;

	made_layout.rows = views_palette_rows ( cells, made_layout.across ) + views_palette_rows ( made_layout.stamps, made_layout.across );

	int32_t room = static_cast < int32_t > ( height * PALETTE_HEIGHT_SHARE / ( PALETTE_SWATCH + PALETTE_GAP ) );
	int32_t down = stock::min ( made_layout.rows, stock::max ( room, PALETTE_ROWS_LEAST ) );

	made_layout.seen = down;
	made_layout.first = stock::clamp ( made.scene.brush.sheet_row, 0, made_layout.rows - down );
	made_layout.width = PALETTE_PADDING * 2.0f + static_cast < float > ( made_layout.across ) * PALETTE_SWATCH + static_cast < float > ( made_layout.across - 1 ) * PALETTE_GAP;
	made_layout.height = PALETTE_PADDING * 2.0f + static_cast < float > ( down ) * PALETTE_SWATCH + static_cast < float > ( down - 1 ) * PALETTE_GAP + ( made_layout.stamps > 0 ? PALETTE_SPLIT : 0.0f );
	made_layout.x = x + made.look.space;
	made_layout.y = y + height - made.look.space - made_layout.height;
	made_layout.shown = made_layout.width + made.look.space * 2.0f <= width && made_layout.height + made.look.space * 2.0f <= height;

	return made_layout;

}

int32_t workshop::views_palette_rows ( int32_t cells, int32_t across ) {

	return ( cells + across - 1 ) / across;

}

int32_t workshop::views_palette_row ( const palette_layout& layout, int32_t index ) {

	return index < layout.count ? index / layout.across : views_palette_rows ( layout.count, layout.across ) + ( index - layout.count ) / layout.across;

}

bool workshop::views_palette_seen ( const palette_layout& layout, int32_t index ) {

	int32_t row = views_palette_row ( layout, index );

	return row >= layout.first && row < layout.first + layout.seen;

}

void workshop::views_palette_swatch ( const palette_layout& layout, int32_t index, float& sx, float& sy ) {

	bool stamp = index >= layout.count;
	int32_t column = ( stamp ? index - layout.count : index ) % layout.across;

	sx = layout.x + PALETTE_PADDING + static_cast < float > ( column ) * ( PALETTE_SWATCH + PALETTE_GAP );
	sy = layout.y + PALETTE_PADDING + static_cast < float > ( views_palette_row ( layout, index ) - layout.first ) * ( PALETTE_SWATCH + PALETTE_GAP ) + ( stamp ? PALETTE_SPLIT : 0.0f );

}

bool workshop::views_palette_wheel ( shell& made, float x, float y, float width, float height ) {

	const world::world* in = shell_world ( made );
	world::entity one = in ? views_palette_map ( made, *in ) : world::entity ( );
	play::tiling_map map;

	if ( !one.valid ( ) || !play::tiling_read ( *in, one, map ) )
		return false;

	palette_layout layout = views_palette_layout ( made, map, x, y, width, height );

	if ( layout.rows <= layout.seen || !views_palette_inside ( layout, made.ui.pointer.x, made.ui.pointer.y ) )
		return false;

	made.scene.brush.sheet_row = stock::clamp ( layout.first - static_cast < int32_t > ( stock::round ( made.ui.pointer.wheel * PALETTE_WHEEL_ROWS ) ), 0, layout.rows - layout.seen );

	return true;

}

void workshop::views_palette_thumb ( const shell& made, const palette_layout& layout, graphics::canvas& paint ) {

	if ( layout.rows <= layout.seen )
		return;

	float room = layout.height - PALETTE_PADDING * 2.0f;
	float tall = stock::round ( room * static_cast < float > ( layout.seen ) / static_cast < float > ( layout.rows ) );
	float down = stock::round ( ( room - tall ) * static_cast < float > ( layout.first ) / static_cast < float > ( layout.rows - layout.seen ) );

	graphics::canvas_rounded ( paint, layout.x + layout.width - PALETTE_PADDING * 0.5f - PALETTE_THUMB * 0.5f, layout.y + PALETTE_PADDING + down, PALETTE_THUMB, tall, PALETTE_THUMB * 0.5f, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );

}

int32_t workshop::views_palette_hit ( const palette_layout& layout, float px, float py ) {

	for ( int32_t i = 0; layout.shown && i < layout.count + layout.stamps; i++ ) {

		float sx = 0.0f;
		float sy = 0.0f;

		if ( !views_palette_seen ( layout, i ) )
			continue;

		views_palette_swatch ( layout, i, sx, sy );

		if ( px >= sx && py >= sy && px < sx + PALETTE_SWATCH && py < sy + PALETTE_SWATCH )
			return i;

	}

	return -1;

}

bool workshop::views_palette_inside ( const palette_layout& layout, float px, float py ) {

	return layout.shown && px >= layout.x && py >= layout.y && px < layout.x + layout.width && py < layout.y + layout.height;

}

bool workshop::views_palette_cell ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float px, float py, int32_t& cx, int32_t& cy ) {

	play::tiling_map map;
	double wx = 0.0;
	double wy = 0.0;

	if ( !play::tiling_read ( in, one, map ) )
		return false;

	views_scene_to_world ( made.scene.camera, x, y, width, height, px, py, wx, wy );

	return play::tiling_cell_of ( map, play::drawing_place ( in, one ), wx, wy, cx, cy );

}

void workshop::views_palette_draw ( shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	world::entity one = views_palette_map ( made, in );

	if ( !one.valid ( ) )
		return;

	play::tiling_map map;
	world::placed_transform placed = play::drawing_place ( in, one );
	float px = made.ui.pointer.x;
	float py = made.ui.pointer.y;
	int32_t cx = 0;
	int32_t cy = 0;

	play::tiling_read ( in, one, map );

	palette_layout layout = views_palette_layout ( made, map, x, y, width, height );
	bool on_palette = views_palette_inside ( layout, px, py );
	bool in_view = px >= x && py >= y && px < x + width && py < y + height;

	if ( made.scene.brush.tool != BRUSHES_NONE && in_view && !on_palette && views_palette_cell ( made, in, one, x, y, width, height, px, py, cx, cy ) )
		views_palette_hover ( made, map, placed, cx, cy, paint, x, y, width, height );

	views_palette_warn ( made, map, layout, paint, x, y, width, height );

	if ( !layout.shown )
		return;

	stock::text path ( map.picture );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t hovered = on_palette ? views_palette_hit ( layout, px, py ) : -1;
	const play::tilework_rules* rules = play::tiling_rules ( map );

	graphics::canvas_rounded ( paint, layout.x, layout.y, layout.width, layout.height, made.look.radius, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, layout.x, layout.y, layout.width, layout.height, made.look.radius, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	views_palette_thumb ( made, layout, paint );

	for ( int32_t i = layout.first * layout.across; i < stock::min ( layout.count, ( layout.first + layout.seen ) * layout.across ); i++ ) {

		float sx = 0.0f;
		float sy = 0.0f;
		uint32_t index = static_cast < uint32_t > ( i );
		float center [ 2 ] = { 0.0f, 0.0f };
		float size [ 2 ] = { PALETTE_SWATCH, PALETTE_SWATCH };
		float window [ 4 ] = { static_cast < float > ( index % map.columns ) / static_cast < float > ( map.columns ), static_cast < float > ( index / map.columns ) / static_cast < float > ( map.rows ), 1.0f / static_cast < float > ( map.columns ), 1.0f / static_cast < float > ( map.rows ) };

		views_palette_swatch ( layout, i, sx, sy );
		center [ 0 ] = sx + PALETTE_SWATCH * 0.5f;
		center [ 1 ] = sy + PALETTE_SWATCH * 0.5f;
		graphics::canvas_game_picture ( paint, path, center, size, 0.0f, window, white, false, false, true );

		if ( rules && play::tilework_object ( *rules, index + 1 ) ) {

			graphics::canvas_rounded ( paint, sx + PALETTE_SWATCH - PALETTE_DOT - 2.0f, sy + 1.0f, PALETTE_DOT + 1.0f, PALETTE_DOT + 1.0f, ( PALETTE_DOT + 1.0f ) * 0.5f, gui::style_color ( made.look, gui::tone::RAISED ) );
			graphics::canvas_rounded ( paint, sx + PALETTE_SWATCH - PALETTE_DOT - 1.5f, sy + 1.5f, PALETTE_DOT, PALETTE_DOT, PALETTE_DOT * 0.5f, gui::style_color ( made.look, gui::tone::TEXT ) );

		}

		int32_t from = made.scene.brush.sheet_from;
		int32_t to = views_palette_end ( map, layout, from, hovered );
		bool dragged = from >= 0 && i % layout.across >= stock::min ( from % layout.across, to % layout.across ) && i % layout.across <= stock::max ( from % layout.across, to % layout.across ) && i / layout.across >= stock::min ( from / layout.across, to / layout.across ) && i / layout.across <= stock::max ( from / layout.across, to / layout.across );
		const play::tilework_stamp& held = made.scene.brush.stamp;
		bool picked = from >= 0 ? dragged : made.scene.brush.tool != BRUSHES_ERASE && ( held.cells.empty ( ) ? made.scene.brush.tile == index + 1 : held.name.empty ( ) && held.cells.find ( index + 1 ) >= 0 );

		if ( picked )
			graphics::canvas_frame ( paint, sx - 1.0f, sy - 1.0f, PALETTE_SWATCH + 2.0f, PALETTE_SWATCH + 2.0f, 2.0f, 2.0f, gui::style_color ( made.look, gui::tone::MARK ) );
		else if ( i == hovered )
			graphics::canvas_frame ( paint, sx, sy, PALETTE_SWATCH, PALETTE_SWATCH, 0.0f, 1.0f, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );

	}

	for ( int32_t i = 0; i < layout.stamps; i++ ) {

		const play::tilework_stamp& stamp = play::tiling_rules ( map )->stamps [ i ];
		float sx = 0.0f;
		float sy = 0.0f;

		if ( !views_palette_seen ( layout, layout.count + i ) )
			continue;

		views_palette_swatch ( layout, layout.count + i, sx, sy );

		if ( i == 0 )
			graphics::canvas_rectangle ( paint, layout.x + PALETTE_PADDING, stock::round ( sy - PALETTE_GAP - PALETTE_SPLIT * 0.5f ), layout.width - PALETTE_PADDING * 2.0f, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

		views_palette_stamp ( map, stamp, paint, sx, sy );

		if ( made.scene.brush.tool != BRUSHES_ERASE && !made.scene.brush.stamp.cells.empty ( ) && made.scene.brush.stamp.name == stamp.name )
			graphics::canvas_frame ( paint, sx - 1.0f, sy - 1.0f, PALETTE_SWATCH + 2.0f, PALETTE_SWATCH + 2.0f, 2.0f, 2.0f, gui::style_color ( made.look, gui::tone::MARK ) );
		else if ( layout.count + i == hovered )
			graphics::canvas_frame ( paint, sx, sy, PALETTE_SWATCH, PALETTE_SWATCH, 0.0f, 1.0f, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );

	}

}

void workshop::views_palette_stamp ( const play::tiling_map& map, const play::tilework_stamp& stamp, graphics::canvas& paint, float x, float y ) {

	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	stock::text path ( map.picture );
	float side = PALETTE_SWATCH / static_cast < float > ( stock::max ( stamp.width, stamp.height ) );
	float left = x + ( PALETTE_SWATCH - side * static_cast < float > ( stamp.width ) ) * 0.5f;
	float top = y + ( PALETTE_SWATCH - side * static_cast < float > ( stamp.height ) ) * 0.5f;
	const float size [ 2 ] = { side, side };

	for ( int32_t i = 0; i < stamp.cells.count ( ); i++ ) {

		if ( stamp.cells [ i ] == 0 || stamp.cells [ i ] > map.columns * map.rows )
			continue;

		uint32_t index = stamp.cells [ i ] - 1;
		const float center [ 2 ] = { left + ( static_cast < float > ( i % stamp.width ) + 0.5f ) * side, top + ( static_cast < float > ( stamp.height - 1 - i / stamp.width ) + 0.5f ) * side };
		const float window [ 4 ] = { static_cast < float > ( index % map.columns ) / static_cast < float > ( map.columns ), static_cast < float > ( index / map.columns ) / static_cast < float > ( map.rows ), 1.0f / static_cast < float > ( map.columns ), 1.0f / static_cast < float > ( map.rows ) };

		graphics::canvas_game_picture ( paint, path, center, size, 0.0f, window, white, false, false, true );

	}

}

void workshop::views_palette_region ( const shell& made, const play::tiling_map& map, const world::placed_transform& placed, int32_t from_x, int32_t from_y, int32_t across, int32_t down, graphics::canvas& paint, float x, float y, float width, float height, const float* color ) {

	if ( !play::tiling_hex ( map ) ) {

		views_palette_outline ( made, map, placed, from_x, from_y, across, down, paint, x, y, width, height, color );

		return;

	}

	for ( int32_t i = 0; i < across * down; i++ )
		views_palette_outline ( made, map, placed, from_x + i % across, from_y + i / across, 1, 1, paint, x, y, width, height, color );

}

void workshop::views_palette_hover ( const shell& made, const play::tiling_map& map, const world::placed_transform& placed, int32_t cx, int32_t cy, graphics::canvas& paint, float x, float y, float width, float height ) {

	const tile_brush& brush = made.scene.brush;
	const float* color = gui::style_color ( made.look, brush.tool == BRUSHES_ERASE ? gui::tone::TEXT : gui::tone::MARK );
	int32_t left = cx;
	int32_t bottom = cy;

	if ( brush.tool == BRUSHES_TAKE && brush.stroking ) {

		left = stock::min ( cx, brush.from_x );
		bottom = stock::min ( cy, brush.from_y );
		views_palette_region ( made, map, placed, left, bottom, stock::min ( stock::abs ( cx - brush.from_x ) + 1, TILEWORK_STAMP_SIDE ), stock::min ( stock::abs ( cy - brush.from_y ) + 1, TILEWORK_STAMP_SIDE ), paint, x, y, width, height, color );

		return;

	}

	if ( brush.tool != BRUSHES_PAINT || brush.stamp.cells.empty ( ) || brush.scatter ) {

		views_palette_outline ( made, map, placed, cx, cy, 1, 1, paint, x, y, width, height, color );

		return;

	}

	if ( brush.stroking ) {

		left = stamps_block ( cx, brush.from_x, brush.stamp.width );
		bottom = stamps_block ( cy, brush.from_y, brush.stamp.height );

	} else {

		stamps_corner ( map, brush.stamp, left, bottom );

	}

	views_palette_region ( made, map, placed, left, bottom, brush.stamp.width, brush.stamp.height, paint, x, y, width, height, color );

}

int32_t workshop::views_palette_end ( const play::tiling_map& map, const palette_layout& layout, int32_t from, int32_t hovered ) {

	int32_t columns = static_cast < int32_t > ( map.columns );

	if ( hovered < 0 || hovered >= layout.count )
		return from;

	if ( columns == layout.across )
		return hovered;

	int32_t first = stock::max ( from / layout.across * layout.across, from / columns * columns );
	int32_t last = stock::min ( first / layout.across * layout.across + layout.across, from / columns * columns + columns ) - 1;

	return stock::clamp ( from / layout.across * layout.across + hovered % layout.across, first, last );

}

void workshop::views_palette_choose ( shell& made, const palette_layout& layout, int32_t from, int32_t to ) {

	int32_t left = stock::min ( from % layout.across, to % layout.across );
	int32_t top = stock::min ( from / layout.across, to / layout.across );
	int32_t across = stock::abs ( from % layout.across - to % layout.across ) + 1;
	int32_t down = stock::abs ( from / layout.across - to / layout.across ) + 1;
	int32_t first = top * layout.across + left + 1;

	if ( across * down == 1 )
		shell_act ( made, action_line ( "tiles_pick" ).number ( "tile", first ) );
	else
		shell_act ( made, action_line ( "tiles_pick" ).entity ( "id", made.selected ).number ( "tile", first ).number ( "across", across ).number ( "down", down ) );

}

stock::text workshop::views_palette_problem ( const play::tiling_map& map ) {

	const play::tilework_file* file = play::tilework_find ( map.rules );

	if ( !file || file->problem.empty ( ) )
		return stock::text ( );

	return stock::writer ( ).add ( map.rules ).add ( " is not used: " ).add ( file->problem ).take ( );

}

void workshop::views_palette_warn ( const shell& made, const play::tiling_map& map, const palette_layout& layout, graphics::canvas& paint, float x, float y, float width, float height ) {

	stock::text problem = views_palette_problem ( map );

	if ( problem.empty ( ) || !made.font )
		return;

	fonts::text_layout laid;
	fonts::text_style style;
	float space = made.look.space;

	style.size = made.look.text;
	style.wrap = stock::min ( PALETTE_WARN_WIDTH, width - space * 2.0f - PALETTE_PADDING * 2.0f );

	if ( style.wrap <= 0.0f )
		return;

	fonts::layout_text ( *made.font, problem.get ( ), problem.size ( ), style, laid );

	float wide = stock::ceil ( laid.width ) + PALETTE_PADDING * 2.0f;
	float tall = stock::ceil ( laid.height ) + PALETTE_PADDING * 2.0f;
	float left = stock::round ( x + space );
	float top = stock::round ( ( layout.shown ? layout.y : y + height ) - space - tall );

	graphics::canvas_rounded ( paint, left, top, wide, tall, made.look.radius, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, left, top, wide, tall, made.look.radius, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );
	graphics::canvas_text ( paint, *made.font, made.ui.face, style.size, laid, left + PALETTE_PADDING, top + PALETTE_PADDING, gui::style_color ( made.look, gui::tone::TEXT ) );

}

void workshop::views_palette_outline ( const shell& made, const play::tiling_map& map, const world::placed_transform& placed, int32_t cx, int32_t cy, int32_t across, int32_t down, graphics::canvas& paint, float x, float y, float width, float height, const float* color ) {

	stock::vector2 corners [ TILEWORK_CORNERS_MOST ];
	float points [ TILEWORK_CORNERS_MOST ] [ 2 ] = { };
	int32_t count = play::tiling_outline ( map, across, down, corners );
	double lx = 0.0;
	double ly = 0.0;

	play::tiling_middle ( map, cx + ( across - 1 ) * 0.5, cy + ( down - 1 ) * 0.5, lx, ly );

	for ( int32_t c = 0; c < count; c++ ) {

		double wx = 0.0;
		double wy = 0.0;

		play::tiling_place ( placed, lx + corners [ c ].x, ly + corners [ c ].y, wx, wy );
		views_scene_to_screen ( made.scene.camera, x, y, width, height, wx, wy, points [ c ] [ 0 ], points [ c ] [ 1 ] );

	}

	for ( int32_t c = 0; c < count; c++ )
		graphics::canvas_line ( paint, points [ c ] [ 0 ], points [ c ] [ 1 ], points [ ( c + 1 ) % count ] [ 0 ], points [ ( c + 1 ) % count ] [ 1 ], 2.0f, color );

}

bool workshop::views_palette_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	tile_brush& brush = made.scene.brush;

	if ( !made.doc || !made.doc->in || made.play.playing ) {

		brush.stroking = false;

		return false;

	}

	world::world& in = *made.doc->in;

	if ( brush.stroking ) {

		world::entity held = world::scenes_find ( in, brush.id );
		int32_t cx = 0;
		int32_t cy = 0;

		if ( ui.pointer.down && held.valid ( ) ) {

			if ( views_palette_cell ( made, in, held, x, y, width, height, ui.pointer.x, ui.pointer.y, cx, cy ) && ( cx != brush.last_x || cy != brush.last_y ) ) {

				if ( brush.tool != BRUSHES_TAKE )
					brush.painted += tiles_line ( in, held, brush.last_x, brush.last_y, cx, cy, stamps_source ( brush ) );

				brush.last_x = cx;
				brush.last_y = cy;

			}

			return true;

		}

		views_palette_finish ( made, in );

		return true;

	}

	world::entity one = views_palette_map ( made, in );

	if ( !one.valid ( ) )
		return false;

	bool started = ui.pointer.down && !ui.was_down;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	play::tiling_map map;

	play::tiling_read ( in, one, map );

	palette_layout layout = views_palette_layout ( made, map, x, y, width, height );

	if ( over && views_palette_inside ( layout, ui.pointer.x, ui.pointer.y ) ) {

		int32_t index = views_palette_hit ( layout, ui.pointer.x, ui.pointer.y );

		if ( started && index >= layout.count )
			shell_act ( made, action_line ( "stamp_use" ).entity ( "id", made.selected ).text ( "name", play::tiling_rules ( map )->stamps [ index - layout.count ].name ) );
		else if ( started )
			brush.sheet_from = index;

		if ( !ui.pointer.down && brush.sheet_from >= 0 )
			views_palette_choose ( made, layout, brush.sheet_from, views_palette_end ( map, layout, brush.sheet_from, index ) );

		if ( !ui.pointer.down )
			brush.sheet_from = -1;

		return true;

	}

	if ( !ui.pointer.down )
		brush.sheet_from = -1;
	else if ( brush.sheet_from >= 0 )
		return true;

	int32_t cx = 0;
	int32_t cy = 0;

	if ( brush.tool == BRUSHES_NONE || !started || !over || !views_palette_cell ( made, in, one, x, y, width, height, ui.pointer.x, ui.pointer.y, cx, cy ) )
		return brush.tool != BRUSHES_NONE && started && over;

	brush.id = made.selected;
	brush.before = journal_capture ( in, one, in.types.tile_map_2d );
	brush.stroking = true;
	brush.painted = 0;
	brush.from_x = cx;
	brush.from_y = cy;

	if ( brush.tool != BRUSHES_TAKE && !brush.stamp.cells.empty ( ) )
		stamps_corner ( map, brush.stamp, brush.from_x, brush.from_y );

	if ( brush.tool == BRUSHES_FILL ) {

		brush.painted = tiles_flood ( in, one, cx, cy, stamps_source ( brush ) );
		views_palette_finish ( made, in );

		return true;

	}

	if ( brush.tool != BRUSHES_TAKE )
		brush.painted = stamps_dab ( in, one, cx, cy, stamps_source ( brush ) );

	brush.last_x = cx;
	brush.last_y = cy;

	return true;

}

void workshop::views_palette_finish ( shell& made, world::world& in ) {

	tile_brush& brush = made.scene.brush;
	world::entity held = world::scenes_find ( in, brush.id );

	if ( brush.tool == BRUSHES_TAKE && brush.stroking ) {

		int32_t across = stock::min ( stock::abs ( brush.last_x - brush.from_x ) + 1, TILEWORK_STAMP_SIDE );
		int32_t down = stock::min ( stock::abs ( brush.last_y - brush.from_y ) + 1, TILEWORK_STAMP_SIDE );

		shell_act ( made, action_line ( "tiles_take" ).entity ( "id", brush.id ).number ( "x", stock::min ( brush.last_x, brush.from_x ) ).number ( "y", stock::min ( brush.last_y, brush.from_y ) ).number ( "width", across ).number ( "height", down ) );
		brush.stroking = false;
		brush.last_x = -1;
		brush.last_y = -1;

		return;

	}

	brush.stroking = false;
	brush.last_x = -1;
	brush.last_y = -1;

	if ( !held.valid ( ) )
		return;

	stock::text after = journal_capture ( in, held, in.types.tile_map_2d );

	if ( after == brush.before )
		return;

	const char* titles [ 4 ] = { "Paint tiles", "Paint tiles", "Erase tiles", "Fill tiles" };

	journal_record ( *made.doc, brush.id, in.types.tile_map_2d, brush.before, titles [ brush.tool ] );
	shell_say ( made, stock::writer ( ).add ( brush.tool == BRUSHES_ERASE ? "erased in " : brush.tool == BRUSHES_FILL ? "filled in " : "painted in " ).add ( naming_title ( in, held ) ).get ( ) );

}

void workshop::views_palette_tools ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );

	if ( !in || !views_palette_map ( made, *in ).valid ( ) )
		return;

	const char* actions [ 4 ] = { "tiles_brush", "tiles_eraser", "tiles_bucket", "tiles_taker" };
	const char* titles [ 4 ] = { "Brush", "Eraser", "Fill", "Take" };
	const gui::glyph shapes [ 4 ] = { gui::glyph::BRUSH, gui::glyph::ERASER, gui::glyph::BUCKET, gui::glyph::TAKE };
	int32_t room = gui::row ( ui, "tiles rule", 0.0f );

	ui.nodes [ room ].padding = 3.0f;

	int32_t rule = gui::column ( ui, "line" );

	ui.nodes [ rule ].fill = gui::tone::BORDER;
	ui.nodes [ rule ].want_width = 1.0f;
	ui.nodes [ rule ].want_height = made.look.control_height - 14.0f;
	gui::end ( ui );
	gui::end ( ui );

	for ( int32_t i = 0; i < 4; i++ )
		if ( views_space_tool_button ( made, titles [ i ], actions [ i ], shapes [ i ], made.scene.brush.tool == i + 1 ) )
			shell_act ( made, actions [ i ] );

	if ( !made.scene.brush.stamp.cells.empty ( ) && views_space_tool_button ( made, "Scatter", "tiles_scatter", gui::glyph::SCATTER, made.scene.brush.scatter ) )
		shell_act ( made, "tiles_scatter" );

}
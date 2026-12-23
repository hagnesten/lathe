#include "workshop/views/palette/palette.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/tiles/tiles.h"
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
	int32_t cells = static_cast < int32_t > ( stock::min < uint32_t > ( map.columns * map.rows, PALETTE_SHOWN_MOST ) );

	if ( !map.picture || !map.picture [ 0 ] || cells <= 0 )
		return made_layout;

	made_layout.count = cells;
	made_layout.across = stock::min ( static_cast < int32_t > ( map.columns ), PALETTE_ACROSS_MOST );

	int32_t down = ( cells + made_layout.across - 1 ) / made_layout.across;

	made_layout.width = PALETTE_PADDING * 2.0f + static_cast < float > ( made_layout.across ) * PALETTE_SWATCH + static_cast < float > ( made_layout.across - 1 ) * PALETTE_GAP;
	made_layout.height = PALETTE_PADDING * 2.0f + static_cast < float > ( down ) * PALETTE_SWATCH + static_cast < float > ( down - 1 ) * PALETTE_GAP;
	made_layout.x = x + made.look.space;
	made_layout.y = y + height - made.look.space - made_layout.height;
	made_layout.shown = made_layout.width + made.look.space * 2.0f <= width && made_layout.height + made.look.space * 2.0f <= height;

	return made_layout;

}

void workshop::views_palette_swatch ( const palette_layout& layout, int32_t index, float& sx, float& sy ) {

	sx = layout.x + PALETTE_PADDING + static_cast < float > ( index % layout.across ) * ( PALETTE_SWATCH + PALETTE_GAP );
	sy = layout.y + PALETTE_PADDING + static_cast < float > ( index / layout.across ) * ( PALETTE_SWATCH + PALETTE_GAP );

}

int32_t workshop::views_palette_hit ( const palette_layout& layout, float px, float py ) {

	for ( int32_t i = 0; layout.shown && i < layout.count; i++ ) {

		float sx = 0.0f;
		float sy = 0.0f;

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
		views_palette_outline ( made, map, placed, cx, cy, paint, x, y, width, height, gui::style_color ( made.look, made.scene.brush.tool == BRUSHES_ERASE ? gui::tone::TEXT : gui::tone::ACCENT ) );

	views_palette_warn ( made, map, layout, paint, x, y, width, height );

	if ( !layout.shown )
		return;

	stock::text path ( map.picture );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t hovered = on_palette ? views_palette_hit ( layout, px, py ) : -1;

	graphics::canvas_rounded ( paint, layout.x, layout.y, layout.width, layout.height, made.look.radius, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_frame ( paint, layout.x, layout.y, layout.width, layout.height, made.look.radius, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	for ( int32_t i = 0; i < layout.count; i++ ) {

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

		bool picked = made.scene.brush.tool != BRUSHES_ERASE && made.scene.brush.tile == index + 1;

		if ( picked )
			graphics::canvas_frame ( paint, sx - 1.0f, sy - 1.0f, PALETTE_SWATCH + 2.0f, PALETTE_SWATCH + 2.0f, 2.0f, 2.0f, gui::style_color ( made.look, gui::tone::ACCENT ) );
		else if ( i == hovered )
			graphics::canvas_frame ( paint, sx, sy, PALETTE_SWATCH, PALETTE_SWATCH, 0.0f, 1.0f, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );

	}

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

void workshop::views_palette_outline ( const shell& made, const play::tiling_map& map, const world::placed_transform& placed, int32_t cx, int32_t cy, graphics::canvas& paint, float x, float y, float width, float height, const float* color ) {

	stock::vector2 corners [ TILEWORK_CORNERS_MOST ];
	float points [ TILEWORK_CORNERS_MOST ] [ 2 ] = { };
	int32_t count = play::tiling_outline ( map, 1, 1, corners );
	double lx = 0.0;
	double ly = 0.0;

	play::tiling_middle ( map, cx, cy, lx, ly );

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

				uint32_t value = brush.tool == BRUSHES_ERASE ? 0u : brush.tile;

				brush.painted += brush.last_x >= 0 ? tiles_line ( in, held, brush.last_x, brush.last_y, cx, cy, value ) : ( play::tiling_set ( in, held, cx, cy, value ) ? 1 : 0 );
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

		int32_t index = started ? views_palette_hit ( layout, ui.pointer.x, ui.pointer.y ) : -1;

		if ( index >= 0 )
			shell_act ( made, action_line ( "tiles_pick" ).number ( "tile", index + 1 ) );

		return true;

	}

	int32_t cx = 0;
	int32_t cy = 0;

	if ( brush.tool == BRUSHES_NONE || !started || !over || !views_palette_cell ( made, in, one, x, y, width, height, ui.pointer.x, ui.pointer.y, cx, cy ) )
		return brush.tool != BRUSHES_NONE && started && over;

	brush.id = made.selected;
	brush.before = journal_capture ( in, one, in.types.tile_map_2d );
	brush.stroking = true;
	brush.painted = 0;

	if ( brush.tool == BRUSHES_FILL ) {

		brush.painted = tiles_flood ( in, one, cx, cy, brush.tile );
		views_palette_finish ( made, in );

		return true;

	}

	brush.painted = play::tiling_set ( in, one, cx, cy, brush.tool == BRUSHES_ERASE ? 0u : brush.tile ) ? 1 : 0;
	brush.last_x = cx;
	brush.last_y = cy;

	return true;

}

void workshop::views_palette_finish ( shell& made, world::world& in ) {

	tile_brush& brush = made.scene.brush;
	world::entity held = world::scenes_find ( in, brush.id );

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

	const char* actions [ 3 ] = { "tiles_brush", "tiles_eraser", "tiles_bucket" };
	const char* titles [ 3 ] = { "Brush", "Eraser", "Fill" };
	const gui::glyph shapes [ 3 ] = { gui::glyph::BRUSH, gui::glyph::ERASER, gui::glyph::BUCKET };
	int32_t room = gui::row ( ui, "tiles rule", 0.0f );

	ui.nodes [ room ].padding = 3.0f;

	int32_t rule = gui::column ( ui, "line" );

	ui.nodes [ rule ].fill = gui::tone::BORDER;
	ui.nodes [ rule ].want_width = 1.0f;
	ui.nodes [ rule ].want_height = made.look.control_height - 14.0f;
	gui::end ( ui );
	gui::end ( ui );

	for ( int32_t i = 0; i < 3; i++ )
		if ( views_space_tool_button ( made, titles [ i ], actions [ i ], shapes [ i ], made.scene.brush.tool == i + 1 ) )
			shell_act ( made, actions [ i ] );

}
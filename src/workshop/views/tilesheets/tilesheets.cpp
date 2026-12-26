#include "workshop/views/tilesheets/tilesheets.h"
#include "workshop/tilesheets/tilesheets.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/inspector/inspector.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "image/decoding/decoding.h"
#include "image/tilesheet/tilesheet.h"
#include "play/tiling/tiling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_tilesheets_row ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	tilesheet_cut& cut = made.sheet_cut;
	play::tiling_map map;

	if ( made.play.playing || made.chosen.count ( ) > 1 || !play::tiling_read ( in, one, map ) || !map.picture || !map.picture [ 0 ] )
		return;

	if ( cut.id != made.selected ) {

		stock::text file;
		stock::text part;

		cut = tilesheet_cut ( );
		cut.id = made.selected;

		if ( image::decoding_split ( stock::text ( map.picture ), file, part ) && part.starts ( "tiles=" ) && !image::tilesheet_size ( part.get ( ) + 6, cut.width, cut.height ) ) {

			cut.width = TILESHEETS_PIXELS;
			cut.height = TILESHEETS_PIXELS;

		}

	}

	views_tilesheets_name ( made, "tile pixels", "Tile pixels", "How wide and high a tile of the picture is, in pixels. Cut works out the columns and rows from it" );
	views_tilesheets_side ( made, "tile wide", "How wide a tile is, in pixels", cut.width );
	views_tilesheets_side ( made, "tile high", "How high a tile is, in pixels", cut.height );

	if ( shell_button ( made, "Cut", "tiles_sheet" ) )
		pending = action_line ( "tiles_sheet" ).entity ( "id", made.selected ).number ( "width", cut.width ).number ( "height", cut.height ).take ( );

	gui::end ( ui );

}

int32_t workshop::views_tilesheets_name ( shell& made, const char* key, const char* name, const char* tip ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space );
	int32_t label = gui::label ( ui, name, gui::tone::TEXT_DIM );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::size ( ui, label, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, label );
	ui.nodes [ label ].inset = PAINT_ARROW + made.look.space_small;
	gui::tip ( ui, label, tip );

	return row;

}

void workshop::views_tilesheets_places ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	play::tiling_map map;
	uint32_t tile = made.scene.brush.tile;

	if ( made.play.playing || made.chosen.count ( ) > 1 || !play::tiling_read ( in, one, map ) || tile == 0 )
		return;

	const play::tilework_file* file = play::tilework_find ( map.rules );

	if ( !file || !file->problem.empty ( ) )
		return;

	const stock::text* placed = play::tilework_object ( file->rules, tile );
	stock::text shown = placed ? *placed : stock::text ( );
	stock::text typed;

	views_tilesheets_name ( made, "tile places", stock::writer ( ).add ( "Tile " ).number ( tile ).add ( " places" ).get ( ), "A pattern that is put at every cell the tile picked in the palette is painted in, once the game runs" );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "pattern", shown.get ( ), typed ) ) && !( typed == shown ) )
		pending = action_line ( "tiles_place" ).entity ( "id", made.selected ).number ( "tile", tile ).text ( "pattern", typed ).take ( );

	gui::field_hint ( ui, field, "Nothing" );
	gui::grow ( ui, field, 1.0f );

	int32_t button = ui.nodes.count ( );

	if ( shell_icon_tool ( made, "Browse", "tiles_place", gui::glyph::FOLDER, gui::tone::NONE ) )
		made.sheet_cut.browse = tile;

	gui::size ( ui, button, made.look.control_height, made.look.control_height );
	gui::tip ( ui, button, "Pick it with the system's file dialog" );
	gui::end ( ui );

}

bool workshop::views_tilesheets_side ( shell& made, const char* key, const char* tip, int32_t& value ) {

	gui::context& ui = made.ui;
	double got = 0.0;
	int32_t field = ui.nodes.count ( );
	int32_t done = gui::number ( ui, key, stock::writer ( ).number ( value ).get ( ), static_cast < double > ( value ), 1.0, got );

	gui::tip ( ui, field, tip );
	gui::grow ( ui, field, 1.0f );

	if ( ui.nodes [ field ].hovered && !ui.nodes [ field ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	if ( done == NUMBER_NONE || done == NUMBER_WRONG )
		return false;

	value = static_cast < int32_t > ( stock::clamp ( stock::round ( got ), 1.0, static_cast < double > ( TILESHEETS_PIXELS_MOST ) ) );

	return true;

}
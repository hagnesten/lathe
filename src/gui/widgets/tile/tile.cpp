#include "gui/widgets/tile/tile.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/layout/layout.h"
#include "gui/paint/paint.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

int32_t gui::tile ( context& ui, const char* key, const char* words, glyph shape, bool selected, int32_t index, const char* shown, float side ) {

	int32_t at = nodes_add ( ui, node_kind::TILE, key, index );
	bool started = ui.pointer.down && !ui.was_down;
	bool hovered = ui.nodes [ at ].hovered;
	int32_t result = TILE_NONE;

	ui.nodes [ at ].axis = node_axis::COLUMN;
	ui.nodes [ at ].align = node_align::CENTER;
	ui.nodes [ at ].selected = selected;
	ui.nodes [ at ].padding = ui.look ? ui.look->space : 8.0f;
	ui.nodes [ at ].gap = ui.look ? ui.look->space_small : 4.0f;
	ui.nodes [ at ].radius = ui.look ? ui.look->radius : 4.0f;

	if ( nodes_press ( ui, at ) )
		result = TILE_PICKED;

	if ( started && hovered && ui.pointer.twice )
		result = TILE_OPENED;

	const node& holder = ui.nodes [ ui.nodes [ at ].parent ];
	float room = holder.wraps ? holder.cell_width - ui.nodes [ at ].padding * 2.0f : 0.0f;
	stock::text whole ( words ? words : "" );
	stock::text line = room > 0.0f ? tile_line ( ui, whole, room ) : whole;

	if ( !( line == whole ) )
		ui.nodes [ at ].tip = whole;

	nodes_push ( ui, at );
	space ( ui, "above", 1.0f );

	int32_t mark = shown && shown [ 0 ] ? picture ( ui, "icon", shown, side, tone::TEXT_DIM ) : icon ( ui, "icon", shape, side, tone::TEXT_DIM );

	ui.nodes [ mark ].shape = shape;
	ui.nodes [ mark ].icon_size = stock::min ( side, TILE_ICON );

	int32_t name = label ( ui, words, tone::TEXT );

	ui.nodes [ name ].words = line;
	ui.nodes [ name ].cut_middle = true;
	space ( ui, "below", 1.0f );
	nodes_pop ( ui );

	return result;

}

int32_t gui::tile_icon ( const context& ui, int32_t at ) {

	for ( int32_t i = at + 1; at >= 0 && i < ui.nodes.count ( ); i++ )
		if ( ui.nodes [ i ].parent == at && ( ui.nodes [ i ].kind == node_kind::ICON || ui.nodes [ i ].kind == node_kind::PICTURE ) )
			return i;

	return NODES_NONE;

}

stock::text gui::tile_line ( const context& ui, const stock::text& words, float room ) {

	float size = ui.look ? ui.look->text : 16.0f;
	float width = 0.0f;
	float tall = 0.0f;
	int32_t ending = words.size ( ) - 1;

	layout_text ( ui, words.get ( ), size, width, tall );

	if ( width <= room + 0.5f )
		return words;

	while ( ending > 0 && words [ ending ] != '.' )
		ending--;

	for ( int32_t kept = ending - 1; ending > 0 && kept >= TILE_LETTERS_LEAST; kept-- ) {

		if ( ( static_cast < uint8_t > ( words [ kept ] ) & 0xC0 ) == 0x80 )
			continue;

		stock::text tried = stock::writer ( ).add ( words.part ( 0, kept ) ).add ( PAINT_DOTS ).add ( words.part ( ending + 1, words.size ( ) - ending - 1 ) ).take ( );

		layout_text ( ui, tried.get ( ), size, width, tall );

		if ( width <= room + 0.5f )
			return tried;

	}

	return paint_fit_middle ( ui, words, size, room );

}
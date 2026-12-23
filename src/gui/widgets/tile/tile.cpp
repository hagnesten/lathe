#include "gui/widgets/tile/tile.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/layout/layout.h"
#include "gui/paint/paint.h"
#include "stock/strings/writer/writer.h"

int32_t gui::tile ( context& ui, const char* key, const char* words, glyph shape, bool selected, int32_t index, const char* shown ) {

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
	stock::text lines = room > 0.0f ? tile_lines ( ui, stock::text ( words ? words : "" ), room ) : stock::text ( words ? words : "" );

	nodes_push ( ui, at );
	space ( ui, "above", 1.0f );

	if ( shown && shown [ 0 ] )
		ui.nodes [ picture ( ui, "icon", shown, TILE_ICON, tone::TEXT_DIM ) ].shape = shape;
	else
		icon ( ui, "icon", shape, TILE_ICON, tone::TEXT_DIM );

	int32_t name = label ( ui, words, tone::TEXT );

	ui.nodes [ name ].words = lines;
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

stock::text gui::tile_lines ( const context& ui, const stock::text& words, float room ) {

	float size = ui.look ? ui.look->text : 16.0f;
	float width = 0.0f;
	float tall = 0.0f;

	layout_text ( ui, words.get ( ), size, width, tall );

	if ( width <= room + 0.5f || words.size ( ) < 2 )
		return words;

	int32_t cut = 0;

	for ( int32_t i = words.size ( ) - 1; i > 0 && cut == 0; i-- ) {

		char before = words [ i - 1 ];

		if ( before != '.' && before != '-' && before != '_' && before != ' ' )
			continue;

		layout_text ( ui, words.part ( 0, i ).get ( ), size, width, tall );

		if ( width <= room + 0.5f )
			cut = i;

	}

	for ( int32_t i = words.size ( ) - 1; i > 0 && cut == 0; i-- ) {

		if ( ( static_cast < uint8_t > ( words [ i ] ) & 0xC0 ) == 0x80 )
			continue;

		layout_text ( ui, words.part ( 0, i ).get ( ), size, width, tall );

		if ( width <= room + 0.5f )
			cut = i;

	}

	if ( cut == 0 )
		return words;

	stock::text rest = words.part ( cut, words.size ( ) - cut );

	layout_text ( ui, rest.get ( ), size, width, tall );

	if ( width > room + 0.5f )
		rest = paint_fit_middle ( ui, rest, size, room );

	return stock::text ( stock::writer ( ).add ( words.part ( 0, cut ) ).letter ( '\n' ).add ( rest ).get ( ) );

}
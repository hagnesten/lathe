#include "gui/widgets/icon/icon.h"

int32_t gui::icon ( context& ui, const char* key, glyph shape, float size, tone ink, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::ICON, key, index );
	node& one = ui.nodes [ at ];

	one.shape = shape;
	one.ink = ink;
	one.want_width = size;
	one.want_height = size;

	return at;

}

int32_t gui::picture ( context& ui, const char* key, const char* path, float size, tone ink, int32_t index ) {

	int32_t at = icon ( ui, key, glyph::PICTURE, size, ink, index );

	ui.nodes [ at ].kind = node_kind::PICTURE;
	ui.nodes [ at ].words = stock::text ( path ? path : "" );

	return at;

}

void gui::with_icon ( context& ui, int32_t at, glyph shape, tone ink ) {

	if ( at < 0 || at >= ui.nodes.count ( ) )
		return;

	ui.nodes [ at ].iconic = true;
	ui.nodes [ at ].shape = shape;
	ui.nodes [ at ].icon_ink = ink;

}

void gui::icon_only ( context& ui, int32_t at ) {

	if ( at >= 0 && at < ui.nodes.count ( ) )
		ui.nodes [ at ].icon_only = true;

}

void gui::flat ( context& ui, int32_t at ) {

	if ( at >= 0 && at < ui.nodes.count ( ) )
		ui.nodes [ at ].flat = true;

}

uint32_t gui::icon_code ( glyph shape ) {

	const uint32_t codes [ ] = { 0xE8B7u, 0xE8A5u, 0xE809u, 0xE943u, 0xE91Bu, 0xE8D6u, 0xE7FCu, 0xE945u, 0xE81Cu, 0xE768u, 0xE769u, 0xE71Au, 0xE893u, 0xE7B8u, 0xE710u, 0xE7A7u, 0xE7A6u, 0xE74Du, 0xE721u, 0xE8FDu, 0xE9E9u, 0xE756u, 0xE838u, 0xE765u, 0xE722u, 0xF16Bu, 0xF126u, 0xE70Du, 0xE76Cu, 0xE711u, 0xE7C8u, 0xE713u, 0xF158u, 0xE930u, 0xE7BAu, 0xE74Eu, 0xE71Eu, 0u, 0xE706u, 0xF126u, 0xE7C2u, 0xE7ADu, 0xE740u, 0u, 0u, 0u, 0u, 0u, 0xE8ACu, 0u, 0u, 0u, 0u, 0u, 0xE71Fu, 0xE708u, 0u, 0u, 0u, 0u, 0u, 0xE718u, 0xEA39u, 0xE946u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0xE968u, 0xE8BDu, 0u };
	int32_t at = static_cast < int32_t > ( shape );

	static_assert ( sizeof ( codes ) == ICON_GLYPHS * 4 && static_cast < int32_t > ( glyph::LINK ) == ICON_GLYPHS - 1, "every glyph has a letter, or 0 when it is drawn" );

	return at >= 0 && at < ICON_GLYPHS ? codes [ at ] : 0u;

}
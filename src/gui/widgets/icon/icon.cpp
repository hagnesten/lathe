#include "gui/widgets/icon/icon.h"
#include "gui/languages/flags/flags.h"

constinit const gui::icon_row gui::icon_rows [ ICON_ROWS ] = {

	{ glyph::FOLDER, 0xE8B7u },
	{ glyph::FILE, 0xE8A5u },
	{ glyph::SCENE, 0xE809u },
	{ glyph::CODE, 0xE943u },
	{ glyph::PICTURE, 0xE91Bu },
	{ glyph::SOUND, 0xE8D6u },
	{ glyph::GAME, 0xE7FCu },
	{ glyph::LIST, 0xE945u },
	{ glyph::REPLAY, 0xE81Cu },
	{ glyph::PLAY, 0xE768u },
	{ glyph::PAUSE, 0xE769u },
	{ glyph::STOP, 0xE71Au },
	{ glyph::STEP, 0xE893u },
	{ glyph::SHIP, 0xE7B8u },
	{ glyph::ADD, 0xE710u },
	{ glyph::UNDO, 0xE7A7u },
	{ glyph::REDO, 0xE7A6u },
	{ glyph::REMOVE, 0xE74Du },
	{ glyph::SEARCH, 0xE721u },
	{ glyph::HIERARCHY, 0xE8FDu },
	{ glyph::INSPECTOR, 0xE9E9u },
	{ glyph::CONSOLE, 0xE756u },
	{ glyph::CONTENT, 0xE838u },
	{ glyph::KEYS, 0xE765u },
	{ glyph::CAMERA, 0xE722u },
	{ glyph::BOX, 0xF16Bu },
	{ glyph::CIRCLE, 0xF126u },
	{ glyph::DOWN, 0xE70Du },
	{ glyph::RIGHT, 0xE76Cu },
	{ glyph::CLOSE, 0xE711u },
	{ glyph::RECORD, 0xE7C8u },
	{ glyph::SETTINGS, 0xE713u },
	{ glyph::ENTITY, 0xF158u },
	{ glyph::CHECK, 0xE930u },
	{ glyph::WARNING, 0xE7BAu },
	{ glyph::SAVE, 0xE74Eu },
	{ glyph::ZOOM, 0xE71Eu },
	{ glyph::LIGHT, 0xE706u },
	{ glyph::SPHERE, 0xF126u },
	{ glyph::MOVE, 0xE7C2u },
	{ glyph::TURN, 0xE7ADu },
	{ glyph::SIZE, 0xE740u },
	{ glyph::RENAME, 0xE8ACu },
	{ glyph::ZOOM_OUT, 0xE71Fu },
	{ glyph::MOON, 0xE708u },
	{ glyph::PIN, 0xE718u },
	{ glyph::ERROR, 0xEA39u },
	{ glyph::INFO, 0xE946u },
	{ glyph::NETWORK, 0xE968u },
	{ glyph::SPEECH, 0xE8BDu }

};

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

void gui::with_flag ( context& ui, int32_t at, const char* code ) {

	if ( at < 0 || at >= ui.nodes.count ( ) )
		return;

	int32_t found = flags_find ( code );

	with_icon ( ui, at, glyph::GLOBE );
	ui.nodes [ at ].flag = found == FLAGS_NONE ? FLAGS_OTHER : found;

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

	for ( const icon_row& one : icon_rows )
		if ( one.shape == shape )
			return one.code;

	return 0u;

}
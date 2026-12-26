#include "workshop/targeting/targeting.h"
#include "world/types/types.h"
#include "stock/formats/lines/lines.h"
#include "content/kinds/kinds.h"

static_assert ( TYPES_ASSET_GRADE == static_cast < int32_t > ( content::asset_kind::GRADE ), "a field's color table is a grade" );

static_assert ( TYPES_ASSET_FILM == static_cast < int32_t > ( content::asset_kind::FILM ), "the kinds a field picks from keep the numbers of the files' kinds" );

static_assert ( TYPES_ASSET_FILM == static_cast < int32_t > ( content::asset_kind::FILM ), "a field's film is a film" );

static_assert ( TYPES_ASSET_SPLATS == static_cast < int32_t > ( content::asset_kind::SPLATS ), "a field's scan is a scan" );

static_assert ( TYPES_ASSET_HEIGHTS == static_cast < int32_t > ( content::asset_kind::HEIGHTS ), "a field's heights are heights" );

const char* workshop::targeting_asset_name ( int32_t asset ) {

	const char* names [ TYPES_ASSET_LAST + 1 ] = { "file", "picture", "model", "sound", "font", "map", "color table", "machine", "ragdoll", "rig", "rove", "stances", "material", "light profile", "take", "data table", "data", "tile rules file", "grains file", "cel sheet", "film", "file", "scan", "height file", "shader file", "picture or light profile", "light code file", "baked light file", "scene", "picture or height file", "mind", "deeds", "page" };

	return asset >= 0 && asset <= TYPES_ASSET_LAST ? names [ asset ] : names [ 0 ];

}

stock::text workshop::targeting_text_value ( const stock::text& words ) {

	stock::lines_writer quoted;

	stock::lines_text ( quoted, words.get ( ), words.size ( ) );

	stock::text made ( quoted.out.get ( ), quoted.out.size ( ) );

	return made.starts ( " " ) ? made.part ( 1, made.size ( ) - 1 ) : made;

}
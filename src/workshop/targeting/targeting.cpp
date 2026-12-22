#include "workshop/targeting/targeting.h"
#include "world/types/types.h"
#include "stock/formats/lines/lines.h"
#include "world/types/types.h"
#include "content/kinds/kinds.h"

static_assert ( TYPES_ASSET_TABLE == static_cast < int32_t > ( content::asset_kind::GRADE ), "a field's color table is a grade" );

static_assert ( TYPES_ASSET_STANCES == static_cast < int32_t > ( content::asset_kind::STANCES ), "the kinds a field picks from keep the numbers of the files' kinds" );

const char* workshop::targeting_asset_name ( int32_t asset ) {

	const char* names [ TYPES_ASSET_SHADE + 1 ] = { "file", "picture", "model", "sound", "font", "map", "color table", "machine", "ragdoll", "rig", "rove", "stances", "material", "light profile", "take", "data table", "data", "picture or light profile" };

	return asset >= 0 && asset <= TYPES_ASSET_SHADE ? names [ asset ] : names [ 0 ];

}

stock::text workshop::targeting_text_value ( const stock::text& words ) {

	stock::lines_writer quoted;

	stock::lines_text ( quoted, words.get ( ), words.size ( ) );

	stock::text made ( quoted.out.get ( ), quoted.out.size ( ) );

	return made.starts ( " " ) ? made.part ( 1, made.size ( ) - 1 ) : made;

}
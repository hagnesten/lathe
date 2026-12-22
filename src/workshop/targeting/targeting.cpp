#include "workshop/targeting/targeting.h"
#include "stock/formats/lines/lines.h"

const char* workshop::targeting_asset_name ( int32_t asset ) {

	const char* names [ 7 ] = { "file", "picture", "model", "sound", "font", "map", "color table" };

	return asset >= 0 && asset < 7 ? names [ asset ] : names [ 0 ];

}

stock::text workshop::targeting_text_value ( const stock::text& words ) {

	stock::lines_writer quoted;

	stock::lines_text ( quoted, words.get ( ), words.size ( ) );

	stock::text made ( quoted.out.get ( ), quoted.out.size ( ) );

	return made.starts ( " " ) ? made.part ( 1, made.size ( ) - 1 ) : made;

}
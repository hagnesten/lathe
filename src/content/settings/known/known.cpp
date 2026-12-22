#include "content/settings/known/known.h"
#include "stock/strings/text/text.h"

const content::known_setting content::known_settings [ KNOWN_SETTINGS ] = {

	{ asset_kind::PICTURE, "largest", "Largest side", "Longest side in pixels; a larger picture is made smaller", { "full", "32", "64", "128", "256", "512", "1024", "2048", "4096" } },
	{ asset_kind::PICTURE, "edges", "Fill clear pixels", "Clear pixels take the color beside them, so no dark line shows around shapes", { "no", "yes" } },
	{ asset_kind::PICTURE, "green", "Turn green over", "For a normal map made with up the other way", { "no", "yes" } },
	{ asset_kind::SOUND, "channels", "Channels", "One mixes every channel into one", { "all", "one" } },
	{ asset_kind::SOUND, "rate", "Highest rate", "Samples a second; a faster sound is resampled to it", { "full", "8000", "11025", "16000", "22050", "32000", "44100" } },
	{ asset_kind::SOUND, "level", "Raise to full level", "Makes the loudest sample 1 dB below the top", { "no", "yes" } },
	{ asset_kind::SOUND, "loop", "Loop", "The file's own loop, none, or the whole sound", { "file", "none", "whole" } },
	{ asset_kind::SOUND, "keep", "Keep as", "Exact is 16-bit samples; packed is ADPCM, a quarter of them and next to no work to play; Vorbis takes about a tenth", { "exact", "packed", "vorbis" } },
	{ asset_kind::SOUND, "quality", "Quality", "How close to the original Vorbis stays, and so how much it takes", { "middle", "low", "high", "highest" } }

};

const content::known_setting* content::known_find ( asset_kind kind, const char* name ) {

	stock::text wanted ( name );

	for ( const known_setting& one : known_settings )
		if ( one.kind == kind && wanted == one.name )
			return &one;

	return nullptr;

}

bool content::known_has ( asset_kind kind ) {

	for ( const known_setting& one : known_settings )
		if ( one.kind == kind )
			return true;

	return false;

}

int32_t content::known_option ( const known_setting& one, const char* value ) {

	stock::text wanted ( value );

	for ( int32_t i = 0; i < KNOWN_OPTIONS_MOST && one.options [ i ]; i++ )
		if ( wanted == one.options [ i ] )
			return i;

	return -1;

}
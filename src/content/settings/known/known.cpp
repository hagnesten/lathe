#include "content/settings/known/known.h"
#include "stock/strings/text/text.h"

const content::known_setting content::known_settings [ KNOWN_SETTINGS ] = {

	{ asset_kind::PICTURE, "largest", "Largest side", "Longest side in pixels; a larger picture is made smaller", { "full", "32", "64", "128", "256", "512", "1024", "2048", "4096" } },
	{ asset_kind::PICTURE, "edges", "Fill clear pixels", "Clear pixels take the color beside them, so no dark line shows around shapes", { "no", "yes" } },
	{ asset_kind::PICTURE, "heights", "Bumps from heights", "Makes a normal map of a gray picture of heights; the number is how many pixels white stands above black", { "no", "1", "2", "4", "8", "16", "32", "64" } },
	{ asset_kind::PICTURE, "green", "Turn green over", "For a normal map made with up the other way", { "no", "yes" } },
	{ asset_kind::PICTURE, "color", "Colors are", "What the numbers in the file mean: sRGB, as in nearly every picture, or light itself, as some tools write", { "file", "srgb", "linear" } },
	{ asset_kind::PICTURE, "mips", "Smaller copies", "What a material shows from farther away: averages, averages made sharper, or none, for pixels that must stay whole", { "even", "sharp", "none" } },
	{ asset_kind::PICTURE, "filter", "Seen up close", "What a material shows where a pixel of the picture covers many of the screen: colors that run into each other, or pixels with hard edges", { "smooth", "pixels" } },
	{ asset_kind::PICTURE, "group", "Belongs to", "What the picture is for in a scene; a quality level can make the pictures of one kind smaller", { "world", "character", "weapon", "effect" } },
	{ asset_kind::SOUND, "channels", "Channels", "One mixes every channel into one", { "all", "one" } },
	{ asset_kind::SOUND, "rate", "Highest rate", "Samples a second; a faster sound is resampled to it", { "full", "8000", "11025", "16000", "22050", "32000", "44100" } },
	{ asset_kind::SOUND, "level", "Raise to full level", "Makes the loudest sample 1 dB below the top", { "no", "yes" } },
	{ asset_kind::SOUND, "loop", "Loop", "The file's own loop, none, or the whole sound", { "file", "none", "whole" } },
	{ asset_kind::SOUND, "keep", "Keep as", "Exact is 16-bit samples; packed is ADPCM, a quarter of them and next to no work to play; Vorbis and Opus take about a tenth", { "exact", "packed", "vorbis", "opus" } },
	{ asset_kind::SOUND, "quality", "Quality", "How close to the original Vorbis or Opus stays, and so how much it takes", { "middle", "low", "high", "highest" } },
	{ asset_kind::MODEL, "scale", "Scale", "Times the size in the file, for files made in millimeters, inches or feet", { "1", "0.001", "0.01", "0.0254", "0.1", "0.3048", "2", "10", "100", "1000" } },
	{ asset_kind::MODEL, "up", "Up in the file", "The axis that points up in the file; Lathe turns it to Y", { "file", "x", "z" } },
	{ asset_kind::MODEL, "origin", "Origin", "Where the model's own zero is: as in the file, in its middle, or in the middle of its base", { "file", "center", "base" } },
	{ asset_kind::MODEL, "normals", "Smooth edges", "Makes new normals: flat faces, or smooth across edges bent by at most this many degrees", { "file", "flat", "30", "45", "60", "80", "180" } },
	{ asset_kind::MODEL, "over", "Turn faces over", "For a model that shows its inside", { "no", "yes" } },
	{ asset_kind::MODEL, "clips", "Animations", "Keep the animations in the file", { "yes", "no" } },
	{ asset_kind::MODEL, "join", "Join meshes", "Makes one mesh of those with the same look that no animation moves apart, so they draw together", { "no", "yes" } },
	{ asset_kind::MODEL, "round", "Round the shape", "Splits every face of the file in four and eases its corners, one to three times: for a coarse shape made to be smoothed", { "no", "1", "2", "3" } },
	{ asset_kind::MODEL, "triangles", "Triangles to keep, %", "Fewer draw faster, and those that show least go first", { "all", "75", "50", "25", "10", "5", "2" } },
	{ asset_kind::MODEL, "flakes", "Split into flakes", "For a very dense model without bones: splits it into small groups of triangles, each with coarser ones for farther away, and the graphics card draws every part as finely as it shows", { "no", "yes" } },
	{ asset_kind::MODEL, "far", "Picture when far away", "For trees, props and houses seen in great numbers: far away one flat picture is drawn in place of the triangles, made from 144 sides when the model loads. Small takes 9 MB on the graphics card and serves up to 64 points across the screen, large 36 MB and 128", { "no", "small", "large" } },
	{ asset_kind::MODEL, "keep_faces", "Keep whole faces", "Keeps the four-sided and larger faces of the file, so exports and editing get the original shape and not its triangles", { "no", "yes" } },
	{ asset_kind::FONT, "letters", "Characters", "Which characters of the font the game loads: Game is English and what the game's languages use, each choice from English on holds the ones before it, and Typed only the ones below", { "all", "game", "english", "western", "latin", "european", "typed" } },
	{ asset_kind::FONT, "also", "And these", "More characters to keep, typed one after another", { "" } },
	{ asset_kind::FONT, "style", "Style", "For a variable font or a collection: the name of one of its styles, as Bold, or values of its axes, as wght=650 wdth=80", { "" } }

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

bool content::known_typed ( const known_setting& one ) {

	return one.options [ 0 ] && !one.options [ 0 ] [ 0 ];

}

bool content::known_truth ( const known_setting& one ) {

	return one.options [ 0 ] && one.options [ 1 ] && !one.options [ 2 ] && known_option ( one, "yes" ) >= 0 && known_option ( one, "no" ) >= 0;

}

bool content::known_fits ( const known_setting& one, const char* value ) {

	int32_t size = 0;

	if ( !known_typed ( one ) )
		return known_option ( one, value ) >= 0;

	while ( value [ size ] )
		if ( static_cast < uint8_t > ( value [ size++ ] ) < ' ' || size > KNOWN_TYPED_MOST )
			return false;

	return size > 0;

}

int32_t content::known_option ( const known_setting& one, const char* value ) {

	stock::text wanted ( value );

	for ( int32_t i = 0; i < KNOWN_OPTIONS_MOST && one.options [ i ]; i++ )
		if ( wanted == one.options [ i ] )
			return i;

	return -1;

}
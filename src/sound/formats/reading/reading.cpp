#include "sound/formats/reading/reading.h"
#include "sound/formats/wav/wav.h"
#include "sound/formats/vorbis/decoding/decoding.h"
#include "stock/strings/paths/paths.h"

bool sound::reading_clip ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why ) {

	if ( bytes && size >= 4 && bytes [ 0 ] == 'O' && bytes [ 1 ] == 'g' && bytes [ 2 ] == 'g' && bytes [ 3 ] == 'S' )
		return decoding_ogg ( bytes, size, out, why );

	wav_facts facts;
	wav_status read = wav_read ( bytes, size, out, facts );

	if ( read == wav_status::OK )
		return true;

	why = stock::text ( read == wav_status::NOT_WAVE ? "it is neither a WAV nor an Ogg Vorbis file" : read == wav_status::UNSUPPORTED ? "the WAV file holds a kind of sound Lathe does not read" : "the WAV file is damaged" );

	return false;

}

bool sound::reading_known ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	return stock::equal_folded ( ending.get ( ), "wav" ) || stock::equal_folded ( ending.get ( ), "ogg" );

}
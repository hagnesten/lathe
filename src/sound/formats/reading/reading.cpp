#include "sound/formats/reading/reading.h"
#include "sound/formats/aiff/aiff.h"
#include "sound/formats/flac/reading/reading.h"
#include "sound/formats/mp3/reading/reading.h"
#include "sound/formats/opus/reading/reading.h"
#include "sound/formats/pressed/pressed.h"
#include "sound/formats/vorbis/decoding/decoding.h"
#include "sound/formats/wav/wav.h"
#include "stock/memory/bytes/bytes.h"

bool sound::reading_clip ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why ) {

	if ( pressed_is ( bytes, size ) )
		return pressed_read ( bytes, size, out, why );

	if ( flac_is ( bytes, size ) )
		return flac_read ( bytes, size, out, why );

	if ( flac_in_ogg ( bytes, size ) )
		return flac_read_ogg ( bytes, size, out, why );

	if ( opus_is ( bytes, size ) )
		return opus_read ( bytes, size, out, why );

	if ( bytes && size >= 4 && stock::bytes_equal ( bytes, "OggS", 4 ) )
		return decoding_ogg ( bytes, size, out, why );

	if ( mp3_is ( bytes, size ) )
		return mp3_read ( bytes, size, out, why );

	if ( aiff_is ( bytes, size ) )
		return aiff_read ( bytes, size, out, why );

	wav_facts facts;
	wav_status read = wav_read ( bytes, size, out, facts );

	if ( read == wav_status::OK )
		return true;

	why = stock::text ( read == wav_status::NOT_WAVE ? "it is not a WAV, AIFF, FLAC, MP3, Ogg Vorbis or Opus file" : read == wav_status::UNSUPPORTED ? "the WAV file holds a kind of sound Lathe does not read" : "the WAV file is damaged" );

	return false;

}
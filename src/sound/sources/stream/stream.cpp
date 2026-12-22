#include "sound/sources/stream/stream.h"
#include "sound/formats/reading/reading.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

sound::stream_source::~stream_source ( ) {

	stream_close ( *this );

}

bool sound::stream_open ( stream_source& source, const stock::text& path, bool looping, int64_t start, stock::text& why ) {

	stream_close ( source );
	source.file.file.open ( path, os::file_mode::READ );

	return stream_begin ( source, looping, start, why );

}

bool sound::stream_begin ( stream_source& source, bool looping, int64_t start, stock::text& why ) {

	uint8_t mark [ 4 ] = { };
	int64_t got = 0;

	if ( source.file.read_at ( 0, mark, 4, got ) != os::file_error::NONE || got != 4 ) {

		why = stock::text ( "the file cannot be read" );
		stream_close ( source );

		return false;

	}

	bool riff = mark [ 0 ] == 'R' && mark [ 1 ] == 'I' && mark [ 2 ] == 'F' && mark [ 3 ] == 'F';
	bool ogg = mark [ 0 ] == 'O' && mark [ 1 ] == 'g' && mark [ 2 ] == 'g' && mark [ 3 ] == 'S';

	if ( riff && wav_feed_open ( source.wav, source.file, why ) ) {

		source.kind = stream_kind::WAV;
		source.channels = source.wav.format.channels;
		source.sample_rate = source.wav.format.sample_rate;
		source.frames = source.wav.frames;
		source.loop_start = source.wav.loop_start;
		source.loop_end = source.wav.loop_end;

	} else if ( ogg && ogg_feed_open ( source.ogg, source.file, why ) ) {

		source.kind = stream_kind::OGG;
		source.channels = source.ogg.decoder.setup.channels;
		source.sample_rate = source.ogg.decoder.setup.sample_rate;
		source.frames = source.ogg.total;

		if ( source.ogg.decoder.setup.loop_end <= source.frames ) {

			source.loop_start = source.ogg.decoder.setup.loop_start;
			source.loop_end = source.ogg.decoder.setup.loop_end;

		}

	} else if ( !stream_open_held ( source, why ) ) {

		stream_close ( source );

		return false;

	}

	if ( source.channels > STREAM_CHANNELS_MOST ) {

		why = stock::text ( "it has more than 8 channels" );
		stream_close ( source );

		return false;

	}

	if ( !stream_ring_make ( source ) ) {

		why = stock::text ( "there is no memory for it" );
		stream_close ( source );

		return false;

	}

	source.base.store ( start );
	source.looping.store ( looping ? 1 : 0 );
	stream_restart ( source, start );
	stream_fill ( source, STREAM_CHUNKS_OPENING );

	return true;

}

bool sound::stream_open_held ( stream_source& source, stock::text& why ) {

	stock::list < uint8_t > bytes;
	int64_t size = 0;
	int64_t got = 0;

	if ( source.file.size ( size ) != os::file_error::NONE || size > STREAM_HELD_MOST )
		return false;

	bytes.resize ( static_cast < int32_t > ( size ) );

	if ( source.file.read_at ( 0, bytes.data ( ), size, got ) != os::file_error::NONE || got != size )
		return false;

	source.file.close ( );

	if ( flac_is ( bytes.data ( ), size ) ) {

		if ( !flac_feed_open ( source.flac, bytes, why ) )
			return false;

		source.kind = stream_kind::FLAC;
		source.channels = source.flac.facts.channels;
		source.sample_rate = source.flac.facts.sample_rate;
		source.frames = source.flac.facts.frames > 0 ? source.flac.facts.frames : -1;

	} else if ( mp3_is ( bytes.data ( ), size ) ) {

		if ( !mp3_feed_open ( source.mp3, bytes, why ) )
			return false;

		source.kind = stream_kind::MP3;
		source.channels = source.mp3.like.channels;
		source.sample_rate = source.mp3.like.sample_rate;
		source.frames = source.mp3.total;

	} else {

		if ( !reading_clip ( bytes.data ( ), size, source.held, why ) )
			return false;

		source.kind = stream_kind::CLIP;
		source.channels = source.held.channels;
		source.sample_rate = source.held.sample_rate;
		source.frames = source.held.frames;
		source.loop_start = source.held.loop_start;
		source.loop_end = source.held.loop_end;

	}

	return true;

}

bool sound::stream_open_song ( stream_source& source, const stock::list < uint8_t >& song, stock::list < uint8_t >& bank, int32_t sample_rate, bool looping, stock::text& why ) {

	stream_close ( source );
	source.song = stock::create < song_feed > ( stock::memory_tag::SOUND );
	source.kind = stream_kind::SONG;
	source.channels = 2;
	source.sample_rate = sample_rate;
	source.frames = -1;

	if ( !song_feed_open ( *source.song, song, bank, sample_rate, why ) || !stream_ring_make ( source ) ) {

		stream_close ( source );

		return false;

	}

	source.loop_start = song_feed_frame ( *source.song, source.song->song.loop_start );
	source.loop_end = song_feed_frame ( *source.song, source.song->song.loop_end );
	source.looping.store ( looping ? 1 : 0 );
	stream_restart ( source, 0 );
	stream_fill ( source, STREAM_CHUNKS_OPENING );

	return true;

}

bool sound::stream_open_tracked ( stream_source& source, const stock::list < uint8_t >& module, int32_t sample_rate, bool looping, stock::text& why ) {

	stream_close ( source );
	source.tracked = stock::create < tracked_feed > ( stock::memory_tag::SOUND );
	source.kind = stream_kind::TRACKED;
	source.channels = 2;
	source.sample_rate = sample_rate;

	if ( !tracked_feed_open ( *source.tracked, module, sample_rate, why ) || !stream_ring_make ( source ) ) {

		stream_close ( source );

		return false;

	}

	source.frames = source.tracked->last + TRACKED_FALL;
	source.loop_start = source.tracked->loop_start;
	source.loop_end = source.tracked->last;
	source.looping.store ( looping ? 1 : 0 );
	stream_restart ( source, 0 );
	stream_fill ( source, STREAM_CHUNKS_OPENING );

	return true;

}

bool sound::stream_open_live ( stream_source& source, int32_t channels, int32_t sample_rate, int32_t lead ) {

	stream_close ( source );
	source.kind = stream_kind::LIVE;
	source.channels = stock::clamp ( channels, 1, STREAM_CHANNELS_MOST );
	source.sample_rate = sample_rate;
	source.frames = -1;
	source.lead = stock::clamp ( lead, 0, STREAM_RING_FRAMES / 2 );
	source.gathering = source.lead > 0;

	if ( stream_ring_make ( source ) )
		return true;

	stream_close ( source );

	return false;

}

bool sound::stream_open_block ( stream_source& source, block_kind& kind, int32_t sample_rate ) {

	int32_t channels = stock::clamp ( kind.channels, 1, STREAM_CHANNELS_MOST );

	if ( source.kind == stream_kind::BLOCK && source.channels == channels ) {

		stream_ring_empty ( source );

	} else {

		stream_close ( source );
		source.channels = channels;

		if ( !stream_ring_make ( source ) )
			return false;

	}

	source.kind = stream_kind::BLOCK;
	source.sample_rate = sample_rate;
	source.frames = -1;
	source.at = 0;

	if ( !block_make ( source.code, kind ) )
		return false;

	for ( int32_t k = 0; k < kind.knob_count; k++ ) {

		source.code.values [ k ] = stock::float_from_bits ( kind.knobs [ k ].wanted.load ( ) );
		source.glides [ k ] = 0;

	}

	return true;

}

void sound::stream_write_block ( stream_source& source, int64_t upto ) {

	if ( source.epoch.load ( ) != source.epoch_done.load ( ) ) {

		stream_turn ( source );
		block_reset ( source.code );

	}

	if ( source.code.version != source.code.kind->version.load ( ) && source.ends.load ( ) < 0 )
		source.ends.store ( source.written.load ( ) );

	while ( source.ends.load ( ) < 0 && source.written.load ( ) < upto ) {

		bool ended = false;
		int64_t have = source.written.load ( );

		for ( int32_t c = 0; c < source.channels; c++ )
			stock::bytes_zero ( source.scratch [ c ], BLOCK_CHUNK * static_cast < int64_t > ( sizeof ( float ) ) );

		stream_turn_knobs ( source, BLOCK_CHUNK );
		block_run ( source.code, source.scratch, source.channels, BLOCK_CHUNK, static_cast < float > ( source.sample_rate ), ended );
		stream_store ( source, have, BLOCK_CHUNK );

		if ( ended && source.looping.load ( ) != 0 )
			block_reset ( source.code );
		else if ( ended )
			source.ends.store ( have + BLOCK_CHUNK );

	}

}

void sound::stream_turn_knobs ( stream_source& source, int32_t frames ) {

	const block_kind& kind = *source.code.kind;

	for ( int32_t k = 0; k < kind.knob_count; k++ ) {

		float wanted = stock::float_from_bits ( kind.knobs [ k ].wanted.load ( ) );
		float& value = source.code.values [ k ];

		if ( value == wanted ) {

			source.glides [ k ] = 0;

			continue;

		}

		if ( source.glides [ k ] <= 0 )
			source.glides [ k ] = stock::max ( kind.knobs [ k ].glide.load ( ), frames );

		value = source.glides [ k ] <= frames ? wanted : value + ( wanted - value ) * static_cast < float > ( frames ) / static_cast < float > ( source.glides [ k ] );
		source.glides [ k ] -= frames;

	}

}

bool sound::stream_ring_make ( stream_source& source ) {

	source.memory = static_cast < float* > ( stock::allocate_zeroed ( static_cast < int64_t > ( source.channels ) * ( STREAM_RING_FRAMES + STREAM_CHUNK ) * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::SOUND ) );

	if ( !source.memory )
		return false;

	float* next = source.memory;

	for ( int32_t c = 0; c < source.channels; c++ ) {

		source.ring [ c ] = next;
		source.scratch [ c ] = next + STREAM_RING_FRAMES;
		next += STREAM_RING_FRAMES + STREAM_CHUNK;

	}

	stream_ring_empty ( source );

	return true;

}

void sound::stream_ring_empty ( stream_source& source ) {

	source.written.store ( 0 );
	source.taken.store ( 0 );
	source.ends.store ( -1 );
	source.base.store ( 0 );
	source.epoch.store ( 0 );
	source.epoch_done.store ( 0 );
	source.looping.store ( 0 );
	source.underruns.store ( 0 );

}

void sound::stream_push ( stream_source& source, const float* frames, int32_t count, int32_t channels ) {

	stream_turn ( source );

	if ( source.users.load ( ) == 0 )
		return;

	for ( int32_t done = 0; done < count; ) {

		int64_t have = source.written.load ( );
		int32_t part = stock::min ( count - done, STREAM_CHUNK );

		if ( STREAM_RING_FRAMES - stream_ahead ( source ) < part )
			return;

		for ( int32_t c = 0; c < source.channels; c++ )
			for ( int32_t i = 0; i < part; i++ )
				source.scratch [ c ] [ i ] = frames [ ( done + i ) * channels + c ];

		stream_store ( source, have, part );
		done += part;

	}

}

void sound::stream_put ( stream_source& source, const float* samples, int32_t count ) {

	int32_t kept = stock::min ( count, stock::min ( STREAM_CHUNK, STREAM_RING_FRAMES - stream_ahead ( source ) ) );

	stock::bytes_copy ( source.scratch [ 0 ], samples, static_cast < int64_t > ( kept ) * static_cast < int64_t > ( sizeof ( float ) ) );
	stream_store ( source, source.written.load ( ), kept );

}

int32_t sound::stream_ahead ( const stream_source& source ) {

	return static_cast < int32_t > ( source.written.load ( ) - source.taken.load ( ) );

}

void sound::stream_turn ( stream_source& source ) {

	int32_t asked = source.epoch.load ( );

	if ( asked == source.epoch_done.load ( ) )
		return;

	stream_restart ( source, source.seek_to.load ( ) );
	source.written.store ( 0 );
	source.taken.store ( 0 );
	source.ends.store ( -1 );
	source.base.store ( source.at );
	source.epoch_done.store ( asked );

}

void sound::stream_close ( stream_source& source ) {

	source.file.close ( );
	stock::release ( source.memory );
	source.memory = nullptr;
	source.kind = stream_kind::NONE;
	source.loop_start = 0;
	source.loop_end = 0;
	source.wav = wav_feed ( );
	source.ogg = ogg_feed ( );
	source.flac = flac_feed ( );
	mp3_feed_close ( source.mp3 );
	stock::destroy ( source.song );
	stock::destroy ( source.tracked );
	source.song = nullptr;
	source.tracked = nullptr;
	source.held.clear ( );

}

void sound::stream_fill ( stream_source& source, int32_t chunks ) {

	for ( int32_t k = 0; k < chunks; k++ ) {

		stream_turn ( source );

		int64_t have = source.written.load ( );

		if ( source.ends.load ( ) >= 0 || STREAM_RING_FRAMES - ( have - source.taken.load ( ) ) < STREAM_CHUNK )
			return;

		int32_t got = stream_produce ( source, STREAM_CHUNK );

		if ( got == 0 && source.looping.load ( ) != 0 ) {

			stream_restart ( source, source.loop_start, true );
			got = stream_produce ( source, STREAM_CHUNK );

		}

		if ( got == 0 ) {

			source.ends.store ( have );

			return;

		}

		stream_store ( source, have, got );

	}

}

void sound::stream_restart ( stream_source& source, int64_t frame, bool around ) {

	source.at = stock::max ( frame, static_cast < int64_t > ( 0 ) );

	if ( source.frames >= 0 )
		source.at = stock::min ( source.at, source.frames );

	if ( source.kind == stream_kind::OGG )
		ogg_feed_seek ( source.ogg, source.file, source.at );
	else if ( source.kind == stream_kind::FLAC )
		flac_feed_seek ( source.flac, source.at );
	else if ( source.kind == stream_kind::MP3 )
		mp3_feed_seek ( source.mp3, source.at );
	else if ( source.kind == stream_kind::SONG )
		song_feed_seek ( *source.song, source.at, around );
	else if ( source.kind == stream_kind::TRACKED )
		tracked_feed_seek ( *source.tracked, source.at, around );

}

int32_t sound::stream_produce ( stream_source& source, int32_t count ) {

	bool looped = source.looping.load ( ) != 0 && source.loop_end > 0 && source.at <= source.loop_end;
	int64_t stop = looped ? source.loop_end : source.frames;
	int32_t wanted = count;

	if ( stop >= 0 )
		wanted = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( count ), stop - source.at ) );

	int32_t got = wanted;

	if ( source.kind == stream_kind::WAV )
		got = wav_feed_read ( source.wav, source.file, source.at, source.scratch, wanted );
	else if ( source.kind == stream_kind::OGG )
		got = ogg_feed_read ( source.ogg, source.file, source.scratch, wanted );
	else if ( source.kind == stream_kind::FLAC )
		got = flac_feed_read ( source.flac, source.scratch, wanted );
	else if ( source.kind == stream_kind::MP3 )
		got = mp3_feed_read ( source.mp3, source.scratch, wanted );
	else if ( source.kind == stream_kind::SONG )
		got = song_feed_read ( *source.song, source.scratch, wanted );
	else if ( source.kind == stream_kind::TRACKED )
		got = tracked_feed_read ( *source.tracked, source.scratch, wanted );
	else
		for ( int32_t c = 0; c < source.channels; c++ )
			stock::bytes_copy ( source.scratch [ c ], source.held.plane ( c ) + source.at, static_cast < int64_t > ( wanted ) * static_cast < int64_t > ( sizeof ( float ) ) );

	source.at += got;

	return got;

}

void sound::stream_store ( stream_source& source, int64_t written, int32_t count ) {

	int32_t first = static_cast < int32_t > ( written % STREAM_RING_FRAMES );
	int32_t head = stock::min ( count, STREAM_RING_FRAMES - first );

	for ( int32_t c = 0; c < source.channels; c++ ) {

		stock::bytes_copy ( source.ring [ c ] + first, source.scratch [ c ], static_cast < int64_t > ( head ) * static_cast < int64_t > ( sizeof ( float ) ) );
		stock::bytes_copy ( source.ring [ c ], source.scratch [ c ] + head, static_cast < int64_t > ( count - head ) * static_cast < int64_t > ( sizeof ( float ) ) );

	}

	source.written.store ( written + count );

}

bool sound::stream_holds ( stream_source& source, int64_t upto ) {

	if ( source.kind == stream_kind::BLOCK )
		stream_write_block ( source, upto );

	if ( !stream_ready ( source ) ) {

		source.gathering = source.lead > 0;

		return true;

	}

	if ( source.gathering && source.written.load ( ) - source.taken.load ( ) < source.lead )
		return true;

	source.gathering = false;

	if ( source.ends.load ( ) >= 0 || source.written.load ( ) >= upto )
		return false;

	source.underruns.add ( 1 );
	source.gathering = source.lead > 0;

	return true;

}

bool sound::stream_ended ( const stream_source& source, int64_t played ) {

	int64_t ends = source.ends.load ( );

	return stream_ready ( source ) && ends >= 0 && played >= ends;

}

void sound::stream_gather ( const stream_source& source, int32_t channel, int64_t first, int32_t count, float* into ) {

	int64_t have = source.written.load ( );
	int64_t oldest = source.taken.load ( );

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t at = first + i;

		into [ i ] = at >= oldest && at < have ? source.ring [ channel ] [ at % STREAM_RING_FRAMES ] : 0.0f;

	}

}

void sound::stream_release ( stream_source& source, int64_t upto ) {

	int64_t kept = stock::min ( upto, source.written.load ( ) );

	if ( kept > source.taken.load ( ) )
		source.taken.store ( kept );

}

void sound::stream_seek ( stream_source& source, int64_t frame ) {

	source.seek_to.store ( frame );
	source.epoch.add ( 1 );

}

bool sound::stream_ready ( const stream_source& source ) {

	return source.epoch_done.load ( ) == source.epoch.load ( );

}

int64_t sound::stream_position ( const stream_source& source, int64_t played ) {

	int64_t at = source.base.load ( ) + played;
	int64_t end = source.loop_end > 0 ? source.loop_end : source.frames;

	if ( source.looping.load ( ) != 0 && end > source.loop_start && at >= end )
		at = source.loop_start + ( at - end ) % ( end - source.loop_start );

	return at;

}
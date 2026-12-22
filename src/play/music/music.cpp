#include "play/music/music.h"
#include "content/fetching/web/web.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/ranging/ranging.h"
#include "films/files/reading/reading.h"
#include "os/threading/address_wait/address_wait.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

play::music_track* play::music_now ( const music_state& state ) {

	return state.tracks.empty ( ) || state.tracks.back ( )->leaving ? nullptr : state.tracks.back ( );

}

bool play::music_play ( music_state& state, sound::mixer& mixer, const stock::text& path, const sound::voice_settings& how, stock::text& why ) {

	music_track* now = music_now ( state );

	if ( now && now->path == path && mixer.playing ( now->voice ) ) {

		mixer.set_volume ( now->voice, how.volume, how.fade_in );
		mixer.set_route ( now->voice, how.bus );

		return true;

	}

	if ( !music_begin ( state, mixer, path, how, why ) )
		return false;

	if ( now )
		music_leave ( *now, mixer, how.fade_in );

	return true;

}

play::music_track* play::music_begin ( music_state& state, sound::mixer& mixer, const stock::text& path, const sound::voice_settings& how, stock::text& why, const music_span& span ) {

	music_track* made = stock::create < music_track > ( stock::memory_tag::SOUND );

	if ( !music_open ( made->source, path, span.looping, why ) || !music_cut ( made->source, span.seconds, why ) ) {

		stock::destroy ( made );

		return nullptr;

	}

	os::thread_settings settings;

	settings.name = "music";

	if ( !state.feeder.started ( ) && !state.feeder.start ( music_feed, &state, settings ) ) {

		why = stock::text ( "no thread could be started to read it" );
		stock::destroy ( made );

		return nullptr;

	}

	made->path = path;
	made->how = how;
	made->voice = mixer.play_stream ( made->source, how );

	if ( !made->voice.valid ( ) ) {

		why = stock::text ( "no voice is free" );
		stock::destroy ( made );

		return nullptr;

	}

	{

		stock::spin_hold hold ( state.lock );

		state.tracks.push ( made );

	}

	state.wakes.add ( 1 );
	os::address_wake_all ( state.wakes );

	return made;

}

bool play::music_open ( sound::stream_source& source, const stock::text& path, bool looping, stock::text& why ) {

	if ( sound::notes_known ( path ) )
		return music_open_song ( source, path, looping, why );

	if ( sound::tracked_known ( path ) )
		return music_open_tracked ( source, path, looping, why );

	if ( content::web_is ( path ) || content::kinds_of ( path ) == content::asset_kind::FILM ) {

		sound::stream_close ( source );

		return films::reader_supply ( path, source.file, why ) && sound::stream_begin ( source, looping, 0, why );

	}

	content::mounted_range* packed = content::ranging_open ( path );

	if ( !packed )
		return sound::stream_open ( source, path, looping, 0, why );

	sound::stream_close ( source );
	source.file.owner = packed;
	source.file.reads = content::ranging_read;
	source.file.drops = content::ranging_drop;
	source.file.length = packed->size;

	return sound::stream_begin ( source, looping, 0, why );

}

bool play::music_open_song ( sound::stream_source& source, const stock::text& path, bool looping, stock::text& why ) {

	stock::list < uint8_t > song;
	stock::list < uint8_t > bank;
	stock::text own = stock::writer ( ).add ( path.get ( ), path.size ( ) - stock::path_extension ( path ).size ( ) - 1 ).add ( BANK_EXTENSION ).take ( );
	stock::text shared = stock::path_join ( stock::path_parent ( path ), MUSIC_INSTRUMENTS );

	if ( content::mounting_load ( path, song ) != os::file_error::NONE ) {

		why = stock::text ( "the file is missing" );

		return false;

	}

	if ( content::mounting_load ( own, bank ) != os::file_error::NONE && content::mounting_load ( shared, bank ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "it has no instruments; put " ).add ( stock::path_name ( own ) ).add ( " or " ).add ( MUSIC_INSTRUMENTS ).add ( " beside it" ).take ( );

		return false;

	}

	return sound::stream_open_song ( source, song, bank, MUSIC_SONG_RATE, looping, why );

}

bool play::music_open_tracked ( sound::stream_source& source, const stock::text& path, bool looping, stock::text& why ) {

	stock::list < uint8_t > module;

	if ( content::mounting_load ( path, module ) == os::file_error::NONE )
		return sound::stream_open_tracked ( source, module, MUSIC_SONG_RATE, looping, why );

	why = stock::text ( "the file is missing" );

	return false;

}

bool play::music_cut ( sound::stream_source& source, double seconds, stock::text& why ) {

	if ( !( seconds > 0.0 ) )
		return true;

	int64_t wanted = static_cast < int64_t > ( stock::round ( seconds * source.sample_rate ) );

	if ( wanted < STREAM_CHUNK * STREAM_CHUNKS_OPENING ) {

		why = stock::text ( "it is too short to repeat" );

		return false;

	}

	if ( source.frames >= 0 && source.frames + 1 < wanted ) {

		why = stock::text ( "the file ends before its bars do" );

		return false;

	}

	source.loop_start = 0;
	source.loop_end = source.frames >= 0 ? stock::min ( wanted, source.frames ) : wanted;

	return true;

}

void play::music_leave ( music_track& track, sound::mixer& mixer, int32_t fade_frames ) {

	mixer.stop ( track.voice, fade_frames, true );
	track.leaving = true;

}

void play::music_end ( music_state& state, sound::mixer& mixer, int32_t fade_frames ) {

	music_track* now = music_now ( state );

	if ( !now )
		return;

	music_leave ( *now, mixer, fade_frames );

}

void play::music_reclaim ( music_state& state ) {

	for ( int32_t i = state.tracks.count ( ) - 1; i >= 0; i-- ) {

		music_track* one = state.tracks [ i ];

		if ( one->source.users.load ( ) != 0 )
			continue;

		{

			stock::spin_hold hold ( state.lock );

			if ( one->feeding.load ( ) != 0 )
				continue;

			state.tracks.remove ( i );

		}

		stock::destroy ( one );

	}

}

void play::music_stop ( music_state& state ) {

	if ( state.feeder.started ( ) ) {

		state.stopping.store ( 1 );
		state.wakes.add ( 1 );
		os::address_wake_all ( state.wakes );
		state.feeder.join ( );
		state.stopping.store ( 0 );

	}

	for ( music_track* one : state.tracks )
		stock::destroy ( one );

	state.tracks.clear ( );

}

void play::music_feed ( void* given ) {

	music_state& state = *static_cast < music_state* > ( given );

	while ( state.stopping.load ( ) == 0 ) {

		uint32_t seen = state.wakes.load ( );

		for ( int32_t i = 0; ; i++ ) {

			music_track* one = nullptr;

			{

				stock::spin_hold hold ( state.lock );

				if ( i >= state.tracks.count ( ) )
					break;

				one = state.tracks [ i ];
				one->feeding.store ( 1 );

			}

			sound::stream_fill ( one->source );
			one->feeding.store ( 0 );

		}

		os::address_wait ( state.wakes, seen, MUSIC_FEED_EVERY );

	}

}
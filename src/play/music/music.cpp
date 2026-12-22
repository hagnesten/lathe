#include "play/music/music.h"
#include "os/threading/address_wait/address_wait.h"
#include "stock/memory/allocator/allocator.h"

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

play::music_track* play::music_begin ( music_state& state, sound::mixer& mixer, const stock::text& path, const sound::voice_settings& how, stock::text& why ) {

	music_track* made = stock::create < music_track > ( stock::memory_tag::SOUND );

	if ( !sound::stream_open ( made->source, path, true, 0, why ) ) {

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
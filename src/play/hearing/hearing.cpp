#include "play/hearing/hearing.h"
#include "play/drawing/drawing.h"
#include "sound/formats/reading/reading.h"
#include "world/queries/queries.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "os/files/files/files.h"
#include "tools/profiler/marks/marks.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

play::hearing_state::~hearing_state ( ) {

	hearing_stop ( *this );

}

bool play::hearing_start ( hearing_state& state, bool aloud ) {

	hearing_stop ( state );

	sound::mixer_settings wanted;

	wanted.sample_rate = HEARING_RATE;

	if ( !state.mixer.start ( wanted ) ) {

		state.problem = stock::text ( "the mixer could not start" );

		return false;

	}

	return !aloud || hearing_aloud ( state );

}

bool play::hearing_aloud ( hearing_state& state ) {

	if ( state.stream )
		return true;

	if ( !state.mixer.started ( ) )
		return false;

	os::sound_stream* stream = os::sound_open_output ( nullptr, HEARING_PERIOD, hearing_fill, &state );

	if ( !stream ) {

		state.problem = stock::text ( "no sound device could be opened; the game plays silent" );

		return false;

	}

	os::sound_stream_facts facts = os::sound_facts ( stream );

	if ( facts.channels != state.mixer.settings.channels || facts.sample_rate != state.mixer.settings.sample_rate ) {

		sound::mixer_settings wanted = state.mixer.settings;

		wanted.channels = stock::clamp ( facts.channels, 1, MIXER_CHANNELS_MOST );
		wanted.sample_rate = facts.sample_rate > 0 ? facts.sample_rate : HEARING_RATE;

		for ( hearing_voice& one : state.voices )
			state.mixer.stop ( one.voice );

		state.voices.clear ( );
		state.mixer.finish ( );

		if ( !state.mixer.start ( wanted ) ) {

			os::sound_close ( stream );
			state.problem = stock::text ( "the mixer could not match the sound device" );

			return false;

		}

	}

	state.stream = stream;

	if ( !os::sound_start ( stream ) ) {

		os::sound_close ( stream );
		state.stream = nullptr;
		state.problem = stock::text ( "the sound device would not start; the game plays silent" );

		return false;

	}

	return true;

}

void play::hearing_stop ( hearing_state& state ) {

	if ( state.stream ) {

		os::sound_stop ( state.stream );
		os::sound_close ( state.stream );
		state.stream = nullptr;

	}

	state.voices.clear ( );

	if ( state.mixer.started ( ) )
		state.mixer.finish ( );

	for ( hearing_clip& one : state.clips )
		stock::destroy ( one.clip );

	state.clips.clear ( );
	state.cues = 0;

}

void play::hearing_fill ( void* given, float* frames, int32_t frame_count, int32_t channels ) {

	hearing_state& state = *static_cast < hearing_state* > ( given );

	if ( state.mixer.started ( ) && channels == state.mixer.settings.channels ) {

		state.mixer.mix ( frames, frame_count );

		return;

	}

	for ( int64_t i = 0; i < static_cast < int64_t > ( frame_count ) * channels; i++ )
		frames [ i ] = 0.0f;

}

const sound::clip* play::hearing_clip_of ( hearing_state& state, const stock::text& path ) {

	for ( const hearing_clip& one : state.clips )
		if ( one.path == path )
			return one.failed ? nullptr : one.clip;

	if ( path.empty ( ) || state.clips.count ( ) >= HEARING_CLIPS_MOST )
		return nullptr;

	tools::mark_scope loading ( tools::marks_text ( path ), tools::mark_group::LOAD );
	hearing_clip made;
	stock::list < uint8_t > bytes;
	bool rooted = path.find ( ":" ) >= 0 || path.starts ( "/" ) || state.root.empty ( );
	stock::text full = rooted ? path : stock::path_join ( state.root, path );
	stock::text why;

	made.path = path;
	made.clip = stock::create < sound::clip > ( stock::memory_tag::SOUND );
	made.failed = os::file_load ( full, bytes ) != os::file_error::NONE || !sound::reading_clip ( bytes.data ( ), bytes.count ( ), *made.clip, why );

	if ( made.failed ) {

		stock::destroy ( made.clip );
		made.clip = nullptr;
		state.problem = stock::text ( stock::writer ( ).add ( "the sound " ).add ( path ).add ( " cannot be read: " ).add ( why.empty ( ) ? "the file is missing" : why.get ( ) ).get ( ) );

	}

	state.clips.push ( made );

	return made.clip;

}

bool play::hearing_cue ( hearing_state& state, const char* cue, float volume, float pitch ) {

	if ( !cue || !cue [ 0 ] || !state.mixer.started ( ) )
		return false;

	stock::text name = stock::text ( cue );
	stock::text path = name.find ( "." ) >= 0 ? name : stock::text ( stock::writer ( ).add ( HEARING_CUES ).letter ( '/' ).add ( name ).add ( ".wav" ).get ( ) );
	const sound::clip* source = hearing_clip_of ( state, path );

	if ( !source )
		return false;

	sound::voice_settings how;

	how.volume = stock::clamp ( volume, 0.0f, 4.0f );
	how.pitch = stock::clamp ( pitch, 0.05f, 8.0f );

	bool fine = state.mixer.play ( *source, how ).valid ( );

	if ( fine )
		state.cues++;

	return fine;

}

void play::hearing_output_cue ( void* listener, const char* cue, float volume, float pitch ) {

	if ( listener )
		hearing_cue ( *static_cast < hearing_state* > ( listener ), cue, volume, pitch );

}

void play::hearing_add ( world::schedule& plan, hearing_state* state ) {

	if ( world::schedule_find ( plan, HEARING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( HEARING_SYSTEM );
	made.when = world::phase::DRAW;
	made.run = hearing_run;
	made.given = state;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::hearing_run ( world::system_context& context ) {

	if ( context.in && context.record && context.record->given )
		hearing_update ( *static_cast < hearing_state* > ( context.record->given ), *context.in );

}

void play::hearing_listen ( world::world& in, hearing_state& state ) {

	drawing_eye eye;

	if ( !drawing_find_eye ( in, eye ) ) {

		state.listener [ 0 ] = 0.0;
		state.listener [ 1 ] = 0.0;
		state.listener [ 2 ] = 0.0;
		state.right [ 0 ] = 1.0f;
		state.right [ 1 ] = 0.0f;
		state.right [ 2 ] = 0.0f;

		return;

	}

	stock::vector3 side = stock::rotate ( eye.turn, { 1.0f, 0.0f, 0.0f } );

	state.listener [ 0 ] = eye.place.x;
	state.listener [ 1 ] = eye.place.y;
	state.listener [ 2 ] = eye.place.z;
	state.right [ 0 ] = side.x;
	state.right [ 1 ] = side.y;
	state.right [ 2 ] = side.z;

}

void play::hearing_shape ( const double* listener, const float* right, const double* source, float near, float far, float& gain, float& pan ) {

	float away [ 3 ] = { static_cast < float > ( source [ 0 ] - listener [ 0 ] ), static_cast < float > ( source [ 1 ] - listener [ 1 ] ), static_cast < float > ( source [ 2 ] - listener [ 2 ] ) };
	float distance = stock::sqrt ( away [ 0 ] * away [ 0 ] + away [ 1 ] * away [ 1 ] + away [ 2 ] * away [ 2 ] );
	float inner = stock::max ( near, 0.001f );
	float outer = stock::max ( far, inner * 1.01f );

	gain = inner / stock::max ( distance, inner );

	if ( distance >= outer )
		gain = 0.0f;
	else if ( distance > outer * HEARING_FADE_FROM )
		gain *= ( outer - distance ) / ( outer * ( 1.0f - HEARING_FADE_FROM ) );

	pan = distance > 0.0001f ? stock::clamp ( ( away [ 0 ] * right [ 0 ] + away [ 1 ] * right [ 1 ] + away [ 2 ] * right [ 2 ] ) / distance, -1.0f, 1.0f ) : 0.0f;

}

void play::hearing_update ( hearing_state& state, world::world& in ) {

	if ( !state.mixer.started ( ) )
		return;

	hearing_listen ( in, state );

	for ( hearing_voice& one : state.voices )
		one.seen = false;

	if ( in.types.sound_3d >= 0 ) {

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		world::query_add ( all, in.types.sound_3d, world::query_access::READ );

		while ( world::query_next ( in, all, walk, chunk ) ) {

			for ( int32_t r = 0; r < chunk.count; r++ ) {

				world::entity one = chunk.ids [ r ];
				const uint8_t* cell = world::world_read ( in, one, in.types.sound_3d );
				uint64_t key = world::scene_key ( in, one );
				world::store_handle handle;
				float values [ 4 ] = { };

				if ( !cell || cell [ 25 ] == 0 )
					continue;

				stock::bytes_copy ( &handle, cell, 8 );
				stock::bytes_copy ( values, cell + 8, 16 );

				const char* named = world::store_text ( in.data, handle );
				stock::text path = stock::text ( named ? named : "" );
				bool looping = cell [ 24 ] != 0;
				world::placed_transform placed = drawing_place ( in, one );
				const double source [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
				float gain = 0.0f;
				float pan = 0.0f;
				hearing_voice* found = nullptr;

				hearing_shape ( state.listener, state.right, source, values [ 2 ], values [ 3 ], gain, pan );

				for ( hearing_voice& each : state.voices )
					if ( each.key == key )
						found = &each;

				if ( found && found->path != path ) {

					state.mixer.stop ( found->voice );
					found->path = path;
					found->done = false;
					found->started = false;
					found->voice = sound::voice_id ( );

				}

				if ( !found ) {

					hearing_voice made;

					made.key = key;
					made.path = path;
					state.voices.push ( made );
					found = &state.voices.back ( );

				}

				found->seen = true;
				found->gain = gain * stock::clamp ( values [ 0 ], 0.0f, 4.0f );
				found->pan = pan;

				if ( found->done )
					continue;

				if ( !found->voice.valid ( ) ) {

					const sound::clip* source_clip = hearing_clip_of ( state, path );

					if ( !source_clip ) {

						found->done = true;

						continue;

					}

					sound::voice_settings how;

					how.volume = found->gain;
					how.pan = pan;
					how.pitch = stock::clamp ( values [ 1 ], 0.05f, 8.0f );
					how.looping = looping;
					found->voice = state.mixer.play ( *source_clip, how );

					continue;

				}

				if ( state.mixer.playing ( found->voice ) ) {

					found->started = true;

				} else if ( found->started ) {

					found->done = true;

					continue;

				}

				state.mixer.set_volume ( found->voice, found->gain, HEARING_GLIDE );
				state.mixer.set_pan ( found->voice, pan );
				state.mixer.set_pitch ( found->voice, stock::clamp ( values [ 1 ], 0.05f, 8.0f ) );

			}

		}

	}

	for ( int32_t i = state.voices.count ( ) - 1; i >= 0; i-- ) {

		if ( state.voices [ i ].seen )
			continue;

		state.mixer.stop ( state.voices [ i ].voice, HEARING_GLIDE );
		state.voices.remove ( i );

	}

}
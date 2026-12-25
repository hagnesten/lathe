#include "play/hearing/hearing.h"
#include "sound/saying/sentence/sentence.h"
#include "play/drawing/drawing.h"
#include "play/spatial/falloff/falloff.h"
#include "play/tones/tones.h"
#include "sound/formats/reading/reading.h"
#include "sound/mixing/levels/levels.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "world/types/types.h"
#include "content/holding/holding.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "tools/profiler/marks/marks.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/codecs/packing/packing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

play::hearing_state::~hearing_state ( ) {

	hearing_stop ( *this );

}

bool play::hearing_start ( hearing_state& state, bool aloud ) {

	hearing_stop ( state );
	sound::desk_start ( state.desk );
	hearing_mixer_load ( state );

	if ( !state.mixer.start ( hearing_settings ( state ) ) ) {

		state.problem = stock::text ( "the mixer could not start" );

		return false;

	}

	if ( state.coded )
		blocks_take ( state.rack, *state.coded );

	state.rig.find_clip = hearing_rig_clip;
	state.rig.find_block = hearing_rig_block;
	state.rig.owner = &state;
	hearing_mixer_apply ( state, 0 );

	return !aloud || hearing_aloud ( state );

}

sound::mixer_settings play::hearing_settings ( const hearing_state& state ) {

	sound::mixer_settings wanted;

	const sound::speaker_layout* speakers = sound::speakers_named ( state.desk.speakers.get ( ) );

	wanted.channels = speakers ? speakers->channels : wanted.channels;
	wanted.headphones = state.desk.speakers == SPEAKERS_HEADPHONES;
	wanted.sample_rate = HEARING_RATE;
	wanted.voices = state.desk.voices;
	wanted.mixed_voices = state.desk.mixed_voices;
	wanted.buses = MIXER_BUSES_MOST;
	wanted.commands = HEARING_COMMANDS;
	wanted.limiter_ceiling = sound::desk_gain ( state.desk.ceiling );
	wanted.limiter_release = state.desk.release;

	return wanted;

}

bool play::hearing_aloud ( hearing_state& state ) {

	if ( !state.aloud )
		state.shelf.chance = stock::random_seeded ( static_cast < uint64_t > ( os::clock_now ( ) ) );

	state.aloud = true;

	if ( state.stream )
		return true;

	if ( !state.mixer.started ( ) )
		return false;

	return hearing_open ( state );

}

bool play::hearing_open ( hearing_state& state ) {

	bool first = state.mixer.now ( ) == 0;
	stock::list < os::sound_device_facts > outputs;
	stock::text device;

	if ( state.desk.stays )
		os::sound_devices ( os::sound_flow::OUTPUT, outputs );

	for ( const os::sound_device_facts& one : outputs )
		if ( one.preferred )
			device = one.id;

	os::sound_stream* stream = os::sound_open_output ( device.empty ( ) ? nullptr : device.get ( ), HEARING_PERIOD, hearing_fill, &state );

	state.output_looked = os::clock_now ( );

	if ( !stream ) {

		state.problem = stock::text ( "no sound device could be opened; the game plays silent" );

		return false;

	}

	os::sound_stream_facts facts = os::sound_facts ( stream );

	if ( ( first && !hearing_match ( state, facts.channels, facts.sample_rate ) ) || !state.out.make ( state.mixer, facts.channels, facts.sample_rate ) ) {

		os::sound_close ( stream );
		state.problem = stock::text ( "the mixer could not match the sound device" );

		return false;

	}

	state.stream = stream;

	if ( !os::sound_start ( stream ) ) {

		hearing_close ( state );
		state.problem = stock::text ( "the sound device would not start; the game plays silent" );

		return false;

	}

	return true;

}

void play::hearing_close ( hearing_state& state ) {

	if ( !state.stream )
		return;

	os::sound_stop ( state.stream );
	os::sound_close ( state.stream );
	state.stream = nullptr;

}

bool play::hearing_match ( hearing_state& state, int32_t channels, int32_t sample_rate ) {

	sound::mixer_settings wanted = state.mixer.settings;
	const music_track* now = music_now ( state.music );
	stock::text music = now ? now->path : stock::text ( );
	sound::voice_settings how = now ? now->how : sound::voice_settings ( );

	if ( state.desk.speakers.empty ( ) )
		wanted.channels = sound::speakers_with ( channels ) ? channels : 2;

	wanted.sample_rate = sample_rate;

	if ( wanted.channels == state.mixer.settings.channels && wanted.sample_rate == state.mixer.settings.sample_rate )
		return true;

	for ( hearing_voice& one : state.voices )
		hearing_hush ( state, one, 0 );

	state.voices.clear ( );
	state.mixer.finish ( );
	music_stop ( state.music );
	speakers_stop ( state.speakers );
	music_stop ( state.songs );
	conductor_stop ( state.band );
	overhearing_stop ( state.ears );
	ambience_stop ( state.places );
	sound::rig_forget ( state.rig );
	hearing_room_forget ( state );

	if ( !state.mixer.start ( wanted ) )
		return false;

	hearing_mixer_apply ( state, 0 );

	if ( !music.empty ( ) )
		music_play ( state.music, state.mixer, music, how, state.problem );

	return true;

}

void play::hearing_follow_output ( hearing_state& state ) {

	if ( !state.aloud )
		return;

	if ( state.stream ) {

		uint32_t notices = os::sound_notices ( state.stream );
		uint32_t moves = SOUND_NOTICE_REMOVED | ( state.desk.stays ? 0u : SOUND_NOTICE_PREFERRED_CHANGED );

		if ( ( notices & moves ) == 0 )
			return;

		hearing_close ( state );

	} else if ( os::clock_now ( ) - state.output_looked < HEARING_OUTPUT_LOOK ) {

		return;

	}

	hearing_open ( state );

}
void play::hearing_stop ( hearing_state& state ) {

	hearing_close ( state );
	state.out.from = nullptr;
	state.voices.clear ( );

	if ( state.mixer.started ( ) )
		state.mixer.finish ( );

	music_stop ( state.music );
	speakers_stop ( state.speakers );
	music_stop ( state.songs );
	conductor_stop ( state.band );
	overhearing_stop ( state.ears );
	ambience_stop ( state.places );
	microphone_forget ( state.input );
	control_close ( state.control );
	state.shelf = sound_shelf ( );
	state.captions = captioning_state ( );
	state.saying = sound::voice_id ( );
	state.loose.clear ( );
	state.aloud = false;

	for ( hearing_clip& one : state.clips )
		stock::destroy ( one.clip );

	state.clips.clear ( );
	state.played = 0;
	hearing_retire ( state );
	sound::rig_forget ( state.rig );
	blocks_stop ( state.rack );
	state.tones.clear ( );
	hearing_room_forget ( state );
	state.mixer_stamp = -1;
	state.mixer_size = -1;
	state.mixer_looked = 0;
	state.reloads = 0;
	state.mood = stock::text ( );
	state.drives = driving_state ( );
	state.owed = 0.0;
	state.noting = false;
	state.noted.clear ( );
	latency_stop ( state.late );
	state.listeners.clear ( );
	state.between.ready = false;
	state.ways.all.clear ( );
	state.ways.active = false;
	state.view_time = -1.0;

}

void play::hearing_fill ( void* given, float* frames, int32_t frame_count, int32_t channels ) {

	hearing_state& state = *static_cast < hearing_state* > ( given );

	latency_filled ( state.late, os::clock_now ( ), state.mixer.now ( ), state.mixer.settings.sample_rate );

	if ( channels == state.out.channels )
		state.out.fill ( frames, frame_count );
	else
		stock::bytes_zero ( frames, static_cast < int64_t > ( frame_count ) * channels * static_cast < int64_t > ( sizeof ( float ) ) );

}

void play::hearing_tick ( hearing_state& state, world::world& in, double seconds ) {

	if ( !state.drawn )
		hearing_update ( state, in, seconds );

	state.drawn = false;
	hearing_follow_output ( state );
	hearing_pass ( state, seconds );
	hearing_keep_time ( state );
	log_follow ( state );

}

void play::hearing_keep_time ( hearing_state& state ) {

	if ( !state.mixer.started ( ) )
		return;

	double mixed = static_cast < double > ( state.mixer.now ( ) ) / state.mixer.settings.sample_rate;

	if ( state.stream ) {

		int64_t now = os::clock_now ( );

		state.late.system = static_cast < double > ( os::sound_latency ( state.stream ) ) / static_cast < double > ( LATENCY_SECOND );
		latency_follow ( state.late, now, latency_reach ( state.late, now, mixed ) );

	} else {

		state.late.system = 0.0;
		state.late.heard = mixed;
		state.late.looked = 0;

	}

	latency_clicks ( state.late, state.mixer );

}

int64_t play::hearing_elapsed ( hearing_state& state, bool by_sound, int64_t clock ) {

	if ( !by_sound || !state.stream )
		return clock;

	hearing_keep_time ( state );

	return stock::min ( latency_spend ( state.late ), clock * 2 );

}

void play::hearing_pass ( hearing_state& state, double seconds ) {

	if ( state.stream || !state.mixer.started ( ) )
		return;

	state.owed += seconds * static_cast < double > ( state.mixer.settings.sample_rate );

	int32_t frames = static_cast < int32_t > ( state.owed );

	state.owed -= static_cast < double > ( frames );

	int32_t channels = state.mixer.settings.channels;
	int32_t kept = state.keeping ? state.unheard.count ( ) : 0;

	if ( kept > static_cast < int32_t > ( HEARING_KEPT_MOST * state.mixer.settings.sample_rate ) * channels )
		kept = 0;

	state.unheard.resize ( kept + frames * channels );
	state.mixer.mix ( state.unheard.data ( ) + kept, frames );

}

bool play::hearing_mixer_load ( hearing_state& state ) {

	state.mixer_problem = stock::text ( );

	if ( state.desk.buses.empty ( ) )
		sound::desk_start ( state.desk );

	if ( state.mixer_file.empty ( ) ) {

		sound::desk_start ( state.desk );

		return true;

	}

	os::file_facts facts;
	stock::list < uint8_t > bytes;
	bool found = os::file_look ( state.mixer_file, facts ) == os::file_error::NONE;

	state.mixer_stamp = found ? facts.modified : -1;
	state.mixer_size = found ? facts.size : -1;

	if ( !found || os::file_load ( state.mixer_file, bytes ) != os::file_error::NONE ) {

		hearing_mixer_fail ( state, stock::text ( "cannot be read; every sound plays on the master bus" ) );

		return false;

	}

	sound::desk read;
	stock::text why;

	if ( !sound::desk_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read, why ) ) {

		hearing_mixer_fail ( state, why );

		return false;

	}

	state.desk = stock::move ( read );

	return true;

}

bool play::hearing_mixer_apply ( hearing_state& state, int32_t fade_frames ) {

	stock::text why;

	if ( !state.mixer.started ( ) )
		return false;

	sound::desk laid = state.desk;
	int32_t mood = sound::desk_find_mood ( state.desk, state.mood.get ( ) );

	if ( mood >= 0 )
		sound::desk_lay ( laid, state.desk.moods [ mood ] );

	driving_again ( state.drives );

	if ( sound::rig_apply ( state.rig, state.mixer, laid, fade_frames, why ) )
		return true;

	hearing_mixer_fail ( state, why );

	return false;

}

bool play::hearing_mixer_check ( hearing_state& state ) {

	if ( state.mixer_file.empty ( ) )
		return false;

	os::file_facts facts;
	bool found = os::file_look ( state.mixer_file, facts ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;

	if ( stamp == state.mixer_stamp && size == state.mixer_size )
		return false;

	if ( !found ) {

		state.mixer_stamp = -1;
		state.mixer_size = -1;
		hearing_mixer_fail ( state, stock::text ( "is gone; the mixer keeps its last buses" ) );

		return false;

	}

	if ( !hearing_mixer_load ( state ) || !hearing_mixer_apply ( state, HEARING_GLIDE ) )
		return false;

	state.reloads++;

	return true;

}

void play::hearing_mixer_fail ( hearing_state& state, const stock::text& why ) {

	state.mixer_problem = stock::writer ( ).add ( "the mixer file " ).add ( stock::path_name ( state.mixer_file ) ).letter ( ' ' ).add ( why ).take ( );
	state.problem = state.mixer_problem;

}

void play::hearing_drive ( hearing_state& state, double seconds ) {

	state.drives.seconds += seconds;

	for ( int32_t d = 0; d < state.desk.drives.count ( ); d++ ) {

		const sound::desk_drive& one = state.desk.drives [ d ];
		float at = 0.0f;

		if ( one.by == sound::drive_by::VALUE )
			at = driving_get ( state.drives, one.source );
		else if ( one.by == sound::drive_by::LEVEL )
			at = sound::gain_to_decibels ( hearing_listen ( state, one.source.get ( ) ).level );
		else
			at = static_cast < float > ( state.drives.seconds / static_cast < double > ( one.every ) - stock::floor ( state.drives.seconds / static_cast < double > ( one.every ) ) );

		driving_send ( state.drives, state.rig, state.desk, d, at, HEARING_GLIDE );

	}

}

bool play::hearing_mood ( hearing_state& state, const char* name, float seconds ) {

	stock::text wanted = stock::text ( name ? name : "" );
	int32_t lead = sound::desk_find_mood ( state.desk, wanted.empty ( ) ? state.mood.get ( ) : wanted.get ( ) );

	if ( lead < 0 && !wanted.empty ( ) ) {

		state.problem = stock::writer ( ).add ( "there is no mood named " ).add ( wanted ).add ( " in the mixer" ).take ( );

		return false;

	}

	float usual = lead >= 0 ? state.desk.moods [ lead ].seconds : 0.0f;

	state.mood = wanted;

	return hearing_mixer_apply ( state, stock::max ( hearing_frames ( state, seconds < 0.0f ? usual : seconds ), HEARING_GLIDE ) );

}

int32_t play::hearing_bus ( hearing_state& state, const char* name ) {

	if ( !name || !name [ 0 ] )
		return MIXER_MASTER;

	int32_t id = sound::rig_bus_id ( state.rig, name );

	if ( id != RIG_NONE )
		return id;

	state.problem = stock::writer ( ).add ( "there is no bus named " ).add ( name ).add ( " in the mixer; it plays on the master bus" ).take ( );

	return MIXER_MASTER;

}

int32_t play::hearing_frames ( const hearing_state& state, float seconds ) {

	if ( !( seconds > 0.0f ) )
		return 0;

	return static_cast < int32_t > ( stock::min ( seconds, HEARING_FADE_MOST ) * static_cast < float > ( state.mixer.settings.sample_rate ) );

}

float play::hearing_speed ( float speed ) {

	return stock::clamp ( speed, STRETCHES_SPEED_LEAST, STRETCHES_SPEED_MOST );

}

stock::text play::hearing_path ( const hearing_state& state, const stock::text& path ) {

	return stock::path_join ( state.root, state.spoken ? content::speaking_place ( *state.spoken, path ) : path );

}

void play::hearing_speak ( hearing_state& state, const content::spoken_files& files ) {

	stock::list < stock::text > changed;

	state.spoken = &files;

	for ( const hearing_clip& one : state.clips )
		if ( one.from != hearing_path ( state, one.path ) )
			changed.push ( one.path );

	for ( const stock::text& path : changed )
		hearing_reload ( state, hearing_path ( state, path ) );

}

void play::hearing_again ( hearing_state& state, const stock::text& path ) {

	for ( hearing_voice& voice : state.voices ) {

		bool plays = voice.path == path;

		for ( const hearing_part& part : voice.parts )
			plays = plays || part.path == path;

		if ( !plays )
			continue;

		hearing_hush ( state, voice, 0 );
		voice.started = false;
		voice.done = false;

	}

}

void play::hearing_shed ( hearing_state& state ) {

	int64_t changes = content::holding_changes ( );

	for ( int32_t i = state.clips.count ( ) - 1; i >= 0; i-- ) {

		hearing_clip& one = state.clips [ i ];

		if ( changes != state.held_seen ) {

			stock::text full = hearing_path ( state, one.path );
			content::held_state held = content::holding_state ( full );

			if ( held == content::held_state::READY && !one.held && one.clip )
				content::holding_settle ( full );

			one.spare = !one.fixed && held == content::held_state::ABSENT && ( one.held || one.spare );
			one.held = held != content::held_state::ABSENT;

		}

		if ( !one.spare || ( one.clip && one.clip->in_use ( ) ) )
			continue;

		bool named = false;

		for ( const hearing_voice& voice : state.voices ) {

			named = named || voice.path == one.path;

			for ( const hearing_part& part : voice.parts )
				named = named || part.path == one.path;

		}

		if ( named )
			continue;

		stock::destroy ( one.clip );
		state.clips.remove ( i );

	}

	state.held_seen = changes;

}

bool play::hearing_reload ( hearing_state& state, const stock::text& full ) {

	stock::text wanted = stock::path_normalize ( full );
	bool found = false;

	for ( int32_t i = state.clips.count ( ) - 1; i >= 0; i-- ) {

		const hearing_clip& one = state.clips [ i ];

		if ( !( stock::path_normalize ( hearing_path ( state, one.path ) ) == wanted ) )
			continue;

		hearing_again ( state, one.path );

		for ( sound::rig_bus& bus : state.rig.buses )
			for ( sound::rig_effect& effect : bus.effects )
				if ( effect.file == one.path )
					effect.file = stock::text ( );

		for ( tone_file& tone : state.tones )
			if ( tone.grains.find ( one.path ) >= 0 )
				tone.stamp = HEARING_STALE;

		if ( one.clip )
			state.retired.push ( one.clip );

		state.clips.remove ( i );
		found = true;

	}

	if ( found )
		hearing_mixer_apply ( state, HEARING_GLIDE );

	return found;

}

void play::hearing_retire ( hearing_state& state ) {

	for ( int32_t i = state.retired.count ( ) - 1; i >= 0; i-- ) {

		if ( state.retired [ i ]->in_use ( ) )
			continue;

		stock::destroy ( state.retired [ i ] );
		state.retired.remove_fast ( i );

	}

}

void play::hearing_code ( hearing_state& state ) {

	if ( !state.coded || !state.mixer.started ( ) )
		return;

	blocks_take ( state.rack, *state.coded );
	hearing_mixer_apply ( state, HEARING_GLIDE );

}

sound::voice_id play::hearing_voice_of ( hearing_state& state, const stock::text& path, const sound::voice_settings& how, bool wait, bool& known ) {

	if ( sound::block_named ( path ) ) {

		sound::block_kind* kind = blocks_find ( state.rack, path );

		known = kind != nullptr;

		if ( kind )
			return blocks_play ( state.rack, state.mixer, *kind, how );

		state.problem = stock::writer ( ).add ( "there is no sound block " ).add ( path ).add ( " in the game's code" ).take ( );

		return sound::voice_id ( );

	}

	if ( sound::tone_known ( path ) ) {

		sound::block_kind* kind = tones_find ( state, path );

		known = kind != nullptr;

		return kind ? blocks_play ( state.rack, state.mixer, *kind, how ) : sound::voice_id ( );

	}

	if ( sound::notes_known ( path ) || sound::tracked_known ( path ) ) {

		stock::text why;
		music_span span;

		span.looping = how.looping;

		music_track* track = music_begin ( state.songs, state.mixer, hearing_path ( state, path ), how, why, span );

		known = track != nullptr;

		if ( track )
			return track->voice;

		state.problem = stock::writer ( ).add ( "the song " ).add ( path ).add ( ": " ).add ( why ).take ( );

		return sound::voice_id ( );

	}

	const sound::clip* source = hearing_clip_of ( state, path, wait );

	known = source || ( !wait && content::holding_state ( hearing_path ( state, path ) ) == content::held_state::WAITING );

	return source ? state.mixer.play ( *source, how ) : sound::voice_id ( );

}

sound::block_kind* play::hearing_rig_block ( void* owner, const stock::text& name ) {

	return blocks_find ( static_cast < hearing_state* > ( owner )->rack, name );

}

const sound::clip* play::hearing_rig_clip ( void* owner, const stock::text& file ) {

	hearing_state& state = *static_cast < hearing_state* > ( owner );
	const sound::clip* found = hearing_clip_of ( state, file, true );

	for ( hearing_clip& one : state.clips )
		one.fixed = one.fixed || one.path == file;

	return found;

}

const sound::clip* play::hearing_clip_of ( hearing_state& state, const stock::text& path, bool wait ) {

	for ( const hearing_clip& one : state.clips )
		if ( one.path == path )
			return one.failed ? nullptr : one.clip;

	if ( path.empty ( ) || state.clips.count ( ) >= HEARING_CLIPS_MOST )
		return nullptr;

	void* data = nullptr;
	content::held_state held = content::holding_take ( hearing_path ( state, path ), data, wait );

	if ( held == content::held_state::WAITING )
		return nullptr;

	tools::mark_scope loading ( tools::marks_text ( path ), tools::mark_group::LOAD );
	hearing_clip made;
	stock::list < uint8_t > bytes;
	stock::text why;

	made.path = path;
	made.from = hearing_path ( state, path );
	made.held = held == content::held_state::READY;
	made.clip = data ? static_cast < sound::clip* > ( data ) : stock::create < sound::clip > ( stock::memory_tag::SOUND );
	made.failed = !data && ( content::mounting_load ( hearing_path ( state, path ), bytes ) != os::file_error::NONE || !sound::reading_clip ( bytes.data ( ), bytes.count ( ), *made.clip, why ) );

	if ( made.failed ) {

		stock::destroy ( made.clip );
		made.clip = nullptr;
		state.problem = stock::text ( stock::writer ( ).add ( "the sound " ).add ( path ).add ( " cannot be read: " ).add ( why.empty ( ) ? "the file is missing" : why.get ( ) ).get ( ) );

	}

	state.clips.push ( made );

	return made.clip;

}

void play::hearing_begin ( hearing_state& state, int64_t tick, hearing_moment moment ) {

	if ( tick != state.early_tick )
		state.early.clear ( );

	state.early_tick = tick;
	state.moment = moment;

	for ( hearing_early& one : state.early )
		one.met = 0;

}

bool play::hearing_heard ( hearing_state& state, uint64_t sound ) {

	if ( state.moment == hearing_moment::FRAME )
		return false;

	bool ahead = state.moment == hearing_moment::AHEAD;
	hearing_early* known = nullptr;

	for ( hearing_early& one : state.early )
		if ( one.sound == sound )
			known = &one;

	if ( !known && !ahead )
		return false;

	if ( !known ) {

		state.early.push ( { sound, 0, 0 } );
		known = &state.early.back ( );

	}

	bool heard = ++known->met <= known->played;

	if ( !heard && ahead )
		known->played = known->met;

	return heard;

}

bool play::hearing_play ( hearing_state& state, const char* name, const char* bus, float volume, float pitch, float speed ) {

	stock::text path = hearing_named ( name );

	if ( path.empty ( ) || state.hushed || !state.mixer.started ( ) )
		return false;

	if ( hearing_heard ( state, stock::hash_bytes ( path.get ( ), path.size ( ) ) ) )
		return true;

	sound::voice_settings how;

	how.volume = stock::clamp ( volume, 0.0f, 4.0f );
	how.pitch = pitch;
	how.speed = hearing_speed ( speed );
	how.bus = hearing_bus ( state, bus );

	return hearing_once ( state, path, how );

}

bool play::hearing_once ( hearing_state& state, const stock::text& path, const sound::voice_settings& how ) {

	stock::list < sound::set_pick > picked;
	sound::voice_settings part = how;
	int32_t before = state.played;

	hearing_pick ( state, path, picked );

	for ( const sound::set_pick& each : picked ) {

		bool known = false;

		part.volume = how.volume * each.gain;
		part.pitch = stock::clamp ( how.pitch * each.pitch, HEARING_PITCH_LEAST, HEARING_PITCH_MOST );

		state.latest = hearing_voice_of ( state, each.path, part, true, known );
		state.played += state.latest.valid ( ) ? 1 : 0;

		if ( state.latest.valid ( ) )
			hearing_caption ( state, each.path, part.pitch * part.speed );

	}

	return state.played > before;

}

void play::hearing_caption ( hearing_state& state, const stock::text& path, float speed ) {

	if ( !captioning_start ( state.captions, hearing_path ( state, path ), speed ) && state.spoken )
		captioning_start ( state.captions, stock::path_join ( state.root, path ), speed );

	if ( state.captions.problem.empty ( ) )
		return;

	state.problem = stock::move ( state.captions.problem );
	state.captions.problem = stock::text ( );

}

bool play::hearing_caption_ask ( hearing_state& state, const lathe::sound_request& one ) {

	sound::caption_line line;

	if ( !one.name || !one.name [ 0 ] || state.hushed || !stock::is_finite ( one.seconds ) )
		return false;

	if ( hearing_heard ( state, stock::hash_bytes ( one.name, stock::length ( one.name ) ) ) )
		return true;

	line.key = stock::text ( one.name );
	line.speaker = stock::text ( one.setting ? one.setting : "" );
	line.seconds = stock::clamp ( one.seconds, 0.0f, CAPTIONS_SECONDS_MOST );
	line.spoken = one.value != 0.0f;
	captioning_say ( state.captions, line );

	return true;

}

bool play::hearing_say ( hearing_state& state, const lathe::sound_request& one ) {

	if ( state.hushed )
		return false;

	stock::text words = stock::text ( one.name ? one.name : "" );

	if ( hearing_heard ( state, stock::hash_bytes ( words.get ( ), words.size ( ) ) ) )
		return true;

	if ( state.saying.valid ( ) )
		state.mixer.stop ( state.saying, HEARING_GLIDE );

	state.saying = sound::voice_id ( );

	if ( words.empty ( ) )
		return true;

	sound::say_settings how;
	sound::voice_settings part;
	sound::clip* made = stock::create < sound::clip > ( stock::memory_tag::SOUND );

	if ( !made )
		return false;

	how.speed = one.speed;
	how.voice.pitch *= one.pitch;

	if ( !sound::say ( words, how, *made ) ) {

		stock::destroy ( made );

		return false;

	}

	part.volume = one.value;
	part.bus = hearing_bus ( state, one.bus );
	state.saying = state.mixer.play ( *made, part );
	state.retired.push ( made );

	return state.saying.valid ( );

}

bool play::hearing_play_at ( hearing_state& state, const lathe::sound_request& one ) {

	stock::text path = hearing_named ( one.name );

	if ( path.empty ( ) || state.hushed )
		return false;

	if ( hearing_heard ( state, stock::hash_bytes ( path.get ( ), path.size ( ) ) ) )
		return true;

	hearing_loose made;

	made.path = path;
	made.bus = stock::text ( one.bus ? one.bus : "" );
	made.place = { one.place.x, one.place.y, one.place.z };
	made.settings.loop = false;
	made.settings.volume = one.value;
	made.settings.pitch = one.pitch;
	made.settings.speed = one.speed;
	made.settings.near = one.near;
	made.settings.far = one.far;
	made.settings.walls = one.walls;
	made.settings.paths = one.walls > 0.0f ? 1.0f : 0.0f;
	made.key = HEARING_LOOSE | state.loose_made++;
	state.loose.push ( stock::move ( made ) );

	return true;

}

stock::text play::hearing_named ( const char* name ) {

	stock::text path = stock::text ( name ? name : "" );

	if ( path.empty ( ) || path.find ( "." ) >= 0 )
		return path;

	return stock::writer ( ).add ( HEARING_FOLDER ).letter ( '/' ).add ( name ).add ( ".wav" ).take ( );

}

void play::hearing_pick ( hearing_state& state, const stock::text& path, stock::list < sound::set_pick >& out ) {

	shelf_pick ( state.shelf, state.root, path, out );

	if ( state.shelf.problem.empty ( ) )
		return;

	state.problem = stock::move ( state.shelf.problem );
	state.shelf.problem = stock::text ( );

}

void play::hearing_output_play ( void* listener, const char* name, float volume, float pitch ) {

	if ( listener )
		hearing_output_ask ( listener, { lathe::sound_act::PLAY, name, nullptr, volume, pitch, 0.0f, nullptr } );

}

bool play::hearing_music ( hearing_state& state, const lathe::sound_request& one ) {

	if ( state.hushed || hearing_heard ( state, stock::hash_bytes ( one.name, one.name ? stock::length ( one.name ) : 0 ) ) )
		return true;

	int32_t fade = hearing_frames ( state, one.seconds );

	if ( !one.name ) {

		music_end ( state.music, state.mixer, fade );

		return true;

	}

	sound::voice_settings how;
	stock::text why;

	how.volume = stock::clamp ( one.value, 0.0f, 4.0f );
	how.speed = hearing_speed ( one.speed );
	how.bus = hearing_bus ( state, one.bus );
	how.priority = MUSIC_PRIORITY;
	how.fade_in = fade;
	how.crossfade = true;

	if ( music_play ( state.music, state.mixer, hearing_path ( state, one.name ), how, why ) )
		return true;

	state.problem = stock::writer ( ).add ( "the music " ).add ( one.name ).add ( " cannot play: " ).add ( why ).take ( );

	return false;

}

bool play::hearing_score ( hearing_state& state, const lathe::sound_request& one ) {

	stock::text why;
	const char* named = one.act == lathe::sound_act::PART ? one.name : one.setting;
	const char* start = one.act == lathe::sound_act::PART ? one.setting : nullptr;
	bool fine = true;

	if ( one.act == lathe::sound_act::SCORE ) {

		stock::text path = hearing_path ( state, stock::text ( one.name ) );

		if ( !( state.band.path == path ) ) {

			conductor_end ( state.band, state.mixer, static_cast < float > ( CONDUCTOR_CUT_SECONDS ) );
			fine = conductor_load ( state.band, path, why );
			state.band.bus = hearing_bus ( state, state.band.made.bus.get ( ) );

		}

	}

	if ( fine && conductor_part ( state.band, state.mixer, state.root, stock::text ( named ), start, why ) )
		return true;

	state.problem = stock::writer ( ).add ( "the score " ).add ( state.band.path.empty ( ) ? stock::text ( one.name ) : stock::path_name ( state.band.path ) ).add ( ": " ).add ( why ).take ( );

	return false;

}

void play::hearing_conduct ( hearing_state& state ) {

	stock::text why;

	conductor_follow ( state.band, state.mixer, state.root, why );

	if ( !why.empty ( ) )
		state.problem = stock::writer ( ).add ( "the score " ).add ( stock::path_name ( state.band.path ) ).add ( ": " ).add ( why ).take ( );

}

bool play::hearing_layer ( hearing_state& state, const lathe::sound_request& one ) {

	sound::score_align align = sound::score_align::NOW;

	if ( !one.name || ( one.setting && !conductor_align ( one.setting, align ) ) )
		return false;

	conductor_layer ( state.band, state.mixer, stock::text ( one.name ), one.value, one.seconds, align );

	return true;

}

bool play::hearing_hit ( hearing_state& state, const char* name ) {

	int32_t at = sound::score_find_hit ( state.band.made, stock::text ( name ) );

	if ( at < 0 )
		return false;

	const sound::score_hit& hit = state.band.made.hits [ at ];
	sound::voice_settings how;

	how.volume = sound::desk_gain ( hit.decibels );
	how.bus = state.band.bus;
	how.priority = MUSIC_PRIORITY;
	how.start_at = conductor_when ( state.band, state.mixer, hit.at );

	return hearing_once ( state, hit.path, how );

}

lathe::sound_facts play::hearing_look ( const hearing_state& state ) {

	lathe::sound_facts out;

	if ( !state.mixer.started ( ) )
		return out;

	conductor_place place = conductor_look ( state.band, state.mixer );

	out.frame = state.mixer.now ( );
	out.sample_rate = state.mixer.settings.sample_rate;
	out.next_beat = out.frame;
	out.next_bar = out.frame;
	out.heard = latency_frame ( state.late, out.sample_rate );
	out.latency = latency_look ( state.late );

	if ( !place.part )
		return out;

	out.bar = place.at.bar;
	out.beat = place.at.beat;
	out.tempo = place.at.tempo;
	out.beat_heard = conductor_find ( state.band, state.mixer, out.heard ).beat;
	out.next_beat = place.next_beat;
	out.next_bar = place.next_bar;

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( out.part ) ) - 1 && place.part [ i ]; i++ )
		out.part [ i ] = place.part [ i ];

	return out;

}

void play::hearing_output_look ( void* listener, lathe::sound_facts& facts ) {

	facts = hearing_look ( *static_cast < hearing_state* > ( listener ) );

}

lathe::bus_facts play::hearing_listen ( hearing_state& state, const char* bus ) {

	lathe::bus_facts out;
	const char* named = bus && bus [ 0 ] ? bus : DESK_MASTER;
	int32_t id = stock::equal ( named, DESK_MASTER ) ? MIXER_MASTER : sound::rig_bus_id ( state.rig, named );

	if ( !state.mixer.started ( ) || id == RIG_NONE )
		return out;

	overheard* one = overhearing_open ( state.ears, state.mixer, named, id );

	if ( one )
		overhearing_facts ( *one, out );

	return out;

}

void play::hearing_output_listen ( void* listener, const char* bus, lathe::bus_facts& facts ) {

	facts = hearing_listen ( *static_cast < hearing_state* > ( listener ), bus );

}

void play::hearing_lines ( const hearing_state& state, stock::list < hearing_line >& out ) {

	out.clear ( );

	if ( !state.mixer.started ( ) )
		return;

	for ( int32_t i = 0; i < state.mixer.settings.voices; i++ ) {

		const sound::voice_report& each = state.mixer.reports [ i ];

		if ( each.taken.load ( ) == 0 )
			continue;

		hearing_line made;

		made.name = hearing_source_name ( state, each.source.load ( ) );
		made.bus = hearing_bus_name ( state, each.bus.load ( ) );
		made.decibels = sound::gain_to_decibels ( stock::float_from_bits ( each.loudness.load ( ) ) );
		made.heard = each.mixed.load ( ) != 0;
		out.push ( stock::move ( made ) );

	}

}

stock::text play::hearing_bus_name ( const hearing_state& state, int32_t bus ) {

	for ( const sound::rig_bus& one : state.rig.buses )
		if ( one.id == bus )
			return one.name;

	return stock::text ( DESK_MASTER );

}

stock::text play::hearing_source_name ( const hearing_state& state, uint64_t source ) {

	for ( const hearing_clip& one : state.clips )
		if ( reinterpret_cast < uint64_t > ( one.clip ) == source )
			return one.path;

	for ( const music_track* one : state.music.tracks )
		if ( reinterpret_cast < uint64_t > ( &one->source ) == source )
			return stock::path_name ( one->path );

	for ( const music_track* one : state.band.reels.tracks )
		if ( reinterpret_cast < uint64_t > ( &one->source ) == source )
			return stock::path_name ( one->path );

	for ( const music_track* one : state.songs.tracks )
		if ( reinterpret_cast < uint64_t > ( &one->source ) == source )
			return stock::path_name ( one->path );

	for ( const block_voice* one : state.rack.voices )
		if ( reinterpret_cast < uint64_t > ( &one->source ) == source )
			return one->kind->filed ? one->kind->name : stock::writer ( ).add ( one->kind->name ).add ( BLOCK_EXTENSION ).take ( );

	return stock::text ( "microphone" );

}

bool play::hearing_ask ( hearing_state& state, const lathe::sound_request& one ) {

	if ( !state.mixer.started ( ) )
		return false;

	sound::mixer_moment moment ( state.mixer, one.when );

	log_asked ( state, one );

	switch ( one.act ) {

		case lathe::sound_act::PLAY:

			return hearing_play ( state, one.name, one.bus, one.value, one.pitch, one.speed );

		case lathe::sound_act::BUS_GAIN:

			return one.bus && sound::rig_gain ( state.rig, one.bus, one.value, hearing_frames ( state, one.seconds ) );

		case lathe::sound_act::BUS_MUTE:

			return one.bus && sound::rig_mute ( state.rig, one.bus, one.value != 0.0f );

		case lathe::sound_act::EFFECT:

			return one.bus && one.name && one.setting && sound::rig_effect_set ( state.rig, one.bus, one.name, one.setting, one.value, hearing_frames ( state, one.seconds ) );

		case lathe::sound_act::EFFECT_ENABLE:

			return one.bus && one.name && sound::rig_effect_enable ( state.rig, one.bus, one.name, one.value != 0.0f, stock::max ( hearing_frames ( state, one.seconds ), HEARING_GLIDE ) );

		case lathe::sound_act::MUSIC:

			return hearing_music ( state, one );

		case lathe::sound_act::PLAY_AT:

			return hearing_play_at ( state, one );

		case lathe::sound_act::CHOOSE:

			if ( one.name && one.setting )
				sound::sets_choose ( state.shelf.choices, one.name, one.setting );

			return one.name && one.setting;

		case lathe::sound_act::SCORE:
		case lathe::sound_act::PART:

			return hearing_score ( state, one );

		case lathe::sound_act::SCORE_END:

			conductor_end ( state.band, state.mixer, one.seconds );

			return true;

		case lathe::sound_act::LAYER:

			return hearing_layer ( state, one );

		case lathe::sound_act::HIT:

			return hearing_hit ( state, one.name );

		case lathe::sound_act::HEADPHONES:

			return state.mixer.set_headphones ( one.value != 0.0f );

		case lathe::sound_act::LATENCY_TEST:

			return latency_begin ( state.late, state.mixer, one.setting != nullptr, one.value );

		case lathe::sound_act::LATENCY_TAP:

			return latency_tap ( state.late, one.seconds );

		case lathe::sound_act::LATENCY_END:

			state.late.test.on = false;

			return true;

		case lathe::sound_act::LATENCY_SET:

			return latency_set ( state.late, one.value, one.seconds );

		case lathe::sound_act::CAPTION:

			return hearing_caption_ask ( state, one );

		case lathe::sound_act::SAY:

			return hearing_say ( state, one );

		case lathe::sound_act::VALUE:

			if ( one.name && stock::is_finite ( one.value ) )
				driving_set ( state.drives, one.name, one.value );

			return one.name != nullptr;

		case lathe::sound_act::TUNE:

			return one.name && blocks_tune ( state.rack, stock::text ( one.name ), one.setting, one.value, hearing_frames ( state, one.seconds ) );

		case lathe::sound_act::MOOD:

			return hearing_mood ( state, one.name, one.seconds );

		default:

			return false;

	}

}

void play::hearing_output_ask ( void* listener, const lathe::sound_request& one ) {

	if ( !listener )
		return;

	hearing_state& state = *static_cast < hearing_state* > ( listener );

	hearing_note ( state, one );
	hearing_ask ( state, one );

}

void play::hearing_note ( hearing_state& state, const lathe::sound_request& one ) {

	if ( !state.noting || state.hushed || state.moment != hearing_moment::TICK || one.act >= lathe::sound_act::HEADPHONES )
		return;

	stock::pack_writer out;
	const lathe::sound_request plain;
	bool placed = one.act == lathe::sound_act::PLAY_AT;
	bool timed = one.when >= 0;
	bool paced = one.speed != plain.speed;
	const char* names [ 3 ] = { one.name ? one.name : "", one.bus ? one.bus : "", one.setting ? one.setting : "" };

	out.u8 ( static_cast < uint8_t > ( static_cast < int32_t > ( one.act ) | ( timed ? HEARING_NOTE_TIMED : 0 ) | ( paced ? HEARING_NOTE_PACED : 0 ) ) );

	for ( const char* name : names ) {

		out.varint ( static_cast < uint64_t > ( stock::length ( name ) ) );
		out.raw ( name, static_cast < int32_t > ( stock::length ( name ) ) );

	}

	out.f32 ( one.value );
	out.f32 ( one.pitch );
	out.f32 ( one.seconds );

	if ( paced )
		out.f32 ( one.speed );

	if ( timed )
		out.f32 ( static_cast < float > ( one.when - state.mixer.now ( ) ) / static_cast < float > ( stock::max ( state.mixer.settings.sample_rate, 1 ) ) );

	if ( placed ) {

		out.f64 ( one.place.x );
		out.f64 ( one.place.y );
		out.f64 ( one.place.z );
		out.f32 ( one.near );
		out.f32 ( one.far );
		out.f32 ( one.walls );

	}

	state.noted.add ( out.bytes.data ( ), out.bytes.count ( ) );

}

void play::hearing_play_noted ( hearing_state& state, const stock::list < uint8_t >& noted ) {

	stock::pack_reader in ( noted.data ( ), noted.count ( ) );

	while ( in.left_bytes ( ) > 0 ) {

		lathe::sound_request one;
		stock::text names [ 3 ];

		int32_t head = in.u8 ( );

		one.act = static_cast < lathe::sound_act > ( head & ( HEARING_NOTE_PACED - 1 ) );

		for ( stock::text& name : names ) {

			uint64_t size = in.varint ( );

			if ( in.failed || size > static_cast < uint64_t > ( in.left_bytes ( ) ) )
				return;

			name = stock::text ( reinterpret_cast < const char* > ( in.bytes + in.at ), static_cast < int32_t > ( size ) );
			in.skip ( static_cast < int32_t > ( size ) );

		}

		one.name = names [ 0 ].empty ( ) ? nullptr : names [ 0 ].get ( );
		one.bus = names [ 1 ].empty ( ) ? nullptr : names [ 1 ].get ( );
		one.setting = names [ 2 ].empty ( ) ? nullptr : names [ 2 ].get ( );
		one.value = in.f32 ( );
		one.pitch = in.f32 ( );
		one.seconds = in.f32 ( );

		if ( ( head & HEARING_NOTE_PACED ) != 0 )
			one.speed = in.f32 ( );

		if ( ( head & HEARING_NOTE_TIMED ) != 0 )
			one.when = stock::max ( state.mixer.now ( ) + stock::round_to_int64 ( static_cast < double > ( in.f32 ( ) ) * state.mixer.settings.sample_rate ), static_cast < int64_t > ( 0 ) );

		if ( one.act == lathe::sound_act::PLAY_AT ) {

			one.place.x = in.f64 ( );
			one.place.y = in.f64 ( );
			one.place.z = in.f64 ( );
			one.near = in.f32 ( );
			one.far = in.f32 ( );
			one.walls = in.f32 ( );

		}

		if ( in.failed || one.act >= lathe::sound_act::HEADPHONES )
			return;

		hearing_ask ( state, one );

	}

}

int32_t play::hearing_microphone ( hearing_state& state, const lathe::microphone_request& one, lathe::microphone_facts* facts ) {

	stock::text why;
	bool fine = true;

	switch ( one.act ) {

		case lathe::microphone_act::OPEN:

			fine = state.aloud && microphone_open ( state.input, one.name, one.value, why );

			if ( !state.aloud )
				why = stock::text ( "this run is silent and opens no sound device" );

			break;

		case lathe::microphone_act::CLOSE:

			microphone_close ( state.input, state.mixer );

			break;

		case lathe::microphone_act::READ:

			return microphone_read ( state.input, one.samples, one.room );

		case lathe::microphone_act::HEAR:

			fine = microphone_hear ( state.input, state.mixer, stock::clamp ( one.value, 0.0f, 4.0f ), hearing_bus ( state, one.name ), why );

			break;

		case lathe::microphone_act::QUIET:

			microphone_quiet ( state.input, state.mixer );

			break;

		case lathe::microphone_act::PLAY:

			fine = microphone_play ( state.input, state.mixer, stock::clamp ( one.value, 0.0f, 4.0f ), hearing_bus ( state, one.name ), why );

			break;

		case lathe::microphone_act::SAVE:

			fine = one.name && microphone_save ( state.input, stock::path_join ( state.root, stock::text ( one.name ) ), why );

			break;

		case lathe::microphone_act::NAME:

			return microphone_name ( state.input, one.index, one.text, one.room );

		default:

			break;

	}

	if ( facts )
		*facts = microphone_look ( state.input );

	if ( !fine )
		state.problem = stock::writer ( ).add ( "the microphone: " ).add ( why ).take ( );

	return fine ? 1 : 0;

}

int32_t play::hearing_output_microphone ( void* listener, const lathe::microphone_request& one, lathe::microphone_facts* facts ) {

	return hearing_microphone ( *static_cast < hearing_state* > ( listener ), one, facts );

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

	if ( !context.in || !context.record || !context.record->given )
		return;

	hearing_state& state = *static_cast < hearing_state* > ( context.record->given );

	hearing_update ( state, *context.in, hearing_since ( state, *context.in ) );
	state.drawn = true;

}

double play::hearing_since ( hearing_state& state, const world::world& in ) {

	const uint8_t* cell = in.types.view >= 0 ? world::resource_read ( in, in.types.view ) : nullptr;

	if ( !cell )
		return 0.0;

	lathe::view facts;

	stock::bytes_copy ( &facts, cell, sizeof ( facts ) );

	double before = state.view_time;

	state.view_time = facts.time;

	return before >= 0.0 ? stock::max ( facts.time - before, 0.0 ) : 0.0;

}

play::hearing_way play::hearing_shape ( const listener& ear, const air& around, const lathe::sound_3d& one, const stock::vector3d& place, const stock::quaternion& turn, const motion& moving ) {

	stock::vector3 away = stock::relative ( place, ear.place );
	float distance = stock::length ( away );
	hearing_way made;

	made.gain = falloff_level ( one, distance ) * ear.volume;

	if ( distance < 0.0001f )
		return made;

	stock::vector3 toward = away * ( 1.0f / distance );

	made.gain *= falloff_cone ( one, stock::rotate ( turn, { 0.0f, 0.0f, -1.0f } ), -toward );
	made.toward = stock::rotate ( stock::conjugate ( ear.turn ), toward );
	made.bend = motion_doppler ( ear.moving.velocity, moving.velocity, toward, one.doppler, around.speed );
	air_dull ( around, distance, one.air, made.tone );

	return made;

}

void play::hearing_room ( hearing_state& state, world::world& in, double seconds ) {

	world::query_walk walk;
	world::query_chunk chunk;
	lathe::echoes_3d wanted;
	bool found = false;

	while ( !found && world::query_each ( in, in.types.echoes_3d, walk, chunk ) ) {

		if ( chunk.count <= 0 )
			continue;

		stock::bytes_copy ( &wanted, world::world_read ( in, chunk.ids [ 0 ], in.types.echoes_3d ), sizeof ( wanted ) );
		found = true;

	}

	state.room.now = echo_facts ( );

	if ( !found || state.listeners.empty ( ) )
		return;

	world::store_handle routed;

	stock::bytes_copy ( &routed, &wanted.bus, 8 );

	if ( !hearing_room_open ( state, hearing_bus ( state, world::store_text ( in.data, routed ) ) ) )
		return;

	walls_need ( state.between, in );

	const stock::vector3d& ear = state.listeners [ 0 ].place;
	echo_facts facts = wanted.mode == lathe::ECHOES_LIVE ? echoes_live ( state.room, state.between, ear, state.around, seconds ) : echoes_points ( in, state.between, ear );

	state.room.now = facts;

	if ( !facts.any )
		return;

	const float values [ 5 ] = { facts.decay [ 0 ], facts.decay [ 1 ], facts.decay [ 2 ], facts.span, facts.level + wanted.level };

	for ( int32_t p = 0; p < 5; p++ )
		state.mixer.set_effect ( state.room_bus, 0, p, values [ p ], HEARING_GLIDE );

}

void play::hearing_ambience ( hearing_state& state, world::world& in, double seconds ) {

	music_reclaim ( state.places.streams );

	if ( state.listeners.empty ( ) )
		return;

	ambience_follow ( state.places, in, state.listeners [ 0 ], seconds );

	for ( int32_t i = state.places.beds.count ( ) - 1; i >= 0; i-- ) {

		ambience_bed& bed = state.places.beds [ i ];

		hearing_bed ( state, bed );

		if ( ambience_over ( bed ) )
			state.places.beds.remove ( i );

	}

	for ( const ambience_shot& one : state.places.due )
		hearing_shot ( state, one );

}

void play::hearing_bed ( hearing_state& state, ambience_bed& bed ) {

	if ( bed.failed )
		return;

	if ( bed.track ) {

		if ( ambience_over ( bed ) )
			music_leave ( *bed.track, state.mixer, HEARING_GLIDE );
		else
			state.mixer.set_volume ( bed.track->voice, bed.level, HEARING_GLIDE );

		if ( bed.field )
			state.mixer.set_facing ( bed.track->voice, bed.facing );

		return;

	}

	if ( ambience_over ( bed ) )
		return;

	sound::voice_settings how;
	stock::text why;

	how.volume = bed.level;
	how.priority = AMBIENCE_PRIORITY;
	how.bus = hearing_bus ( state, bed.bus.get ( ) );
	how.field = bed.field;
	how.facing = bed.facing;
	bed.track = music_begin ( state.places.streams, state.mixer, hearing_path ( state, bed.path ), how, why );

	if ( bed.track && bed.field && sound::fields_order ( bed.track->source.channels ) == 0 ) {

		music_leave ( *bed.track, state.mixer, HEARING_GLIDE );
		bed.track = nullptr;
		why = stock::text ( "a field has 4, 9 or 16 channels" );

	}

	bed.failed = !bed.track;

	if ( bed.failed )
		state.problem = stock::writer ( ).add ( "the ambience " ).add ( bed.path ).add ( " cannot play: " ).add ( why ).take ( );

}

void play::hearing_shot ( hearing_state& state, const ambience_shot& shot ) {

	sound::voice_settings how;

	how.volume = shot.volume;
	how.placed = true;
	how.toward = { stock::sin ( shot.angle ), 0.0f, -stock::cos ( shot.angle ) };
	how.pitch = shot.pitch;
	how.bus = hearing_bus ( state, shot.bus.get ( ) );
	hearing_once ( state, shot.path, how );

}

float play::hearing_echo ( const hearing_state& state, const lathe::sound_3d& one, const stock::vector3d& place ) {

	if ( !state.room.now.any )
		return 0.0f;

	float away = stock::length ( stock::relative ( place, state.listeners [ 0 ].place ) );

	return stock::clamp ( one.volume, 0.0f, 4.0f ) * stock::clamp ( one.echoes, 0.0f, 4.0f ) * stock::max ( falloff_edge ( away, stock::max ( one.far, FALLOFF_NEAR_LEAST ) ), 0.0f );

}

bool play::hearing_room_open ( hearing_state& state, int32_t parent ) {

	if ( state.room_bus != RIG_NONE ) {

		if ( state.room_parent != parent && state.mixer.set_bus_parent ( state.room_bus, parent ) )
			state.room_parent = parent;

		return true;

	}

	sound::effect_unit* unit = stock::create < sound::effect_unit > ( stock::memory_tag::SOUND );
	bool made = unit && sound::unit_make ( *unit, sound::effect_kind::ROOM, state.mixer.settings.channels, state.mixer.settings.sample_rate );
	int32_t bus = made ? state.mixer.open_bus ( parent ) : RIG_NONE;

	if ( bus < 0 || !state.mixer.set_bus_insert ( bus, 0, unit ) ) {

		if ( bus >= 0 )
			state.mixer.close_bus ( bus );

		stock::destroy ( unit );

		return false;

	}

	state.room_unit = unit;
	state.room_bus = bus;
	state.room_parent = parent;

	return true;

}

void play::hearing_room_forget ( hearing_state& state ) {

	stock::destroy ( state.room_unit );
	state.room_unit = nullptr;
	state.room_bus = RIG_NONE;
	state.room = echoes ( );

}

void play::hearing_block ( hearing_state& state, world::world& in, const listener& ear, const lathe::sound_3d& one, uint64_t key, world::entity source, const stock::vector3d& place, hearing_way& way ) {

	walls_need ( state.between, in );

	if ( one.walls > 0.0f )
		walls_muffle ( state.between, place, ear.place, source, one.walls, way.tone );

	if ( !( one.paths > 0.0f ) )
		return;

	route wanted;

	wanted.source = source;
	wanted.from = stock::relative ( place, stock::vector3d ( ) );
	wanted.to = stock::relative ( ear.place, stock::vector3d ( ) );
	wanted.most = one.far;

	if ( walls_clear ( state.between, wanted.from, wanted.to, source, walls_holding ( state.between, wanted.to, source ) ) )
		return;

	const route& found = routes_ask ( state.ways, state.between, stock::lookup_mix ( key ) ^ ear.key, wanted );

	if ( !found.found )
		return;

	sound::band_levels bent;

	air_dull ( state.around, found.length, one.air, bent );
	routes_bend ( found.extra, state.around.speed, bent );
	hearing_join ( way, falloff_level ( one, found.length ) * ear.volume * stock::saturate ( one.paths ), stock::rotate ( stock::conjugate ( ear.turn ), found.toward ), bent );

}

void play::hearing_join ( hearing_way& way, float gain, const stock::vector3& toward, const sound::band_levels& tone ) {

	float straight = 0.0f;
	float round = 0.0f;
	float levels [ BANDS_COUNT ] = { };

	for ( int32_t b = 0; b < BANDS_COUNT; b++ ) {

		float one = way.gain * way.tone.of [ b ];
		float two = gain * tone.of [ b ];

		straight += one * one;
		round += two * two;
		levels [ b ] = stock::sqrt ( one * one + two * two );

	}

	float most = stock::max ( levels [ 0 ], stock::max ( levels [ 1 ], levels [ 2 ] ) );

	if ( !( most > 0.0f ) )
		return;

	way.toward = ( way.toward * straight + toward * round ) * ( 1.0f / ( straight + round ) );
	way.gain = most;

	for ( int32_t b = 0; b < BANDS_COUNT; b++ )
		way.tone.of [ b ] = levels [ b ] / most;

}

void play::hearing_tend ( hearing_state& state, double seconds ) {

	int64_t now = os::clock_now ( );

	if ( now - state.mixer_looked >= HEARING_MIXER_LOOK ) {

		state.mixer_looked = now;
		hearing_mixer_check ( state );
		shelf_check ( state.shelf );
		tones_check ( state );
		sound::rig_reclaim ( state.rig );

	}

	music_reclaim ( state.music );
	music_reclaim ( state.songs );
	hearing_retire ( state );
	hearing_shed ( state );
	blocks_reclaim ( state.rack );
	hearing_conduct ( state );
	overhearing_follow ( state.ears );
	captioning_pass ( state.captions, seconds );
	hearing_drive ( state, seconds );

}

void play::hearing_update ( hearing_state& state, world::world& in, double seconds ) {

	if ( !state.mixer.started ( ) )
		return;

	hearing_tend ( state, seconds );
	state.around = air_find ( in );
	walls_follow ( state.between, seconds );
	routes_follow ( state.ways, state.between, seconds );
	listeners_follow ( in, state.listeners, seconds, state.around.speed );

	hearing_room ( state, in, seconds );
	hearing_ambience ( state, in, seconds );
	microphone_follow ( state.input, state.mixer, seconds );

	for ( hearing_voice& one : state.voices )
		one.seen = false;

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.sound_3d, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			hearing_emitter ( state, in, chunk.ids [ r ], seconds );

	for ( int32_t i = state.loose.count ( ) - 1; i >= 0; i-- ) {

		const hearing_loose& one = state.loose [ i ];
		hearing_voice& voice = hearing_keep ( state, one.key, one.path );

		hearing_follow ( state, in, voice, one.settings, one.bus.get ( ), world::entity ( ), one.place, stock::quaternion ( ), seconds );

		if ( voice.done || voice.parts.empty ( ) )
			state.loose.remove ( i );

	}

	for ( int32_t i = state.voices.count ( ) - 1; i >= 0; i-- ) {

		if ( state.voices [ i ].seen )
			continue;

		hearing_hush ( state, state.voices [ i ], HEARING_GLIDE );
		state.voices.remove ( i );

	}

}

play::hearing_voice& play::hearing_keep ( hearing_state& state, uint64_t key, const stock::text& path ) {

	for ( hearing_voice& one : state.voices ) {

		if ( one.key != key )
			continue;

		if ( !( one.path == path ) ) {

			hearing_hush ( state, one, 0 );
			one.path = path;
			one.done = false;
			one.started = false;
			one.again = false;

		}

		return one;

	}

	hearing_voice made;

	made.key = key;
	made.path = path;
	state.voices.push ( made );

	return state.voices.back ( );

}

void play::hearing_start_voice ( hearing_state& state, hearing_voice& one, const sound::voice_settings& how ) {

	stock::list < sound::set_pick > picked;
	sound::voice_settings part = how;
	bool set = sound::sets_known ( one.path );
	bool wait = set || ( one.key & HEARING_LOOSE ) != 0;
	bool readable = false;

	hearing_pick ( state, one.path, picked );
	one.parts.clear ( );
	one.again = false;
	one.waits = 0.0f;

	if ( set && how.looping ) {

		const sound::sound_set& from = shelf_find ( state.shelf, hearing_path ( state, one.path ) ).made;

		one.again = from.order != sound::set_order::TOGETHER || from.wait.most > 0.0f;
		one.waits = stock::random_between ( state.shelf.chance, from.wait.least, from.wait.most );
		part.looping = !one.again;

	}

	for ( const sound::set_pick& each : picked ) {

		hearing_part made;
		bool known = false;

		part.volume = how.volume * each.gain;
		part.pitch = stock::clamp ( how.pitch * each.pitch, HEARING_PITCH_LEAST, HEARING_PITCH_MOST );
		made.voice = hearing_voice_of ( state, each.path, part, wait, known );
		readable = readable || known;
		made.path = each.path;
		made.gain = each.gain;
		made.pitch = each.pitch;

		if ( !made.voice.valid ( ) )
			continue;

		one.parts.push ( made );
		hearing_caption ( state, each.path, part.pitch * part.speed );

	}

	one.done = !readable;
	one.route = how.bus;
	one.speed = how.speed;
	one.tone = how.tone;
	one.echo_bus = how.echo_bus;
	one.echo = how.echo;

}

void play::hearing_steer_voice ( hearing_state& state, hearing_voice& one, const sound::voice_settings& how ) {

	bool toned = !one.tone.same ( how.tone );
	bool echoed = one.echo != how.echo || one.echo_bus != how.echo_bus;
	bool taken = true;

	for ( const hearing_part& each : one.parts ) {

		state.mixer.set_volume ( each.voice, how.volume * each.gain, HEARING_GLIDE );
		state.mixer.set_place ( each.voice, how.toward );
		state.mixer.set_pitch ( each.voice, stock::clamp ( how.pitch * each.pitch, HEARING_PITCH_LEAST, HEARING_PITCH_MOST ) );
		state.mixer.set_priority ( each.voice, how.priority );

		if ( toned )
			taken = state.mixer.set_tone ( each.voice, how.tone, HEARING_GLIDE ) && taken;

		if ( echoed )
			taken = state.mixer.set_echo ( each.voice, how.echo_bus, how.echo, HEARING_GLIDE ) && taken;

		if ( one.route != how.bus )
			taken = state.mixer.set_route ( each.voice, how.bus ) && taken;

		if ( one.speed != how.speed )
			taken = state.mixer.set_speed ( each.voice, how.speed ) && taken;

	}

	if ( !taken )
		return;

	one.tone = how.tone;
	one.echo = how.echo;
	one.echo_bus = how.echo_bus;
	one.route = how.bus;
	one.speed = how.speed;

}

bool play::hearing_sounds ( const hearing_state& state, const hearing_voice& one ) {

	for ( const hearing_part& each : one.parts )
		if ( state.mixer.playing ( each.voice ) )
			return true;

	return false;

}

void play::hearing_hush ( hearing_state& state, hearing_voice& one, int32_t fade_frames ) {

	for ( const hearing_part& each : one.parts )
		state.mixer.stop ( each.voice, fade_frames );

	one.parts.clear ( );

}

void play::hearing_emitter ( hearing_state& state, world::world& in, world::entity one, double seconds ) {

	lathe::sound_3d settings;

	stock::bytes_copy ( &settings, world::world_read ( in, one, in.types.sound_3d ), sizeof ( settings ) );

	if ( !settings.playing )
		return;

	world::store_handle handle;
	world::store_handle routed;

	stock::bytes_copy ( &handle, &settings.clip, 8 );
	stock::bytes_copy ( &routed, &settings.bus, 8 );

	hearing_voice& voice = hearing_keep ( state, world::scene_key ( in, one ), stock::text ( world::store_text ( in.data, handle ) ) );
	world::placed_transform placed = drawing_place ( in, one );

	hearing_follow ( state, in, voice, settings, world::store_text ( in.data, routed ), one, placed.position, placed.rotation, seconds );

}

void play::hearing_follow ( hearing_state& state, world::world& in, hearing_voice& voice, const lathe::sound_3d& settings, const char* bus, world::entity one, const stock::vector3d& place, const stock::quaternion& turn, double seconds ) {

	hearing_way best;

	motion_follow ( voice.moving, place, seconds, state.around.speed );

	for ( const listener& ear : state.listeners ) {

		hearing_way way = hearing_shape ( ear, state.around, settings, place, turn, voice.moving );

		if ( way.gain > 0.0f && ( settings.walls > 0.0f || settings.paths > 0.0f ) )
			hearing_block ( state, in, ear, settings, voice.key, one, place, way );

		if ( way.gain * way.tone.most ( ) >= best.gain * best.tone.most ( ) )
			best = way;

	}

	sound::voice_settings how;

	how.volume = best.gain * stock::clamp ( settings.volume, 0.0f, 4.0f );
	how.placed = true;
	how.toward = best.toward;
	how.pitch = stock::clamp ( settings.pitch * best.bend, HEARING_PITCH_LEAST, HEARING_PITCH_MOST );
	how.speed = hearing_speed ( settings.speed );
	how.looping = settings.loop;
	how.priority = settings.priority;
	how.tone = best.tone;
	how.echo_bus = state.room_bus;
	how.echo = best.gain > 0.0f ? hearing_echo ( state, settings, place ) : 0.0f;
	how.bus = hearing_bus ( state, bus );
	voice.seen = true;
	voice.gain = how.volume;

	if ( voice.done )
		return;

	if ( voice.parts.empty ( ) ) {

		hearing_start_voice ( state, voice, how );

		return;

	}

	if ( hearing_sounds ( state, voice ) ) {

		voice.started = true;
		hearing_steer_voice ( state, voice, how );

		return;

	}

	if ( !voice.again ) {

		voice.done = voice.started;

		return;

	}

	voice.waits -= static_cast < float > ( seconds );

	if ( voice.waits <= 0.0f )
		hearing_start_voice ( state, voice, how );

}
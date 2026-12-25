#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/speaking/speaking.h"
#include "play/captioning/captioning.h"
#include "play/conductor/conductor.h"
#include "play/control/control.h"
#include "play/microphone/microphone.h"
#include "play/latency/latency.h"
#include "play/music/music.h"
#include "play/overhearing/overhearing.h"
#include "play/blocks/blocks.h"
#include "play/driving/driving.h"
#include "play/shelf/shelf.h"
#include "play/sound_log/sound_log.h"
#include "play/spatial/listeners/listeners.h"
#include "play/spatial/motion/motion.h"
#include "play/spatial/air/air.h"
#include "play/spatial/ambience/ambience.h"
#include "play/spatial/echoes/echoes.h"
#include "play/spatial/routes/routes.h"
#include "play/spatial/walls/walls.h"
#include "play/speakers/speakers.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/mixing/desk/desk.h"
#include "sound/mixing/rig/rig.h"
#include "sound/outputs/outlet/outlet.h"
#include "sound/sources/clip/clip.h"
#include "sdk/lathe/lathe.h"
#include "os/devices/sound_device/sound_device.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"

#define HEARING_STALE -2
#define HEARING_SYSTEM "lathe_hear"
#define HEARING_RATE 48000
#define HEARING_PERIOD 480
#define HEARING_CLIPS_MOST 256
#define HEARING_PITCH_LEAST 0.05f
#define HEARING_PITCH_MOST 8.0f
#define HEARING_FOLDER "sounds"
#define HEARING_GLIDE 256
#define HEARING_MIXER_LOOK 500000000ll
#define HEARING_COMMANDS 4096
#define HEARING_KEPT_MOST 0.5
#define HEARING_FADE_MOST 60.0f
#define HEARING_OUTPUT_LOOK 1000000000ll
#define HEARING_LOOSE 0x8000000000000000ull
#define HEARING_NOTE_PACED 64
#define HEARING_NOTE_TIMED 128

namespace play {

	struct hearing_clip {

		stock::text path;
		stock::text from;
		sound::clip* clip = nullptr;
		bool failed = false;
		bool held = false;
		bool spare = false;
		bool fixed = false;

	};

	struct hearing_part {

		sound::voice_id voice;
		stock::text path;
		float gain = 1.0f;
		float pitch = 1.0f;

	};

	struct hearing_voice {

		uint64_t key = 0;
		stock::text path;
		stock::list < hearing_part > parts;
		bool again = false;
		float waits = 0.0f;
		int32_t route = MIXER_MASTER;
		bool seen = false;
		bool started = false;
		bool done = false;
		float gain = 0.0f;
		float speed = 1.0f;
		sound::band_levels tone;
		int32_t echo_bus = RIG_NONE;
		float echo = 0.0f;
		motion moving;

	};

	struct hearing_loose {

		uint64_t key = 0;
		stock::text path;
		stock::text bus;
		stock::vector3d place;
		lathe::sound_3d settings;

	};

	struct hearing_line {

		stock::text name;
		stock::text bus;
		float decibels = 0.0f;
		bool heard = false;

	};

	struct hearing_way {

		float gain = 0.0f;
		stock::vector3 toward;
		float bend = 1.0f;
		sound::band_levels tone;

	};

	enum class hearing_moment : uint8_t {

		FRAME,
		AHEAD,
		TICK,

	};

	struct hearing_early {

		uint64_t sound = 0;
		int32_t played = 0;
		int32_t met = 0;

	};

	struct tone_file {

		stock::text path;
		sound::block_kind* kind = nullptr;
		stock::list < stock::text > grains;
		int64_t stamp = -1;
		int64_t size = -1;

	};

	struct hearing_state {

		sound::mixer mixer;
		os::sound_stream* stream = nullptr;
		sound::outlet out;
		int64_t output_looked = 0;
		stock::text root;
		const content::spoken_files* spoken = nullptr;
		stock::list < hearing_clip > clips;
		stock::list < sound::clip* > retired;
		stock::list < hearing_voice > voices;
		music_state music;
		speakers_state speakers;
		music_state songs;
		conductor band;
		overhearing ears;
		block_rack rack;
		stock::list < tone_file > tones;
		driving_state drives;
		const stock::list < code::module_block >* coded = nullptr;
		microphone input;
		control_desk control;
		latency_state late;
		sound_log log;
		sound_shelf shelf;
		captioning_state captions;
		stock::list < hearing_loose > loose;
		uint64_t loose_made = 0;
		bool aloud = false;
		stock::list < listener > listeners;
		air around;
		walls between;
		routes ways;
		echoes room;
		ambience_state places;
		sound::effect_unit* room_unit = nullptr;
		int32_t room_bus = RIG_NONE;
		int32_t room_parent = MIXER_MASTER;
		double view_time = -1.0;
		int32_t played = 0;
		sound::voice_id latest;
		sound::voice_id saying;
		int64_t held_seen = 0;
		stock::text problem;
		stock::text mixer_file;
		sound::desk desk;
		sound::desk_rig rig;
		int64_t mixer_stamp = -1;
		int64_t mixer_size = -1;
		int64_t mixer_looked = 0;
		int32_t reloads = 0;
		stock::text mixer_problem;
		stock::text mood;
		stock::list < float > unheard;
		bool keeping = false;
		double owed = 0.0;
		bool drawn = false;
		stock::list < hearing_early > early;
		int64_t early_tick = 0;
		hearing_moment moment = hearing_moment::FRAME;
		bool hushed = false;
		bool noting = false;
		stock::list < uint8_t > noted;

		hearing_state ( ) = default;

		hearing_state ( const hearing_state& ) = delete;

		hearing_state& operator = ( const hearing_state& ) = delete;

		~hearing_state ( );

	};

	bool hearing_start ( hearing_state& state, bool aloud );

	sound::mixer_settings hearing_settings ( const hearing_state& state );

	bool hearing_aloud ( hearing_state& state );

	bool hearing_open ( hearing_state& state );

	void hearing_close ( hearing_state& state );

	bool hearing_match ( hearing_state& state, int32_t channels, int32_t sample_rate );

	void hearing_follow_output ( hearing_state& state );

	void hearing_stop ( hearing_state& state );

	void hearing_fill ( void* given, float* frames, int32_t frame_count, int32_t channels );

	void hearing_tick ( hearing_state& state, world::world& in, double seconds );

	void hearing_pass ( hearing_state& state, double seconds );

	void hearing_keep_time ( hearing_state& state );

	int64_t hearing_elapsed ( hearing_state& state, bool by_sound, int64_t clock );

	bool hearing_mixer_load ( hearing_state& state );

	bool hearing_mixer_apply ( hearing_state& state, int32_t fade_frames );

	bool hearing_mixer_check ( hearing_state& state );

	void hearing_mixer_fail ( hearing_state& state, const stock::text& why );

	void hearing_code ( hearing_state& state );

	sound::voice_id hearing_voice_of ( hearing_state& state, const stock::text& path, const sound::voice_settings& how, bool wait, bool& known );

	sound::block_kind* hearing_rig_block ( void* owner, const stock::text& name );

	void hearing_drive ( hearing_state& state, double seconds );

	bool hearing_mood ( hearing_state& state, const char* name, float seconds );

	int32_t hearing_bus ( hearing_state& state, const char* name );

	int32_t hearing_frames ( const hearing_state& state, float seconds );

	float hearing_speed ( float speed );

	stock::text hearing_path ( const hearing_state& state, const stock::text& path );

	const sound::clip* hearing_rig_clip ( void* owner, const stock::text& file );

	const sound::clip* hearing_clip_of ( hearing_state& state, const stock::text& path, bool wait = false );

	void hearing_shed ( hearing_state& state );

	void hearing_begin ( hearing_state& state, int64_t tick, hearing_moment moment );

	bool hearing_heard ( hearing_state& state, uint64_t sound );

	void hearing_again ( hearing_state& state, const stock::text& path );

	bool hearing_reload ( hearing_state& state, const stock::text& full );

	void hearing_speak ( hearing_state& state, const content::spoken_files& files );

	void hearing_retire ( hearing_state& state );

	bool hearing_once ( hearing_state& state, const stock::text& path, const sound::voice_settings& how );

	void hearing_caption ( hearing_state& state, const stock::text& path, float speed );

	bool hearing_caption_ask ( hearing_state& state, const lathe::sound_request& one );

	bool hearing_say ( hearing_state& state, const lathe::sound_request& one );

	bool hearing_play_at ( hearing_state& state, const lathe::sound_request& one );

	stock::text hearing_named ( const char* name );

	void hearing_pick ( hearing_state& state, const stock::text& path, stock::list < sound::set_pick >& out );

	bool hearing_play ( hearing_state& state, const char* name, const char* bus, float volume, float pitch, float speed = 1.0f );

	void hearing_output_play ( void* listener, const char* name, float volume, float pitch );

	bool hearing_music ( hearing_state& state, const lathe::sound_request& one );

	bool hearing_score ( hearing_state& state, const lathe::sound_request& one );

	void hearing_conduct ( hearing_state& state );

	bool hearing_layer ( hearing_state& state, const lathe::sound_request& one );

	bool hearing_hit ( hearing_state& state, const char* name );

	lathe::sound_facts hearing_look ( const hearing_state& state );

	void hearing_output_look ( void* listener, lathe::sound_facts& facts );

	lathe::bus_facts hearing_listen ( hearing_state& state, const char* bus );

	void hearing_output_listen ( void* listener, const char* bus, lathe::bus_facts& facts );

	void hearing_lines ( const hearing_state& state, stock::list < hearing_line >& out );

	stock::text hearing_bus_name ( const hearing_state& state, int32_t bus );

	stock::text hearing_source_name ( const hearing_state& state, uint64_t source );

	bool hearing_ask ( hearing_state& state, const lathe::sound_request& one );

	void hearing_output_ask ( void* listener, const lathe::sound_request& one );

	void hearing_note ( hearing_state& state, const lathe::sound_request& one );

	void hearing_play_noted ( hearing_state& state, const stock::list < uint8_t >& noted );

	int32_t hearing_microphone ( hearing_state& state, const lathe::microphone_request& one, lathe::microphone_facts* facts );

	int32_t hearing_output_microphone ( void* listener, const lathe::microphone_request& one, lathe::microphone_facts* facts );

	void hearing_add ( world::schedule& plan, hearing_state* state );

	void hearing_run ( world::system_context& context );

	double hearing_since ( hearing_state& state, const world::world& in );

	void hearing_tend ( hearing_state& state, double seconds );

	void hearing_update ( hearing_state& state, world::world& in, double seconds = 0.0 );

	void hearing_emitter ( hearing_state& state, world::world& in, world::entity one, double seconds );

	void hearing_follow ( hearing_state& state, world::world& in, hearing_voice& voice, const lathe::sound_3d& settings, const char* bus, world::entity one, const stock::vector3d& place, const stock::quaternion& turn, double seconds );

	void hearing_block ( hearing_state& state, world::world& in, const listener& ear, const lathe::sound_3d& one, uint64_t key, world::entity source, const stock::vector3d& place, hearing_way& way );

	void hearing_join ( hearing_way& way, float gain, const stock::vector3& toward, const sound::band_levels& tone );

	void hearing_room ( hearing_state& state, world::world& in, double seconds );

	void hearing_ambience ( hearing_state& state, world::world& in, double seconds );

	void hearing_bed ( hearing_state& state, ambience_bed& bed );

	void hearing_shot ( hearing_state& state, const ambience_shot& shot );

	float hearing_echo ( const hearing_state& state, const lathe::sound_3d& one, const stock::vector3d& place );

	bool hearing_room_open ( hearing_state& state, int32_t parent );

	void hearing_room_forget ( hearing_state& state );

	hearing_voice& hearing_keep ( hearing_state& state, uint64_t key, const stock::text& path );

	void hearing_start_voice ( hearing_state& state, hearing_voice& one, const sound::voice_settings& how );

	void hearing_steer_voice ( hearing_state& state, hearing_voice& one, const sound::voice_settings& how );

	bool hearing_sounds ( const hearing_state& state, const hearing_voice& one );

	void hearing_hush ( hearing_state& state, hearing_voice& one, int32_t fade_frames );

	hearing_way hearing_shape ( const listener& ear, const air& around, const lathe::sound_3d& one, const stock::vector3d& place, const stock::quaternion& turn, const motion& moving );

}